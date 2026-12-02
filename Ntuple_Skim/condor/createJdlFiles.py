#!/usr/bin/env python3
"""Prepare a frozen Ntuple payload and JDL files. Never submits or changes EOS."""
import argparse
from datetime import datetime, timezone
import importlib.util
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import subprocess
import sys
import tarfile
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
NTUPLE = HERE.parent
sys.path.insert(0, str(NTUPLE))
import workflow as wf


def dependencies(value, years):
    result = set()
    if isinstance(value, dict):
        for key, child in value.items():
            if key == "eras":
                for year in years:
                    result.update(dependencies(child[year], years))
            else:
                result.update(dependencies(child, years))
    elif isinstance(value, list):
        for child in value:
            result.update(dependencies(child, years))
    elif isinstance(value, str) and value.startswith("weight/"):
        path = PurePosixPath(value)
        if ".." in path.parts:
            raise ValueError("Invalid correction path: " + value)
        result.add(value)
    return result


def main(argv=None):
    spec = importlib.util.spec_from_file_location("ntuple_inputs", NTUPLE / "NtupleInputs.py")
    config = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(config)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--years", nargs="+", choices=wf.YEARS, default=config.Years)
    parser.add_argument("--decays", nargs="+", choices=wf.DECAYS, default=config.Decays)
    parser.add_argument("--samples", nargs="+")
    parser.add_argument("--systematics", nargs="+")
    parser.add_argument("--jobs", type=int, help="Override the existing per-sample job reduction")
    parser.add_argument("--input-json", type=Path, default=NTUPLE.parent / "Skim_NanoAOD/normalization/Run2_normalization.json")
    parser.add_argument("--submission-dir", type=Path, default=HERE / "tmpSub")
    parser.add_argument("--output-base", default=config.outNtupleDir)
    parser.add_argument("--eos-host", default="root://eoscms.cern.ch")
    parser.add_argument("--proxy", type=Path, default=Path(os.environ.get("X509_USER_PROXY", str(Path.home() / ("x509up_u" + str(os.getuid()))))))
    parser.add_argument("--memory", type=int, default=9216)
    parser.add_argument("--plan-only", action="store_true", help="Print job counts without building or writing anything")
    args = parser.parse_args(argv)
    if not re.fullmatch(r"/store/[A-Za-z0-9_./-]+", args.output_base) or ".." in Path(args.output_base).parts:
        raise ValueError("Output base must be an EOS /store path")
    args.eos_host = args.eos_host.rstrip("/")
    if not re.fullmatch(r"root://[A-Za-z0-9.-]+(?::[0-9]+)?", args.eos_host):
        raise ValueError("Invalid EOS host")
    if args.memory < 1 or args.jobs is not None and args.jobs < 1:
        raise ValueError("Memory/job counts must be positive")
    samples = wf.sample_inputs(args.input_json, args.years)
    cross_sections = wf.load(NTUPLE / "config/SampleNormalizer.json")["cross_sections_pb"]
    selected, jobs = {}, []
    for year in args.years:
        selected[year] = {}
        if args.samples:
            missing = set(args.samples) - set(samples[year])
            if missing:
                raise ValueError("Unknown samples in " + year + ": " + ", ".join(sorted(missing)))
        for sample, info in samples[year].items():
            if args.samples and sample not in args.samples:
                continue
            if info["is_mc"] and sample not in cross_sections:
                raise ValueError("No Ntuple cross section for " + sample)
            selected[year][sample] = info
            total = args.jobs or config.reducedJob(len(info["files"]), sample)
            if total < 1 or total > info["selected_events"]:
                raise ValueError("Invalid job count for " + sample)
            for decay in args.decays:
                allowed = config.get_syst_List(year, decay)
                systematics = args.systematics or allowed
                if set(systematics) - set(allowed):
                    raise ValueError("Unsupported systematic for " + year + "/" + decay)
                for syst in systematics:
                    if not info["is_mc"] and syst != "JetBase":
                        continue
                    if decay == "Dilep" and "Signal" in sample and "700" not in sample:
                        continue
                    out_dir = "/".join((args.output_base.rstrip("/"), year, decay, syst))
                    for job in range(1, total + 1):
                        row = wf.job_record(year, decay, syst, sample, job, total, out_dir)
                        wf.input_partition(row, info["files"])
                        jobs.append(row)
    if not jobs or len({job["id"] for job in jobs}) != len(jobs):
        raise ValueError("No jobs selected, or duplicate selections")
    print(json.dumps(dict(samples=sum(map(len, selected.values())), jobs=len(jobs),
                          jobs_by_year={y: sum(j["year"] == y for j in jobs) for y in args.years},
                          submission_directory=str(args.submission_dir.resolve()), eos_changes=False, submitted=False), indent=2))
    if args.plan_only:
        return 0
    destination = args.submission_dir.resolve()
    if destination.exists():
        raise FileExistsError("Submission directory already exists; preserve its logs and choose a new --submission-dir: " + str(destination))
    if os.environ.get("CMSSW_VERSION") != wf.CMSSW or not os.environ.get("SCRAM_ARCH"):
        raise RuntimeError("Initialize " + wf.CMSSW + " before preparing the package")
    # One clean build at preparation; workers run the verified binary in the same release.
    subprocess.run(["make", "-B", "-j2"], cwd=NTUPLE, check=True)
    configs = sorted((NTUPLE / "config").glob("*.json"))
    assets = set()
    for path in configs:
        assets.update(dependencies(wf.load(path), args.years))
    tracked = subprocess.check_output(["git", "ls-files", "-z", "src", "interface"], cwd=NTUPLE).decode().split("\0")
    payload = {name for name in tracked if name and Path(name).suffix in (".h", ".cc", ".cpp")}
    payload.update(("makeNtuple", "makeNtuple.C", "Makefile", "runNtuple.py", "runLocal.sh", "workflow.py", "config/README.txt"))
    payload.update(str(p.relative_to(NTUPLE)) for p in configs)
    payload.update(assets)
    for name in payload:
        path = NTUPLE / name
        if not path.is_file() or not path.resolve().is_relative_to(NTUPLE):
            raise ValueError("Missing or external package dependency: " + name)
    manifest = dict(schema_version=1, created_utc=datetime.now(timezone.utc).isoformat(),
                    source_commit=subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=NTUPLE, text=True).strip(),
                    runtime=dict(release=wf.CMSSW, arch=os.environ["SCRAM_ARCH"]), eos_host=args.eos_host,
                    source_input_json=dict(path=str(args.input_json.resolve()), sha256=wf.digest(args.input_json)),
                    normalization="Input JSON freezes file lists only; producer still reads full-sample ROOT count/sumw.",
                    samples=selected, jobs=jobs, memory=args.memory, proxy=str(args.proxy.resolve()),
                    payload_sha256={name: wf.digest(NTUPLE / name) for name in sorted(payload)})
    destination.mkdir(parents=True, exist_ok=False)
    (destination / "log").mkdir()
    wf.save(destination / "production.json", manifest)
    with tarfile.open(destination / "Ntuple_Skim.tar.gz", "w:gz", dereference=True) as archive:
        for name in sorted(payload):
            archive.add(NTUPLE / name, arcname="Ntuple_Skim/" + name)
        archive.add(destination / "production.json", arcname="Ntuple_Skim/production.json")
    shutil.copy2(HERE / "runMakeNtuple.sh", destination / "runMakeNtuple.sh")
    submit = ['#!/bin/bash', 'set -e', 'cd -- "$(dirname -- "$0")"']
    for year in args.years:
        rows = [j for j in jobs if j["year"] == year]
        if not rows:
            continue
        filename = "submitJobs_" + year + ".jdl"
        (destination / filename).write_text(wf.jdl_text(rows, memory=args.memory, proxy=args.proxy.resolve(),
                                                     production_sha=wf.digest(destination / "production.json")))
        submit.append("condor_submit " + filename)
    (destination / "condorSubmit.sh").write_text("\n".join(submit) + "\n")
    wf.save(destination / "package.json", dict(archive_sha256=wf.digest(destination / "Ntuple_Skim.tar.gz"),
             manifest_sha256=wf.digest(destination / "production.json"),
             wrapper_sha256=wf.digest(destination / "runMakeNtuple.sh"), jobs=len(jobs), correction_files=len(assets)))
    print("Prepared only; no jobs submitted and no EOS commands executed.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as error:
        print("ERROR: " + str(error), file=sys.stderr)
        raise SystemExit(1)

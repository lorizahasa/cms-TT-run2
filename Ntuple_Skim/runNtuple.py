#!/usr/bin/env python3
"""Run one frozen or local Ntuple job, validate it, and optionally stage it out."""
import argparse
from datetime import datetime, timezone
import os
from pathlib import Path
import subprocess
import sys
sys.dont_write_bytecode = True
import workflow as wf

HERE = Path(__file__).resolve().parent


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("year", choices=wf.YEARS)
    parser.add_argument("decay", choices=wf.DECAYS)
    parser.add_argument("systematic")
    parser.add_argument("sample")
    parser.add_argument("job", type=int)
    parser.add_argument("total", type=int)
    parser.add_argument("output_dir", help="Local directory with --local; EOS /store directory otherwise")
    parser.add_argument("--local", action="store_true", help="Keep output locally; never call EOS transfer tools")
    parser.add_argument("--input-json", type=Path, default=HERE.parent / "Skim_NanoAOD/normalization/Run2_normalization.json")
    parser.add_argument("--dry-run", action="store_true", help="Print the plan without building, processing or transferring")
    parser.add_argument("--overwrite", action="store_true", help="Allow replacing the exact local output filename")
    args = parser.parse_args(argv)
    report_path = None
    report = dict(status="failed", phase="planning", started_utc=datetime.now(timezone.utc).isoformat())
    try:
        job = wf.job_record(args.year, args.decay, args.systematic, args.sample, args.job, args.total, args.output_dir)
        manifest_path = HERE / "production.json"
        manifest = wf.load(manifest_path) if manifest_path.exists() else None
        if manifest:
            if manifest.get("schema_version") != 1:
                raise ValueError("Unsupported production manifest")
            info = manifest["samples"][args.year][args.sample]
            report["production_sha256"] = wf.digest(manifest_path)
            frozen = next((row for row in manifest["jobs"] if row["id"] == job["id"]), None)
            if not frozen or (not args.local and frozen != job):
                raise ValueError("Job arguments do not match the frozen production")
            for name, expected in manifest["payload_sha256"].items():
                if wf.digest(HERE / name) != expected:
                    raise ValueError("Packaged input changed: " + name)
        else:
            if not args.local:
                raise ValueError("Batch execution requires production.json from createJdlFiles.py")
            from NtupleInputs import get_syst_List
            if args.systematic not in get_syst_List(args.year, args.decay):
                raise ValueError("Unsupported systematic for this year/decay")
            info = wf.sample_inputs(args.input_json, [args.year])[args.year][args.sample]
        if not info["is_mc"] and args.systematic != "JetBase":
            raise ValueError("Data are produced only for JetBase")
        output_dir = Path(args.output_dir).expanduser().resolve() if args.local else Path(os.environ["_CONDOR_SCRATCH_DIR"]) / "ntuple_output"
        output = output_dir / job["filename"]
        command = [str(HERE / "makeNtuple"), args.decay, args.year, args.sample + "__" + args.systematic,
                   f"{args.job}of{args.total}", str(output_dir), *info["files"]]
        report.update(job=job, command=command, input_files=info["files"], output=str(output))
        if args.dry_run:
            report.update(status="planned", phase="dry_run")
            import json
            print(json.dumps(report, indent=2))
            return 0
        output_dir.mkdir(parents=True, exist_ok=True)
        report_path = Path(os.environ["NTUPLE_JOB_REPORT"]) if not args.local else output.with_suffix(".job.json")
        if output.exists() and args.local and not args.overwrite:
            report_path = None
            raise FileExistsError("Output exists; choose another directory or use --overwrite: " + str(output))
        wf.save(report_path, report)
        if os.environ.get("CMSSW_VERSION") != wf.CMSSW:
            raise RuntimeError("Initialize " + wf.CMSSW + " before running")
        if manifest and os.environ.get("SCRAM_ARCH") != manifest["runtime"]["arch"]:
            raise RuntimeError("Runtime SCRAM_ARCH differs from the frozen package")
        if not manifest:
            report["phase"] = "build"
            wf.save(report_path, report)
            subprocess.run(["make", "-j2"], cwd=HERE, check=True)
        report["phase"] = "input_check"
        wf.save(report_path, report)
        expected = wf.expected_entries(job, info["files"])
        report.update(expected_processed=expected, phase="processing", executable_sha256=wf.digest(HERE / "makeNtuple"))
        wf.save(report_path, report)
        environment = os.environ.copy()
        environment["NTUPLE_CONFIG_DIR"] = str(HERE / "config")
        completed = subprocess.run(command, cwd=HERE, env=environment)
        report["producer_returncode"] = completed.returncode
        if completed.returncode:
            raise RuntimeError("makeNtuple failed with status " + str(completed.returncode))
        report["phase"] = "validation"
        wf.save(report_path, report)
        report["validation"] = wf.validate_output(output, expected, "Signal" in args.sample and args.decay == "Semilep")
        report["output_sha256"] = wf.digest(output)
        if not args.local:
            report["phase"] = "transfer"
            wf.save(report_path, report)
            host = manifest["eos_host"]
            destination = host + "//" + args.output_dir.strip("/") + "/" + job["filename"]
            # No EOS removal command: create the path and copy this exact validated file.
            subprocess.run(["xrdfs", host, "mkdir", "-p", args.output_dir], check=True)
            subprocess.run(["xrdcp", "--force", "--cksum", "adler32", str(output), destination], check=True)
            report["destination"] = destination
        report.update(status="complete", phase="finished", ended_utc=datetime.now(timezone.utc).isoformat())
        wf.save(report_path, report)
        print("NTUPLE_JOB_COMPLETE " + job["id"], flush=True)
        return 0
    except Exception as error:
        report.update(error=str(error), ended_utc=datetime.now(timezone.utc).isoformat())
        if report_path:
            wf.save(report_path, report)
        print("ERROR: Ntuple job: " + str(error), file=sys.stderr, flush=True)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())

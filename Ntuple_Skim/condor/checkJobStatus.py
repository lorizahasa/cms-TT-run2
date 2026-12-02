#!/usr/bin/env python3
"""Validate frozen Ntuple jobs and prepare retries. Never submits or changes EOS."""
import argparse
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from datetime import datetime, timezone
import fcntl
import multiprocessing
import os
from pathlib import Path
import shutil
import subprocess
import sys
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import workflow as wf


def check_job(item):
    job, info, host, local_base, report, executable, production_sha = item
    try:
        if not report or report.get("status") != "complete" or report.get("producer_returncode") != 0:
            raise RuntimeError("Missing successful completion report")
        if report.get("executable_sha256") != executable:
            raise RuntimeError("Completion report belongs to a different executable")
        if report.get("production_sha256") != production_sha:
            raise RuntimeError("Completion report belongs to a different production")
        path = (str(Path(local_base) / job["year"] / job["decay"] / job["systematic"] / job["filename"])
                if local_base else host + "/" + job["output_dir"] + "/" + job["filename"])
        if not local_base and report.get("destination") != path:
            raise RuntimeError("Completion report has the wrong transfer destination")
        expected = wf.expected_entries(job, info["files"])
        result = wf.validate_output(path, expected, "Signal" in job["sample"] and job["decay"] == "Semilep")
        if result["uuid"] != report.get("validation", {}).get("uuid"):
            raise RuntimeError("Output UUID differs from the validated job output (stale/wrong file)")
        return job["id"], dict(status="complete", validation=result)
    except Exception as error:
        return job["id"], dict(status="failed", error=str(error))


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--submission-dir", type=Path, default=HERE / "tmpSub")
    parser.add_argument("--workers", type=int, default=4)
    parser.add_argument("--all", action="store_true", help="Recheck passed jobs too; default checks unresolved jobs after round one")
    parser.add_argument("--offline", action="store_true", help="Skip queue lookup for an inactive production or local tests")
    parser.add_argument("--local-output-base", type=Path, help="Read local YEAR/DECAY/SYSTEMATIC outputs instead of EOS")
    args = parser.parse_args(argv)
    if args.workers < 1:
        raise ValueError("Workers must be positive")
    directory = args.submission_dir.resolve()
    manifest_path = directory / "production.json"
    if not manifest_path.is_file():
        raise ValueError("No frozen production.json. Preserve legacy tmpSub and prepare a fresh submission directory.")
    manifest = wf.load(manifest_path)
    package = wf.load(directory / "package.json")
    if manifest.get("schema_version") != 1:
        raise ValueError("Unsupported production manifest")
    if (wf.digest(directory / "Ntuple_Skim.tar.gz") != package["archive_sha256"]
            or wf.digest(directory / "production.json") != package["manifest_sha256"]
            or wf.digest(directory / "runMakeNtuple.sh") != package["wrapper_sha256"]):
        raise ValueError("Frozen package/wrapper changed; do not mix productions")
    lock = (directory / "check.lock").open("a")
    fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    state_path = directory / "check_state.json"
    state = wf.load(state_path) if state_path.exists() else dict(round=0, manifest_sha256=wf.digest(manifest_path), results={})
    if state["manifest_sha256"] != wf.digest(manifest_path):
        raise ValueError("Production changed since the previous check")
    queued = {}
    if not args.offline:
        if not shutil.which("condor_q"):
            raise RuntimeError("condor_q unavailable; use --offline only for an inactive production")
        import json
        query = subprocess.run(["condor_q", "-json", "-attributes", "NtupleJobId,NtupleProductionSHA,JobStatus"], check=True, text=True, capture_output=True, timeout=60)
        identities = {job["id"] for job in manifest["jobs"]}
        queued = {row["NtupleJobId"]: row["JobStatus"] for row in json.loads(query.stdout)
                  if row.get("NtupleJobId") in identities and row.get("NtupleProductionSHA") == state["manifest_sha256"]}
    reports = {}
    report_files = list(directory.glob("log*/*.report.json"))
    if args.local_output_base:
        report_files += list(args.local_output_base.rglob("*.job.json"))
    for path in sorted(report_files, key=lambda p: p.stat().st_mtime_ns):
        try:
            report = wf.load(path)
            if "job" in report and report.get("production_sha256") == state["manifest_sha256"]:
                reports[report["job"]["id"]] = report
        except (ValueError, KeyError):
            continue
    pending = []
    for job in manifest["jobs"]:
        identity = job["id"]
        if identity in queued:
            state["results"][identity] = dict(status="queued", condor_status=queued[identity])
        elif args.all or state["results"].get(identity, {}).get("status") != "complete":
            pending.append((job, manifest["samples"][job["year"]][job["sample"]], manifest["eos_host"],
                            str(args.local_output_base.resolve()) if args.local_output_base else None,
                            reports.get(identity), manifest["payload_sha256"]["makeNtuple"], state["manifest_sha256"]))
    if args.workers == 1:
        results = map(check_job, pending)
        for identity, result in results:
            state["results"][identity] = result
    else:
        with ProcessPoolExecutor(max_workers=args.workers, mp_context=multiprocessing.get_context("spawn")) as pool:
            for identity, result in pool.map(check_job, pending):
                state["results"][identity] = result
    state["round"] += 1
    state["checked_utc"] = datetime.now(timezone.utc).isoformat()
    wf.save(state_path, state)
    retries = [j for j in manifest["jobs"] if state["results"][j["id"]]["status"] == "failed"]
    label = f"round_{state['round']:03d}"
    log_dir = "log_" + label
    (directory / log_dir).mkdir(exist_ok=False)
    wf.save(directory / ("failed_jobs_" + label + ".json"), retries)
    if retries:
        filename = "resubmit_" + label + ".jdl"
        (directory / filename).write_text(wf.jdl_text(retries, log_dir, manifest["memory"], manifest["proxy"], state["manifest_sha256"]))
        (directory / ("resubmit_" + label + ".sh")).write_text('#!/bin/bash\nset -e\ncd -- "$(dirname -- "$0")"\ncondor_submit ' + filename + '\n')
    print(dict(round=state["round"], checked=len(pending), counts=dict(Counter(r["status"] for r in state["results"].values())), retry_jobs=len(retries)))
    print("Retry files prepared only. Queued/held jobs are excluded; no jobs submitted and no EOS changes.")
    return 0 if not retries and not queued else 1


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as error:
        print("ERROR: " + str(error), file=sys.stderr)
        raise SystemExit(2)

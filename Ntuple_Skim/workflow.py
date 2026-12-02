"""Shared input, job and ROOT-output checks for local and Condor execution."""
import hashlib
import json
import math
from pathlib import Path
import re

YEARS = ("2016Pre", "2016Post", "2017", "2018")
DECAYS = ("Semilep", "Dilep")
CMSSW = "CMSSW_14_1_0_pre4"


def load(path):
    return json.loads(Path(path).read_text())


def save(path, data):
    path = Path(path)
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(json.dumps(data, indent=2, allow_nan=False) + "\n")
    temporary.replace(path)


def digest(path):
    result = hashlib.sha256()
    with Path(path).open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            result.update(block)
    return result.hexdigest()


def token(value):
    if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*", value) or "__" in value:
        raise ValueError("Invalid selection name: " + value)
    return value


def sample_inputs(path, years):
    source = load(path)
    if source.get("schema_version") != 1 or source.get("status") != "complete" or source.get("normalization_ready") is not True:
        raise ValueError("Input JSON must be a completed skim normalization export")
    selected = {}
    for year in years:
        if year not in YEARS or year not in source["samples"]:
            raise ValueError("Unavailable input year: " + year)
        selected[year] = {}
        for sample, info in source["samples"][year].items():
            token(sample)
            files = info["files"]
            if not isinstance(files, list) or not files or len(files) != len(set(files)):
                raise ValueError("Missing/duplicate skim files: " + year + "/" + sample)
            if any(not isinstance(f, str) or not f or any(c.isspace() for c in f) for f in files):
                raise ValueError("Invalid input URI: " + sample)
            if len(files) != info["expected_jobs"] or info["validated_jobs"] != info["expected_jobs"]:
                raise ValueError("Incomplete skim sample: " + year + "/" + sample)
            if type(info["selected_events"]) is not int or info["selected_events"] <= 0:
                raise ValueError("Sample has no usable skim entries: " + sample)
            if type(info["is_mc"]) is not bool or info["is_mc"] != ("Data" not in sample):
                raise ValueError("Data/MC classification mismatch: " + sample)
            selected[year][sample] = {k: info[k] for k in
                ("files", "is_mc", "selected_events", "genEventCount", "genEventSumw")}
    return selected


def job_record(year, decay, systematic, sample, job, total, output_dir):
    if year not in YEARS or decay not in DECAYS:
        raise ValueError("Unsupported year or decay")
    token(systematic)
    token(sample)
    if not 1 <= job <= total:
        raise ValueError("Require 1 <= JOB <= TOTAL")
    return dict(id="__".join((year, decay, systematic, sample, f"{job}of{total}")),
                year=year, decay=decay, systematic=systematic, sample=sample,
                job=job, total=total, output_dir=output_dir,
                filename=f"{sample}_Ntuple_{job}of{total}.root")


def arguments(job):
    return [job[k] for k in ("year", "decay", "systematic", "sample")] + [str(job["job"]), str(job["total"]), job["output_dir"]]


def input_partition(job, files):
    """Match makeNtuple's existing file-versus-entry split, without changing it."""
    if job["total"] > 1 and len(files) >= job["total"]:
        per_job = 1.0 * len(files) / job["total"]
        if int(job["total"] * per_job) != len(files):
            raise ValueError("Legacy file-split rounding would omit an input file; choose another job count")
        return files[int((job["job"] - 1) * per_job):int(job["job"] * per_job)], False
    return files, job["total"] > 1


def expected_entries(job, files):
    import ROOT
    assigned, split_entries = input_partition(job, files)
    count = 0
    for name in assigned:
        source = ROOT.TFile.Open(name, "READ")
        if not source or source.IsZombie() or not source.Get("Events"):
            if source:
                source.Close()
            raise RuntimeError("Cannot inspect skim input: " + name)
        try:
            count += int(source.Get("Events").GetEntries())
        finally:
            source.Close()
    if split_entries:
        per_job = int(1.0 * count / job["total"])
        start = (job["job"] - 1) * per_job
        end = count if job["job"] == job["total"] else job["job"] * per_job
        count = end - start
    if count <= 0:
        raise RuntimeError("Job would process no input entries: " + job["id"])
    return count


def validate_output(path, expected, channel_cutflows):
    import ROOT
    source = ROOT.TFile.Open(str(path), "READ")
    if not source or source.IsZombie():
        raise RuntimeError("Cannot read output: " + str(path))
    try:
        if source.TestBit(ROOT.TFile.kRecovered):
            raise RuntimeError("Recovered/incomplete ROOT output")
        names = ["nSkim", "hCount", "hCutflow"] + (["hCutflowEle", "hCutflowMu"] if channel_cutflows else [])
        tree = source.Get("AnalysisTree")
        if not tree or not tree.InheritsFrom("TTree"):
            raise RuntimeError("Missing AnalysisTree")
        histograms = {name: source.Get(name) for name in names}
        if any(not h or not h.InheritsFrom("TH1") for h in histograms.values()):
            raise RuntimeError("Missing bookkeeping histogram")
        entries = int(tree.GetEntries())
        for branch in tree.GetListOfBranches():
            if branch.GetEntries() != entries:
                raise RuntimeError("Incomplete branch: " + branch.GetName())
        for name in ("Event_run", "Event_number", "Event_is_data", "Event_pass_presel_mu",
                     "Event_pass_presel_ele", "Weight_lumi", "Weight_gen", "Weight_pu",
                     "Weight_btag", "Weight_ttag", "Weight_mu", "Weight_ele", "Weight_pho", "Reco_st", "Reco_mass_T"):
            if not tree.GetBranch(name):
                raise RuntimeError("Missing output branch: " + name)
        counts = [histograms["nSkim"].GetBinContent(histograms["nSkim"].FindBin(0)),
                  histograms["hCount"].GetBinContent(1), histograms["hCutflow"].GetBinContent(1)]
        if any(not math.isfinite(c) or c != expected for c in counts):
            raise RuntimeError(f"Processed-input count mismatch: expected {expected}, found {counts}")
        if histograms["hCutflow"].GetBinContent(8) != entries:
            raise RuntimeError("Selected-event count differs between tree and cutflow")
        for name in names[2:]:
            h = histograms[name]
            values = [h.GetBinContent(i) for i in range(1, 9)]
            if values[0] != expected or any(v < 0 or not math.isfinite(v) for v in values) or any(a < b for a, b in zip(values, values[1:])):
                raise RuntimeError("Invalid cumulative cutflow: " + name)
        # Empty selected samples are valid. Read actual payloads when present.
        for entry in sorted({0, entries - 1}) if entries else []:
            if tree.GetEntry(entry) <= 0:
                raise RuntimeError("Unreadable output entry: " + str(entry))
        return dict(processed=expected, selected=entries, branches=len(tree.GetListOfBranches()),
                    bytes=int(source.GetSize()), uuid=source.GetUUID().AsString())
    finally:
        source.Close()


def jdl_text(jobs, report_dir="log", memory=9216, proxy=None, production_sha=""):
    if not re.fullmatch(r"[A-Za-z0-9_/-]+", report_dir) or ".." in Path(report_dir).parts:
        raise ValueError("Invalid log directory")
    proxy_line = "" if not proxy else "x509userproxy = " + json.dumps(str(proxy)) + "\n"
    header = ("Universe = vanilla\nExecutable = runMakeNtuple.sh\n"
        "should_transfer_files = YES\nwhen_to_transfer_output = ON_EXIT\n"
        "transfer_input_files = Ntuple_Skim.tar.gz\ntransfer_output_files = job_report.json\n"
        f'transfer_output_remaps = "job_report.json={report_dir}/log_$(Cluster)_$(Process).report.json"\n'
        "use_x509userproxy = true\n" + proxy_line +
        f"request_memory = {int(memory)}\nrequest_cpus = 1\n"
        f"Output = {report_dir}/log_$(Cluster)_$(Process).stdout\n"
        f"Error = {report_dir}/log_$(Cluster)_$(Process).stderr\n"
        f"Log = {report_dir}/log_$(Cluster)_$(Process).condor\n"
        "on_exit_hold = (ExitBySignal == true) || (ExitCode != 0)\n" +
        "+NtupleProductionSHA = " + json.dumps(production_sha) + "\n\n")
    rows = []
    for job in jobs:
        args = arguments(job)
        if any(not re.fullmatch(r"[A-Za-z0-9_./-]+", value) for value in args):
            raise ValueError("Unsafe JDL argument")
        rows.append('+NtupleJobId = "' + job["id"] + '"\nArguments = "' + " ".join(args) + '"\nQueue 1\n\n')
    return header + "".join(rows)

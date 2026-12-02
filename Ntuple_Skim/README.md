# Ntuple production on `revamp`

The producer reads the completed NanoAOD skims and writes `AnalysisTree` plus
bookkeeping and cutflow histograms. Selection, corrections, reconstruction,
input branches and output writing have separate C++ responsibilities.
Settings are in [`config/`](config/README.txt); fixed and deferred issues are
recorded in [`fixed_bug.txt`](fixed_bug.txt).

## Environment and inputs

Use the existing `CMSSW_14_1_0_pre4` project. From its `src/` directory:

```bash
source /cvmfs/cms.cern.ch/cmsset_default.sh
eval "$(scram runtime -sh)"
cd cms-TT-run2/Ntuple_Skim
export X509_USER_PROXY="$HOME/x509up_u$(id -u)"
voms-proxy-init -voms cms -out "$X509_USER_PROXY"
```

ROOT, correctionlib and nlohmann JSON are supplied by this CMSSW environment.
The era-specific correction files must be present under `weight/`.

The default input file is
`../Skim_NanoAOD/normalization/Run2_normalization.json`. It is a production
export, not a tracked source file. Generate a completed export using the
[skim finalization instructions](../Skim_NanoAOD/condor/README.md). Both local
execution and Condor preparation accept `--input-json /path/to/export.json`.
The export must be complete and normalization-ready for every requested era.
The old `sample/FilesSkim_*.sh` lists are not used by these wrappers.

The JSON supplies input file lists only. The producer still reads the full
sample's ROOT generator counts and sum of weights for normalization, including
files outside the job's assigned processing split.

## Run locally

From `Ntuple_Skim/`:

```bash
bash runLocal.sh 2016Post Semilep JetBase SignalSpin12_M800 1 1 ./local_output --dry-run
bash runLocal.sh 2016Post Semilep JetBase SignalSpin12_M800 1 1 ./local_output
```

The argument order is:

```text
YEAR DECAY SYSTEMATIC SAMPLE JOB TOTAL OUTPUT_DIR
```

- Eras: `2016Pre`, `2016Post`, `2017`, `2018`.
- Modes: `Semilep` or `Dilep`. `Semilep` retains both lepton channels in the
  output; it does not select only the muon or electron channel.
- `JetBase` is nominal. Supported variations are listed by
  `get_syst_List()` in `NtupleInputs.py`. Data use `JetBase` only.
- `JOB` is one-based. `1 1` runs the full sample; `1 10` runs the first of
  ten processing partitions with the full-sample normalization retained.

The wrapper builds the current executable, runs it and validates the output.
`--dry-run` prints the plan without building, processing or writing output.
An existing ROOT output is refused unless `--overwrite` is explicitly used.
Local execution never transfers to EOS.

The example writes:

```text
local_output/SignalSpin12_M800_Ntuple_1of1.root
local_output/SignalSpin12_M800_Ntuple_1of1.job.json
```

The JSON report records inputs, command, executable hash, exit status and
validation results. Run `bash runLocal.sh --help` for all options.

## Prepare Condor jobs

Inspect the plan first. This does not build, submit or contact EOS:

```bash
python3 condor/createJdlFiles.py --years 2016Post --samples SignalSpin12_M800 --systematics JetBase --plan-only
```

Prepare that selection in a fresh local submission directory:

```bash
python3 condor/createJdlFiles.py --years 2016Post --samples SignalSpin12_M800 --systematics JetBase --submission-dir condor/production_example
```

To prepare all four eras instead, with configured samples and systematics:

```bash
python3 condor/createJdlFiles.py --years 2016Pre 2016Post 2017 2018 --decays Semilep --submission-dir condor/production_run2
```

These commands only prepare files. They freeze the executable, configuration,
needed correction inputs, file lists, explicit jobs and release/architecture
in the submission directory. Workers use the prebuilt executable. Existing
submission directories, including legacy `condor/tmpSub`, are refused and
preserved. Use a new directory name for another production.

Without explicit selections, the settings come from `NtupleInputs.py`.
Useful overrides include `--decays`, `--systematics`, `--jobs`, `--input-json`,
`--output-base`, `--eos-host`, `--proxy` and `--memory`.

## Submit and check, when ready

Submission is a separate manual action:

```bash
bash condor/production_example/condorSubmit.sh
```

The default EOS output layout is:

```text
root://eoscms.cern.ch//store/group/phys_b2g/lhasa/Output/cms-TT-run2/Ntuple_Skim/YEAR/DECAY/SYSTEMATIC/SAMPLE_Ntuple_JOBofTOTAL.root
```

It follows `outNtupleDir` in `NtupleInputs.py` unless overridden during
preparation. A worker copies only its exact validated ROOT file and can
overwrite that file on retry. No EOS directory or file is deleted.

Check the production in the same CMSSW environment:

```bash
python3 condor/checkJobStatus.py --submission-dir condor/production_example --workers 4
```

The first round checks all finished jobs; subsequent rounds check unresolved
jobs. `--all` rechecks successes too. The checker reads EOS but never changes
it, and prepares retry files without submitting them. Queued jobs, including
held jobs, are excluded to prevent duplicate execution. Resolve held jobs in
the scheduler before preparing another attempt for them.

If a retry file was generated, submit it explicitly when appropriate:

```bash
bash condor/production_example/resubmit_round_001.sh
```

`--offline` skips queue protection and is only for inactive productions or
local tests. Checker return codes are `0` for all complete, `1` for unresolved
or queued jobs, and `2` for a setup/configuration error. Local/batch execution
returns nonzero when setup, processing, validation or transfer fails.

See [`condor/README.txt`](condor/README.txt) for frozen-package details,
completion reports, local mirrors and the exact validation scope. The new
workflow has passed local package/replay and failure-handling checks; actual
Condor execution and EOS stage-out still require a batch validation run.

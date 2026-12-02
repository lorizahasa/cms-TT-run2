Ntuple local and Condor workflow
===============================
Start with ../README.md for CMSSW/proxy setup and local/batch examples.
Run commands from Ntuple_Skim/. No command below submits unless explicitly
identified as the manual submission step. Preparation and status checking
never create, remove or change EOS files or directories.

Inputs and physics
------------------
The default input is ../Skim_NanoAOD/normalization/Run2_normalization.json.
It must be a completed, normalization-ready skim export. Its file lists replace
the old FilesSkim_*.sh lists; their order is preserved. Override --input-json
when preparing a production or running directly from the source directory.
The JSON is used to select/freeze input files, NOT as a replacement for the
producer's luminosity normalization. Every producer command still receives
the complete sample file list and reads full-sample ROOT generator metadata.
No object selections, correction values, output branches or physics algorithms
are changed by this workflow.

Local execution
---------------
  bash runLocal.sh 2016Post Semilep JetBase SignalSpin12_M800 1 1 ./local_output

Arguments retain YEAR DECAY SYSTEMATIC SAMPLE JOB TOTAL OUTPUT_DIR. Both
lepton channels are produced by Semilep, as before. The wrapper initializes
the existing CMSSW project when needed and builds the current source. Use
--dry-run to print the command without building, processing or writing output.
Use --help for options. Local output is never copied to EOS. An existing
output is refused unless --overwrite is explicitly passed. The adjacent
*.job.json records inputs, command, exit status and validation results.

Preparing a batch production
----------------------------
Initialize CMSSW_14_1_0_pre4, and have a valid delegated X509 proxy for the
eventual workers. Then, for example:

  python3 condor/createJdlFiles.py --years 2016Post --samples SignalSpin12_M800 --systematics JetBase --plan-only
  python3 condor/createJdlFiles.py --years 2016Post --samples SignalSpin12_M800 --systematics JetBase --submission-dir condor/production_example

Without selection arguments, Years/Decays/systematics and reducedJob() still
come from NtupleInputs.py. --jobs overrides the per-sample reduction. Data
have only JetBase; the existing Dilep signal restriction is retained. The
planner refuses job counts affected by the legacy floating-point file-split
rounding edge case rather than silently omitting an input file.

Preparation refuses an existing submission directory, preserving logs and
previous packages. In particular, the legacy condor/tmpSub is left untouched.
Choose a fresh --submission-dir; there is no need to delete an EOS directory.
--output-base and --eos-host select the existing output layout; they do not
contact EOS during preparation. --proxy and --memory are optional overrides.

Preparation builds once, then freezes production.json, a small archive,
the worker wrapper, package hashes, per-year JDLs and condorSubmit.sh. Only
production source/configuration and correction files needed for the selected
eras are packaged. Studies, output ntuples and intermediate object files are
excluded. Do not modify a frozen package, manifest, wrapper or JDL to mix
productions. Prepare another directory when inputs/code/configuration change.

MANUAL submission, only when authorized:
  bash condor/production_example/condorSubmit.sh

The worker sets up the recorded CMSSW release/architecture and runs the
verified prebuilt executable with the frozen configuration and inputs. Build,
setup, processing, validation or transfer failures return nonzero; failed jobs
are held by the JDL. A JSON report is the only explicit transferred output,
avoiding attempts to transfer missing ntuples back to the submit host.

After successful validation, and only in batch mode, the worker creates the
destination path with mkdir -p and copies the exact ntuple with an Adler-32
checksum. It can replace that exact file on retry. There is no EOS removal
command, directory cleanup, wildcard transfer or automatic submission.

Checking and retry preparation
-----------------------------
In the same CMSSW environment:
  python3 condor/checkJobStatus.py --submission-dir condor/production_example --workers 4

This reads completion reports, queries the queue and opens ROOT inputs/output
read-only. It checks unresolved jobs after round one; add --all to recheck
previously successful jobs. Separate logs/state/retry files are written locally
for each round. A lock prevents simultaneous checkers for one production.
Queued jobs, including held jobs, are excluded from retry JDLs to prevent
duplicate execution. Resolve or remove a held scheduler job before preparing
a new attempt for it. The checker does not release or remove scheduler jobs.
It never submits retries. When appropriate, explicitly run the generated:
  bash condor/production_example/resubmit_round_001.sh

Use --offline only when the production is inactive (or for local tests), since
it disables queue protection. --local-output-base PATH checks a local mirror
with YEAR/DECAY/SYSTEMATIC subdirectories and *.job.json reports instead of
EOS output. Input skim headers are still read from their recorded locations.
Return codes are 0 for all complete, 1 for unresolved/queued jobs, 2 for a
checker setup/configuration error. Old productions without production.json
are explicitly refused; their original files and logs are not changed.

Validation scope
----------------
Success requires a zero producer exit, a readable non-recovered AnalysisTree,
required branches, matching branch lengths, processed counts matching the
assigned skim input entries, consistent selected counts/cumulative cutflows,
and readable first/last selected entries. A sample with zero selected events
is valid. Negative MC weights are not rejected. No obsolete trigger-test
histograms or minimum output-size shortcuts are required. Reports are tied
to the frozen production/executable and output UUID to reject stale outputs.
This is a production-completeness check, not a per-event physics comparison
or a full scan of every compressed ROOT basket. EOS stage-out and scheduler
behavior require an eventual authorized batch test; local checks do not
establish that remote destination permissions or proxy lifetimes are adequate.

## Basic setups 
* cmsrel CMSSW_12_6_0
* cd CMSSW_12_6_0/src
* cmsenv
* git clone git@github.com:ravindkv/cms-TT-run2.git


## To produce one skim file from NanoAOD
* cd Skim_NanoAOD
* make clean
* make
* voms-proxy-init -voms cms
* cd sample
* python getFiles.py
* cd ..
* source sample/FilesNano_cff.sh
* ./makeNtuple Semilep 2017 SignalSpin12_M800__JEC_SubTotalRelative_up 1of1 . $SignalSpin12_M800_FileList_2017

### to produce many skim files using the condor setup
* cd condor
* python createJdlFiles.py
* cd tmpSub
* source condorSubmit.sh

Monitor the conodr jobs on linux terminal
* condor_q 
* condor_q -better-analyze 75671743.5
* condor_release rverma -name lpcschedd3.fnal.gov
* condor_qedit rverma RequestMemory 3072 -name lpcschedd3.fnal.gov

Once all condor jobs are finished, check the output Skim directories to collect
failed or corrupted jobs
* python checkJobStatus.py

Resubmit the failed jobs again using
* condor_submit resubmitJobs.jdl

If the jobs are failing multiple times, run them locally
* source condor/tmpSub/localResubmitJobs.sh


## To produce ntuples from skim files on `revamp`

Use CMSSW_14_1_0_pre4 for the restructured ntuple code. From its `src/`
directory, initialize the environment and enter the ntuple directory:

```bash
source /cvmfs/cms.cern.ch/cmsset_default.sh
eval "$(scram runtime -sh)"
cd cms-TT-run2/Ntuple_Skim
```

The input file lists come from a completed skim normalization JSON, by default
`Skim_NanoAOD/normalization/Run2_normalization.json` relative to the repository.
Generate it using the [skim finalization instructions](Skim_NanoAOD/condor/README.md),
or supply another completed export with `--input-json`.

Run one sample locally, keeping the output locally:

```bash
bash runLocal.sh 2016Post Semilep JetBase SignalSpin12_M800 1 1 ./local_output
```

The arguments are `YEAR DECAY SYSTEMATIC SAMPLE JOB TOTAL OUTPUT_DIR`.
The wrapper builds the executable, processes the job and validates its ROOT
output. Add `--dry-run` to inspect the command without processing.

Prepare Condor files in a fresh local directory:

```bash
python3 condor/createJdlFiles.py --years 2016Post --samples SignalSpin12_M800 --systematics JetBase --submission-dir condor/production_example
```

Preparation does not submit jobs or change EOS. See the
[ntuple run instructions](Ntuple_Skim/README.md) for proxy setup, all-era
production, manual submission, output locations and status/retry checks.


## Cutbased analysis on the Ntuple
* cd CBA_Ntuple/Hist_Ntuple/
* cd HistMain
* cd sample
* python getFiles.py
* cd ..
* makeHists.py -s TTbar -y 2017 -r ttyg_Enriched_CR_Resolved --hist Reco_mass_T

### To produce multiple hists from Ntuple
Submit the condor jobs as before




## Gitlab link for the AN
https://gitlab.cern.ch/tdr/notes/AN-21-151
## Gitlab link for the PAS, Paper, Thesis, etc

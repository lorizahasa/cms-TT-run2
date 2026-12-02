#!/bin/bash
set -eo pipefail
echo "All arguements: $*"
if [[ -z ${_CONDOR_SCRATCH_DIR:-} ]]; then
    script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
    exec bash "$script_dir/../runLocal.sh" "$@"
fi
cd "$_CONDOR_SCRATCH_DIR"
export NTUPLE_JOB_REPORT="$_CONDOR_SCRATCH_DIR/job_report.json"
printf '{"status":"failed","phase":"bootstrap"}\n' > "$NTUPLE_JOB_REPORT"
tar -xzf Ntuple_Skim.tar.gz
runtime=./Ntuple_Skim/production.json
release=$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["runtime"]["release"])' "$runtime")
export SCRAM_ARCH
SCRAM_ARCH=$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["runtime"]["arch"])' "$runtime")
[[ $release == CMSSW_14_1_0_pre4 && $SCRAM_ARCH =~ ^[a-zA-Z0-9_]+$ ]] || exit 2
ntuple_proxy=${X509_USER_PROXY:-}
source /cvmfs/cms.cern.ch/cmsset_default.sh
scramv1 project CMSSW "$release"
cd "$release/src"
eval "$(scramv1 runtime -sh)"
if [[ -n $ntuple_proxy ]]; then export X509_USER_PROXY="$ntuple_proxy"; fi
cd "$_CONDOR_SCRATCH_DIR/Ntuple_Skim"
exec python3 runNtuple.py "$@"

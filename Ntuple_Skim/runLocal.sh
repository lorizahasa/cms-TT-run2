#!/bin/bash
set -eo pipefail
ntuple_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
if [[ " $* " != *" --help "* && " $* " != *" --dry-run "* ]]; then
    if [[ ${CMSSW_VERSION:-} != CMSSW_14_1_0_pre4 ]]; then
        source /cvmfs/cms.cern.ch/cmsset_default.sh
        cd "$ntuple_dir/../.."
        eval "$(scram runtime -sh)"
    fi
fi
exec python3 "$ntuple_dir/runNtuple.py" --local "$@"

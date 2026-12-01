#ifndef NTUPLE_MET_CORRECTOR_H
#define NTUPLE_MET_CORRECTOR_H

#include "METBranches.h"
#include "JetTypes.h"

// Deterministic recoil propagation; eligible jets and calibration stay in JetCorrector.
class METCorrector {
public:
    METKinematics propagate(METKinematics initial, const std::vector<JetMomentumShift>& shifts) const;
};

#endif

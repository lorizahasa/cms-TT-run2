#ifndef NTUPLE_JET_TYPES_H
#define NTUPLE_JET_TYPES_H

#include <RtypesCore.h>
#include <vector>

// Small data views/results shared by AK4 and AK8 components; no ownership.
struct GenJetView {
    UInt_t count;
    const Float_t *pt, *eta, *phi;
};
struct JetCorrection {
    double pt, resolution, smear;
};
struct JetMomentumShift {
    Float_t beforePt, afterPt, eta, phi;
};
struct SelectedDirections {
    UInt_t count;
    const Float_t *eta, *phi;
    const std::vector<int>& indices;
};

#endif

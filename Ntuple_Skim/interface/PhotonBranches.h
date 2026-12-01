#ifndef NTUPLE_PHOTON_BRANCHES_H
#define NTUPLE_PHOTON_BRANCHES_H

#include "AnalysisConfig.h"
#include <RtypesCore.h>

class EventTree;
class TChain;
class TTree;
class TBranch;

struct PhotonView {
    UInt_t count;
    const Float_t *pt, *eta, *phi, *pfRelIso, *pfRelChIso;
    const Int_t *cutBasedId, *vidBitmap;
    const Bool_t *pixelSeed, *electronVeto, *mvaWP80;
    const Int_t* genPartIndex; // Null for data; generator information is MC-only.
};

// Transitional adapter: EventTree retains storage while access is extracted.
class PhotonBranches {
public:
    PhotonBranches(EventTree& storage, PhotonBranchConfig config, bool isSimulation);
    void bind(TChain& chain);
    void prepareEntry(TChain& chain, Long64_t entry);
    PhotonView view() const;
private:
    void validate(TTree& tree) const;
    EventTree& storage_;
    const PhotonBranchConfig config_;
    const bool isSimulation_;
    int treeNumber_{-1};
    TBranch* countBranch_{nullptr};
};

#endif

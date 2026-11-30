#ifndef NTUPLE_MUON_BRANCHES_H
#define NTUPLE_MUON_BRANCHES_H

#include "AnalysisConfig.h"
#include <RtypesCore.h>

class TChain;
class TTree;
class TBranch;
class EventTree;

// Read-only view of existing storage; no ROOT ownership or selection logic.
struct MuonView {
    UInt_t count;
    const Float_t *pt, *eta, *phi, *mass, *dxy, *dz;
    const Int_t* charge;
    const Bool_t *mediumId, *tightId, *highPurity, *isPF, *isGlobal, *isTracker;
    const UChar_t *highPtId, *tkIsoId;
    const Float_t *pfRelIso, *tkRelIso;
};

class MuonBranches {
public:
    MuonBranches(EventTree& storage, MuonBranchConfig config);
    void bind(TChain& chain);
    void prepareEntry(TChain& chain, Long64_t entry);
    MuonView view() const;
private:
    void validate(TTree& tree) const;
    EventTree& storage_;
    const MuonBranchConfig config_;
    int treeNumber_{-1};
    TBranch* countBranch_{nullptr};
};

#endif

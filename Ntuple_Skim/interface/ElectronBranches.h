#ifndef NTUPLE_ELECTRON_BRANCHES_H
#define NTUPLE_ELECTRON_BRANCHES_H

#include "AnalysisConfig.h"
#include <RtypesCore.h>

class TChain;
class TTree;
class TBranch;
class EventTree;

// Read-only adapter over the existing EventTree storage.
struct ElectronView {
    UInt_t count;
    const Float_t *pt, *eta, *deltaEtaSC, *phi, *mass, *miniPFRelIso;
    const Int_t *charge, *cutBasedId;
    const Bool_t *mvaIsoWP80, *mvaIsoWPL;
};

class ElectronBranches {
public:
    ElectronBranches(EventTree& storage, ElectronBranchConfig config);
    void bind(TChain& chain);
    void prepareEntry(TChain& chain, Long64_t entry);
    ElectronView view() const;
private:
    void validate(TTree& tree) const;
    EventTree& storage_;
    const ElectronBranchConfig config_;
    int treeNumber_{-1};
    TBranch* countBranch_{nullptr};
};

#endif

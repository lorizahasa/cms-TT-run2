#ifndef NTUPLE_FATJET_BRANCHES_H
#define NTUPLE_FATJET_BRANCHES_H

#include "AnalysisConfig.h"
#include <RtypesCore.h>
class EventTree;
class TChain;
class TTree;
class TBranch;

struct FatJetView {
    UInt_t count;
    const Float_t *pt, *eta, *phi, *area, *mass, *softDropMass, *deepTagMD, *deepTag, *particleNet;
    const Int_t *id, *genJetIndex, *hadronFlavor;
};

class FatJetBranches {
public:
    FatJetBranches(EventTree& storage, FatJetBranchConfig config, bool isSimulation);
    void bind(TChain& chain);
    void prepareEntry(TChain& chain, Long64_t entry);
    FatJetView view() const;
private:
    void validate(TTree& tree) const;
    EventTree& storage_;
    const FatJetBranchConfig config_;
    const bool isSimulation_;
    int treeNumber_{-1};
    TBranch* countBranch_{nullptr};
};

#endif

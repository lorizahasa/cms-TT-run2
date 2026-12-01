#ifndef NTUPLE_JET_BRANCHES_H
#define NTUPLE_JET_BRANCHES_H

#include "AnalysisConfig.h"
#include <RtypesCore.h>
class EventTree;
class TChain;
class TTree;
class TBranch;

struct JetView {
    UInt_t count;
    const Float_t *pt, *eta, *phi, *mass, *qgl, *rawFactor, *area, *muEF, *btag;
    const Int_t *id, *puId, *hadronFlavor, *genJetIndex;
};

class JetBranches {
public:
    JetBranches(EventTree& storage, JetBranchConfig config, bool isSimulation);
    void bind(TChain& chain);
    void prepareEntry(TChain& chain, Long64_t entry);
    JetView view() const;
private:
    void validate(TTree& tree) const;
    EventTree& storage_;
    const JetBranchConfig config_;
    const bool isSimulation_;
    int treeNumber_{-1};
    TBranch* countBranch_{nullptr};
};

#endif

#ifndef NTUPLE_MET_BRANCHES_H
#define NTUPLE_MET_BRANCHES_H

#include "AnalysisConfig.h"
#include <RtypesCore.h>
class EventTree;
class TChain;
class TTree;

struct METKinematics {
    Float_t pt, phi;
};

class METBranches {
public:
    METBranches(EventTree& storage, METBranchConfig config);
    void bind(TChain& chain);
    void prepareEntry(TChain& chain, Long64_t entry);
    METKinematics view() const;
private:
    void validate(TTree& tree) const;
    EventTree& storage_;
    const METBranchConfig config_;
    int treeNumber_{-1};
};

#endif

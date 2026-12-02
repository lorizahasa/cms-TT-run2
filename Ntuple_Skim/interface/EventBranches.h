#ifndef NTUPLE_EVENT_BRANCHES_H
#define NTUPLE_EVENT_BRANCHES_H

#include "AnalysisConfig.h"
#include <RtypesCore.h>
#include <vector>
class TChain;
class TTree;
class EventTree;

struct EventView {
    UInt_t run, luminosityBlock;
    ULong64_t event;
    Int_t goodVertices, muonTriggerOR, electronTriggerOR;
    Float_t rho;
    Int_t pileupCount;
    Float_t trueInteractions, prefireDown, prefireNominal, prefireUp;
};

class EventBranches {
public:
    EventBranches(EventTree& storage, EventBranchConfig config, bool isSimulation, bool readPrefire);
    void bind(TChain& chain);
    void prepareEntry(TChain& chain, Long64_t entry);
    EventView view() const;
private:
    struct Field { const char *key, *type; void* address; bool enabled; };
    void validate(TTree& tree) const;
    EventTree& storage_;
    const EventBranchConfig config_;
    const bool isSimulation_, readPrefire_;
    const std::vector<Field> fields_;
    int treeNumber_{-1};
};

#endif

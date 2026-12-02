#ifndef NTUPLE_GENERATOR_BRANCHES_H
#define NTUPLE_GENERATOR_BRANCHES_H

#include "AnalysisConfig.h"
#include "EventWeighter.h"
#include <RtypesCore.h>
#include <vector>
class TBranch;
class TChain;
class TTree;
class EventTree;

struct GeneratorReadRequirements { bool lheParticles, theoryWeights, topPtWeights; };
struct GeneratorParticleView {
    UInt_t count;
    const Float_t *pt, *eta, *phi, *mass;
    const Int_t *mother, *pdgId, *status, *statusFlags;
};
struct LHEParticleView { UInt_t count; const Float_t* pt; const Int_t* pdgId; };

class GeneratorBranches {
public:
    GeneratorBranches(EventTree& storage, GeneratorBranchConfig config, bool isSimulation,
                      GeneratorReadRequirements requirements);
    void bind(TChain& chain);
    void prepareEntry(TChain& chain, Long64_t entry);
    void validateEntry() const;
    GeneratorParticleView particles() const;
    LHEParticleView lheParticles() const;
    Float_t weight() const;
    GeneratorWeightInput weightInput() const;
private:
    struct Field { const char *key, *type, *countKey; void* address; bool enabled; };
    struct Count { const char* key; UInt_t* address; std::size_t capacity; bool enabled; TBranch* branch{nullptr}; };
    void validate(TTree& tree) const;
    EventTree& storage_;
    const GeneratorBranchConfig config_;
    const bool isSimulation_;
    const GeneratorReadRequirements requirements_;
    const std::vector<Field> fields_;
    std::vector<Count> counts_;
    int treeNumber_{-1};
    Long64_t entry_{-1};
    std::string file_;
};

#endif

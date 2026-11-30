#ifndef NTUPLE_MUON_SELECTOR_H
#define NTUPLE_MUON_SELECTOR_H

#include "AnalysisConfig.h"
#include "MuonBranches.h"
#include <vector>

struct MuonSelection {
    std::vector<int> prompt;
    std::vector<int> loose;
};

class MuonSelector {
public:
    explicit MuonSelector(MuonSelectionConfig config) : config_(config) {}
    MuonSelection select(const MuonView& muons) const;
private:
    const MuonSelectionConfig config_;
};

#endif

#ifndef NTUPLE_ELECTRON_SELECTOR_H
#define NTUPLE_ELECTRON_SELECTOR_H

#include "AnalysisConfig.h"
#include "ElectronBranches.h"
#include <vector>

struct ElectronSelection {
    std::vector<int> prompt, loose;
};

class ElectronSelector {
public:
    explicit ElectronSelector(const ElectronSelectionConfig& config) : config_(config) {}
    ElectronSelection select(const ElectronView& electrons) const;
private:
    const ElectronSelectionConfig config_;
};

#endif

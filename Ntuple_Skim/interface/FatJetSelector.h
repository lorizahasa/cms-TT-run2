#ifndef NTUPLE_FATJET_SELECTOR_H
#define NTUPLE_FATJET_SELECTOR_H

#include "AnalysisConfig.h"
#include "FatJetBranches.h"
#include "JetTypes.h"

struct FatJetOverlapViews {
    SelectedDirections electrons, muons, photons;
};

class FatJetSelector {
public:
    explicit FatJetSelector(const FatJetSelectionConfig& config) : config_(config) {}
    std::vector<int> select(const FatJetView& jets, const std::vector<JetCorrection>& corrected,
                           const FatJetOverlapViews& overlaps, double topTagCut) const;
private:
    const FatJetSelectionConfig config_;
};

#endif

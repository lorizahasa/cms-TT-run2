#ifndef NTUPLE_JET_SELECTOR_H
#define NTUPLE_JET_SELECTOR_H

#include "AnalysisConfig.h"
#include "JetBranches.h"
#include <vector>

struct JetKinematics {
    double pt, resolution, smear;
    bool passesId; // Evaluated before smearing, as in the original selection.
};
struct SelectedDirections {
    UInt_t count;
    const Float_t *eta, *phi;
    const std::vector<int>& indices;
};
struct JetOverlapViews {
    SelectedDirections electrons, muons, photons, topJets;
    bool skipAK8Overlap;
};
struct JetSelection {
    std::vector<int> jets, bJets;
    std::vector<double> resolution, smear, drElectrons, drMuons, drPhotons, drAK8;
    std::vector<bool> tagged;
};

class JetSelector {
public:
    explicit JetSelector(const JetSelectionConfig& config) : config_(config) {}
    bool passesId(int jetId, int puId, double ptBeforeSmearing) const;
    JetSelection select(const JetView& jets, const std::vector<JetKinematics>& kinematics,
                        const JetOverlapViews& overlaps, double btagCut) const;
private:
    const JetSelectionConfig config_;
};

#endif

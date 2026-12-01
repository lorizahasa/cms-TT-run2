#ifndef NTUPLE_PHOTON_SELECTOR_H
#define NTUPLE_PHOTON_SELECTOR_H

#include "AnalysisConfig.h"
#include "PhotonBranches.h"
#include "ElectronBranches.h"
#include "MuonBranches.h"
#include <vector>

struct PhotonSelection {
    std::vector<int> prompt, loose;
    std::vector<double> drElectrons, drMuons;
};

class PhotonSelector {
public:
    explicit PhotonSelector(const PhotonSelectionConfig& config) : config_(config) {}
    PhotonSelection select(const PhotonView& photons,
        const ElectronView& electrons, const std::vector<int>& selectedElectrons,
        const MuonView& muons, const std::vector<int>& selectedMuons) const;
private:
    const PhotonSelectionConfig config_;
};

#endif

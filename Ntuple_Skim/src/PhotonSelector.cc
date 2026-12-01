#include "../interface/PhotonSelector.h"
#include "../interface/Utils.h"
#include <cmath>
#include <stdexcept>

PhotonSelection PhotonSelector::select(const PhotonView& p,
    const ElectronView& e, const std::vector<int>& selectedElectrons,
    const MuonView& m, const std::vector<int>& selectedMuons) const {
    // Check selected indices once, before accessing their raw storage.
    for (int i : selectedElectrons)
        if (i < 0 || static_cast<UInt_t>(i) >= e.count)
            throw std::runtime_error("PhotonSelector: electron index outside input view");
    for (int i : selectedMuons)
        if (i < 0 || static_cast<UInt_t>(i) >= m.count)
            throw std::runtime_error("PhotonSelector: muon index outside input view");
    PhotonSelection selected;
    for (UInt_t i = 0; i < p.count; ++i) {
        const double eta = p.eta[i], phi = p.phi[i];
        bool separated = true;
        for (int index : selectedElectrons) {
            const double dr = dR(eta, phi, e.eta[index], e.phi[index]);
            selected.drElectrons.push_back(dr);
            if (dr < config_.minLeptonDR) separated = false;
        }
        for (int index : selectedMuons) {
            const double dr = dR(eta, phi, m.eta[index], m.phi[index]);
            selected.drMuons.push_back(dr);
            if (dr < config_.minLeptonDR) separated = false;
        }
        const bool preselection = p.pt[i] >= config_.minPt && std::abs(eta) <= config_.maxAbsEta &&
            (!config_.rejectPixelSeed || !p.pixelSeed[i]) &&
            (!config_.requireElectronVeto || p.electronVeto[i]) && separated;
        const auto cuts = parsePhotonVIDCuts(p.vidBitmap[i], config_.looseVIDLevel);
        const bool looseId = cuts[1] && cuts[4] && cuts[5];
        if (preselection && p.mvaWP80[i]) selected.prompt.push_back(i);
        // Independent of prompt ID: preserve overlapping nominal/loose collections.
        if (preselection && looseId) selected.loose.push_back(i);
    }
    return selected;
}

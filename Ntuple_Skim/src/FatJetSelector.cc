#include "../interface/FatJetSelector.h"
#include "../interface/Utils.h"
#include <cmath>
#include <stdexcept>

std::vector<int> FatJetSelector::select(const FatJetView& jets, const std::vector<JetCorrection>& corrected,
                                      const FatJetOverlapViews& overlaps, double topTagCut) const {
    if (corrected.size() != jets.count) throw std::runtime_error("FatJetSelector: inconsistent corrected-jet count");
    const auto validate = [](const SelectedDirections& objects) {
        for (int i : objects.indices)
            if (i < 0 || static_cast<UInt_t>(i) >= objects.count)
                throw std::runtime_error("FatJetSelector: selected overlap-object index outside input");
    };
    validate(overlaps.electrons); validate(overlaps.muons); validate(overlaps.photons);
    std::vector<int> selected;
    for (UInt_t i = 0; i < jets.count; ++i) {
        const double eta = jets.eta[i], phi = jets.phi[i];
        const auto separated = [&](const SelectedDirections& objects, double minimum) {
            bool pass = true;
            for (int index : objects.indices)
                if (dR(eta, phi, objects.eta[index], objects.phi[index]) < minimum) pass = false;
            return pass;
        };
        const bool electron = separated(overlaps.electrons, config_.minLeptonDR);
        const bool muon = separated(overlaps.muons, config_.minLeptonDR);
        const bool photon = separated(overlaps.photons, config_.minPhotonDR);
        if (corrected[i].pt >= config_.minPt && std::abs(eta) <= config_.maxAbsEta &&
            jets.softDropMass[i] >= config_.minSoftDropMass && jets.softDropMass[i] <= config_.maxSoftDropMass &&
            jets.particleNet[i] >= topTagCut && electron && muon && photon && jets.id[i] >= config_.minJetId)
            selected.push_back(i);
    }
    return selected;
}

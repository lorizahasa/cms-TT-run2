#include "../interface/JetSelector.h"
#include "../interface/Utils.h"
#include <cmath>
#include <stdexcept>

bool JetSelector::passesId(int jetId, int puId, double ptBeforeSmearing) const {
    return jetId >= config_.minJetId && (puId >= config_.minPuId || ptBeforeSmearing >= config_.puIdMaxPt);
}

JetSelection JetSelector::select(const JetView& j, const std::vector<JetKinematics>& k,
                               const JetOverlapViews& overlaps, double btagCut) const {
    JetSelection selected;
    // Preserve the historical selection guard even though storage can hold 200.
    if (j.count >= static_cast<UInt_t>(config_.maxMultiplicityExclusive)) return selected;
    if (k.size() != j.count) throw std::runtime_error("JetSelector: inconsistent kinematics count");
    const auto validate = [](const SelectedDirections& objects) {
        for (int i : objects.indices)
            if (i < 0 || static_cast<UInt_t>(i) >= objects.count)
                throw std::runtime_error("JetSelector: selected overlap-object index outside input view");
    };
    validate(overlaps.electrons); validate(overlaps.muons); validate(overlaps.photons);
    if (!overlaps.skipAK8Overlap) validate(overlaps.topJets);
    for (UInt_t i = 0; i < j.count; ++i) {
        const double eta = j.eta[i], phi = j.phi[i];
        const auto separated = [&](const SelectedDirections& objects, double minimum, std::vector<double>& values) {
            bool pass = true;
            for (int index : objects.indices) {
                const double dr = dR(eta, phi, objects.eta[index], objects.phi[index]);
                values.push_back(dr);
                if (dr < minimum) pass = false;
            }
            return pass;
        };
        // Evaluate every distance, even when a previous overlap already failed.
        const bool electron = separated(overlaps.electrons, config_.minLeptonDR, selected.drElectrons);
        const bool muon = separated(overlaps.muons, config_.minLeptonDR, selected.drMuons);
        const bool photon = separated(overlaps.photons, config_.minPhotonDR, selected.drPhotons);
        const bool top = overlaps.skipAK8Overlap || separated(overlaps.topJets, config_.minAK8DR, selected.drAK8);
        if (k[i].pt >= config_.minPt && std::abs(eta) <= config_.maxAbsEta && k[i].passesId && electron && muon && photon && top) {
            selected.jets.push_back(i);
            selected.resolution.push_back(k[i].resolution);
            selected.smear.push_back(k[i].smear);
            const bool tagged = j.btag[i] > btagCut;
            selected.tagged.push_back(tagged);
            if (tagged) selected.bJets.push_back(i);
        }
    }
    return selected;
}

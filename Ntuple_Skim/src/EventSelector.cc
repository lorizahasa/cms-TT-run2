#include "../interface/EventSelector.h"
#include <TLorentzVector.h>
#include <cmath>
#include <stdexcept>

namespace {
template <typename Leptons>
bool passesPair(const Leptons& leptons, const std::vector<int>& selected,
                const EventSelectionConfig& config) {
    const int first = selected.at(0), second = selected.at(1);
    if (first < 0 || second < 0 || static_cast<unsigned>(first) >= leptons.count ||
        static_cast<unsigned>(second) >= leptons.count)
        throw std::runtime_error("EventSelector: selected dilepton index outside input collection");
    if (!leptons.charge || !leptons.pt || !leptons.eta || !leptons.phi || !leptons.mass)
        throw std::runtime_error("EventSelector: missing dilepton kinematics or charge");
    if (leptons.charge[first] * leptons.charge[second] > 0) return false;
    TLorentzVector one, two;
    one.SetPtEtaPhiM(leptons.pt[first], leptons.eta[first], leptons.phi[first], leptons.mass[first]);
    two.SetPtEtaPhiM(leptons.pt[second], leptons.eta[second], leptons.phi[second], leptons.mass[second]);
    // Keep the original rejection comparison, including its boundary behavior.
    return !(std::abs((one + two).M() - config.dileptonZMass) > config.dileptonMassWindow);
}
}

EventSelectionResult EventSelector::select(const EventSelectionInput& input) const {
    EventSelectionResult result;
    result.passPreselMu = input.passMuonTrigger && input.goodVertices;
    result.passPreselEle = input.passElectronTrigger && input.goodVertices;
    result.cutFlowMu[0] = result.passPreselMu;
    result.cutFlowEle[0] = result.passPreselEle;
    if (!result.passPreselMu && !result.passPreselEle) return result;

    const bool dilepton = mode_ == LeptonSelectionMode::Dilepton;
    const std::size_t requiredLeptons = dilepton ? 2 : 1;
    if (result.passPreselMu) {
        result.passPreselMu = input.selectedMuons.size() == requiredLeptons;
        if (result.passPreselMu && dilepton)
            result.passPreselMu = passesPair(input.muons, input.selectedMuons, config_);
    }
    result.cutFlowMu[1] = result.passPreselMu;
    if (result.passPreselMu &&
        (input.looseMuonCount > static_cast<std::size_t>(config_.maxLooseMuons) ||
         input.looseElectronCount + input.selectedElectrons.size() > static_cast<std::size_t>(config_.maxLooseElectrons)))
        result.passPreselMu = false;
    result.cutFlowMu[2] = result.passPreselMu;

    if (result.passPreselEle) {
        result.passPreselEle = input.selectedElectrons.size() == requiredLeptons;
        if (result.passPreselEle && dilepton)
            result.passPreselEle = passesPair(input.electrons, input.selectedElectrons, config_);
    }
    result.cutFlowEle[1] = result.passPreselEle;
    if (result.passPreselEle &&
        (input.looseElectronCount > static_cast<std::size_t>(config_.maxLooseElectrons) ||
         input.looseMuonCount + input.selectedMuons.size() > static_cast<std::size_t>(config_.maxLooseMuons)))
        result.passPreselEle = false;
    result.cutFlowEle[2] = result.passPreselEle;

    if (result.passPreselMu && input.metPt < config_.minMET) result.passPreselMu = false;
    if (result.passPreselEle && input.metPt < config_.minMET) result.passPreselEle = false;
    result.cutFlowMu[3] = result.passPreselMu;
    result.cutFlowEle[3] = result.passPreselEle;
    return result;
}

#ifndef NTUPLE_EVENT_OBSERVABLES_H
#define NTUPLE_EVENT_OBSERVABLES_H

#include "AnalysisConfig.h"
#include "MuonBranches.h"
#include "ElectronBranches.h"
#include "PhotonBranches.h"
#include "JetBranches.h"
#include "FatJetBranches.h"
#include "GeneratorBranches.h"
#include "METBranches.h"
#include <TLorentzVector.h>
#include <vector>
struct NtupleRecord;

struct EventObservablesInput {
    MuonView muons;
    ElectronView electrons;
    PhotonView photons;
    JetView jets;
    FatJetView fatJets;
    GeneratorParticleView particles;
    METKinematics met;
    const std::vector<int> &selectedMuons, &selectedElectrons, &selectedPhotons, &selectedJets, &selectedFatJets, &selectedBJets;
    const std::vector<double> &jetResolutions, &jetSmears;
    const std::vector<bool>& jetTagged;
    std::size_t loosePhotonCount;
    bool isData, dilepton, jecVariation;
};
struct EventKinematics {
    TLorentzVector lepton;
    std::vector<TLorentzVector> jets, fatJets, photons, bJets;
    std::vector<double> jetResolutions, btagScores;
};

class EventObservables {
public:
    explicit EventObservables(EventObservablesConfig config);
    // Fill an already-reset plain record; no ROOT file/tree or correction work.
    // The working result remains valid until the next fill on this instance.
    const EventKinematics& fill(const EventObservablesInput& input, NtupleRecord& record);
private:
    struct PhotonOrigin { bool genuine{false}, electron{false}, hadronic{false}, fake{false}, pileup{false}; };
    PhotonOrigin classifyPhoton(int photon, const EventObservablesInput& input) const;
    const EventObservablesConfig config_;
    EventKinematics kinematics_;
    // Preserve the old diagnostic-mode behavior for events with no selected lepton.
    TLorentzVector legacyLepton_;
};
#endif

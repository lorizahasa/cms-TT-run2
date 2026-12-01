#ifndef SELECTOR_H
#define SELECTOR_H

#include <vector>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <string>
#include <TH1F.h>
#include <TMath.h>
#include <TLorentzVector.h>
#include "EventTree.h"
#include "Utils.h"
#include "TRandom3.h"
#include "MuonSelector.h"
#include "ElectronSelector.h"
#include "PhotonSelector.h"
#include "JetSelector.h"
#include "JetCorrector.h"
#include "FatJetSelector.h"
#include "FatJetCorrector.h"
#include <memory>
#include <bitset>
#include <random>

class Selector {
public:
    Selector();
    ~Selector();

    /// Process objects from the given event tree.
    void processObjects(EventTree* inpTree);

    // Selected physics objects (indices into the EventTree arrays)
    std::vector<int> muons;
    std::vector<int> muonsLoose;

    std::vector<int> electrons;
    std::vector<int> electronsLoose;

    std::vector<int> photons;
    std::vector<bool> phoPassChHadIso;
    std::vector<bool> phoPassPhoIso;
    std::vector<bool> phoPassSih;
    std::vector<int> loosePhotons;
    std::vector<int> photonsNoId;
    std::vector<double> phoChHadIsoCorr;
    std::vector<double> phoNeuHadIsoCorr;
    std::vector<double> phoPhoIsoCorr;
    std::vector<std::vector<float>> phoRandConeChHadIsoCorr;

    std::vector<int> jets;
    std::vector<int> bJets;
    std::vector<int> fatJets;
    std::vector<double> jetResolution;
    std::vector<double> jetSmear;
    std::vector<bool> jetIsTagged;

    std::vector<double> dRPhoMu;
    std::vector<double> dRPhoEle;
    std::vector<double> dRJetMu;
    std::vector<double> dRJetEle;
    std::vector<double> dRJetPho;
    std::vector<double> dRJetAK8;

    // Configuration parameters
    double btagCut;
    double topTagWp;
    std::string systVariation;
    bool smearJetPt;
    bool scaleEle;
    bool smearEle;
    bool scalePho;
    bool smearPho;
    bool looseJetId;
    bool qcdSelect;
    bool isSignal;
    bool isQCD;
    bool sampForTopPt;
    bool skipAk4Ak8Dr;

    std::string year;
    int printEvent;

    /// Clear all object vectors (to be called at the start of each event).
    void clearVectors();

    void configureMuonSelection(const MuonSelectionConfig& config);
    void configureElectronSelection(const ElectronSelectionConfig& config);
    void configurePhotonSelection(const PhotonSelectionConfig& config);
    void configureJetSelection(const JetSelectionConfig& config);
    void configureJetCorrections(const JetCorrector& corrector) { jetCorrector_ = &corrector; }
    void configureFatJetSelection(const FatJetSelectionConfig& config);
    void configureFatJetCorrections(const FatJetCorrector& corrector) { fatJetCorrector_ = &corrector; }

private:
    std::unique_ptr<MuonSelector> muonSelector_;
    std::unique_ptr<ElectronSelector> electronSelector_;
    std::unique_ptr<PhotonSelector> photonSelector_;
    std::unique_ptr<JetSelector> jetSelector_;
    int maxJetMultiplicityExclusive_{200};
    const JetCorrector* jetCorrector_{nullptr}; // Owned by makeNtuple.
    std::unique_ptr<FatJetSelector> fatJetSelector_;
    const FatJetCorrector* fatJetCorrector_{nullptr}; // Owned by makeNtuple.
    // Pointer to the event tree (set in processObjects)
    EventTree* tree;

    // Object filters
    void filterPhotons();
    void filterElectrons();
    void filterMuons();
    void filterJets();
    void filterFatJets();

    // Effective area functions (for electrons, muons, and photons)
    double eleEffArea03(double scEta);
    double muEffArea04(double muEta);
    int getEgammaRegion(double absEta);


};

#endif // SELECTOR_H


#include "../interface/Selector.h"
#include <TLorentzVector.h>
#include <iostream>
#include <iomanip>
#include <cmath>
#include<stdexcept>  // For std::runtime_error

// Put the TRandom3 generator in an anonymous namespace as a local static instance.
namespace {
    TRandom3 generator(0);
}

Selector::Selector() {
    year = "2016";
    printEvent = -1;

    looseJetId   = false;
    systVariation = "nom"; 
    // https://twiki.cern.ch/twiki/bin/viewauth/CMS/BtagRecommendation80XReReco
    btagCut = 0.8484;
    topTagWp = 0.74;

    qcdSelect = false;
    skipAk4Ak8Dr = false;

    smearJetPt = true;
    smearPho   = true;
    smearEle   = true;
    scaleEle   = true;
    scalePho   = true;
    isSignal   = false;
    isQCD      = false;
    sampForTopPt = false; // default if not set externally
}

Selector::~Selector() {
    // No dynamic memory owned by this class to delete.
}

void Selector::initJER(cRef jerRefSF, cRef jerRefSF8, cRef jerRefReso, cRef jerRefReso8) {
    jerRefSf_    = jerRefSF;
    jerRefSf8_   = jerRefSF8;
    jerRefReso_  = jerRefReso;
    jerRefReso8_ = jerRefReso8;
}

void Selector::processObjects(EventTree* inpTree) {
    if (!inpTree) {
        std::cerr << "Error in Selector::processObjects: Null event tree pointer!" << std::endl;
        return;
    }
    tree = inpTree;
    clearVectors();

    // Use a seed based on the event number, run number, and luminosity block.
    generator.SetSeed(tree->event_ + tree->run_ + tree->lumis_);

    filterMuons();
    filterElectrons();
    filterPhotons();
    filterFatJets();
    filterJets();
}

void Selector::clearVectors() {
    muons.clear();
    muonsLoose.clear();

    electrons.clear();
    electronsLoose.clear();

    photons.clear();
    phoPassChHadIso.clear();
    phoPassPhoIso.clear();
    phoPassSih.clear();
    loosePhotons.clear();
    photonsNoId.clear();

    phoChHadIsoCorr.clear();
    phoNeuHadIsoCorr.clear();
    phoPhoIsoCorr.clear();
    phoRandConeChHadIsoCorr.clear();

    jets.clear();
    bJets.clear();
    fatJets.clear();
    jetResolution.clear();
    jetSmear.clear();
    jetIsTagged.clear();

    dRPhoMu.clear();
    dRPhoEle.clear();
    dRJetMu.clear();
    dRJetEle.clear();
    dRJetPho.clear();
    dRJetAK8.clear();
}

void Selector::configureMuonSelection(const MuonSelectionConfig& config) {
    muonSelector_ = std::make_unique<MuonSelector>(config);
}

void Selector::filterMuons() {
    if (!muonSelector_) throw std::logic_error("MuonSelector has not been configured");
    auto selected = muonSelector_->select(tree->muonBranches().view());
    muons = std::move(selected.prompt);
    muonsLoose = std::move(selected.loose);
    if (tree->event_ == printEvent) {
        std::cout << "Muon prompt/loose selection: " << muons.size() << "/" << muonsLoose.size() << std::endl;
    }
}

void Selector::configureElectronSelection(const ElectronSelectionConfig& config) {
    electronSelector_ = std::make_unique<ElectronSelector>(config);
}

void Selector::filterElectrons() {
    if (!electronSelector_) throw std::logic_error("ElectronSelector has not been configured");
    auto selected = electronSelector_->select(tree->electronBranches().view());
    electrons = std::move(selected.prompt);
    electronsLoose = std::move(selected.loose);
    if (tree->event_ == printEvent) {
        std::cout << "Electron prompt/loose selection: " << electrons.size() << "/" << electronsLoose.size() << std::endl;
    }
}

void Selector::configurePhotonSelection(const PhotonSelectionConfig& config) {
    photonSelector_ = std::make_unique<PhotonSelector>(config);
}

void Selector::filterPhotons() {
    if (!photonSelector_) throw std::logic_error("PhotonSelector has not been configured");
    auto selected = photonSelector_->select(tree->photonBranches().view(),
        tree->electronBranches().view(), electrons, tree->muonBranches().view(), muons);
    photons = std::move(selected.prompt);
    loosePhotons = std::move(selected.loose);
    dRPhoEle = std::move(selected.drElectrons);
    dRPhoMu = std::move(selected.drMuons);
    if (tree->event_ == printEvent) {
        std::cout << "Photon prompt/loose selection: " << photons.size() << "/" << loosePhotons.size() << std::endl;
    }
}

void Selector::configureJetSelection(const JetSelectionConfig& config) {
    jetSelector_ = std::make_unique<JetSelector>(config);
    maxJetMultiplicityExclusive_ = config.maxMultiplicityExclusive;
    btagCut = config.btagCut;
}

void Selector::filterJets() {
    if (!jetSelector_) throw std::logic_error("JetSelector has not been configured");
    std::vector<JetKinematics> kinematics;
    if (tree->nJet_ < static_cast<UInt_t>(maxJetMultiplicityExclusive_)) {
        kinematics.reserve(tree->nJet_);
        for (UInt_t jetInd = 0; jetInd < tree->nJet_; ++jetInd) {
            double pt = tree->jetPt_[jetInd];
            const bool jetIdPass = jetSelector_->passesId(tree->jetID_[jetInd], tree->puID_[jetInd], pt);
            double resolution = 0.0;
            double jetSmearFactor = 1.0;
            if (!tree->isData_) {
                if (!jetCorrector_) throw std::logic_error("JetCorrector has not been configured");
                const GenJetView gen{tree->nGenJet_, tree->GenJet_pt_, tree->GenJet_eta_, tree->GenJet_phi_};
                const auto corrected = jetCorrector_->smear(tree->jetBranches().view(), jetInd, gen,
                    tree->rho_, systVariation, smearJetPt, generator);
                pt = corrected.pt;
                resolution = corrected.resolution;
                jetSmearFactor = corrected.smear;
                if (smearJetPt) tree->jetPt_[jetInd] = pt;
            }
            kinematics.push_back({pt, resolution, jetSmearFactor, jetIdPass});
        }
    }
    const JetOverlapViews overlaps{
        {tree->nEle_, tree->eleEta_, tree->elePhi_, electrons},
        {tree->nMuon_, tree->muEta_, tree->muPhi_, muons},
        {tree->nPho_, tree->phoEta_, tree->phoPhi_, photons},
        {tree->nFatJet_, tree->fatJetEta_, tree->fatJetPhi_, fatJets}, skipAk4Ak8Dr};
    auto selected = jetSelector_->select(tree->jetBranches().view(), kinematics, overlaps, btagCut);
    jets = std::move(selected.jets); bJets = std::move(selected.bJets);
    jetResolution = std::move(selected.resolution); jetSmear = std::move(selected.smear);
    jetIsTagged = std::move(selected.tagged);
    dRJetEle = std::move(selected.drElectrons); dRJetMu = std::move(selected.drMuons);
    dRJetPho = std::move(selected.drPhotons); dRJetAK8 = std::move(selected.drAK8);
}

void Selector::filterFatJets() {
    if (tree->event_ == printEvent) {
        std::cout << std::endl;
        std::cout << "Found Event, Starting Fat Jets" << std::endl;
        std::cout << " nFatJet = " << tree->nFatJet_ << std::endl;
    }
    for (int jetInd = 0; jetInd < tree->nFatJet_; ++jetInd) {
        double pt  = tree->fatJetPt_[jetInd];
        double eta = tree->fatJetEta_[jetInd];
        double phi = tree->fatJetPhi_[jetInd];
        int id     = tree->fatJetID_[jetInd];
        float mSD  = tree->fatJetMassSoftDrop_[jetInd];
        // For example, using ParticleNet score for top tagging.
        float tVsQCD = tree->fatJetPNET_[jetInd];
        bool isId = (id >= 1);
        double resolution = 0.0;
        if (!tree->isData_) {
            double jetSF = 1.0;
            jetSF = jerRefSf_->evaluate({tree->fatJetEta_[jetInd], systVariation});
            resolution = jerRefReso_->evaluate({tree->fatJetEta_[jetInd], tree->fatJetPt_[jetInd], tree->rho_});
            double jetSmearFactor = 1.0;
            int genIdx = tree->fatJetGenJetAK8Idx_[jetInd];
            bool isMatch = false;
            if ((genIdx > -1) && (genIdx < tree->nGenJetAK8_)) {
                double delR = dR(eta, phi, tree->GenJetAK8_eta_[genIdx], tree->GenJetAK8_phi_[genIdx]);
                if (delR < 0.2 && std::abs(pt - tree->GenJetAK8_pt_[genIdx]) < 3 * resolution * pt) {
                    isMatch = true;
                }
            }
            if (isMatch) { // scaling method
                jetSmearFactor = std::max(0.0, 1.0 + (jetSF - 1.0) * (pt - tree->GenJetAK8_pt_[genIdx]) / pt);
            } else { // stochastic smearing
                jetSmearFactor = std::max(0.0, 1.0 + generator.Gaus(0, resolution) *
                                              std::sqrt(std::max(jetSF * jetSF - 1.0, 0.0)));
            }
            if (tree->event_ == printEvent) {
                std::cout << "  DoJetSmear: " << smearJetPt << std::endl;
                std::cout << "  GenIdx: " << genIdx << std::endl;
                std::cout << "  jetSF: "  << jetSF << std::endl;
                std::cout << "  JetSmear: " << jetSmearFactor << std::endl;
            }
            if (smearJetPt) {
                pt = pt * jetSmearFactor;
                tree->fatJetPt_[jetInd] = pt;
            }
        }
        bool passDrLepJet = true;
        for (const auto& eleInd : electrons) {
            if (dR(eta, phi, tree->eleEta_[eleInd], tree->elePhi_[eleInd]) < 0.8)
                passDrLepJet = false;
        }
        for (const auto& muInd : muons) {
            if (dR(eta, phi, tree->muEta_[muInd], tree->muPhi_[muInd]) < 0.8)
                passDrLepJet = false;
        }
        bool passDrPhoJet = true;
        for (const auto& phoInd : photons) {
            if (dR(eta, phi, tree->phoEta_[phoInd], tree->phoPhi_[phoInd]) < 0.8)
                passDrPhoJet = false;
        }
        bool jetPresel = (pt >= 350.0 &&
                          std::abs(eta) <= 2.4 &&
                          mSD >= 105.0 && mSD <= 210.0 &&
                          tVsQCD >= topTagWp &&
                          passDrLepJet &&
                          passDrPhoJet &&
                          isId);
        if (jetPresel)
            fatJets.push_back(jetInd);
        if (tree->event_ == printEvent) {
            std::cout << "   -----" << std::endl;
            std::cout << "   presel = " << jetPresel << std::endl;
            std::cout << "     pt >= 350: " << (pt >= 350.0) << ", pt = " << pt << std::endl;
            std::cout << "     |eta| <= 2.4: " << (std::abs(eta) <= 2.4) << ", eta = " << eta << std::endl;
            std::cout << "     fatJetID: " << isId << std::endl;
            std::cout << "     mass SD in [105,210]: " << ((mSD >= 105.0 && mSD <= 210.0)) << ", mSD = " << mSD << std::endl;
            std::cout << "     TvsQCD >= topTagWp: " << (tVsQCD >= topTagWp) << ", TvsQCD = " << tVsQCD << std::endl;
            std::cout << "      dRLep = " << passDrLepJet << std::endl;
            std::cout << "      dRPho = " << passDrPhoJet << std::endl;
        }
    }
}


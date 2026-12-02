#include "../interface/EventObservables.h"
#include "../interface/NtupleRecord.h"
#include "../interface/Utils.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <stdexcept>
#include <utility>

namespace {
void indices(UInt_t count, const std::vector<int>& selected, const char* object) {
    if (selected.size() > count) throw std::runtime_error(std::string("EventObservables: too many selected ") + object);
    for (int i : selected) if (i < 0 || static_cast<UInt_t>(i) >= count)
        throw std::runtime_error(std::string("EventObservables: invalid selected ") + object + " index");
}
void payload(bool needed, std::initializer_list<const void*> arrays, const char* object) {
    if (needed && std::any_of(arrays.begin(), arrays.end(), [](const void* p) { return !p; }))
        throw std::runtime_error(std::string("EventObservables: missing ") + object + " payload");
}
}

EventObservables::EventObservables(EventObservablesConfig config) : config_(std::move(config)) {}

EventObservables::PhotonOrigin EventObservables::classifyPhoton(int photon, const EventObservablesInput& input) const {
    const auto& gen = input.particles;
    if (!input.photons.genPartIndex) throw std::runtime_error("EventObservables: missing photon generator match");
    const int match = input.photons.genPartIndex[photon];
    if (match < -1 || (match >= 0 && static_cast<UInt_t>(match) >= gen.count))
        throw std::runtime_error("EventObservables: photon generator match outside particle collection");
    payload(gen.count != 0, {gen.pt, gen.eta, gen.phi, gen.pdgId, gen.mother}, "generator particle");
    PhotonOrigin result;
    if (match == -1) {
        bool any = false, meson = false, gamma = false;
        for (UInt_t i = 0; i < gen.count; ++i) {
            if (gen.pt[i] < config_.classificationMinPt) continue;
            if (std::find(config_.excludedParticleIds.begin(), config_.excludedParticleIds.end(), gen.pdgId[i]) != config_.excludedParticleIds.end()) continue;
            if (dR(gen.eta[i], gen.phi[i], input.photons.eta[photon], input.photons.phi[photon]) < config_.classificationCone) {
                any = true;
                if (gen.pdgId[i] == config_.hadronicMesonPdg) meson = true;
                if (gen.pdgId[i] == 22) gamma = true;
            }
        }
        if (!any) result.pileup = true;
        else if (meson && gamma) result.hadronic = true;
        else result.fake = true;
        return result;
    }
    int parent = match, maxPdg = 0;
    UInt_t steps = 0;
    while (parent != -1) {
        if (parent < 0 || static_cast<UInt_t>(parent) >= gen.count || ++steps > gen.count)
            throw std::runtime_error("EventObservables: invalid/cyclic photon ancestry");
        maxPdg = std::max(maxPdg, std::abs(gen.pdgId[parent]));
        parent = gen.mother[parent];
    }
    if (gen.pdgId[match] == 22) {
        if (maxPdg < config_.maxAncestorPdgExclusive) result.genuine = true;
        else result.hadronic = true;
    } else if (std::abs(gen.pdgId[match]) == 11) result.electron = true;
    else result.fake = true;
    return result;
}

const EventKinematics& EventObservables::fill(const EventObservablesInput& in, NtupleRecord& r) {
    indices(in.muons.count,in.selectedMuons,"muon"); indices(in.electrons.count,in.selectedElectrons,"electron");
    indices(in.photons.count,in.selectedPhotons,"photon"); indices(in.jets.count,in.selectedJets,"jet");
    indices(in.fatJets.count,in.selectedFatJets,"AK8 jet"); indices(in.jets.count,in.selectedBJets,"b jet");
    if (in.selectedJets.size() != in.jetResolutions.size() || in.selectedJets.size() != in.jetSmears.size() || in.selectedJets.size() != in.jetTagged.size())
        throw std::runtime_error("EventObservables: unaligned selected-jet metadata");
    payload(!in.selectedMuons.empty(),{in.muons.pt,in.muons.eta,in.muons.phi,in.muons.mass,in.muons.tkRelIso},"muon");
    payload(!in.selectedElectrons.empty(),{in.electrons.pt,in.electrons.eta,in.electrons.phi,in.electrons.mass,in.electrons.deltaEtaSC,in.electrons.miniPFRelIso},"electron");
    payload(!in.selectedPhotons.empty(),{in.photons.pt,in.photons.eta,in.photons.phi,in.photons.pfRelIso},"photon");
    payload(!in.selectedJets.empty(),{in.jets.pt,in.jets.eta,in.jets.phi,in.jets.mass,in.jets.qgl,in.jets.btag},"jet");
    payload(!in.selectedJets.empty() && in.jecVariation,{in.jets.muEF},"JEC diagnostic");
    payload(!in.selectedFatJets.empty(),{in.fatJets.pt,in.fatJets.eta,in.fatJets.phi,in.fatJets.mass,in.fatJets.softDropMass},"AK8 jet");
    auto& k = kinematics_;
    k.jets.clear(); k.fatJets.clear(); k.photons.clear(); k.bJets.clear(); k.jetResolutions.clear(); k.btagScores.clear();
    r.pfMET = in.met.pt; r.pfMETPhi = in.met.phi;
    r.nMu = in.selectedMuons.size(); r.nEle = in.selectedElectrons.size();
    r.nPho = in.selectedPhotons.size(); r.nLoosePho = in.loosePhotonCount;
    r.nJet = in.selectedJets.size(); r.nBJet = in.selectedBJets.size(); r.nFatJet = in.selectedFatJets.size();
    double ht = 0.;
    // Preserve the existing first-N-input-jet HT convention for the physics pass.
    for (int i = 0; i < r.nJet; ++i) ht += in.jets.pt[i];
    r.HT = ht;
    double lt = 0.;
    for (int i : in.selectedElectrons) {
        r.elePt.push_back(in.electrons.pt[i]); r.elePhi.push_back(in.electrons.phi[i]); r.eleEta.push_back(in.electrons.eta[i]);
        r.eleSCEta.push_back(in.electrons.eta[i] + in.electrons.deltaEtaSC[i]); r.elePFRelIso.push_back(in.electrons.miniPFRelIso[i]);
        legacyLepton_.SetPtEtaPhiM(in.electrons.pt[i],in.electrons.eta[i],in.electrons.phi[i],in.electrons.mass[i]);
        lt += in.electrons.pt[i];
    }
    for (int i : in.selectedMuons) {
        r.muPt.push_back(in.muons.pt[i]); r.muPhi.push_back(in.muons.phi[i]); r.muEta.push_back(in.muons.eta[i]); r.muTkRelIso.push_back(in.muons.tkRelIso[i]);
        legacyLepton_.SetPtEtaPhiM(in.muons.pt[i],in.muons.eta[i],in.muons.phi[i],in.muons.mass[i]);
        lt += in.muons.pt[i];
    }
    r.ST = ht + lt + in.met.pt;
    if (in.dilepton) {
        const auto pair = [&](const auto& leptons, const std::vector<int>& selected) {
            const int first = selected.at(0), second = selected.at(1);
            TLorentzVector other;
            legacyLepton_.SetPtEtaPhiM(leptons.pt[first],leptons.eta[first],leptons.phi[first],leptons.mass[first]);
            other.SetPtEtaPhiM(leptons.pt[second],leptons.eta[second],leptons.phi[second],leptons.mass[second]);
            r.DilepMass = (legacyLepton_+other).M(); r.DilepDelR = legacyLepton_.DeltaR(other);
        };
        if (r.nMu == 2) pair(in.muons,in.selectedMuons);
        if (r.nEle == 2) pair(in.electrons,in.selectedElectrons);
    }
    k.lepton = legacyLepton_;
    if (r.nPho > 1) {
        TLorentzVector one,two; const int a=in.selectedPhotons.at(0), b=in.selectedPhotons.at(1);
        one.SetPtEtaPhiM(in.photons.pt[a],in.photons.eta[a],in.photons.phi[a],0.);
        two.SetPtEtaPhiM(in.photons.pt[b],in.photons.eta[b],in.photons.phi[b],0.);
        r.DiphoMass=(one+two).M();
    }
    for (int i : in.selectedPhotons) {
        r.ST += in.photons.pt[i];
        TLorentzVector photon; photon.SetPtEtaPhiM(in.photons.pt[i],in.photons.eta[i],in.photons.phi[i],0.);
        k.photons.push_back(photon); r.phoEt.push_back(in.photons.pt[i]); r.phoEta.push_back(in.photons.eta[i]); r.phoPhi.push_back(in.photons.phi[i]); r.phoPFRelIso.push_back(in.photons.pfRelIso[i]);
        r.phoMassLepGamma.push_back((photon+legacyLepton_).M());
        if (!in.isData) {
            const auto origin=classifyPhoton(i,in);
            r.photonIsGenuine.push_back(origin.genuine); r.photonIsMisIDEle.push_back(origin.electron);
            r.photonIsHadronicPhoton.push_back(origin.hadronic); r.photonIsHadronicFake.push_back(origin.fake || origin.pileup);
        }
        r.MPhotonLepton.push_back((photon+legacyLepton_).M());
    }
    if (!r.phoMassLepGamma.empty()) r.phoMassLepGamma0=r.phoMassLepGamma[0];
    if (!r.phoEt.empty()) r.phoEt0=r.phoEt[0];
    for (int i : in.selectedFatJets) {
        const auto pt=in.fatJets.pt[i], eta=in.fatJets.eta[i];
        r.fatJetPt.push_back(pt); r.fatJetEta.push_back(eta); r.fatJetPhi.push_back(in.fatJets.phi[i]);
        r.fatJetMass.push_back(in.fatJets.mass[i]); r.fatJetMassSoftDrop.push_back(in.fatJets.softDropMass[i]);
        TLorentzVector jet; jet.SetPtEtaPhiM(pt,eta,in.fatJets.phi[i],in.fatJets.mass[i]); k.fatJets.push_back(jet);
    }
    if (!r.fatJetPt.empty()) r.fatJetPt0=r.fatJetPt[0];
    if (!r.fatJetEta.empty()) r.fatJetEta0=r.fatJetEta[0];
    if (!r.fatJetMassSoftDrop.empty()) r.fatJetMassSoftDrop0=r.fatJetMassSoftDrop[0];
    for (std::size_t j=0; j<in.selectedJets.size(); ++j) {
        const int i=in.selectedJets.at(j);
        r.jetPt.push_back(in.jets.pt[i]); r.jetEta.push_back(in.jets.eta[i]); r.jetPhi.push_back(in.jets.phi[i]); r.jetMass.push_back(in.jets.mass[i]);
        r.jetQGL.push_back(in.jets.qgl[i]); r.jetDeepB.push_back(in.jets.btag[i]);
        const double resolution=in.jetResolutions.at(j);
        r.jetRes.push_back(resolution); r.jerWeight.push_back(in.jetSmears.at(j)); r.jesWeight.push_back(in.jecVariation ? in.jets.muEF[i] : 1.0);
        k.jetResolutions.push_back(resolution); k.btagScores.push_back(in.jets.btag[i]);
        TLorentzVector jet; jet.SetPtEtaPhiM(in.jets.pt[i],in.jets.eta[i],in.jets.phi[i],in.jets.mass[i]); k.jets.push_back(jet);
        if (in.jetTagged.at(j)) k.bJets.push_back(jet);
    }
    if (!r.jetQGL.empty()) r.jetQGL0=r.jetQGL[0];
    if (r.jetQGL.size()>1) r.jetQGL1=r.jetQGL[1];
    if (!r.jetDeepB.empty()) r.jetDeepB0=r.jetDeepB[0];
    if (r.jetDeepB.size()>1) r.jetDeepB1=r.jetDeepB[1];
    return k;
}

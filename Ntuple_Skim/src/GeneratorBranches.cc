#include "../interface/GeneratorBranches.h"
#include "../interface/EventTree.h"
#include "../interface/BranchReaderChecks.h"
#include <array>
#include <iterator>
#include <type_traits>
#include <utility>

GeneratorBranches::GeneratorBranches(EventTree& storage, GeneratorBranchConfig config, bool isSimulation,
                                     GeneratorReadRequirements requirements)
    : storage_(storage), config_(std::move(config)), isSimulation_(isSimulation), requirements_(requirements),
      fields_{{"weight","Float_t","",&storage_.genWeight_,true},
          {"lhe_count","UInt_t","",&storage_.nLHEPart_,requirements_.lheParticles},
          {"lhe_pt","Float_t","lhe_count",storage_.LHEPart_pt_,requirements_.lheParticles},
          {"lhe_pdg_id","Int_t","lhe_count",storage_.LHEPart_pdgId_,requirements_.lheParticles},
          {"particle_count","UInt_t","",&storage_.nGenPart_,true},
          {"particle_pt","Float_t","particle_count",storage_.GenPart_pt_,true},
          {"particle_eta","Float_t","particle_count",storage_.GenPart_eta_,true},
          {"particle_phi","Float_t","particle_count",storage_.GenPart_phi_,true},
          {"particle_mass","Float_t","particle_count",storage_.GenPart_mass_,true},
          {"particle_mother","Int_t","particle_count",storage_.GenPart_genPartIdxMother_,true},
          {"particle_pdg_id","Int_t","particle_count",storage_.GenPart_pdgId_,true},
          {"particle_status","Int_t","particle_count",storage_.GenPart_status_,true},
          {"particle_status_flags","Int_t","particle_count",storage_.GenPart_statusFlags_,true},
          {"jet_count","UInt_t","",&storage_.nGenJet_,true},
          {"jet_pt","Float_t","jet_count",storage_.GenJet_pt_,true},
          {"jet_eta","Float_t","jet_count",storage_.GenJet_eta_,true},
          {"jet_phi","Float_t","jet_count",storage_.GenJet_phi_,true},
          {"jet_mass","Float_t","jet_count",storage_.GenJet_mass_,true},
          {"ak8_count","UInt_t","",&storage_.nGenJetAK8_,true},
          {"ak8_pt","Float_t","ak8_count",storage_.GenJetAK8_pt_,true},
          {"ak8_eta","Float_t","ak8_count",storage_.GenJetAK8_eta_,true},
          {"ak8_phi","Float_t","ak8_count",storage_.GenJetAK8_phi_,true},
          {"ak8_mass","Float_t","ak8_count",storage_.GenJetAK8_mass_,true},
          {"scale_count","UInt_t","",&storage_.nLHEScaleWeight_,requirements_.theoryWeights},
          {"scale_weights","Float_t","scale_count",storage_.LHEScaleWeight_,requirements_.theoryWeights},
          {"pdf_count","UInt_t","",&storage_.nLHEPdfWeight_,requirements_.theoryWeights},
          {"pdf_weights","Float_t","pdf_count",storage_.LHEPdfWeight_,requirements_.theoryWeights},
          {"shower_count","UInt_t","",&storage_.nPSWeight_,requirements_.theoryWeights},
          {"shower_weights","Float_t","shower_count",storage_.PSWeight_,requirements_.theoryWeights}},
      counts_{{"lhe_count",&storage_.nLHEPart_,std::size(storage_.LHEPart_pt_),requirements_.lheParticles},
          {"particle_count",&storage_.nGenPart_,std::size(storage_.GenPart_pt_),true},
          {"jet_count",&storage_.nGenJet_,std::size(storage_.GenJet_pt_),true},
          {"ak8_count",&storage_.nGenJetAK8_,std::size(storage_.GenJetAK8_pt_),true},
          {"scale_count",&storage_.nLHEScaleWeight_,std::size(storage_.LHEScaleWeight_),requirements_.theoryWeights},
          {"pdf_count",&storage_.nLHEPdfWeight_,std::size(storage_.LHEPdfWeight_),requirements_.theoryWeights},
          {"shower_count",&storage_.nPSWeight_,std::size(storage_.PSWeight_),requirements_.theoryWeights}} {}

void GeneratorBranches::validate(TTree& tree) const {
    for (const auto& field : fields_) if (field.enabled) {
        const auto count = *field.countKey ? config_.at(field.countKey).name : "";
        BranchReaderChecks::validate(tree, config_.at(field.key).name, field.type, count, "GeneratorBranches");
    }
}

void GeneratorBranches::bind(TChain& chain) {
    if (!isSimulation_) return;
    chain.LoadTree(0);
    if (!chain.GetTree()) throw std::runtime_error("GeneratorBranches: no input Events tree");
    validate(*chain.GetTree());
    for (const auto& field : fields_) if (field.enabled)
        BranchReaderChecks::bind(chain, config_.at(field.key).name, field.address, "GeneratorBranches");
}

void GeneratorBranches::prepareEntry(TChain& chain, Long64_t entry) {
    if (!isSimulation_) return;
    const auto local = chain.LoadTree(entry);
    if (local < 0) throw std::runtime_error("GeneratorBranches: cannot load entry " + std::to_string(entry));
    if (treeNumber_ != chain.GetTreeNumber()) {
        validate(*chain.GetTree());
        file_ = BranchReaderChecks::location(*chain.GetTree());
        treeNumber_ = chain.GetTreeNumber();
        for (auto& count : counts_) if (count.enabled)
            count.branch = chain.GetTree()->GetBranch(config_.at(count.key).name.c_str());
    }
    entry_ = entry;
    // Read every enabled count before TChain can read any generator payload.
    for (const auto& count : counts_) if (count.enabled) {
        if (count.branch->GetEntry(local) <= 0)
            throw std::runtime_error("GeneratorBranches: cannot read " + config_.at(count.key).name + " at entry " + std::to_string(entry));
        if (*count.address > count.capacity)
            throw std::runtime_error("GeneratorBranches: " + config_.at(count.key).name + " exceeds storage at entry " + std::to_string(entry));
    }
}

void GeneratorBranches::validateEntry() const {
    if (!isSimulation_) return;
    const auto count = storage_.nGenPart_;
    const auto* mothers = storage_.GenPart_genPartIdxMother_;
    for (UInt_t i = 0; i < count; ++i)
        if (mothers[i] < -1 || (mothers[i] >= 0 && static_cast<UInt_t>(mothers[i]) >= count))
            throw std::runtime_error("GeneratorBranches: invalid mother index at particle " + std::to_string(i) +
                                     " at entry " + std::to_string(entry_) + " in " + file_);
    std::array<unsigned char, std::extent<decltype(EventTree::GenPart_pt_)>::value> state{};
    for (UInt_t i = 0; i < count; ++i) {
        int node = i;
        while (node >= 0 && state[node] == 0) { state[node] = 1; node = mothers[node]; }
        if (node >= 0 && state[node] == 1)
            throw std::runtime_error("GeneratorBranches: cyclic particle ancestry at entry " + std::to_string(entry_) + " in " + file_);
        node = i;
        while (node >= 0 && state[node] == 1) { state[node] = 2; node = mothers[node]; }
    }
}

GeneratorParticleView GeneratorBranches::particles() const {
    if (!isSimulation_) return {};
    return {storage_.nGenPart_,storage_.GenPart_pt_,storage_.GenPart_eta_,storage_.GenPart_phi_,storage_.GenPart_mass_,
        storage_.GenPart_genPartIdxMother_,storage_.GenPart_pdgId_,storage_.GenPart_status_,storage_.GenPart_statusFlags_};
}

LHEParticleView GeneratorBranches::lheParticles() const {
    if (!isSimulation_ || !requirements_.lheParticles) return {};
    return {storage_.nLHEPart_,storage_.LHEPart_pt_,storage_.LHEPart_pdgId_};
}

Float_t GeneratorBranches::weight() const { return isSimulation_ ? storage_.genWeight_ : 1.f; }

GeneratorWeightInput GeneratorBranches::weightInput() const {
    GeneratorWeightInput result{};
    result.generatorWeight = weight();
    if (!isSimulation_) return result;
    if (requirements_.theoryWeights) {
        result.scaleCount = storage_.nLHEScaleWeight_; result.pdfCount = storage_.nLHEPdfWeight_; result.showerCount = storage_.nPSWeight_;
        result.scale = storage_.LHEScaleWeight_; result.pdf = storage_.LHEPdfWeight_; result.shower = storage_.PSWeight_;
        result.scaleCapacity = std::size(storage_.LHEScaleWeight_); result.pdfCapacity = std::size(storage_.LHEPdfWeight_);
        result.showerCapacity = std::size(storage_.PSWeight_);
    }
    if (requirements_.topPtWeights) {
        result.particleCount = storage_.nGenPart_; result.particlePt = storage_.GenPart_pt_;
        result.particlePdgId = storage_.GenPart_pdgId_; result.particleStatusFlags = storage_.GenPart_statusFlags_;
        result.particleCapacity = std::size(storage_.GenPart_pt_);
    }
    return result;
}

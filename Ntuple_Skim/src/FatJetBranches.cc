#include "../interface/FatJetBranches.h"
#include "../interface/EventTree.h"
#include <TBranch.h>
#include <TLeaf.h>
#include <TFile.h>
#include <iterator>
#include <stdexcept>
#include <utility>

FatJetBranches::FatJetBranches(EventTree& storage, FatJetBranchConfig config, bool isSimulation)
    : storage_(storage), config_(std::move(config)), isSimulation_(isSimulation) {}

void FatJetBranches::validate(TTree& tree) const {
    const std::pair<const char*, const char*> types[] = {
        {"count", "UInt_t"}, {"pt", "Float_t"}, {"eta", "Float_t"}, {"phi", "Float_t"},
        {"area", "Float_t"}, {"mass", "Float_t"}, {"soft_drop_mass", "Float_t"},
        {"deep_tag_md", "Float_t"}, {"deep_tag", "Float_t"}, {"particle_net", "Float_t"},
        {"id", "Int_t"}, {"gen_jet_index", "Int_t"}, {"hadron_flavor", "Int_t"}};
    const std::string file = tree.GetCurrentFile() ? tree.GetCurrentFile()->GetName() : tree.GetName();
    for (const auto& type : types) {
        const std::string key = type.first;
        if (!isSimulation_ && (key == "gen_jet_index" || key == "hadron_flavor")) continue;
        const auto& name = config_.at(key).name;
        auto* branch = tree.GetBranch(name.c_str());
        auto* leaf = branch ? branch->GetLeaf(name.c_str()) : nullptr;
        if (!leaf || std::string(leaf->GetTypeName()) != type.second)
            throw std::runtime_error("FatJetBranches: missing or incompatible " + name + " in " + file);
        if (key == "count" ? (leaf->GetLeafCount() || leaf->GetLenStatic() != 1)
                           : (!leaf->GetLeafCount() || leaf->GetLenStatic() != 1 ||
                              std::string(leaf->GetLeafCount()->GetName()) != config_.at("count").name))
            throw std::runtime_error("FatJetBranches: invalid count/array shape for " + name + " in " + file);
    }
}

void FatJetBranches::bind(TChain& chain) {
    chain.LoadTree(0);
    if (!chain.GetTree()) throw std::runtime_error("FatJetBranches: no input Events tree");
    validate(*chain.GetTree());
    const auto bindOne = [&](const char* key, auto* address) {
        const auto& name = config_.at(key).name;
        chain.SetBranchStatus(name.c_str(), true);
        if (chain.SetBranchAddress(name.c_str(), address) < 0) throw std::runtime_error("FatJetBranches: cannot bind " + name);
    };
    bindOne("count", &storage_.nFatJet_);
    bindOne("pt", storage_.fatJetPt_); bindOne("eta", storage_.fatJetEta_); bindOne("phi", storage_.fatJetPhi_);
    bindOne("area", storage_.fatJetArea_); bindOne("mass", storage_.fatJetMass_);
    bindOne("soft_drop_mass", storage_.fatJetMassSoftDrop_);
    bindOne("deep_tag_md", storage_.fatJetDeepTagMDT_); bindOne("deep_tag", storage_.fatJetDeepTagT_);
    bindOne("particle_net", storage_.fatJetPNET_); bindOne("id", storage_.fatJetID_);
    if (isSimulation_) {
        bindOne("gen_jet_index", storage_.fatJetGenJetAK8Idx_);
        bindOne("hadron_flavor", storage_.fatJetHadFlvr_);
    }
}

void FatJetBranches::prepareEntry(TChain& chain, Long64_t entry) {
    const auto local = chain.LoadTree(entry);
    if (local < 0) throw std::runtime_error("FatJetBranches: cannot load entry " + std::to_string(entry));
    if (treeNumber_ != chain.GetTreeNumber()) {
        validate(*chain.GetTree()); treeNumber_ = chain.GetTreeNumber();
        countBranch_ = chain.GetTree()->GetBranch(config_.at("count").name.c_str());
    }
    if (countBranch_->GetEntry(local) <= 0) throw std::runtime_error("FatJetBranches: cannot read count at entry " + std::to_string(entry));
    if (storage_.nFatJet_ > std::size(storage_.fatJetPt_)) throw std::runtime_error("FatJetBranches: nFatJet exceeds storage at entry " + std::to_string(entry));
}

FatJetView FatJetBranches::view() const {
    return {storage_.nFatJet_, storage_.fatJetPt_, storage_.fatJetEta_, storage_.fatJetPhi_, storage_.fatJetArea_,
        storage_.fatJetMass_, storage_.fatJetMassSoftDrop_, storage_.fatJetDeepTagMDT_, storage_.fatJetDeepTagT_,
        storage_.fatJetPNET_, storage_.fatJetID_, isSimulation_ ? storage_.fatJetGenJetAK8Idx_ : nullptr,
        isSimulation_ ? storage_.fatJetHadFlvr_ : nullptr};
}

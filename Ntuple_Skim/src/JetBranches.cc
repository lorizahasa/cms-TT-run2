#include "../interface/JetBranches.h"
#include "../interface/EventTree.h"
#include <TBranch.h>
#include <TLeaf.h>
#include <TFile.h>
#include <iterator>
#include <stdexcept>
#include <utility>

JetBranches::JetBranches(EventTree& storage, JetBranchConfig config, bool isSimulation)
    : storage_(storage), config_(std::move(config)), isSimulation_(isSimulation) {}

void JetBranches::validate(TTree& tree) const {
    const std::pair<const char*, const char*> types[] = {
        {"count", "UInt_t"}, {"pt", "Float_t"}, {"eta", "Float_t"}, {"phi", "Float_t"},
        {"mass", "Float_t"}, {"qgl", "Float_t"}, {"raw_factor", "Float_t"}, {"area", "Float_t"},
        {"mu_ef", "Float_t"}, {"btag", "Float_t"}, {"id", "Int_t"}, {"pu_id", "Int_t"},
        {"hadron_flavor", "Int_t"}, {"gen_jet_index", "Int_t"}};
    const std::string file = tree.GetCurrentFile() ? tree.GetCurrentFile()->GetName() : tree.GetName();
    for (const auto& type : types) {
        const std::string key = type.first;
        if (!isSimulation_ && (key == "hadron_flavor" || key == "gen_jet_index")) continue;
        const auto& name = config_.at(key).name;
        auto* branch = tree.GetBranch(name.c_str());
        auto* leaf = branch ? branch->GetLeaf(name.c_str()) : nullptr;
        if (!leaf || std::string(leaf->GetTypeName()) != type.second)
            throw std::runtime_error("JetBranches: missing or incompatible " + name + " in " + file);
        if (key == "count" ? (leaf->GetLeafCount() || leaf->GetLenStatic() != 1)
                           : (!leaf->GetLeafCount() || leaf->GetLenStatic() != 1 ||
                              std::string(leaf->GetLeafCount()->GetName()) != config_.at("count").name))
            throw std::runtime_error("JetBranches: invalid count/array shape for " + name + " in " + file);
    }
}

void JetBranches::bind(TChain& chain) {
    chain.LoadTree(0);
    if (!chain.GetTree()) throw std::runtime_error("JetBranches: no input Events tree");
    validate(*chain.GetTree());
    const auto bindOne = [&](const char* key, auto* address) {
        const auto& name = config_.at(key).name;
        chain.SetBranchStatus(name.c_str(), true);
        if (chain.SetBranchAddress(name.c_str(), address) < 0) throw std::runtime_error("JetBranches: cannot bind " + name);
    };
    bindOne("count", &storage_.nJet_);
    bindOne("pt", storage_.jetPt_); bindOne("eta", storage_.jetEta_); bindOne("phi", storage_.jetPhi_);
    bindOne("mass", storage_.jetMass_); bindOne("qgl", storage_.jetQGL_);
    bindOne("raw_factor", storage_.jetRawFactor_); bindOne("area", storage_.jetArea_);
    bindOne("mu_ef", storage_.jetmuEF_); bindOne("btag", storage_.jetBtagDeepB_);
    bindOne("id", storage_.jetID_); bindOne("pu_id", storage_.puID_);
    if (isSimulation_) {
        bindOne("hadron_flavor", storage_.jetHadFlvr_);
        bindOne("gen_jet_index", storage_.jetGenJetIdx_);
    }
}

void JetBranches::prepareEntry(TChain& chain, Long64_t entry) {
    const auto local = chain.LoadTree(entry);
    if (local < 0) throw std::runtime_error("JetBranches: cannot load entry " + std::to_string(entry));
    if (treeNumber_ != chain.GetTreeNumber()) {
        validate(*chain.GetTree());
        treeNumber_ = chain.GetTreeNumber();
        countBranch_ = chain.GetTree()->GetBranch(config_.at("count").name.c_str());
    }
    if (countBranch_->GetEntry(local) <= 0) throw std::runtime_error("JetBranches: cannot read count at entry " + std::to_string(entry));
    if (storage_.nJet_ > std::size(storage_.jetPt_)) throw std::runtime_error("JetBranches: nJet exceeds storage at entry " + std::to_string(entry));
}

JetView JetBranches::view() const {
    return {storage_.nJet_, storage_.jetPt_, storage_.jetEta_, storage_.jetPhi_, storage_.jetMass_,
        storage_.jetQGL_, storage_.jetRawFactor_, storage_.jetArea_, storage_.jetmuEF_, storage_.jetBtagDeepB_,
        storage_.jetID_, storage_.puID_, isSimulation_ ? storage_.jetHadFlvr_ : nullptr,
        isSimulation_ ? storage_.jetGenJetIdx_ : nullptr};
}

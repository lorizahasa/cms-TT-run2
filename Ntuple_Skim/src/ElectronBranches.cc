#include "../interface/ElectronBranches.h"
#include "../interface/EventTree.h"
#include <TBranch.h>
#include <TLeaf.h>
#include <TFile.h>
#include <iterator>
#include <stdexcept>
#include <utility>

ElectronBranches::ElectronBranches(EventTree& storage, ElectronBranchConfig config)
    : storage_(storage), config_(std::move(config)) {}

void ElectronBranches::validate(TTree& tree) const {
    const std::pair<const char*, const char*> types[] = {
        {"count", "UInt_t"}, {"charge", "Int_t"}, {"cut_based_id", "Int_t"},
        {"pt", "Float_t"}, {"eta", "Float_t"}, {"delta_eta_sc", "Float_t"},
        {"phi", "Float_t"}, {"mass", "Float_t"}, {"mini_pf_rel_iso", "Float_t"},
        {"mva_iso_wp80", "Bool_t"}, {"mva_iso_wpl", "Bool_t"}};
    const std::string file = tree.GetCurrentFile() ? tree.GetCurrentFile()->GetName() : tree.GetName();
    for (const auto& type : types) {
        const auto& name = config_.at(type.first).name;
        auto* branch = tree.GetBranch(name.c_str());
        auto* leaf = branch ? branch->GetLeaf(name.c_str()) : nullptr;
        if (!leaf || std::string(leaf->GetTypeName()) != type.second)
            throw std::runtime_error("ElectronBranches: missing or incompatible " + name +
                                     " (expected " + type.second + ") in " + file);
        const bool count = std::string(type.first) == "count";
        if (count ? (leaf->GetLeafCount() || leaf->GetLenStatic() != 1)
                  : (!leaf->GetLeafCount() || leaf->GetLenStatic() != 1 ||
                     std::string(leaf->GetLeafCount()->GetName()) != config_.at("count").name))
            throw std::runtime_error("ElectronBranches: invalid count/array shape for " + name + " in " + file);
    }
}

void ElectronBranches::bind(TChain& chain) {
    chain.LoadTree(0);
    if (!chain.GetTree()) throw std::runtime_error("ElectronBranches: no input Events tree");
    validate(*chain.GetTree());
    const auto bindOne = [&](const char* key, auto* address) {
        const auto& name = config_.at(key).name;
        chain.SetBranchStatus(name.c_str(), true);
        if (chain.SetBranchAddress(name.c_str(), address) < 0)
            throw std::runtime_error("ElectronBranches: cannot bind " + name);
    };
    bindOne("count", &storage_.nEle_);
    bindOne("charge", storage_.eleCharge_);
    bindOne("pt", storage_.elePt_);
    bindOne("eta", storage_.eleEta_);
    bindOne("delta_eta_sc", storage_.eleDeltaEtaSC_);
    bindOne("phi", storage_.elePhi_);
    bindOne("mass", storage_.eleMass_);
    bindOne("cut_based_id", storage_.eleID_);
    bindOne("mini_pf_rel_iso", storage_.eleMiniPFRelIso_);
    bindOne("mva_iso_wp80", storage_.eleMVAFall17V2Iso_WP80_);
    bindOne("mva_iso_wpl", storage_.eleMVAFall17V2Iso_WPL_);
}

void ElectronBranches::prepareEntry(TChain& chain, Long64_t entry) {
    const auto local = chain.LoadTree(entry);
    if (local < 0) throw std::runtime_error("ElectronBranches: cannot load entry " + std::to_string(entry));
    if (treeNumber_ != chain.GetTreeNumber()) {
        validate(*chain.GetTree());
        treeNumber_ = chain.GetTreeNumber();
        countBranch_ = chain.GetTree()->GetBranch(config_.at("count").name.c_str());
    }
    if (countBranch_->GetEntry(local) <= 0)
        throw std::runtime_error("ElectronBranches: cannot read count at entry " + std::to_string(entry));
    if (storage_.nEle_ > std::size(storage_.elePt_))
        throw std::runtime_error("ElectronBranches: nElectron exceeds storage at entry " + std::to_string(entry));
}

ElectronView ElectronBranches::view() const {
    return {storage_.nEle_, storage_.elePt_, storage_.eleEta_, storage_.eleDeltaEtaSC_,
        storage_.elePhi_, storage_.eleMass_, storage_.eleMiniPFRelIso_, storage_.eleCharge_,
        storage_.eleID_, storage_.eleMVAFall17V2Iso_WP80_, storage_.eleMVAFall17V2Iso_WPL_};
}

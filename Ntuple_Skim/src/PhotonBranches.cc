#include "../interface/PhotonBranches.h"
#include "../interface/EventTree.h"
#include <TBranch.h>
#include <TLeaf.h>
#include <TFile.h>
#include <iterator>
#include <stdexcept>
#include <utility>

PhotonBranches::PhotonBranches(EventTree& storage, PhotonBranchConfig config, bool isSimulation)
    : storage_(storage), config_(std::move(config)), isSimulation_(isSimulation) {}

void PhotonBranches::validate(TTree& tree) const {
    const std::pair<const char*, const char*> types[] = {
        {"count", "UInt_t"}, {"pt", "Float_t"}, {"eta", "Float_t"}, {"phi", "Float_t"},
        {"pf_rel_iso", "Float_t"}, {"pf_rel_ch_iso", "Float_t"}, {"cut_based_id", "Int_t"},
        {"vid_bitmap", "Int_t"}, {"pixel_seed", "Bool_t"}, {"electron_veto", "Bool_t"},
        {"mva_wp80", "Bool_t"}, {"gen_part_index", "Int_t"}};
    const std::string file = tree.GetCurrentFile() ? tree.GetCurrentFile()->GetName() : tree.GetName();
    for (const auto& type : types) {
        if (!isSimulation_ && std::string(type.first) == "gen_part_index") continue;
        const auto& name = config_.at(type.first).name;
        auto* branch = tree.GetBranch(name.c_str());
        auto* leaf = branch ? branch->GetLeaf(name.c_str()) : nullptr;
        if (!leaf || std::string(leaf->GetTypeName()) != type.second)
            throw std::runtime_error("PhotonBranches: missing or incompatible " + name +
                                     " (expected " + type.second + ") in " + file);
        const bool count = std::string(type.first) == "count";
        if (count ? (leaf->GetLeafCount() || leaf->GetLenStatic() != 1)
                  : (!leaf->GetLeafCount() || leaf->GetLenStatic() != 1 ||
                     std::string(leaf->GetLeafCount()->GetName()) != config_.at("count").name))
            throw std::runtime_error("PhotonBranches: invalid count/array shape for " + name + " in " + file);
    }
}

void PhotonBranches::bind(TChain& chain) {
    chain.LoadTree(0);
    if (!chain.GetTree()) throw std::runtime_error("PhotonBranches: no input Events tree");
    validate(*chain.GetTree());
    const auto bindOne = [&](const char* key, auto* address) {
        const auto& name = config_.at(key).name;
        chain.SetBranchStatus(name.c_str(), true);
        if (chain.SetBranchAddress(name.c_str(), address) < 0)
            throw std::runtime_error("PhotonBranches: cannot bind " + name);
    };
    bindOne("count", &storage_.nPho_);
    bindOne("pt", storage_.phoEt_);
    bindOne("eta", storage_.phoEta_);
    bindOne("phi", storage_.phoPhi_);
    bindOne("cut_based_id", storage_.phoIDcutbased_);
    bindOne("pf_rel_iso", storage_.phoPFRelIso_);
    bindOne("pf_rel_ch_iso", storage_.phoPFRelChIso_);
    bindOne("vid_bitmap", storage_.phoVidWPBitmap_);
    bindOne("pixel_seed", storage_.phoPixelSeed_);
    bindOne("electron_veto", storage_.phoEleVeto_);
    bindOne("mva_wp80", storage_.phoMVAId_WP80_);
    if (isSimulation_) bindOne("gen_part_index", storage_.phoGenPartIdx_);
}

void PhotonBranches::prepareEntry(TChain& chain, Long64_t entry) {
    const auto local = chain.LoadTree(entry);
    if (local < 0) throw std::runtime_error("PhotonBranches: cannot load entry " + std::to_string(entry));
    if (treeNumber_ != chain.GetTreeNumber()) {
        validate(*chain.GetTree());
        treeNumber_ = chain.GetTreeNumber();
        countBranch_ = chain.GetTree()->GetBranch(config_.at("count").name.c_str());
    }
    if (countBranch_->GetEntry(local) <= 0)
        throw std::runtime_error("PhotonBranches: cannot read count at entry " + std::to_string(entry));
    if (storage_.nPho_ > std::size(storage_.phoEt_))
        throw std::runtime_error("PhotonBranches: nPhoton exceeds storage at entry " + std::to_string(entry));
}

PhotonView PhotonBranches::view() const {
    return {storage_.nPho_, storage_.phoEt_, storage_.phoEta_, storage_.phoPhi_,
        storage_.phoPFRelIso_, storage_.phoPFRelChIso_, storage_.phoIDcutbased_,
        storage_.phoVidWPBitmap_, storage_.phoPixelSeed_, storage_.phoEleVeto_,
        storage_.phoMVAId_WP80_, isSimulation_ ? storage_.phoGenPartIdx_ : nullptr};
}

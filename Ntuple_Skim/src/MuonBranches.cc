#include "../interface/MuonBranches.h"
#include "../interface/EventTree.h"
#include <TBranch.h>
#include <TLeaf.h>
#include <TFile.h>
#include <iterator>
#include <stdexcept>
#include <utility>

MuonBranches::MuonBranches(EventTree& storage, MuonBranchConfig config)
    : storage_(storage), config_(std::move(config)) {}

void MuonBranches::validate(TTree& tree) const {
    const std::pair<const char*, const char*> types[] = {
        {"count", "UInt_t"}, {"charge", "Int_t"}, {"pt", "Float_t"},
        {"eta", "Float_t"}, {"phi", "Float_t"}, {"mass", "Float_t"},
        {"medium_id", "Bool_t"}, {"tight_id", "Bool_t"}, {"high_pt_id", "UChar_t"},
        {"high_purity", "Bool_t"}, {"tk_iso_id", "UChar_t"}, {"pf_rel_iso", "Float_t"},
        {"tk_rel_iso", "Float_t"}, {"is_pf", "Bool_t"}, {"is_global", "Bool_t"},
        {"is_tracker", "Bool_t"}, {"dxy", "Float_t"}, {"dz", "Float_t"}};
    const std::string file = tree.GetCurrentFile() ? tree.GetCurrentFile()->GetName() : tree.GetName();
    for (const auto& type : types) {
        const auto& name = config_.at(type.first).name;
        auto* branch = tree.GetBranch(name.c_str());
        auto* leaf = branch ? branch->GetLeaf(name.c_str()) : nullptr;
        if (!leaf || std::string(leaf->GetTypeName()) != type.second)
            throw std::runtime_error("MuonBranches: missing or incompatible " + name +
                                     " (expected " + type.second + ") in " + file);
        const bool isCount = std::string(type.first) == "count";
        if (isCount ? (leaf->GetLeafCount() || leaf->GetLenStatic() != 1)
                    : (!leaf->GetLeafCount() || std::string(leaf->GetLeafCount()->GetName()) != config_.at("count").name))
            throw std::runtime_error("MuonBranches: invalid count/array shape for " + name + " in " + file);
    }
}

void MuonBranches::bind(TChain& chain) {
    chain.LoadTree(0);
    if (!chain.GetTree()) throw std::runtime_error("MuonBranches: no input Events tree");
    validate(*chain.GetTree());
    const auto bindOne = [&](const char* key, auto* address) {
        const auto& name = config_.at(key).name;
        chain.SetBranchStatus(name.c_str(), true);
        if (chain.SetBranchAddress(name.c_str(), address) < 0)
            throw std::runtime_error("MuonBranches: cannot bind " + name);
    };
    bindOne("count", &storage_.nMuon_);
    bindOne("charge", storage_.muCharge_);
    bindOne("pt", storage_.muPt_);
    bindOne("eta", storage_.muEta_);
    bindOne("phi", storage_.muPhi_);
    bindOne("mass", storage_.muMass_);
    bindOne("medium_id", storage_.muMediumId_);
    bindOne("tight_id", storage_.muTightId_);
    bindOne("high_pt_id", storage_.muHighPtId_);
    bindOne("high_purity", storage_.muHighPurity_);
    bindOne("tk_iso_id", storage_.muTkIsoId_);
    bindOne("pf_rel_iso", storage_.muPFRelIso_);
    bindOne("tk_rel_iso", storage_.muTkRelIso_);
    bindOne("is_pf", storage_.muIsPFMuon_);
    bindOne("is_global", storage_.muIsGlobal_);
    bindOne("is_tracker", storage_.muIsTracker_);
    bindOne("dxy", storage_.muDxy_);
    bindOne("dz", storage_.muDz_);
}

void MuonBranches::prepareEntry(TChain& chain, Long64_t entry) {
    const auto local = chain.LoadTree(entry);
    if (local < 0) throw std::runtime_error("MuonBranches: cannot load entry " + std::to_string(entry));
    if (treeNumber_ != chain.GetTreeNumber()) {
        validate(*chain.GetTree());
        treeNumber_ = chain.GetTreeNumber();
        countBranch_ = chain.GetTree()->GetBranch(config_.at("count").name.c_str());
    }
    // Read the count before any array payload can exceed the legacy storage.
    if (countBranch_->GetEntry(local) <= 0)
        throw std::runtime_error("MuonBranches: cannot read count at entry " + std::to_string(entry));
    if (storage_.nMuon_ > std::size(storage_.muPt_))
        throw std::runtime_error("MuonBranches: nMuon exceeds storage at entry " + std::to_string(entry));
}

MuonView MuonBranches::view() const {
    return {storage_.nMuon_, storage_.muPt_, storage_.muEta_, storage_.muPhi_,
        storage_.muMass_, storage_.muDxy_, storage_.muDz_, storage_.muCharge_,
        storage_.muMediumId_, storage_.muTightId_, storage_.muHighPurity_,
        storage_.muIsPFMuon_, storage_.muIsGlobal_, storage_.muIsTracker_,
        storage_.muHighPtId_, storage_.muTkIsoId_, storage_.muPFRelIso_, storage_.muTkRelIso_};
}

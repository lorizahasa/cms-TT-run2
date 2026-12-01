#include "../interface/METBranches.h"
#include "../interface/EventTree.h"
#include <TBranch.h>
#include <TLeaf.h>
#include <TFile.h>
#include <stdexcept>
#include <utility>

METBranches::METBranches(EventTree& storage, METBranchConfig config)
    : storage_(storage), config_(std::move(config)) {}

void METBranches::validate(TTree& tree) const {
    const std::string file = tree.GetCurrentFile() ? tree.GetCurrentFile()->GetName() : tree.GetName();
    for (const auto& field : config_) {
        const auto& name = field.second.name;
        auto* branch = tree.GetBranch(name.c_str());
        auto* leaf = branch ? branch->GetLeaf(name.c_str()) : nullptr;
        if (!leaf || std::string(leaf->GetTypeName()) != "Float_t" || leaf->GetLeafCount() || leaf->GetLenStatic() != 1)
            throw std::runtime_error("METBranches: missing/incompatible Float_t scalar " + name + " in " + file);
    }
}

void METBranches::bind(TChain& chain) {
    chain.LoadTree(0);
    if (!chain.GetTree()) throw std::runtime_error("METBranches: no input Events tree");
    validate(*chain.GetTree());
    const auto bindOne = [&](const char* key, Float_t* address) {
        const auto& name = config_.at(key).name;
        chain.SetBranchStatus(name.c_str(), true);
        if (chain.SetBranchAddress(name.c_str(), address) < 0) throw std::runtime_error("METBranches: cannot bind " + name);
    };
    bindOne("pt", &storage_.MET_pt_);
    bindOne("phi", &storage_.MET_phi_);
}

void METBranches::prepareEntry(TChain& chain, Long64_t entry) {
    if (chain.LoadTree(entry) < 0) throw std::runtime_error("METBranches: cannot load entry " + std::to_string(entry));
    if (treeNumber_ != chain.GetTreeNumber()) {
        validate(*chain.GetTree());
        treeNumber_ = chain.GetTreeNumber();
    }
}

METKinematics METBranches::view() const {
    return {storage_.MET_pt_, storage_.MET_phi_};
}

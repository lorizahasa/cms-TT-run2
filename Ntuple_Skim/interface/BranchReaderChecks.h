#ifndef NTUPLE_BRANCH_READER_CHECKS_H
#define NTUPLE_BRANCH_READER_CHECKS_H

#include <TBranch.h>
#include <TChain.h>
#include <TFile.h>
#include <TLeaf.h>
#include <TObjArray.h>
#include <stdexcept>
#include <string>

// Shared schema checks for the event/generator readers, without owning storage.
namespace BranchReaderChecks {
inline std::string location(TTree& tree) {
    return tree.GetCurrentFile() ? tree.GetCurrentFile()->GetName() : tree.GetName();
}
inline void validate(TTree& tree, const std::string& name, const std::string& type,
                     const std::string& count, const std::string& context) {
    auto* branch = tree.GetBranch(name.c_str());
    auto* leaf = branch ? branch->GetLeaf(name.c_str()) : nullptr;
    const auto title = count.empty() ? name : name + "[" + count + "]";
    if (!leaf || branch->GetEntries() != tree.GetEntries() ||
        branch->GetListOfLeaves()->GetEntries() != 1 || leaf->GetBranch() != branch ||
        std::string(leaf->GetTypeName()) != type || leaf->GetLenStatic() != 1 ||
        std::string(leaf->GetTitle()) != title ||
        (count.empty() ? leaf->GetLeafCount() != nullptr :
            (!leaf->GetLeafCount() || std::string(leaf->GetLeafCount()->GetName()) != count)))
        throw std::runtime_error(context + ": missing/incompatible " + type + " branch " + name + " in " + location(tree));
}
inline void bind(TChain& chain, const std::string& name, void* address, const std::string& context) {
    chain.SetBranchStatus(name.c_str(), true);
    if (chain.SetBranchAddress(name.c_str(), address) < 0) throw std::runtime_error(context + ": cannot bind " + name);
}
}

#endif

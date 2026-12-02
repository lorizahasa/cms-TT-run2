#include "../interface/EventBranches.h"
#include "../interface/EventTree.h"
#include "../interface/BranchReaderChecks.h"
#include <utility>

EventBranches::EventBranches(EventTree& storage, EventBranchConfig config, bool isSimulation, bool readPrefire)
    : storage_(storage), config_(std::move(config)), isSimulation_(isSimulation), readPrefire_(isSimulation && readPrefire),
      fields_{{"run","UInt_t",&storage_.run_,true}, {"event","ULong64_t",&storage_.event_,true},
          {"luminosity_block","UInt_t",&storage_.lumis_,true}, {"good_vertices","Int_t",&storage_.nGoodVtx_,true},
          {"muon_trigger_or","Int_t",&storage_.passTrigMuTable9_,true},
          {"electron_trigger_or","Int_t",&storage_.passTrigEleTable9_,true}, {"rho","Float_t",&storage_.rho_,true},
          {"pileup_count","Int_t",&storage_.nPU_,isSimulation_}, {"pileup_true","Float_t",&storage_.nPUTrue_,isSimulation_},
          {"prefire_down","Float_t",&storage_.prefireDn_,readPrefire_},
          {"prefire_nominal","Float_t",&storage_.prefireNom_,readPrefire_}, {"prefire_up","Float_t",&storage_.prefireUp_,readPrefire_}} {}

void EventBranches::validate(TTree& tree) const {
    for (const auto& field : fields_) if (field.enabled)
        BranchReaderChecks::validate(tree, config_.at(field.key).name, field.type, "", "EventBranches");
}

void EventBranches::bind(TChain& chain) {
    chain.LoadTree(0);
    if (!chain.GetTree()) throw std::runtime_error("EventBranches: no input Events tree");
    validate(*chain.GetTree());
    for (const auto& field : fields_) if (field.enabled)
        BranchReaderChecks::bind(chain, config_.at(field.key).name, field.address, "EventBranches");
}

void EventBranches::prepareEntry(TChain& chain, Long64_t entry) {
    if (chain.LoadTree(entry) < 0) throw std::runtime_error("EventBranches: cannot load entry " + std::to_string(entry));
    if (treeNumber_ != chain.GetTreeNumber()) {
        validate(*chain.GetTree());
        treeNumber_ = chain.GetTreeNumber();
    }
}

EventView EventBranches::view() const {
    return {storage_.run_, storage_.lumis_, storage_.event_, storage_.nGoodVtx_,
        storage_.passTrigMuTable9_, storage_.passTrigEleTable9_, storage_.rho_,
        isSimulation_ ? storage_.nPU_ : 0, isSimulation_ ? storage_.nPUTrue_ : 0.f,
        readPrefire_ ? storage_.prefireDn_ : 1.f, readPrefire_ ? storage_.prefireNom_ : 1.f,
        readPrefire_ ? storage_.prefireUp_ : 1.f};
}

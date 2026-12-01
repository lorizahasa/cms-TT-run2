#ifndef NTUPLE_EVENT_SELECTOR_H
#define NTUPLE_EVENT_SELECTOR_H

#include "AnalysisConfig.h"
#include "ElectronBranches.h"
#include "MuonBranches.h"
#include <array>
#include <vector>

enum class LeptonSelectionMode { SingleLepton, Dilepton };

// The caller runs object selection first. This view neither owns nor changes it.
struct EventSelectionInput {
    bool passMuonTrigger, passElectronTrigger;
    int goodVertices;
    float metPt;
    const MuonView& muons;
    const ElectronView& electrons;
    const std::vector<int>& selectedMuons;
    const std::vector<int>& selectedElectrons;
    std::size_t looseMuonCount, looseElectronCount;
};

struct EventSelectionResult {
    bool passPreselMu{false}, passPreselEle{false};
    // Cumulative: trigger+PV, tight lepton/pair, loose-lepton veto, MET.
    std::array<bool, 4> cutFlowMu{}, cutFlowEle{};
};

class EventSelector {
public:
    EventSelector(EventSelectionConfig config, LeptonSelectionMode mode)
        : config_(config), mode_(mode) {}
    EventSelectionResult select(const EventSelectionInput& input) const;
private:
    const EventSelectionConfig config_;
    const LeptonSelectionMode mode_;
};

#endif

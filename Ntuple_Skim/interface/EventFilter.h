#ifndef NTUPLE_EVENT_FILTER_H
#define NTUPLE_EVENT_FILTER_H

#include "AnalysisConfig.h"
#include <map>
#include <utility>
#include <vector>

class EventTree;
struct HEMDecision { bool affected, rejectData; };

// Independent stages let the coordinator preserve the existing cutflow order.
class EventFilter {
public:
    EventFilter(const EventFilterConfig& config, const std::string& sample, bool isSimulation);
    bool rejectOverlap(EventTree& event, bool verbose = false) const;
    bool rejectHighPtPhoton(const EventTree& event) const;
    HEMDecision hem(const EventTree& event) const;
    bool validLumi(unsigned run, unsigned lumi) const;
    double hemMCFraction() const { return config_.hemMCFraction; }
    bool requiresLHEParticles() const { return stitchInclusive_; }
private:
    const EventFilterConfig config_;
    const bool isSimulation_, stitchInclusive_;
    std::vector<OverlapRuleConfig> activeRules_;
    std::map<unsigned, std::vector<std::pair<unsigned, unsigned>>> lumiRanges_;
};

#endif

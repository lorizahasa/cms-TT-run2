#include "../interface/EventFilter.h"
#include "../interface/EventTree.h"
#include "../interface/OverlapRemove.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace {
bool matches(const OverlapRuleConfig& rule, const std::string& sample) {
    return std::find(rule.exactSamples.begin(), rule.exactSamples.end(), sample) != rule.exactSamples.end() ||
        std::any_of(rule.containsTokens.begin(), rule.containsTokens.end(),
                    [&](const std::string& token) { return sample.find(token) != std::string::npos; });
}
unsigned lumiNumber(const nlohmann::json& value) {
    if (!value.is_number_integer() || value.get<double>() < 0 ||
        value.get<double>() > std::numeric_limits<unsigned>::max())
        throw std::runtime_error("expected an unsigned run/luminosity-block number");
    return value.get<unsigned>();
}
}

EventFilter::EventFilter(const EventFilterConfig& config, const std::string& sample, bool isSimulation)
    : config_(config), isSimulation_(isSimulation),
      stitchInclusive_(isSimulation && std::find(config.inclusivePhotonSamples.begin(),
          config.inclusivePhotonSamples.end(), sample) != config.inclusivePhotonSamples.end()) {
    if (isSimulation_)
        for (const auto& rule : config_.overlapRules)
            if (matches(rule, sample)) activeRules_.push_back(rule);
    try {
        std::ifstream stream(config_.lumiMask);
        if (!stream) throw std::runtime_error("cannot open file");
        nlohmann::json json;
        stream >> json;
        if (!json.is_object()) throw std::runtime_error("expected an object");
        for (auto it = json.begin(); it != json.end(); ++it) {
            if (it.key().empty() || it.key().find_first_not_of("0123456789") != std::string::npos)
                throw std::runtime_error("invalid run key " + it.key());
            const auto runValue = std::stoull(it.key());
            if (runValue > std::numeric_limits<unsigned>::max() || !it.value().is_array())
                throw std::runtime_error("invalid run or lumi ranges");
            auto& ranges = lumiRanges_[static_cast<unsigned>(runValue)];
            for (const auto& range : it.value()) {
                if (!range.is_array() || range.size() != 2) throw std::runtime_error("expected a lumi interval");
                const auto first = lumiNumber(range.at(0)), last = lumiNumber(range.at(1));
                if (first > last) throw std::runtime_error("reversed lumi interval");
                ranges.emplace_back(first, last);
            }
        }
    } catch (const std::exception& error) {
        throw std::runtime_error("EventFilter luminosity mask (" + config_.lumiMask + "): " + error.what());
    }
}

bool EventFilter::rejectOverlap(EventTree& event, bool verbose) const {
    bool reject = false;
    for (const auto& rule : activeRules_) {
        const bool overlap = rule.algorithm == OverlapAlgorithm::ExcludeTopDecay
            ? overlapRemoval_2To3(&event, rule.minPhotonPt, rule.maxAbsPhotonEta, rule.minDR, verbose)
            : overlapRemoval(&event, rule.minPhotonPt, rule.maxAbsPhotonEta, rule.minDR, verbose);
        if (overlap != rule.keepOverlap) reject = true;
    }
    return reject;
}

bool EventFilter::rejectHighPtPhoton(const EventTree& event) const {
    if (!stitchInclusive_) return false;
    for (UInt_t i = 0; i < event.nLHEPart_; ++i)
        if (event.LHEPart_pdgId_[i] == 22 && event.LHEPart_pt_[i] >= config_.stitchingMinPhotonPt)
            return true;
    return false;
}

HEMDecision EventFilter::hem(const EventTree& event) const {
    bool affected = false;
    if (config_.applyHEM) {
        const auto inside = [&](double eta, double phi) {
            return eta > config_.minEta && eta < config_.maxEta && phi > config_.minPhi && phi < config_.maxPhi;
        };
        for (UInt_t i = 0; i < event.nEle_; ++i)
            if (event.elePt_[i] >= config_.minElectronPt && inside(event.eleEta_[i], event.elePhi_[i])) affected = true;
        for (UInt_t i = 0; i < event.nPho_; ++i)
            if (event.phoEt_[i] >= config_.minPhotonPt && inside(event.phoEta_[i], event.phoPhi_[i])) affected = true;
        // The original HEM jet test uses all input AK4 jets, with no added pT cut.
        for (UInt_t i = 0; i < event.nJet_; ++i)
            if (inside(event.jetEta_[i], event.jetPhi_[i])) affected = true;
    }
    return {affected, !isSimulation_ && event.run_ >= config_.firstHEMRun && affected};
}

bool EventFilter::validLumi(unsigned run, unsigned lumi) const {
    if (isSimulation_) return true;
    const auto found = lumiRanges_.find(run);
    if (found == lumiRanges_.end()) return false;
    return std::any_of(found->second.begin(), found->second.end(),
                       [&](const auto& range) { return lumi >= range.first && lumi <= range.second; });
}

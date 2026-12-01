#include "../interface/TopTagCorrector.h"
#include <cmath>
#include <stdexcept>

TopTagCorrector::TopTagCorrector(const TopTagCorrectionConfig& config) : config_(config) {
    try {
        corrections_ = correction::CorrectionSet::from_file(config.file);
        correction_ = corrections_->at(config.correction);
    } catch (const std::exception& error) {
        throw std::runtime_error("TopTagCorrector (" + config.file + "): " + error.what());
    }
}

TopTagScaleFactors TopTagCorrector::evaluate(const FatJetView& jets, const std::vector<int>& selected) const {
    TopTagScaleFactors weights;
    for (int i : selected) {
        if (i < 0 || static_cast<UInt_t>(i) >= jets.count) throw std::runtime_error("TopTagCorrector: selected jet index outside input");
        double pt = jets.pt[i];
        if (pt > config_.maxPt) pt = config_.highPtReplacement;
        weights.down *= correction_->evaluate({jets.eta[i], pt, "down", config_.workingPoint});
        weights.nominal *= correction_->evaluate({jets.eta[i], pt, "nom", config_.workingPoint});
        weights.up *= correction_->evaluate({jets.eta[i], pt, "up", config_.workingPoint});
    }
    if (!std::isfinite(weights.nominal) || !std::isfinite(weights.down) || !std::isfinite(weights.up))
        throw std::runtime_error("TopTagCorrector: nonfinite event weight");
    return weights;
}

#include "../interface/JetCorrector.h"
#include "../interface/Utils.h"
#include <TRandom3.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>

JetCorrector::JetCorrector(const JetCorrectionConfig& config, const std::string& source)
    : config_(config) {
    try {
        corrections_ = correction::CorrectionSet::from_file(config.file);
        jec_ = corrections_->compound().at(config.jecCompound);
        jecUncertainty_ = corrections_->at(config.jecUncertaintyPrefix + source + config.jecUncertaintySuffix);
        jerSF_ = corrections_->at(config.jerScaleFactor);
        jerResolution_ = corrections_->at(config.jerResolution);
    } catch (const std::exception& error) {
        throw std::runtime_error("JetCorrector (" + config.file + ", " + source + "): " + error.what());
    }
}

JetCorrection JetCorrector::smear(const JetView& jets, UInt_t i, const GenJetView& gen,
    double rho, const std::string& variation, bool apply, TRandom3& random) const {
    if (i >= jets.count || !jets.genJetIndex) throw std::runtime_error("JetCorrector: invalid MC jet input");
    const double pt = jets.pt[i], eta = jets.eta[i], phi = jets.phi[i];
    const double resolution = jerResolution_->evaluate({jets.eta[i], jets.pt[i], rho});
    const double sf = jerSF_->evaluate({jets.eta[i], variation});
    const int genIndex = jets.genJetIndex[i];
    bool matched = false;
    if (genIndex > -1 && static_cast<UInt_t>(genIndex) < gen.count) {
        const double dr = dR(eta, phi, gen.eta[genIndex], gen.phi[genIndex]);
        if (dr < config_.matchingDR && std::abs(pt - gen.pt[genIndex]) < config_.matchingNSigma * resolution * pt)
            matched = true;
    }
    double factor;
    if (matched) factor = std::max(0.0, 1.0 + (sf - 1.0) * (pt - gen.pt[genIndex]) / pt);
    else factor = std::max(0.0, 1.0 + random.Gaus(0, resolution) * std::sqrt(std::max(sf * sf - 1.0, 0.0)));
    const double correctedPt = apply ? pt * factor : pt;
    if (!std::isfinite(correctedPt) || !std::isfinite(resolution) || !std::isfinite(factor))
        throw std::runtime_error("JetCorrector: nonfinite AK4 smearing result");
    return {correctedPt, resolution, factor};
}

std::vector<JetMomentumShift> JetCorrector::applyJEC(const JetView& jets, Float_t* pt, Float_t* diagnostic,
                                                 double rho, const std::string& variation) const {
    std::vector<JetMomentumShift> shifts;
    shifts.reserve(jets.count);
    for (UInt_t i = 0; i < jets.count; ++i) {
        if (jets.pt[i] < config_.jecMinPt || std::fabs(jets.eta[i]) > config_.jecMaxAbsEta) continue;
        const Float_t beforePt = jets.pt[i];
        const double rawPt = jets.pt[i] * (1. - jets.rawFactor[i]);
        auto corr = jec_->evaluate({jets.area[i], jets.eta[i], rawPt, rho});
        const auto unc = jecUncertainty_->evaluate({jets.eta[i], jets.pt[i]});
        // Preserve the existing additive uncertainty prescription for later review.
        if (variation == "down") corr -= unc;
        if (variation == "up") corr += unc;
        const double jes = (1. - jets.rawFactor[i]) * corr;
        pt[i] = jets.pt[i] * jes;
        diagnostic[i] = jes; // Preserve the legacy Jet_muEF diagnostic overwrite.
        shifts.push_back({beforePt, pt[i], jets.eta[i], jets.phi[i]});
    }
    return shifts;
}

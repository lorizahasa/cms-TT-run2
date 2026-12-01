#include "../interface/FatJetCorrector.h"
#include "../interface/Utils.h"
#include <TRandom3.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>

FatJetCorrector::FatJetCorrector(const FatJetCorrectionConfig& config) : config_(config) {
    try {
        corrections_ = correction::CorrectionSet::from_file(config.file);
        scaleFactor_ = corrections_->at(config.jerScaleFactor);
        resolution_ = corrections_->at(config.jerResolution);
    } catch (const std::exception& error) {
        throw std::runtime_error("FatJetCorrector (" + config.file + "): " + error.what());
    }
}

JetCorrection FatJetCorrector::smear(const FatJetView& jets, UInt_t i, const GenJetView& gen,
    double rho, const std::string& variation, bool apply, TRandom3& random) const {
    if (i >= jets.count || !jets.genJetIndex) throw std::runtime_error("FatJetCorrector: invalid MC jet input");
    const double pt = jets.pt[i], eta = jets.eta[i], phi = jets.phi[i];
    // Preserve the original AK8 scale-factor-before-resolution evaluation order.
    const double sf = scaleFactor_->evaluate({jets.eta[i], variation});
    const double resolution = resolution_->evaluate({jets.eta[i], jets.pt[i], rho});
    const int index = jets.genJetIndex[i];
    bool matched = false;
    if (index > -1 && static_cast<UInt_t>(index) < gen.count) {
        const double dr = dR(eta, phi, gen.eta[index], gen.phi[index]);
        if (dr < config_.matchingDR && std::abs(pt - gen.pt[index]) < config_.matchingNSigma * resolution * pt)
            matched = true;
    }
    const double factor = matched ? std::max(0.0, 1.0 + (sf - 1.0) * (pt - gen.pt[index]) / pt)
        : std::max(0.0, 1.0 + random.Gaus(0, resolution) * std::sqrt(std::max(sf * sf - 1.0, 0.0)));
    const double corrected = apply ? pt * factor : pt;
    if (!std::isfinite(corrected) || !std::isfinite(resolution) || !std::isfinite(factor))
        throw std::runtime_error("FatJetCorrector: nonfinite AK8 smearing result");
    return {corrected, resolution, factor};
}

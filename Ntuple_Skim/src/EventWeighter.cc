#include "../interface/EventWeighter.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
bool containsAny(const std::string& sample, const std::vector<std::string>& tokens) {
    return std::any_of(tokens.begin(), tokens.end(),
                       [&](const std::string& token) { return sample.find(token) != std::string::npos; });
}
void checkArray(UInt_t count, std::size_t capacity, const void* pointer, const char* name) {
    if (count > capacity || (count && !pointer)) throw std::runtime_error(std::string("EventWeighter: invalid ") + name + " input");
}
}

EventWeighter::EventWeighter(EventWeightConfig config, const std::string& sample, bool isSimulation)
    : config_(std::move(config)), isSimulation_(isSimulation),
      doGenerator_(isSimulation && !containsAny(sample, config_.disableGeneratorTokens)),
      doTopPt_(isSimulation && containsAny(sample, config_.topPtSampleTokens)),
      pileupSet_(correction::CorrectionSet::from_file(config_.pileupFile)), pileup_(pileupSet_->at(config_.pileupCorrection)) {}

EventWeightVariations EventWeighter::pileup(Float_t trueInteractions) const {
    EventWeightVariations result;
    if (isSimulation_) {
        result.down = pileup_->evaluate({trueInteractions, "down"});
        result.nominal = pileup_->evaluate({trueInteractions, "nominal"});
        result.up = pileup_->evaluate({trueInteractions, "up"});
    }
    return result;
}

EventWeightVariations EventWeighter::prefire(Float_t down, Float_t nominal, Float_t up) const {
    return appliesPrefire() ? EventWeightVariations{down, nominal, up} : EventWeightVariations{};
}

double EventWeighter::topPtWeight(const GeneratorWeightInput& input) const {
    checkArray(input.particleCount, input.particleCapacity, input.particlePt, "generator particle");
    checkArray(input.particleCount, input.particleCapacity, input.particlePdgId, "generator particle PDG ID");
    checkArray(input.particleCount, input.particleCapacity, input.particleStatusFlags, "generator particle flags");
    double topPt = 0., antiTopPt = 0.;
    for (UInt_t i = 0; i < input.particleCount; ++i) {
        if (input.particlePdgId[i] == 6 && (input.particleStatusFlags[i] >> config_.lastCopyStatusBit & 1)) topPt = input.particlePt[i];
        if (input.particlePdgId[i] == -6 && (input.particleStatusFlags[i] >> config_.lastCopyStatusBit & 1)) antiTopPt = input.particlePt[i];
    }
    if (topPt > config_.minTopPt && antiTopPt > config_.minTopPt)
        return sqrt(exp(config_.topPtA + config_.topPtB * topPt) * exp(config_.topPtA + config_.topPtB * antiTopPt));
    return 1.;
}

GeneratorWeights EventWeighter::generator(const GeneratorWeightInput& input) const {
    GeneratorWeights result;
    if (doTopPt_) result.topPt.up = topPtWeight(input) * topPtWeight(input);
    if (!doGenerator_) return result;
    checkArray(input.scaleCount, input.scaleCapacity, input.scale, "LHE scale");
    checkArray(input.pdfCount, input.pdfCapacity, input.pdf, "LHE PDF");
    checkArray(input.showerCount, input.showerCapacity, input.shower, "parton shower");
    std::vector<float> scaleWeights;
    if (input.scaleCount == 9) {
        for (int i = 0; i < 9; ++i) if (i != 2 && i != 6) scaleWeights.push_back(input.scale[i]);
        result.scaleNN = input.scale[4];
        result.scaleDD = input.scale[0];
        result.scaleDN = input.scale[1];
        result.scaleND = input.scale[3];
        result.scaleNU = input.scale[5];
        result.scaleUN = input.scale[7];
        result.scaleUU = input.scale[8];
        const double nominal = input.scale[4];
        if (nominal != 0.) {
            result.scale.up = *std::max_element(scaleWeights.begin(), scaleWeights.end()) / nominal;
            result.scale.down = *std::min_element(scaleWeights.begin(), scaleWeights.end()) / nominal;
        }
    }
    if (input.scaleCount == 44) {
        for (const int i : {0,5,15,24,34,39}) scaleWeights.push_back(input.scale[i]);
        result.scale.up = *std::max_element(scaleWeights.begin(), scaleWeights.end());
        result.scale.down = *std::min_element(scaleWeights.begin(), scaleWeights.end());
    }
    double pdfMean = 0.;
    std::vector<float> pdfWeights;
    for (UInt_t i = 1; i < input.pdfCount; ++i) {
        pdfWeights.push_back(input.pdf[i]);
        pdfMean += input.pdf[i];
    }
    // Deliberately retain the legacy empty-PDF behavior pending the physics pass.
    pdfMean = pdfMean / pdfWeights.size();
    double pdfVariance = 0.;
    for (std::size_t i = 0; i < pdfWeights.size(); ++i) pdfVariance += pow(pdfWeights[i] - pdfMean, 2.);
    if (pdfMean == 0.) pdfMean = 1.;
    float pdfUncertainty = sqrt(pdfVariance / pdfWeights.size()) / pdfMean;
    result.pdf.up = std::exp(+pdfUncertainty);
    result.pdf.down = std::exp(-pdfUncertainty);
    if (input.showerCount == 4 && input.generatorWeight != 0.) {
        // Existing code reads slot 4 despite nPSWeight == 4. Preserve the backing
        // storage value explicitly; correcting this prescription is deferred.
        if (input.showerCapacity < 5) throw std::runtime_error("EventWeighter: legacy PS reference requires five backing slots");
        double reference = input.shower[4];
        if (reference == 0.) reference = 1.;
        result.isr.up = input.shower[2] / reference;
        result.isr.down = input.shower[0] / reference;
        result.fsr.up = input.shower[3] / reference;
        result.fsr.down = input.shower[1] / reference;
    }
    return result;
}

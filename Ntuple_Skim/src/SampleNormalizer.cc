#include "../interface/SampleNormalizer.h"
#include <TFile.h>
#include <TH1.h>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <utility>

namespace {
bool testSample(const std::string& sample) { return sample == "Test" || sample == "TestAll" || sample == "TestFull"; }
}

SampleNormalizer::SampleNormalizer(const SampleNormalizationConfig& config, std::string sample, bool isSimulation)
    : config_(config), sample_(std::move(sample)), isSimulation_(isSimulation),
      needsMetadata_(isSimulation && !testSample(sample_)) {
    if (isSimulation_ && !config_.crossSections.count(sample_) && sample_.find("Test") == std::string::npos)
        throw std::runtime_error("SampleNormalizer: unknown simulated sample " + sample_);
}

void SampleNormalizer::readMetadata(const std::vector<std::string>& fullSampleFiles) {
    if (ready_) throw std::runtime_error("SampleNormalizer: metadata already initialized for " + sample_);
    SampleMetadata metadata;
    if (needsMetadata_) {
        metadata.genEventCount = metadata.genEventSumw = 0.;
        for (const auto& name : fullSampleFiles) {
            std::unique_ptr<TFile> file(TFile::Open(name.c_str(), "READ"));
            if (!file || file->IsZombie()) throw std::runtime_error("SampleNormalizer: cannot open skim " + name);
            const auto* count = dynamic_cast<TH1*>(file->Get("hGenEventCount"));
            const auto* sumw = dynamic_cast<TH1*>(file->Get("hGenEventSumw"));
            if (!count || !sumw) throw std::runtime_error("SampleNormalizer: missing generator metadata in " + name);
            metadata.genEventCount += count->GetBinContent(1);
            metadata.genEventSumw += sumw->GetBinContent(1);
        }
        if (!std::isfinite(metadata.genEventCount) || !std::isfinite(metadata.genEventSumw) ||
            metadata.genEventCount <= 0. || std::abs(metadata.genEventSumw) < 1.e-12)
            throw std::runtime_error("SampleNormalizer: invalid full-sample generator metadata for " + sample_);
        metadata.averageGenWeight = metadata.genEventSumw / metadata.genEventCount;
    }
    double luminosityWeight = -1.;
    if (sample_.substr(0,4) == "Data" || testSample(sample_)) luminosityWeight = 1.;
    else if (config_.crossSections.count(sample_))
        luminosityWeight = config_.crossSections.at(sample_) * config_.luminosity / metadata.genEventCount;
    metadata_ = metadata;
    luminosityWeight_ = luminosityWeight; // Preserve the original Float_t rounding.
    ready_ = true;
}

NormalizedEventWeight SampleNormalizer::evaluate(Float_t generatorWeight, bool inHEM, double hemFraction) const {
    if (!ready_) throw std::runtime_error("SampleNormalizer: metadata not initialized for " + sample_);
    NormalizedEventWeight result;
    if (isSimulation_) {
        result.generator = generatorWeight / metadata_.averageGenWeight;
        result.event = luminosityWeight_ * result.generator;
        if (inHEM) result.event = result.event * hemFraction;
    }
    return result;
}

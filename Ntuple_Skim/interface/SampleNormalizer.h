#ifndef NTUPLE_SAMPLE_NORMALIZER_H
#define NTUPLE_SAMPLE_NORMALIZER_H

#include "AnalysisConfig.h"
#include <RtypesCore.h>
#include <string>
#include <vector>

struct SampleMetadata {
    double genEventCount{1.}, genEventSumw{1.}, averageGenWeight{1.};
};
struct NormalizedEventWeight {
    Float_t generator{1.}, event{1.};
};

class SampleNormalizer {
public:
    SampleNormalizer(const SampleNormalizationConfig& config, std::string sample, bool isSimulation);
    // Always pass the full sample list, including files outside this job's split.
    void readMetadata(const std::vector<std::string>& fullSampleFiles);
    Float_t luminosityWeight() const { return luminosityWeight_; }
    const SampleMetadata& metadata() const { return metadata_; }
    NormalizedEventWeight evaluate(Float_t generatorWeight, bool inHEM, double hemFraction) const;
private:
    const SampleNormalizationConfig config_;
    const std::string sample_;
    const bool isSimulation_, needsMetadata_;
    bool ready_{false};
    SampleMetadata metadata_;
    Float_t luminosityWeight_{1.};
};

#endif

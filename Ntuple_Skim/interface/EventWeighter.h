#ifndef NTUPLE_EVENT_WEIGHTER_H
#define NTUPLE_EVENT_WEIGHTER_H

#include "AnalysisConfig.h"
#include "correction.h"
#include <RtypesCore.h>
#include <memory>

struct EventWeightVariations { Float_t down{1.}, nominal{1.}, up{1.}; };
struct GeneratorWeightInput {
    Float_t generatorWeight;
    UInt_t scaleCount, pdfCount, showerCount;
    const Float_t *scale, *pdf, *shower;
    std::size_t scaleCapacity, pdfCapacity, showerCapacity;
    UInt_t particleCount;
    const Float_t* particlePt;
    const Int_t *particlePdgId, *particleStatusFlags;
    std::size_t particleCapacity;
};
struct GeneratorWeights {
    EventWeightVariations topPt, scale, pdf, isr, fsr;
    Float_t scaleNN{1.}, scaleUN{1.}, scaleDN{1.}, scaleNU{1.}, scaleND{1.}, scaleUU{1.}, scaleDD{1.};
};

class EventWeighter {
public:
    EventWeighter(EventWeightConfig config, const std::string& sample, bool isSimulation);
    EventWeightVariations pileup(Float_t trueInteractions) const;
    EventWeightVariations prefire(Float_t down, Float_t nominal, Float_t up) const;
    GeneratorWeights generator(const GeneratorWeightInput& input) const;
    bool appliesPrefire() const { return isSimulation_ && config_.applyPrefire; }
    bool appliesGeneratorWeights() const { return doGenerator_; }
    bool appliesTopPtWeights() const { return doTopPt_; }
private:
    double topPtWeight(const GeneratorWeightInput& input) const;
    const EventWeightConfig config_;
    const bool isSimulation_, doGenerator_, doTopPt_;
    std::unique_ptr<correction::CorrectionSet> pileupSet_;
    correction::Correction::Ref pileup_;
};

#endif

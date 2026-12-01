#ifndef NTUPLE_BTAG_CORRECTOR_H
#define NTUPLE_BTAG_CORRECTOR_H

#include "AnalysisConfig.h"
#include "JetBranches.h"
#include "correction.h"
#include <memory>
class TH2;

enum class BTagVariation { Central, HeavyUp, HeavyDown, LightUp, LightDown };

class BTagCorrector {
public:
    BTagCorrector(const BTagCorrectionConfig& config, const std::string& sample);
    ~BTagCorrector();
    float evaluate(const JetView& jets, const std::vector<int>& selected, double cut,
                   BTagVariation variation, bool verbose = false) const;
private:
    const BTagCorrectionConfig config_;
    std::unique_ptr<correction::CorrectionSet> corrections_;
    correction::Correction::Ref heavy_, light_;
    std::array<std::unique_ptr<TH2>, 3> efficiencies_;
};

#endif

#ifndef NTUPLE_TOPTAG_CORRECTOR_H
#define NTUPLE_TOPTAG_CORRECTOR_H

#include "AnalysisConfig.h"
#include "FatJetBranches.h"
#include "correction.h"
#include <memory>

struct TopTagScaleFactors {
    double nominal = 1., down = 1., up = 1.;
};

class TopTagCorrector {
public:
    explicit TopTagCorrector(const TopTagCorrectionConfig& config);
    TopTagScaleFactors evaluate(const FatJetView& jets, const std::vector<int>& selected) const;
private:
    const TopTagCorrectionConfig config_;
    std::unique_ptr<correction::CorrectionSet> corrections_;
    correction::Correction::Ref correction_;
};

#endif

#ifndef NTUPLE_FATJET_CORRECTOR_H
#define NTUPLE_FATJET_CORRECTOR_H

#include "AnalysisConfig.h"
#include "FatJetBranches.h"
#include "JetTypes.h"
#include "correction.h"
#include <memory>
class TRandom3;

class FatJetCorrector {
public:
    explicit FatJetCorrector(const FatJetCorrectionConfig& config);
    JetCorrection smear(const FatJetView& jets, UInt_t index, const GenJetView& gen,
                        double rho, const std::string& variation, bool apply, TRandom3& random) const;
private:
    const FatJetCorrectionConfig config_;
    std::unique_ptr<correction::CorrectionSet> corrections_;
    correction::Correction::Ref scaleFactor_, resolution_;
};

#endif

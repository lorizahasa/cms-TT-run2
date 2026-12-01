#ifndef NTUPLE_JET_CORRECTOR_H
#define NTUPLE_JET_CORRECTOR_H

#include "AnalysisConfig.h"
#include "JetBranches.h"
#include "JetTypes.h"
#include "correction.h"
#include <memory>
class TRandom3;

class JetCorrector {
public:
    JetCorrector(const JetCorrectionConfig& config, const std::string& uncertaintySource);
    JetCorrection smear(const JetView& jets, UInt_t index, const GenJetView& gen,
                       double rho, const std::string& variation, bool apply, TRandom3& random) const;
    std::vector<JetMomentumShift> applyJEC(const JetView& jets, Float_t* pt, Float_t* diagnostic,
                                         double rho, const std::string& variation) const;
private:
    const JetCorrectionConfig config_;
    std::unique_ptr<correction::CorrectionSet> corrections_;
    correction::CompoundCorrection::Ref jec_;
    correction::Correction::Ref jecUncertainty_, jerSF_, jerResolution_;
};

#endif

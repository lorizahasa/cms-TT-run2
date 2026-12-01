#ifndef NTUPLE_JET_CORRECTOR_H
#define NTUPLE_JET_CORRECTOR_H

#include "AnalysisConfig.h"
#include "JetBranches.h"
#include "correction.h"
#include <memory>
class TRandom3;

struct GenJetView {
    UInt_t count;
    const Float_t *pt, *eta, *phi;
};
struct JetCorrection {
    double pt, resolution, smear;
};

class JetCorrector {
public:
    JetCorrector(const JetCorrectionConfig& config, const std::string& uncertaintySource);
    JetCorrection smear(const JetView& jets, UInt_t index, const GenJetView& gen,
                       double rho, const std::string& variation, bool apply, TRandom3& random) const;
    void applyJEC(const JetView& jets, Float_t* pt, Float_t* diagnostic,
                  Float_t& metPt, Float_t& metPhi, double rho, const std::string& variation) const;
    // Temporary access for the existing AK8 path; its extraction is separate.
    correction::Correction::Ref resolutionScaleFactor() const { return jerSF_; }
    correction::Correction::Ref resolution() const { return jerResolution_; }
private:
    const JetCorrectionConfig config_;
    std::unique_ptr<correction::CorrectionSet> corrections_;
    correction::CompoundCorrection::Ref jec_;
    correction::Correction::Ref jecUncertainty_, jerSF_, jerResolution_;
};

#endif

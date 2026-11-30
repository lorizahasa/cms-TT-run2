#ifndef NTUPLE_MUON_CORRECTOR_H
#define NTUPLE_MUON_CORRECTOR_H

#include "AnalysisConfig.h"
#include <memory>
class TH2;

enum class MuonVariation { Down = -1, Nominal = 0, Up = 1 };
struct MuonScaleFactors {
    double total, identification, isolation, trigger;
};

class MuonCorrector {
public:
    explicit MuonCorrector(const MuonCorrectionConfig& config);
    ~MuonCorrector();
    MuonScaleFactors evaluate(double eta, double pt, MuonVariation variation) const;
private:
    static std::unique_ptr<TH2> load(const HistogramInput& input);
    static double evaluateMap(const TH2& map, double eta, double pt, MuonVariation variation);
    std::unique_ptr<TH2> identification_, isolation_, trigger_;
};

#endif

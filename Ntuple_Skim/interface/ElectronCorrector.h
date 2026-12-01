#ifndef NTUPLE_ELECTRON_CORRECTOR_H
#define NTUPLE_ELECTRON_CORRECTOR_H

#include "AnalysisConfig.h"
#include <memory>
#include <array>
class TH1;
class TH2;

enum class ElectronVariation { Down = -1, Nominal = 0, Up = 1 };
struct ElectronScaleFactors {
    double total, identification, reconstruction, trigger;
};

class ElectronCorrector {
public:
    explicit ElectronCorrector(const ElectronCorrectionConfig& config);
    ~ElectronCorrector();
    ElectronScaleFactors evaluate(double pt, double scEta, ElectronVariation variation) const;
private:
    static std::unique_ptr<TH1> load(const HistogramInput& input, int dimension);
    static double evaluate2D(const TH2& map, double pt, double eta, ElectronVariation variation);
    const ElectronCorrectionConfig config_;
    std::unique_ptr<TH1> identification_, reconstruction_;
    // Three pT intervals, each with down/nominal/up trigger maps.
    std::array<std::array<std::unique_ptr<TH1>, 3>, 3> trigger_;
};

#endif

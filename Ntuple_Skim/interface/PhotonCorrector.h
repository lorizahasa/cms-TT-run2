#ifndef NTUPLE_PHOTON_CORRECTOR_H
#define NTUPLE_PHOTON_CORRECTOR_H

#include "AnalysisConfig.h"
#include <memory>
class TH1;
class TH2;

enum class PhotonVariation { Down = -1, Nominal = 0, Up = 1 };
struct PhotonScaleFactors {
    double total, identification, pixelSeed, electronVeto;
};

class PhotonCorrector {
public:
    explicit PhotonCorrector(const PhotonCorrectionConfig& config);
    ~PhotonCorrector();
    PhotonScaleFactors evaluate(double pt, double eta, PhotonVariation variation) const;
private:
    static std::unique_ptr<TH1> load(const HistogramInput& input, int dimension);
    static double evaluateID(const TH2& map, double pt, double eta, PhotonVariation variation);
    const PhotonCorrectionConfig config_;
    std::unique_ptr<TH1> identification_, pixelSeed_, electronVeto_;
};

#endif

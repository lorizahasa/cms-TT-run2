#include "../interface/MuonCorrector.h"
#include <TFile.h>
#include <TH2.h>
#include <cmath>
#include <stdexcept>

std::unique_ptr<TH2> MuonCorrector::load(const HistogramInput& input) {
    std::unique_ptr<TFile> file(TFile::Open(input.file.c_str(), "READ"));
    if (!file || file->IsZombie())
        throw std::runtime_error("MuonCorrector: cannot open " + input.file);
    auto* histogram = dynamic_cast<TH2*>(file->Get(input.histogram.c_str()));
    if (!histogram)
        throw std::runtime_error("MuonCorrector: missing TH2 " + input.histogram + " in " + input.file);
    histogram->SetDirectory(nullptr);
    return std::unique_ptr<TH2>(histogram);
}

MuonCorrector::MuonCorrector(const MuonCorrectionConfig& config)
    : identification_(load(config.identification)), isolation_(load(config.isolation)),
      trigger_(load(config.trigger)) {}

MuonCorrector::~MuonCorrector() = default;

double MuonCorrector::evaluateMap(const TH2& map, double eta, double pt, MuonVariation variation) {
    const auto* x = map.GetXaxis();
    const auto* y = map.GetYaxis();
    // Retain the existing last-bin convention; coverage changes need their own validation.
    const double maxX = x->GetBinLowEdge(map.GetNbinsX());
    const double maxY = y->GetBinLowEdge(map.GetNbinsY());
    const int bx = x->FindFixBin(eta <= maxX ? eta : maxX);
    const int by = y->FindFixBin(pt <= maxY ? pt : maxY);
    const double value = map.GetBinContent(bx, by);
    const double error = map.GetBinError(bx, by);
    if (value == 0. && error == 0.) return 1.;
    return value + static_cast<int>(variation) * error;
}

MuonScaleFactors MuonCorrector::evaluate(double eta, double pt, MuonVariation variation) const {
    if (!std::isfinite(eta) || !std::isfinite(pt))
        throw std::runtime_error("MuonCorrector: nonfinite muon eta/pT");
    const double id = evaluateMap(*identification_, std::abs(eta), pt, variation);
    const double iso = evaluateMap(*isolation_, std::abs(eta), pt, variation);
    const double trig = evaluateMap(*trigger_, std::abs(eta), pt, variation);
    const double total = id * iso * trig;
    if (!std::isfinite(total)) throw std::runtime_error("MuonCorrector: nonfinite scale factor");
    return {total, id, iso, trig};
}

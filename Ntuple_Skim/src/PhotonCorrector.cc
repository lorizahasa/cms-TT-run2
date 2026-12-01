#include "../interface/PhotonCorrector.h"
#include <TFile.h>
#include <TH1.h>
#include <TH2.h>
#include <cmath>
#include <stdexcept>
#include <algorithm>

std::unique_ptr<TH1> PhotonCorrector::load(const HistogramInput& input, int dimension) {
    std::unique_ptr<TFile> file(TFile::Open(input.file.c_str(), "READ"));
    if (!file || file->IsZombie()) throw std::runtime_error("PhotonCorrector: cannot open " + input.file);
    auto* map = dynamic_cast<TH1*>(file->Get(input.histogram.c_str()));
    if (!map || map->GetDimension() != dimension)
        throw std::runtime_error("PhotonCorrector: missing/incompatible histogram " + input.histogram + " in " + input.file);
    map->SetDirectory(nullptr);
    return std::unique_ptr<TH1>(map);
}

PhotonCorrector::PhotonCorrector(const PhotonCorrectionConfig& config)
    : config_(config), identification_(load(config.identification, 2)),
      pixelSeed_(load(config.pixelSeed, 1)), electronVeto_(load(config.electronVeto, 1)) {
    if (!std::isfinite(config.vetoEtaBoundary) || config.vetoEtaBoundary <= 0 ||
        config.vetoBarrelBin < 1 || config.vetoEndcapBin < 1 ||
        std::max(config.vetoBarrelBin, config.vetoEndcapBin) > pixelSeed_->GetNbinsX() ||
        std::max(config.vetoBarrelBin, config.vetoEndcapBin) > electronVeto_->GetNbinsX())
        throw std::runtime_error("PhotonCorrector: invalid veto eta boundary or histogram bin");
}

PhotonCorrector::~PhotonCorrector() = default;

double PhotonCorrector::evaluateID(const TH2& map, double pt, double eta, PhotonVariation variation) {
    const auto* x = map.GetXaxis();
    const auto* y = map.GetYaxis();
    const double maxX = x->GetBinLowEdge(map.GetNbinsX());
    const double maxY = y->GetBinLowEdge(map.GetNbinsY());
    const int bx = x->FindFixBin(eta <= maxX ? eta : maxX);
    const int by = y->FindFixBin(pt <= maxY ? pt : maxY);
    // Unlike the lepton readers, the photon reader has no empty-bin unity fallback.
    return map.GetBinContent(bx, by) + static_cast<int>(variation) * map.GetBinError(bx, by);
}

PhotonScaleFactors PhotonCorrector::evaluate(double pt, double eta, PhotonVariation variation) const {
    if (!std::isfinite(pt) || !std::isfinite(eta))
        throw std::runtime_error("PhotonCorrector: nonfinite photon pT/eta");
    const int v = static_cast<int>(variation);
    if (v < -1 || v > 1) throw std::runtime_error("PhotonCorrector: invalid variation");
    const double id = evaluateID(static_cast<const TH2&>(*identification_), pt, eta, variation);
    const int bin = std::abs(eta) < config_.vetoEtaBoundary ? config_.vetoBarrelBin : config_.vetoEndcapBin;
    const double ps = pixelSeed_->GetBinContent(bin) + v * pixelSeed_->GetBinError(bin);
    const double cs = electronVeto_->GetBinContent(bin) + v * electronVeto_->GetBinError(bin);
    const double total = id * ps * cs;
    if (!std::isfinite(id) || !std::isfinite(ps) || !std::isfinite(cs) || !std::isfinite(total))
        throw std::runtime_error("PhotonCorrector: nonfinite scale factor");
    return {total, id, ps, cs};
}

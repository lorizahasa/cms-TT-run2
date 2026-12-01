#include "../interface/ElectronCorrector.h"
#include <TFile.h>
#include <TH1.h>
#include <TH2.h>
#include <cmath>
#include <stdexcept>

std::unique_ptr<TH1> ElectronCorrector::load(const HistogramInput& input, int dimension) {
    std::unique_ptr<TFile> file(TFile::Open(input.file.c_str(), "READ"));
    if (!file || file->IsZombie())
        throw std::runtime_error("ElectronCorrector: cannot open " + input.file);
    auto* map = dynamic_cast<TH1*>(file->Get(input.histogram.c_str()));
    if (!map || map->GetDimension() != dimension)
        throw std::runtime_error("ElectronCorrector: missing/incompatible histogram " + input.histogram + " in " + input.file);
    map->SetDirectory(nullptr);
    return std::unique_ptr<TH1>(map);
}

ElectronCorrector::ElectronCorrector(const ElectronCorrectionConfig& config)
    : config_(config), identification_(load(config.identification, 2)),
      reconstruction_(load(config.reconstruction, 2)) {
    for (std::size_t i = 0; i < trigger_.size(); ++i) {
        trigger_[i][0] = load(config.trigger[i].down, 1);
        trigger_[i][1] = load(config.trigger[i].nominal, 1);
        trigger_[i][2] = load(config.trigger[i].up, 1);
    }
}

ElectronCorrector::~ElectronCorrector() = default;

double ElectronCorrector::evaluate2D(const TH2& map, double pt, double eta, ElectronVariation variation) {
    const auto* x = map.GetXaxis();
    const auto* y = map.GetYaxis();
    const double maxX = x->GetBinLowEdge(map.GetNbinsX());
    const double maxY = y->GetBinLowEdge(map.GetNbinsY());
    const int bx = x->FindFixBin(eta <= maxX ? eta : maxX);
    const int by = y->FindFixBin(pt <= maxY ? pt : maxY);
    const double sf = map.GetBinContent(bx, by), error = map.GetBinError(bx, by);
    return sf == 0. && error == 0. ? 1. : sf + static_cast<int>(variation) * error;
}

ElectronScaleFactors ElectronCorrector::evaluate(double pt, double scEta, ElectronVariation variation) const {
    if (!std::isfinite(pt) || !std::isfinite(scEta))
        throw std::runtime_error("ElectronCorrector: nonfinite electron pT/SC eta");
    const int v = static_cast<int>(variation);
    if (v < -1 || v > 1) throw std::runtime_error("ElectronCorrector: invalid variation");
    const double id = evaluate2D(static_cast<const TH2&>(*identification_), pt, scEta, variation);
    const double reco = evaluate2D(static_cast<const TH2&>(*reconstruction_), pt, scEta, variation);
    const std::size_t interval = pt <= config_.triggerPtEdges[0] ? 0 : pt <= config_.triggerPtEdges[1] ? 1 : 2;
    const auto& map = *trigger_[interval][v + 1];
    const auto* x = map.GetXaxis();
    const double maxX = x->GetBinLowEdge(map.GetNbinsX());
    const int bin = x->FindFixBin(scEta <= maxX ? scEta : maxX);
    const double sf = map.GetBinContent(bin), error = map.GetBinError(bin);
    // Preserve the legacy histogram-plus-error prescription pending a separate physics check.
    const double trig = sf == 0. && error == 0. ? 1. : sf + v * error;
    const double vertex = v < 0 ? config_.vertexDown : v > 0 ? config_.vertexUp : config_.vertexNominal;
    const double total = vertex * (id * reco * trig);
    if (!std::isfinite(total)) throw std::runtime_error("ElectronCorrector: nonfinite scale factor");
    return {total, id, reco, trig};
}

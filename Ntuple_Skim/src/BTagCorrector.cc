#include "../interface/BTagCorrector.h"
#include <TFile.h>
#include <TH2.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

BTagCorrector::BTagCorrector(const BTagCorrectionConfig& config, const std::string& sample)
    : config_(config) {
    try {
        corrections_ = correction::CorrectionSet::from_file(config.file);
        heavy_ = corrections_->at(config.heavyCorrection);
        light_ = corrections_->at(config.lightCorrection);
        const bool top = std::any_of(config.topSampleTokens.begin(), config.topSampleTokens.end(),
            [&](const std::string& token) { return sample.find(token) != std::string::npos; });
        const auto& names = top ? config.topHistograms : config.otherHistograms;
        std::unique_ptr<TFile> file(TFile::Open(config.efficiencyFile.c_str(), "READ"));
        if (!file || file->IsZombie()) throw std::runtime_error("cannot open " + config.efficiencyFile);
        for (std::size_t i = 0; i < efficiencies_.size(); ++i) {
            auto* map = dynamic_cast<TH2*>(file->Get(names[i].c_str()));
            if (!map) throw std::runtime_error("missing TH2 " + names[i] + " in " + config.efficiencyFile);
            map->SetDirectory(nullptr);
            efficiencies_[i].reset(map);
        }
    } catch (const std::exception& error) {
        throw std::runtime_error("BTagCorrector (" + sample + "): " + error.what());
    }
}

BTagCorrector::~BTagCorrector() = default;

float BTagCorrector::evaluate(const JetView& jets, const std::vector<int>& selected, double cut,
                             BTagVariation variation, bool verbose) const {
    if (!jets.hadronFlavor) throw std::runtime_error("BTagCorrector: MC flavour input is required");
    std::string heavy = "central", light = "central";
    switch (variation) {
        case BTagVariation::Central: break;
        case BTagVariation::HeavyUp: heavy = "up"; break;
        case BTagVariation::HeavyDown: heavy = "down"; break;
        case BTagVariation::LightUp: light = "up"; break;
        case BTagVariation::LightDown: light = "down"; break;
        default: throw std::runtime_error("BTagCorrector: invalid variation");
    }
    double pMC = 1, pData = 1;
    for (int index : selected) {
        if (index < 0 || static_cast<UInt_t>(index) >= jets.count) throw std::runtime_error("BTagCorrector: selected jet index outside input");
        double pt = jets.pt[index];
        if (pt > config_.maxSFPt) pt = config_.maxSFPt;
        const double eta = std::fabs(jets.eta[index]);
        const int flavor = std::abs(jets.hadronFlavor[index]);
        const bool heavyFlavor = flavor == 5 || flavor == 4;
        const double sf = (heavyFlavor ? heavy_ : light_)->evaluate({heavyFlavor ? heavy : light, config_.workingPoint, flavor, eta, pt});
        const auto& map = *efficiencies_[flavor == 5 ? 2 : flavor == 4 ? 1 : 0];
        const int bx = map.GetXaxis()->FindBin(std::min(pt, config_.maxEfficiencyPt));
        const int by = map.GetYaxis()->FindBin(std::abs(eta));
        const double eff = map.GetBinContent(bx, by);
        if (!std::isfinite(sf) || !std::isfinite(eff)) throw std::runtime_error("BTagCorrector: nonfinite SF/efficiency");
        if (jets.btag[index] > cut) { pMC *= eff; pData *= eff * sf; }
        else { pMC *= 1. - eff; pData *= 1. - (eff * sf); }
        if (verbose) std::cout << "Btag jet " << index << " pT=" << pt << " eta=" << eta << " flavor=" << flavor
                               << " efficiency=" << eff << " SF=" << sf << " pMC=" << pMC << " pData=" << pData << '\n';
    }
    // Keep zero-probability and signed weights exactly as in the original code.
    return pMC == 0 ? 0.f : static_cast<float>(pData / pMC);
}

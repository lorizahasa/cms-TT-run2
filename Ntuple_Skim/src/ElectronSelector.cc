#include "../interface/ElectronSelector.h"
#include <cmath>

ElectronSelection ElectronSelector::select(const ElectronView& e) const {
    ElectronSelection selected;
    for (UInt_t i = 0; i < e.count; ++i) {
        const double eta = e.eta[i];
        const double scEta = eta + e.deltaEtaSC[i];
        const double absSCEta = std::abs(scEta);
        const bool acceptance = std::abs(eta) <= config_.maxAbsEta &&
            (absSCEta < config_.gapMinAbsSCEta || absSCEta > config_.gapMaxAbsSCEta);
        const bool prompt = acceptance && e.pt[i] >= config_.promptMinPt && e.mvaIsoWP80[i];
        const bool loose = acceptance && e.pt[i] >= config_.looseMinPt && e.mvaIsoWPL[i] && !prompt;
        if (prompt) selected.prompt.push_back(i);
        else if (loose) selected.loose.push_back(i);
    }
    return selected;
}

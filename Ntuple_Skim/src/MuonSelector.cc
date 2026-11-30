#include "../interface/MuonSelector.h"
#include <cmath>

MuonSelection MuonSelector::select(const MuonView& m) const {
    MuonSelection selected;
    for (UInt_t i = 0; i < m.count; ++i) {
        const double pt = m.pt[i];
        const double eta = m.eta[i];
        const bool looseId = (!config_.requireLoosePF || m.isPF[i]) &&
            (!config_.requireLooseTrackerOrGlobal || m.isTracker[i] || m.isGlobal[i]);
        const bool loose = pt >= config_.looseMinPt && std::abs(eta) <= config_.looseMaxAbsEta &&
            looseId && static_cast<int>(m.tkIsoId[i]) == config_.looseTkIsoId;
        // Impact-parameter limits constrain distance, independently of sign.
        const bool prompt = pt >= config_.promptMinPt && std::abs(eta) <= config_.promptMaxAbsEta &&
            static_cast<int>(m.tkIsoId[i]) == config_.promptTkIsoId &&
            (!config_.requireHighPurity || m.highPurity[i]) &&
            static_cast<int>(m.highPtId[i]) == config_.highPtId &&
            std::abs(m.dxy[i]) < config_.maxAbsDxy && std::abs(m.dz[i]) < config_.maxAbsDz;
        if (prompt) selected.prompt.push_back(i);
        else if (loose) selected.loose.push_back(i);
    }
    return selected;
}

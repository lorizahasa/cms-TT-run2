#include "../interface/METCorrector.h"
#include <TLorentzVector.h>
#include <cmath>
#include <stdexcept>

METKinematics METCorrector::propagate(METKinematics initial, const std::vector<JetMomentumShift>& shifts) const {
    if (!std::isfinite(initial.pt) || !std::isfinite(initial.phi))
        throw std::runtime_error("METCorrector: nonfinite input MET");
    TLorentzVector met;
    met.SetPtEtaPhiM(initial.pt, 0.0, initial.phi, 0.0);
    for (const auto& shift : shifts) {
        if (!std::isfinite(shift.beforePt) || !std::isfinite(shift.afterPt) ||
            !std::isfinite(shift.eta) || !std::isfinite(shift.phi))
            throw std::runtime_error("METCorrector: nonfinite jet momentum shift");
        TLorentzVector jet;
        jet.SetPtEtaPhiM(shift.beforePt, shift.eta, shift.phi, 0.0);
        met += jet;
        jet.SetPtEtaPhiM(shift.afterPt, shift.eta, shift.phi, 0.0);
        met -= jet;
    }
    // Retain the vector round trip even for an empty shift list, as in the old JEC path.
    return {static_cast<Float_t>(met.Pt()), static_cast<Float_t>(met.Phi())};
}

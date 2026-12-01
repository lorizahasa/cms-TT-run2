#ifndef NTUPLE_MASS_RECONSTRUCTOR_H
#define NTUPLE_MASS_RECONSTRUCTOR_H

#include "AnalysisConfig.h"
#include "METBranches.h"
#include "TopEventCombinatorics.h"

struct ReconstructionInput {
    const TLorentzVector& lepton;
    METKinematics met;
    const std::vector<TLorentzVector>& jets;
    const std::vector<TLorentzVector>& fatJets;
    const std::vector<TLorentzVector>& photons;
    const std::vector<TLorentzVector>& bJets;
    const std::vector<double>& jetResolutions;
    const std::vector<double>& btagScores;
};

struct ReconstructionAssignment {
    int bHad = -1, bLep = -1, wJet1 = -1, wJet2 = -1, gluon = -1, photon = -1, hadronicTop = -1;
    bool photonOnLeptonicSide = false;
    double neutrinoPz = 0.;
};

struct ReconstructionResult {
    bool valid = false, boosted = false;
    ReconstructionAssignment assignment;
    // Float_t deliberately preserves the existing rounding points and ROOT contract.
    Float_t chi2 = -9., dijetMass = -9., hadronicTopMass = -9., leptonicTopMass = -9.;
    Float_t hadronicTMass = -9., leptonicTMass = -9., averageTMass = -9., pairMass = -9., pairMassDifference = -9.;
    Float_t hadronicTEta = -9., hadronicTPt = -9., hadronicTPhi = -9.;
    Float_t leptonicTEta = -9., leptonicTPt = -9., leptonicTPhi = -9.;
    Float_t photonToHadronicT = -9., photonToHadronicTop = -9., photonToHadronicB = -9.;
    Float_t photonToWJet1 = -9., photonToWJet2 = -9.;
    Float_t photonToLeptonicT = -9., photonToLeptonicTop = -9., photonToGluon = -9.;
    Float_t photonToLeptonicB = -9., photonToLepton = -9., photonToNeutrino = -9.;
    Float_t gluonToHadronicT = -9., gluonToHadronicTop = -9., gluonToLeptonicT = -9., gluonToLeptonicTop = -9.;
    Float_t hadronicTopToT = -9., leptonicTopToT = -9., hadronicTToLeptonicT = -9.;
    Float_t angleLeptonMET = -9., anglePhotonLepton = -9., anglePhotonMET = -9.;
    Float_t angleLeadingJetMET = -9., angleLeadingBJetMET = -9., wTransverseMass = -9.;
};

class MassReconstructor {
public:
    MassReconstructor(const MassReconstructionConfig& config, double btagCut);
    ReconstructionResult reconstruct(const ReconstructionInput& input);
private:
    const MassReconstructionConfig config_;
    TopEventCombinatorics combinator_;
    // Compatibility state: one old boosted observable uses the last resolved assignment.
    // Keep until the separately requested physics pass; see fixed_bug.txt.
    TLorentzVector legacyBHad_, legacyWJet1_, legacyWJet2_;
};

#endif

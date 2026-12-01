#include "../interface/MassReconstructor.h"
#include <stdexcept>

MassReconstructor::MassReconstructor(const MassReconstructionConfig& config, double btagCut)
    : config_(config) {
    combinator_.SetMtop(config.topMass);
    combinator_.SetMW(config.wMass);
    combinator_.SetMassResolutions(config.sigmaHadronicTop, config.sigmaHadronicW,
                                  config.sigmaLeptonicTop, config.sigmaHeavyDifference);
    combinator_.SetNeutrinoOptions(config.neutrinoLeptonType, config.neutrinoRootStrategy);
    combinator_.SetBtagThresh(btagCut);
}

ReconstructionResult MassReconstructor::reconstruct(const ReconstructionInput& input) {
    if (input.jetResolutions.size() != input.jets.size() || input.btagScores.size() != input.jets.size())
        throw std::runtime_error("MassReconstructor: inconsistent jet/resolution/tag input sizes");
    ReconstructionResult result;
    result.boosted = !input.fatJets.empty();
    auto& topEvent = combinator_;
    const auto& lepVector = input.lepton;
    const auto& jetVectors = input.jets;
    const auto& fatJetVectors = input.fatJets;
    const auto& phoVectors = input.photons;
    const auto& bjetVectors = input.bJets;
    const auto& jetResolutionVectors = input.jetResolutions;
    const auto& jetBtagVectors = input.btagScores;
    auto& bhad = legacyBHad_;
    auto& Wj1 = legacyWJet1_;
    auto& Wj2 = legacyWJet2_;
    TLorentzVector METVector, blep, topHad, hadDecay, lepDecay;
    // // // Calculate MET z
    METVector.SetPtEtaPhiM(input.met.pt,
                   0.,
                   input.met.phi,
                   0.);
    result.wTransverseMass = TMath::Sqrt(2*lepVector.Pt()*input.met.pt*( 1.0 - TMath::Cos( lepVector.DeltaPhi(METVector))));
    topEvent.SetJetVector(jetVectors);
    topEvent.SetFatJetVector(fatJetVectors);
    topEvent.SetJetResVector(jetResolutionVectors);
    topEvent.SetBtagVector(jetBtagVectors);
    topEvent.SetLepton(lepVector);
    topEvent.SetMET(METVector);
    topEvent.SetPhotonVector(phoVectors);

    if (fatJetVectors.size()==0){
        topEvent.CalculateTstarGluGamma(config_.resolvedJetLimit);
        if (topEvent.GoodCombinationTstarGluGamma()){
            result.valid = true;
            result.assignment.bLep = topEvent.getBLep();
            result.assignment.gluon = topEvent.getG();
            result.assignment.photon = topEvent.getPho();
            result.assignment.photonOnLeptonicSide = topEvent.getPhotonSide();
            result.assignment.neutrinoPz = topEvent.getNuPz();
            result.assignment.bHad = topEvent.getBHad();
            result.assignment.wJet1 = topEvent.getJ1();
            result.assignment.wJet2 = topEvent.getJ2();
            bhad = jetVectors.at(topEvent.getBHad());
            blep = jetVectors.at(topEvent.getBLep());
            Wj1 = jetVectors.at(topEvent.getJ1());
            Wj2 = jetVectors.at(topEvent.getJ2());
            if (topEvent.getPhotonSide()){ //photon is on leptonic side
                hadDecay = jetVectors.at(topEvent.getG());
                lepDecay = phoVectors.at(topEvent.getPho());
            }else{ //photon is on hadronic side
                hadDecay = phoVectors.at(topEvent.getPho());
                lepDecay = jetVectors.at(topEvent.getG());
            }

            METVector.SetXYZM(METVector.Px(), METVector.Py(), topEvent.getNuPz(), 0);
            result.chi2 = topEvent.getChi2_TstarGluGamma();
            result.dijetMass  = ( Wj1 + Wj2 ).M();
            result.hadronicTopMass = (bhad + Wj1 + Wj2).M();
            result.leptonicTopMass = (blep + lepVector + METVector).M();
            //Hadronic Tstar
            TLorentzVector Reco_hadT = bhad + Wj1 + Wj2 + hadDecay;
            result.hadronicTEta     = Reco_hadT.Eta();
            result.hadronicTPt      = Reco_hadT.Pt();
            result.hadronicTPhi     = Reco_hadT.Phi();
            result.hadronicTMass   = Reco_hadT.M();
            //Leptonic Tstar
            TLorentzVector Reco_lepT = blep + lepVector + METVector + lepDecay;
            result.leptonicTEta     = Reco_lepT.Eta();
            result.leptonicTPt      = Reco_lepT.Pt();
            result.leptonicTPhi     = Reco_lepT.Phi();
            result.leptonicTMass   = Reco_lepT.M();
            //Combined TT
            result.pairMass      = (Reco_hadT + Reco_lepT).M();
            result.pairMassDifference = Reco_hadT.M() -  Reco_lepT.M();
            result.averageTMass   = (result.hadronicTMass + result.leptonicTMass)/2.;

            //DeltaR between photon and other particles
            //hadronic side
            result.photonToHadronicT     = phoVectors.at(topEvent.getPho()).DeltaR(Reco_hadT);
            result.photonToHadronicTop         = phoVectors.at(topEvent.getPho()).DeltaR(bhad + Wj1 + Wj2);
            result.photonToHadronicB         = phoVectors.at(topEvent.getPho()).DeltaR(bhad);
            result.photonToWJet1          = phoVectors.at(topEvent.getPho()).DeltaR(Wj1);
            result.photonToWJet2          = phoVectors.at(topEvent.getPho()).DeltaR(Wj2);
            //leptonic side
            result.photonToLeptonicT     = phoVectors.at(topEvent.getPho()).DeltaR(Reco_lepT);
            result.photonToLeptonicTop         = phoVectors.at(topEvent.getPho()).DeltaR(blep + lepVector + METVector);
            result.photonToGluon        = phoVectors.at(topEvent.getPho()).DeltaR(jetVectors.at(topEvent.getG()));
            result.photonToLeptonicB         = phoVectors.at(topEvent.getPho()).DeltaR(blep);
            result.photonToLepton          = phoVectors.at(topEvent.getPho()).DeltaR(lepVector);
            result.photonToNeutrino           = phoVectors.at(topEvent.getPho()).DeltaR(METVector);
            //DeltaR between gluon and other particles
            result.gluonToHadronicT   = jetVectors.at(topEvent.getG()).DeltaR(Reco_hadT);
            result.gluonToHadronicTop       = jetVectors.at(topEvent.getG()).DeltaR(bhad + Wj1 + Wj2);
            result.gluonToLeptonicT   = jetVectors.at(topEvent.getG()).DeltaR(Reco_lepT);
            result.gluonToLeptonicTop       = jetVectors.at(topEvent.getG()).DeltaR(blep + lepVector + METVector);
            //DeltaR between t and t*
            result.hadronicTopToT    = (bhad + Wj1 + Wj2).DeltaR(Reco_hadT);
            result.leptonicTopToT    = (blep + lepVector + METVector).DeltaR(Reco_lepT);
            result.hadronicTToLeptonicT= Reco_hadT.DeltaR(Reco_lepT);

        }
    } else {
        topEvent.CalculateTstarGluGamma_Boosted(config_.boostedJetLimit);
        if (topEvent.GoodCombinationTstarGluGamma()){
            result.valid = true;
            result.assignment.bLep = topEvent.getBLep();
            result.assignment.gluon = topEvent.getG();
            result.assignment.photon = topEvent.getPho();
            result.assignment.photonOnLeptonicSide = topEvent.getPhotonSide();
            result.assignment.neutrinoPz = topEvent.getNuPz();
            blep = jetVectors.at(topEvent.getBLep());
            result.assignment.hadronicTop = topEvent.getTHad();
            topHad = fatJetVectors.at(topEvent.getTHad());
            //std::cout<<"jetHadFlvr_= "<<abs(tree->jetHadFlvr_[topEvent.getBLep()])<<std::endl;

            if (topEvent.getPhotonSide()){ //photon is on leptonic side
                hadDecay = jetVectors.at(topEvent.getG());
                lepDecay = phoVectors.at(topEvent.getPho());
            }else{ //photon is on hadronic side
                hadDecay = phoVectors.at(topEvent.getPho());
                lepDecay = jetVectors.at(topEvent.getG());
            }

            METVector.SetXYZM(METVector.Px(), METVector.Py(), topEvent.getNuPz(), 0);
            result.chi2 = topEvent.getChi2_TstarGluGamma();
            result.hadronicTopMass = (topHad).M();
            result.leptonicTopMass = (blep + lepVector + METVector).M();
            //Hadronic Tstar
            TLorentzVector Reco_hadT = topHad + hadDecay;
            result.hadronicTEta     = Reco_hadT.Eta();
            result.hadronicTPt      = Reco_hadT.Pt();
            result.hadronicTPhi     = Reco_hadT.Phi();
            result.hadronicTMass   = Reco_hadT.M();
            //Leptonic Tstar
            TLorentzVector Reco_lepT = blep + lepVector + METVector + lepDecay;
            result.leptonicTEta     = Reco_lepT.Eta();
            result.leptonicTPt      = Reco_lepT.Pt();
            result.leptonicTPhi     = Reco_lepT.Phi();
            result.leptonicTMass   = Reco_lepT.M();
            //Combined TT
            result.pairMass      = (Reco_hadT + Reco_lepT).M();
            result.pairMassDifference = Reco_hadT.M() -  Reco_lepT.M();
            result.averageTMass   = (result.hadronicTMass + result.leptonicTMass)/2.;
            result.dijetMass  = -9.0; //In the boosted category, we don't reconstruct W_had
            //DeltaR between photon and other particles
            //hadronic side
            result.photonToHadronicT     = phoVectors.at(topEvent.getPho()).DeltaR(Reco_hadT);
            result.photonToHadronicTop         = phoVectors.at(topEvent.getPho()).DeltaR(bhad + Wj1 + Wj2);
            result.photonToHadronicB         = -9.0;
            result.photonToWJet1          = -9.0;
            result.photonToWJet2          = -9.0;
            //leptonic side
            result.photonToLeptonicT     = phoVectors.at(topEvent.getPho()).DeltaR(Reco_lepT);
            result.photonToLeptonicTop         = phoVectors.at(topEvent.getPho()).DeltaR(blep + lepVector + METVector);
            result.photonToGluon        = phoVectors.at(topEvent.getPho()).DeltaR(jetVectors.at(topEvent.getG()));
            result.photonToLeptonicB         = phoVectors.at(topEvent.getPho()).DeltaR(blep);
            result.photonToLepton          = phoVectors.at(topEvent.getPho()).DeltaR(lepVector);
            result.photonToNeutrino           = phoVectors.at(topEvent.getPho()).DeltaR(METVector);
            //DeltaR between gluon and other particles
            result.gluonToHadronicT   = jetVectors.at(topEvent.getG()).DeltaR(Reco_hadT);
            result.gluonToHadronicTop       = jetVectors.at(topEvent.getG()).DeltaR(topHad);
            result.gluonToLeptonicT   = jetVectors.at(topEvent.getG()).DeltaR(Reco_lepT);
            result.gluonToLeptonicTop       = jetVectors.at(topEvent.getG()).DeltaR(blep + lepVector + METVector);
            //DeltaR between t and t*
            result.hadronicTopToT    = (topHad).DeltaR(Reco_hadT);
            result.leptonicTopToT    = (blep + lepVector + METVector).DeltaR(Reco_lepT);
            result.hadronicTToLeptonicT= Reco_hadT.DeltaR(Reco_lepT);

        }
    }
    result.angleLeptonMET = lepVector.Angle(METVector.Vect());
    if(phoVectors.size()>0){
        result.anglePhotonMET = phoVectors.at(0).Angle(METVector.Vect());
        result.anglePhotonLepton = phoVectors.at(0).Angle(lepVector.Vect());
    }
    if(jetVectors.size()>0){
        result.angleLeadingJetMET = jetVectors.at(0).Angle(METVector.Vect());
    }
    if(bjetVectors.size()>0){
        result.angleLeadingBJetMET = bjetVectors.at(0).Angle(METVector.Vect());
    }
    return result;
}

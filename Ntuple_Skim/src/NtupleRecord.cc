#include "../interface/NtupleRecord.h"
#include "../interface/MassReconstructor.h"

void NtupleRecord::reset() {


    run      = -9;
    event    = -9;
    lumis	  = -9;
    isData	   = false;
    nGoodVtx = -1;
    nPUTrue  = -1.;

    PUweight = 1.;
    PUweight_Up = 1.;
    PUweight_Do = 1.;

    TopWeight      = 1.;
    TopWeight_Up   = 1.;
    TopWeight_Do   = 1.;

    TopPtWeight    = 1.;
    TopPtWeight_Up = 1.;
    TopPtWeight_Do = 1.;

    q2weight_nominal = 1.;
    q2weight_Up = 1.;
    q2weight_Do = 1.;
    q2weight_NN = 1.;
    q2weight_UN = 1.;
    q2weight_DN = 1.;
    q2weight_NU = 1.;
    q2weight_ND = 1.;
    q2weight_UU = 1.;
    q2weight_DD = 1.;
    genWeight = 0.;

    pdfWeight    = 1.;
    pdfweight_Up = 1.;
    pdfweight_Do = 1.;

    ISRweight = 1.;
    ISRweight_Up = 1.;
    ISRweight_Do = 1.;

    FSRweight    = 1.;
    FSRweight_Up = 1.;
    FSRweight_Do = 1.;

    prefireSF = 1.;
    prefireSF_Up = 1.;
    prefireSF_Do = 1.;

    btagWeight_1a = 1.;
    btagWeight_1a_b_Up = 1.;
    btagWeight_1a_b_Do = 1.;
    btagWeight_1a_l_Up = 1.;
    btagWeight_1a_l_Do = 1.;

    muEffWeight    = 1.;
    muEffWeight_Do = 1.;
    muEffWeight_Up = 1.;

    muEffWeight_Id    = 1.;
    muEffWeight_Id_Do = 1.;
    muEffWeight_Id_Up = 1.;

    muEffWeight_Iso    = 1.;
    muEffWeight_Iso_Do = 1.;
    muEffWeight_Iso_Up = 1.;

    muEffWeight_Trig    = 1.;
    muEffWeight_Trig_Do = 1.;
    muEffWeight_Trig_Up = 1.;

    eleEffWeight    = 1.;
    eleEffWeight_Do = 1.;
    eleEffWeight_Up = 1.;

    eleEffWeight_Trig    = 1.;
    eleEffWeight_Trig_Do = 1.;
    eleEffWeight_Trig_Up = 1.;

    eleEffWeight_Id    = 1.;
    eleEffWeight_Id_Do = 1.;
    eleEffWeight_Id_Up = 1.;

    eleEffWeight_Reco    = 1.;
    eleEffWeight_Reco_Do = 1.;
    eleEffWeight_Reco_Up = 1.;

    evtWeight = 1.;

    pfMET		     = -9.;
    pfMETPhi	     = -9.;
    WtransMass      = -9.;
    DilepMass   = -9.;
    DiphoMass       = -9.;
    DilepDelR   = -9.;

    Reco_dr_pho_tstarHad      = -9.;
    Reco_dr_pho_tHad          = -9.;
    Reco_dr_pho_bHad          = -9.;
    Reco_dr_pho_Wj1           = -9.;
    Reco_dr_pho_Wj2           = -9.;
    Reco_dr_pho_tstarLep      = -9.;
    Reco_dr_pho_tLep          = -9.;
    Reco_dr_pho_gluon         = -9.;
    Reco_dr_pho_bLep          = -9.;
    Reco_dr_pho_lep           = -9.;
    Reco_dr_pho_nu            = -9.;
    Reco_dr_gluon_tstarHad    = -9.;
    Reco_dr_gluon_tHad        = -9.;
    Reco_dr_gluon_tstarLep    = -9.;
    Reco_dr_gluon_tLep        = -9.;
    Reco_dr_tHad_tstarHad     = -9.;
    Reco_dr_tLep_tstarLep     = -9.;
    Reco_dr_tstarHad_tstarLep = -9.;

    Reco_eta_hadT = -9.;
    Reco_pt_hadT = -9.;
    Reco_phi_hadT = -9.;
    Reco_eta_lepT = -9.;
    Reco_pt_lepT = -9.;
    Reco_phi_lepT = -9.;
    Reco_angle_lepton_met  = -9.;
    Reco_angle_pho_lepton  = -9.;
    Reco_angle_pho_met= -9.;
    Reco_angle_leadJet_met  = -9.;
    Reco_angle_leadBjet_met  = -9.;
    M_jj     = -9.;
    TopHad_mass     = -9.;
    TopLep_mass     = -9.;
    TopStarLep_mass     = -9.;
    TopStarHad_mass     = -9.;
    TopStar_mass     = -9.;
    tgtg_mass     = -9.;
    tgtg_mass_diff     = -9.;
    chi2   = -9.;

    nPho		 = -9;
    phoMassLepGamma0 = -9;
    phoEt0 =-9;
    phoEffWeight0 =-9;

    phoEt.clear();
    phoEta.clear();
    phoPhi.clear();
    phoPFRelIso.clear();
    phoMassLepGamma.clear();
    photonIsGenuine.clear();
    photonIsMisIDEle.clear();
    photonIsHadronicPhoton.clear();
    photonIsHadronicFake.clear();

    phoEffWeight.clear();
    phoEffWeight_Up.clear();
    phoEffWeight_Do.clear();
    phoEffWeight_Id.clear();
    phoEffWeight_Id_Up.clear();
    phoEffWeight_Id_Do.clear();
    phoEffWeight_PS.clear();
    phoEffWeight_PS_Up.clear();
    phoEffWeight_PS_Do.clear();
    phoEffWeight_CS.clear();
    phoEffWeight_CS_Up.clear();
    phoEffWeight_CS_Do.clear();

    MPhotonLepton.clear();

    nLoosePho    = -9;
    nEle		  = -9;
    elePt.clear();
    elePhi.clear();
    eleEta.clear();
    eleSCEta.clear();
    elePFRelIso.clear();

    nMu		     = -9;
    muPt.clear();
    muEta.clear();
    muPhi.clear();
    muTkRelIso.clear();

    nJet     = -9;
    nBJet    = -9;

    jetQGL0 = -1;
    jetQGL1 = -1;
    jetDeepB0 = -1;
    jetDeepB1 = -1;

    jetPt.clear();
    jetQGL.clear();
    jetEta.clear();
    jetPhi.clear();
    jetMass.clear();
    jetRes.clear();
    jerWeight.clear();
    jesWeight.clear();
    jetDeepB.clear();

    nFatJet  =-9;

    fatJetPt0 =-9;
    fatJetEta0 =-9;
    fatJetMassSoftDrop0 =-9;

    fatJetPt.clear();
    fatJetEta.clear();
    fatJetPhi.clear();
    fatJetMass.clear();
    fatJetMassSoftDrop.clear();

    HT		 = -9.;
    ST		 = -9.;
    passPresel_Ele  = false;
    passPresel_Mu   = false;


    inHEMVeto = false;
}

void NtupleRecord::setReconstruction(const ReconstructionResult& result) {
    chi2 = result.chi2;
    M_jj = result.dijetMass;
    TopHad_mass = result.hadronicTopMass;
    TopLep_mass = result.leptonicTopMass;
    TopStarHad_mass = result.hadronicTMass;
    TopStarLep_mass = result.leptonicTMass;
    TopStar_mass = result.averageTMass;
    tgtg_mass = result.pairMass;
    tgtg_mass_diff = result.pairMassDifference;
    Reco_eta_hadT = result.hadronicTEta;
    Reco_pt_hadT = result.hadronicTPt;
    Reco_phi_hadT = result.hadronicTPhi;
    Reco_eta_lepT = result.leptonicTEta;
    Reco_pt_lepT = result.leptonicTPt;
    Reco_phi_lepT = result.leptonicTPhi;
    Reco_dr_pho_tstarHad = result.photonToHadronicT;
    Reco_dr_pho_tHad = result.photonToHadronicTop;
    Reco_dr_pho_bHad = result.photonToHadronicB;
    Reco_dr_pho_Wj1 = result.photonToWJet1;
    Reco_dr_pho_Wj2 = result.photonToWJet2;
    Reco_dr_pho_tstarLep = result.photonToLeptonicT;
    Reco_dr_pho_tLep = result.photonToLeptonicTop;
    Reco_dr_pho_gluon = result.photonToGluon;
    Reco_dr_pho_bLep = result.photonToLeptonicB;
    Reco_dr_pho_lep = result.photonToLepton;
    Reco_dr_pho_nu = result.photonToNeutrino;
    Reco_dr_gluon_tstarHad = result.gluonToHadronicT;
    Reco_dr_gluon_tHad = result.gluonToHadronicTop;
    Reco_dr_gluon_tstarLep = result.gluonToLeptonicT;
    Reco_dr_gluon_tLep = result.gluonToLeptonicTop;
    Reco_dr_tHad_tstarHad = result.hadronicTopToT;
    Reco_dr_tLep_tstarLep = result.leptonicTopToT;
    Reco_dr_tstarHad_tstarLep = result.hadronicTToLeptonicT;
    Reco_angle_lepton_met = result.angleLeptonMET;
    Reco_angle_pho_lepton = result.anglePhotonLepton;
    Reco_angle_pho_met = result.anglePhotonMET;
    Reco_angle_leadJet_met = result.angleLeadingJetMET;
    Reco_angle_leadBjet_met = result.angleLeadingBJetMET;
    WtransMass = result.wTransverseMass;
}

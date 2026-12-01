#include<iostream>
#include "../interface/EventTree.h"
#include "../interface/MuonBranches.h"
#include "../interface/ElectronBranches.h"
#include "../interface/PhotonBranches.h"
#include "../interface/JetBranches.h"
#include "../interface/FatJetBranches.h"
#include "../interface/METBranches.h"

EventTree::EventTree(int nFiles, bool xRootDAccess, string year, bool isData, char** fileNames,
                     const MuonBranchConfig& muonConfig, const ElectronBranchConfig& electronConfig,
                     const PhotonBranchConfig& photonConfig, const JetBranchConfig& jetConfig,
                     const FatJetBranchConfig& fatJetConfig, const METBranchConfig& metConfig){
    auto input = std::make_unique<TChain>("Events");
    chain = input.get();

    isData_ = isData;

    //std::cout << chain->GetCacheSize() << std::endl;
    chain->SetCacheSize(100*1024*1024);
    if (xRootDAccess){
	//string dir = "root://cms-xrd-global.cern.ch/";
	string dir = "root://cmsxrootd.fnal.gov/";
	for(int fileI=0; fileI<nFiles; fileI++){
	    string fName = (string) fileNames[fileI];
	    chain->Add( (dir + fileNames[fileI]).c_str() );
	    cout << fName << "  " << chain->GetEntries() << endl;
	}
    }
    else{
	for(int fileI=0; fileI<nFiles; fileI++){
	    string fName = (string) fileNames[fileI];
	    chain->Add(fileNames[fileI]);
	    cout << fName << "  " << chain->GetEntries() << endl;
	}
    }
    chain->SetBranchStatus("*",0);
    
    // keep some important branches
    chain->SetBranchStatus("PV_npvsGood",1);
    chain->SetBranchAddress("PV_npvsGood",&nGoodVtx_);
    // Channel-specific trigger ORs already evaluated by the skim (Table 9).
    chain->SetBranchStatus("passTrigMuTable9", 1);
    chain->SetBranchAddress("passTrigMuTable9",&passTrigMuTable9_);
    chain->SetBranchStatus("passTrigEleTable9", 1);
    chain->SetBranchAddress("passTrigEleTable9",&passTrigEleTable9_);

    if (!isData_){
	chain->SetBranchStatus("Pileup_nPU",1);
	chain->SetBranchAddress("Pileup_nPU", &nPU_);
	chain->SetBranchStatus("Pileup_nTrueInt",1);
	chain->SetBranchAddress("Pileup_nTrueInt", &nPUTrue_);
    }

    // event
    chain->SetBranchStatus("run",1);
    chain->SetBranchAddress("run", &run_);
    chain->SetBranchStatus("event",1);
    chain->SetBranchAddress("event", &event_);
    chain->SetBranchStatus("luminosityBlock",1);
    chain->SetBranchAddress("luminosityBlock", &lumis_);

    if (!isData_){
	chain->SetBranchStatus("Generator_weight",1);
	chain->SetBranchAddress("Generator_weight", &genWeight_);

	chain->SetBranchStatus("nLHEScaleWeight",1);
	chain->SetBranchAddress("nLHEScaleWeight", &nLHEScaleWeight_);
	
	chain->SetBranchStatus("LHEScaleWeight",1);
	chain->SetBranchAddress("LHEScaleWeight", &LHEScaleWeight_);
	
	chain->SetBranchStatus("nLHEPdfWeight",1);
	chain->SetBranchAddress("nLHEPdfWeight", &nLHEPdfWeight_);
	
	chain->SetBranchStatus("LHEPdfWeight",1);
	chain->SetBranchAddress("LHEPdfWeight", &LHEPdfWeight_);
	
	chain->SetBranchStatus("PSWeight",1);
	chain->SetBranchAddress("PSWeight", &PSWeight_);
	
	chain->SetBranchStatus("nPSWeight",1);
	chain->SetBranchAddress("nPSWeight", &nPSWeight_);
    }

    metBranches_ = std::make_unique<METBranches>(*this, metConfig);
    metBranches_->bind(*chain);

    electronBranches_ = std::make_unique<ElectronBranches>(*this, electronConfig);
    electronBranches_->bind(*chain);

    muonBranches_ = std::make_unique<MuonBranches>(*this, muonConfig);
    muonBranches_->bind(*chain);

    jetBranches_ = std::make_unique<JetBranches>(*this, jetConfig, !isData_);
    jetBranches_->bind(*chain);

    fatJetBranches_ = std::make_unique<FatJetBranches>(*this, fatJetConfig, !isData_);
    fatJetBranches_->bind(*chain);

    photonBranches_ = std::make_unique<PhotonBranches>(*this, photonConfig, !isData_);
    photonBranches_->bind(*chain);

    // Gen Partons
    if (!isData_){
    chain->SetBranchStatus("nLHEPart",1);
    chain->SetBranchAddress("nLHEPart", &nLHEPart_);
    
    chain->SetBranchStatus("LHEPart_pt",1);
    chain->SetBranchAddress("LHEPart_pt", &LHEPart_pt_);
    
    chain->SetBranchStatus("LHEPart_pdgId",1);
    chain->SetBranchAddress("LHEPart_pdgId", &LHEPart_pdgId_);

	chain->SetBranchStatus("nGenPart",1);
	chain->SetBranchAddress("nGenPart", &nGenPart_);
	
	chain->SetBranchStatus("GenPart_pt",1);
	chain->SetBranchAddress("GenPart_pt", &GenPart_pt_);
	
	chain->SetBranchStatus("GenPart_eta",1);
	chain->SetBranchAddress("GenPart_eta", &GenPart_eta_);
	
	chain->SetBranchStatus("GenPart_phi",1);
	chain->SetBranchAddress("GenPart_phi", &GenPart_phi_);

	chain->SetBranchStatus("GenPart_mass",1);
	chain->SetBranchAddress("GenPart_mass", &GenPart_mass_);

	chain->SetBranchStatus("GenPart_genPartIdxMother",1);
	chain->SetBranchAddress("GenPart_genPartIdxMother", &GenPart_genPartIdxMother_);

	chain->SetBranchStatus("GenPart_pdgId",1);
	chain->SetBranchAddress("GenPart_pdgId", &GenPart_pdgId_);
	
	chain->SetBranchStatus("GenPart_status",1);
	chain->SetBranchAddress("GenPart_status", &GenPart_status_);
	
	chain->SetBranchStatus("GenPart_statusFlags",1);
	chain->SetBranchAddress("GenPart_statusFlags", &GenPart_statusFlags_);
    
	chain->SetBranchStatus("nGenJet",1);
	chain->SetBranchAddress("nGenJet", &nGenJet_);
	
	chain->SetBranchStatus("GenJet_pt",1);
	chain->SetBranchAddress("GenJet_pt", &GenJet_pt_);

	chain->SetBranchStatus("GenJet_eta",1);
	chain->SetBranchAddress("GenJet_eta", &GenJet_eta_);

	chain->SetBranchStatus("GenJet_phi",1);
	chain->SetBranchAddress("GenJet_phi", &GenJet_phi_);

	chain->SetBranchStatus("GenJet_mass",1);
	chain->SetBranchAddress("GenJet_mass", &GenJet_mass_);

	chain->SetBranchStatus("nGenJetAK8",1);
	chain->SetBranchAddress("nGenJetAK8", &nGenJetAK8_);
	
	chain->SetBranchStatus("GenJetAK8_pt",1);
	chain->SetBranchAddress("GenJetAK8_pt", &GenJetAK8_pt_);

	chain->SetBranchStatus("GenJetAK8_eta",1);
	chain->SetBranchAddress("GenJetAK8_eta", &GenJetAK8_eta_);

	chain->SetBranchStatus("GenJetAK8_phi",1);
	chain->SetBranchAddress("GenJetAK8_phi", &GenJetAK8_phi_);

	chain->SetBranchStatus("GenJetAK8_mass",1);
	chain->SetBranchAddress("GenJetAK8_mass", &GenJetAK8_mass_);
    }

    chain->SetBranchStatus("fixedGridRhoFastjetAll",1);
    chain->SetBranchAddress("fixedGridRhoFastjetAll", &rho_);

    chain->SetBranchStatus("L1PreFiringWeight_Dn",1);
    chain->SetBranchAddress("L1PreFiringWeight_Dn", &prefireDn_);

    chain->SetBranchStatus("L1PreFiringWeight_Nom",1);
    chain->SetBranchAddress("L1PreFiringWeight_Nom",&prefireNom_);

    chain->SetBranchStatus("L1PreFiringWeight_Up",1);
    chain->SetBranchAddress("L1PreFiringWeight_Up",&prefireUp_);

    input.release(); // Successful construction transfers ownership to EventTree.
}

EventTree::~EventTree(){
    delete chain;
    // will be some memory leak due to created vectors
}

Long64_t EventTree::GetEntries(){
    return chain->GetEntries();
}

Int_t EventTree::GetEntry(Long64_t entry){
    metBranches_->prepareEntry(*chain, entry);
    muonBranches_->prepareEntry(*chain, entry);
    electronBranches_->prepareEntry(*chain, entry);
    photonBranches_->prepareEntry(*chain, entry);
    jetBranches_->prepareEntry(*chain, entry);
    fatJetBranches_->prepareEntry(*chain, entry);
    chain->GetEntry(entry);
    return chain->GetEntries();
}

const MuonBranches& EventTree::muonBranches() const {
    return *muonBranches_;
}

const ElectronBranches& EventTree::electronBranches() const {
    return *electronBranches_;
}

const PhotonBranches& EventTree::photonBranches() const {
    return *photonBranches_;
}

const JetBranches& EventTree::jetBranches() const {
    return *jetBranches_;
}

const FatJetBranches& EventTree::fatJetBranches() const {
    return *fatJetBranches_;
}

const METBranches& EventTree::metBranches() const {
    return *metBranches_;
}

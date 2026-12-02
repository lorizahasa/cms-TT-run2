#include<iostream>
#include "../interface/EventTree.h"
#include "../interface/MuonBranches.h"
#include "../interface/ElectronBranches.h"
#include "../interface/PhotonBranches.h"
#include "../interface/JetBranches.h"
#include "../interface/FatJetBranches.h"
#include "../interface/METBranches.h"
#include "../interface/EventBranches.h"
#include "../interface/GeneratorBranches.h"

EventTree::EventTree(int nFiles, bool xRootDAccess, string year, bool isData, char** fileNames,
                     const AnalysisConfig& config, GeneratorReadRequirements requirements){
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
    
    eventBranches_ = std::make_unique<EventBranches>(*this, config.eventBranches, !isData_, config.eventWeights.applyPrefire);
    eventBranches_->bind(*chain);
    generatorBranches_ = std::make_unique<GeneratorBranches>(*this, config.generatorBranches, !isData_, requirements);
    generatorBranches_->bind(*chain);

    metBranches_ = std::make_unique<METBranches>(*this, config.metBranches);
    metBranches_->bind(*chain);

    electronBranches_ = std::make_unique<ElectronBranches>(*this, config.electronBranches);
    electronBranches_->bind(*chain);

    muonBranches_ = std::make_unique<MuonBranches>(*this, config.muonBranches);
    muonBranches_->bind(*chain);

    jetBranches_ = std::make_unique<JetBranches>(*this, config.jetBranches, !isData_);
    jetBranches_->bind(*chain);

    fatJetBranches_ = std::make_unique<FatJetBranches>(*this, config.fatJetBranches, !isData_);
    fatJetBranches_->bind(*chain);

    photonBranches_ = std::make_unique<PhotonBranches>(*this, config.photonBranches, !isData_);
    photonBranches_->bind(*chain);

    input.release(); // Successful construction transfers ownership to EventTree.
}

EventTree::~EventTree(){
    delete chain;
}

Long64_t EventTree::GetEntries(){
    return chain->GetEntries();
}

Int_t EventTree::GetEntry(Long64_t entry){
    eventBranches_->prepareEntry(*chain, entry);
    generatorBranches_->prepareEntry(*chain, entry);
    metBranches_->prepareEntry(*chain, entry);
    muonBranches_->prepareEntry(*chain, entry);
    electronBranches_->prepareEntry(*chain, entry);
    photonBranches_->prepareEntry(*chain, entry);
    jetBranches_->prepareEntry(*chain, entry);
    fatJetBranches_->prepareEntry(*chain, entry);
    const auto bytes = chain->GetEntry(entry);
    if (bytes <= 0) throw std::runtime_error("EventTree: cannot read entry " + std::to_string(entry));
    generatorBranches_->validateEntry();
    return bytes;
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

const EventBranches& EventTree::eventBranches() const { return *eventBranches_; }
const GeneratorBranches& EventTree::generatorBranches() const { return *generatorBranches_; }

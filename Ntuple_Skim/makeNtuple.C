#include "interface/makeNtuple.h"
#include <cstdlib>
#define makeNtuple_cxx

bool runSystJES = false;
bool runSystJER = false;
bool dilepSel;
bool semilepSel;
bool semileptonsample;
auto startClock = std::chrono::high_resolution_clock::now();

#ifdef makeNtuple_cxx
makeNtuple::makeNtuple(int ac, char** av)
{
    startClock = std::chrono::high_resolution_clock::now();
    std::string eventStr = "-1";
    bool debug = false;
    if(ac < 5){
	std::cout << "usage: ./makeNtuple year sampleName outputFileDir inputFile[s]" << std::endl;
	return;
    }
    /*
    printf("Git Commit Number: %s\n", VERSION);
    printf("Git Commit Time: %s\n", COMMITTIME);
    printf("Git Branch: %s\n", BRANCH);
    printf("Git Status: %s\n", STATUS);

    if (STATUS != ""){
	cout << endl;
	cout <<"=============================================" << endl;
	cout <<"=============================================" << endl;
	cout <<"Warning, files are missing from github" << endl;
	cout <<"=============================================" << endl;
	cout <<"=============================================" << endl;
	cout << endl;
    }
    */
    if (std::string(av[1])=="event"){
	std::string tempEventStr(av[2]);
//eventNum = std::stoi(tempEventStr);
	eventNum = 6;
	for (int i = 1; i < ac-2; i++){
	    av[i] = av[i+2];
	    //cout << av[i] << " ";
	}
	ac = ac-2;
	//	cout  << endl;
	eventStr = tempEventStr;
	//cout << eventStr << "  "  << eventNum << endl;
    }
    dilepSel    = false;
    semilepSel  = false;

    if (std::string(av[1])=="semilepton" || 
        std::string(av[1])=="semilept" ||
        std::string(av[1])=="semilep" ||
        std::string(av[1])=="Semilepton" || 
        std::string(av[1])=="Semilept" ||
        std::string(av[1])=="Semilep"){
        semilepSel=true;
        for (int i = 1; i < ac-1; i++){
            av[i] = av[i+1];
	}
	ac = ac-1;
        cout << "---------------------------------------" << endl;
        cout << "Using Semilepton Selection" << endl;
        cout << "---------------------------------------" << endl;
    }
    if (std::string(av[1])=="dilepton" || 
        std::string(av[1])=="dilept" ||
        std::string(av[1])=="dilep" ||
        std::string(av[1])=="Dilepton" || 
        std::string(av[1])=="Dilept" ||
        std::string(av[1])=="Dilep"){
        dilepSel=true;
        for (int i = 1; i < ac-1; i++){
            av[i] = av[i+1];
	}
	ac = ac-1;
        cout << "---------------------------------------" << endl;
        cout << "Using Dilepton Selection" << endl;
        cout << "---------------------------------------" << endl;
    }

    if (std::string(av[1])=="qcd" || 
        std::string(av[1])=="qcdCR" ||
        std::string(av[1])=="QCDcr" ||
        std::string(av[1])=="QCD" ||
        std::string(av[1])=="QCDCR"){
  
        for (int i = 1; i < ac-1; i++){
            av[i] = av[i+1];
	}
	ac = ac-1;
        cout << "----------------------------------" << endl;
        cout << "Using QCD Control Region Selection" << endl;
        cout << "----------------------------------" << endl;
    }
    if(debug){
        std::cout<<"DEBUG: "<<std::endl;
    }
    //check if NofM type format is before output name (for splitting jobs)
    int nJob = -1;
    int totJob = -1;
    std::string checkJobs(av[3]);
    size_t pos = checkJobs.find("of");
    if (pos != std::string::npos){
	nJob = std::stoi(checkJobs.substr(0,pos));
	totJob = std::stoi(checkJobs.substr(pos+2,checkJobs.length()));
	for (int i = 3; i < ac-1; i++){
	    av[i] = av[i+1];
	    //cout << av[i] << " ";
	}
	ac = ac-1;
    }
    cout << nJob << " of " << totJob << endl;
    bool splitByEvents = false;
    int nFiles = ac-4;                                                          
    int startFile = 0;                                                          
    if (nJob>0 && totJob>1){                                                    
        if (ac-4 >= totJob){                                                    
        double filesPerJob = 1.*(ac-4)/totJob;                                  
        cout << "Processing " << filesPerJob << " files per job on average" << endl;
        startFile = int((nJob-1)*filesPerJob);                                  
        nFiles = int(nJob*filesPerJob) - startFile;                             
        cout << "   total of " << (ac-4) << " files" << endl;                   
        cout << "   this job will process files " << startFile << " to " << startFile+nFiles << endl;
        } else {                                                                
        splitByEvents = true;                                                   
        }                                                                       
                                                                                
    }                                                                           
    char** fileList(av+4+startFile);                                            

    sampleType = av[2];
    systematicType = "";
    cout << "Sample = "<<sampleType << endl;
    isMC = true;
    if (sampleType.find("Data") != std::string::npos){
	isMC = false;
    isSystematicRun =false;
    }

    std::string year(av[1]);
    cout << "HERE: "<<year<< endl;          
    const char* configDirectory = std::getenv("NTUPLE_CONFIG_DIR");
    const auto config = AnalysisConfig::load(configDirectory ? configDirectory : "config", year);
    tree = new EventTree(nFiles, false, year, !isMC, fileList, config.muonBranches, config.electronBranches, config.photonBranches, config.jetBranches, config.fatJetBranches, config.metBranches);
    pos = sampleType.find("__");
    if (pos != std::string::npos){
	systematicType = sampleType.substr(pos+2,sampleType.length());
	sampleType = sampleType.substr(0,pos);
    }
    
    sampleNormalizer_ = std::make_unique<SampleNormalizer>(config.sampleNormalization, sampleType, isMC);
    if (eventNum > -1) {
	string cut = "event=="+eventStr;
	cout << "Selecting only entries with " << cut << endl;
	tree->chain = (TChain*) tree->chain->CopyTree(cut.c_str());
    }
    eventWeighter_ = std::make_unique<EventWeighter>(config.eventWeights, sampleType, isMC);

    muCorrector_ = std::make_unique<MuonCorrector>(config.muonCorrections);

    eleCorrector_ = std::make_unique<ElectronCorrector>(config.electronCorrections);

    phoCorrector_ = std::make_unique<PhotonCorrector>(config.photonCorrections);

    //-----------------------------------------------------------
    //JES and JER SFs
    //-----------------------------------------------------------
    std::string jmeU = "Total"; 
    std::string systVar    = "nom";
    if (checkStr(systematicType, "up")){
        systVar    = "up";
        if(checkStr(systematicType, "JER")) runSystJER = true;
        else{
            runSystJES = true;
            jmeU = getElementByIndex(systematicType, 2);
            if(checkStr(systematicType, "201")){                                                                                                                
                jmeU = getElementByIndex(systematicType, 2) + "_" + getElementByIndex(systematicType, 3);
                     }

        }

    }
    if (checkStr(systematicType, "down")){
        systVar    = "down";
        if(checkStr(systematicType, "JER")) runSystJER = true;
        else{ 
            runSystJES = true;
            jmeU = getElementByIndex(systematicType, 2);
            if(checkStr(systematicType, "201")){
                jmeU = getElementByIndex(systematicType, 2) + "_" + getElementByIndex(systematicType, 3);
            }
        }
    }
    cout <<"HERE-2 "<< sampleType << "  " << systematicType << " "<< jmeU << endl;

    //https://twiki.cern.ch/twiki/bin/view/CMS/JECDataMC
    //https://gitlab.cern.ch/cms-nanoAOD/jsonpog-integration/-/tree/master/POG/JME
    //https://gitlab.cern.ch/cms-nanoAOD/jsonpog-integration/-/blob/master/examples/jercExample.py
    // Both JES and JER are read from the same JSON file
    // JES = Jet Energy Scale, JER = Jet Energy Resolution
    jetCorrector_ = std::make_unique<JetCorrector>(config.jetCorrections, jmeU);
    fatJetCorrector_ = std::make_unique<FatJetCorrector>(config.fatJetCorrections);

    eventFilter_ = std::make_unique<EventFilter>(config.eventFilter, sampleType, isMC);

    topTagCorrector_ = std::make_unique<TopTagCorrector>(config.topTagCorrections);

    selector = new Selector();
    selector->configureMuonSelection(config.muonSelection);
    selector->configureElectronSelection(config.electronSelection);
    selector->configurePhotonSelection(config.photonSelection);
    selector->configureJetSelection(config.jetSelection);
    selector->configureJetCorrections(*jetCorrector_);
    selector->configureFatJetSelection(config.fatJetSelection);
    selector->configureFatJetCorrections(*fatJetCorrector_);
    eventSelector_ = std::make_unique<EventSelector>(config.eventSelection,
        dilepSel ? LeptonSelectionMode::Dilepton : LeptonSelectionMode::SingleLepton);
    selector->year = year;
    selector->printEvent = eventNum;

    selector->looseJetId = false;
    const bool isSignalSample = sampleType.find("Signal") != std::string::npos;
    const bool makeChannelCutflow = isSignalSample && semilepSel;
    if (isSignalSample){
	selector->isSignal = true;
    }
    selector->systVariation = systVar;
    cout<<"HERE-3"<<endl;
    btagCorrector_ = std::make_unique<BTagCorrector>(config.btagCorrections, sampleType);
    massReconstructor_ = std::make_unique<MassReconstructor>(config.massReconstruction, selector->btagCut);
    if (tree == 0) {
	std::cout <<"Tree not recognized" << endl;
    }
    std::cout << "Dilepton Sample :" << dilepSel << std::endl;

    if (runSystJES || runSystJER){
	std::cout << "  Systematic Run : Dropping genMC variables from tree" << endl;
    }

    std::string outputDirectory(av[3]);
    std::string outputFileName;
    if (nJob==-1){
	outputFileName = outputDirectory + "/" + sampleType+"_Ntuple.root";
    } else {
	outputFileName = outputDirectory + "/" + sampleType+"_Ntuple_"+to_string(nJob)+"of"+to_string(totJob)+".root";
    }
    // char outputFileName[100];
    cout << av[3] << " " << sampleType << " " << systematicType << endl;
    cout << outputDirectory<<"/"<<outputFileName << endl;
    cout << "HERE" << endl;
    tree->GetEntry(0);
    std::cout << "isMC: " << isMC << endl;

    std::vector<std::string> fullSampleFiles;
    for (int fileI = 4; fileI < ac; ++fileI) fullSampleFiles.emplace_back(av[fileI]);
    sampleNormalizer_->readMetadata(fullSampleFiles);
    const auto& metadata = sampleNormalizer_->metadata();
    if (isMC) {
        cout << std::setprecision(15)
             << "Full-sample genEventCount = " << metadata.genEventCount << endl
             << "Full-sample genEventSumw  = " << metadata.genEventSumw << endl
             << "Average genWeight         = " << metadata.averageGenWeight << endl;
    }

    // Create the output only after all required normalization metadata has
    // been validated, so a failed job cannot leave an empty/partial ntuple.
    TFile* outputFile = TFile::Open(outputFileName.c_str(), "RECREATE");
    if (!outputFile || outputFile->IsZombie()){
        cerr << "ERROR: cannot create output file: "
             << outputFileName << endl;
        if (outputFile) delete outputFile;
        return;
    }

    outputTree = new TTree("AnalysisTree", "AnalysisTree");
    outputTree->SetCacheSize(50*1024*1024);
    InitBranches();

    _lumiWeight = sampleNormalizer_->luminosityWeight();
    if(_lumiWeight < 0){
        cout<< "Negative Lumi Weight: "<<_lumiWeight<<endl;}
    Long64_t nEntr = tree->GetEntries();

    bool saveAllEntries = false;
    if (sampleType=="Test") {
	if (nEntr > 20000) nEntr = 20000;
    }
    if (sampleType=="TestFull") {
	nEntr = tree->GetEntries();
    }
    if (sampleType=="TestAll") {
	if (nEntr > 1000) nEntr = 10;
	saveAllEntries = true;
    }

    int count_overlap=0;
    int count_HEM=0;
    int count_BadLumi=0;

    int startEntry = 0;                                                         
    int endEntry = nEntr;                                                       
    int eventsPerJob = nEntr;                                                   
                                                                                
    if (splitByEvents) {                                                        
        eventsPerJob = int(1.*nEntr/totJob);                                    
        startEntry = (nJob-1)*eventsPerJob;                                     
        endEntry = nJob*eventsPerJob;                                           
        if (nJob==totJob){                                                      
        endEntry=nEntr;                                                         
        }                                                                       
    }                                                                           
    //--------------------------
    //Event for loop
    //--------------------------
    TH1F* hCount = new TH1F("hCount", "Cutflow", 5, 0.5, 5.5);
    hCount->GetXaxis()->SetBinLabel(1, "nSkim");
    hCount->GetXaxis()->SetBinLabel(2, "nOverlapRemoved");
    hCount->GetXaxis()->SetBinLabel(3, "nHemVetoed");
    hCount->GetXaxis()->SetBinLabel(4, "nLumiMasked");
    hCount->GetXaxis()->SetBinLabel(5, "highPtRemoved");

    TH1D* hCutflow = new TH1D("hCutflow", "Cumulative event cutflow", 8, 0.5, 8.5);
    hCutflow->GetXaxis()->SetBinLabel(1, "Input");
    hCutflow->GetXaxis()->SetBinLabel(2, "Overlap filter");
    hCutflow->GetXaxis()->SetBinLabel(3, "HEM veto");
    hCutflow->GetXaxis()->SetBinLabel(4, "Lumi mask");
    hCutflow->GetXaxis()->SetBinLabel(5, "Trigger + PV");
    hCutflow->GetXaxis()->SetBinLabel(6, "Tight lepton");
    hCutflow->GetXaxis()->SetBinLabel(7, "Loose lepton veto");
    hCutflow->GetXaxis()->SetBinLabel(8, "MET / selected");
    hCutflow->Sumw2();

    TH1D* hCutflowEle = nullptr;
    TH1D* hCutflowMu = nullptr;
    if (makeChannelCutflow){
        hCutflowEle = new TH1D("hCutflowEle", "Cumulative Semilep electron-channel cutflow", 8, 0.5, 8.5);
        hCutflowMu = new TH1D("hCutflowMu", "Cumulative Semilep muon-channel cutflow", 8, 0.5, 8.5);

        const char* channelCutflowLabels[8] = {
            "Input",
            "Overlap filter",
            "HEM veto",
            "Lumi mask",
            "Trigger + PV",
            "Tight lepton",
            "Loose lepton veto",
            "MET / Ntuple selected"
        };
        for (int bin = 1; bin <= 8; ++bin){
            hCutflowEle->GetXaxis()->SetBinLabel(bin, channelCutflowLabels[bin - 1]);
            hCutflowMu->GetXaxis()->SetBinLabel(bin, channelCutflowLabels[bin - 1]);
        }
        hCutflowEle->Sumw2();
        hCutflowMu->Sumw2();
    }

    cout << "Processing events "<<startEntry<< " to " << endEntry << endl;
    std::cout<<"nEvents_Skim = "<<endEntry<<endl;
    std::cout<<"---------------------------"<<std::endl;
    std::cout<<setw(10)<<"Progress"<<setw(10)<<"Time"<<std::endl;
    std::cout<<"---------------------------"<<std::endl;
    double totalTime = 0.0;
	TH1F* hEvents_ = new TH1F("nSkim", "nSkim", 5, -1.5, 3.5);
    for(Long64_t entry=startEntry; entry<endEntry; entry++){
        hCount->Fill(1);
        hCutflow->Fill(1);
        if (makeChannelCutflow){
            hCutflowEle->Fill(1);
            hCutflowMu->Fill(1);
        }
        hEvents_->Fill(0);
        //if(entry>10000) break;;
        //cout<<entry<<endl;
        //--------------------------
        //print event after each 1%
        //--------------------------
        bool isPrint = false;
        if(eventsPerJob > 100){
            isPrint = (entry%(eventsPerJob/100) == 0);
        }else{
            isPrint = true;
        }
        if(isPrint){
            totalTime+= std::chrono::duration<double>(std::chrono::high_resolution_clock::now()-startClock).count();
            int sec = (int)(totalTime)%60;
            int min = (int)(totalTime)/60;
        	std::cout<<setw(10)<<100*entry/endEntry<<" %"<<setw(10)<<min<<"m "<<sec<<"s"<<std::endl;
            startClock = std::chrono::high_resolution_clock::now();			
        }
        tree->GetEntry(entry);
        
        //--------------------------
        //Apply overlap removal
        //--------------------------
        const bool isOverlapRemove = eventFilter_->rejectOverlap(*tree, tree->event_==eventNum);
        if(isOverlapRemove){
            count_overlap++;
            hCount->Fill(2);
        	continue;
        }
        hCutflow->Fill(2);
        if (makeChannelCutflow){
            hCutflowEle->Fill(2);
            hCutflowMu->Fill(2);
        }
        if (eventFilter_->rejectHighPtPhoton(*tree)) {
            hCount->Fill(5);
            continue;
        }

        //--------------------------
        //Apply HEM veto
        //--------------------------
        const auto hem = eventFilter_->hem(*tree);
        _inHEMVeto = hem.affected;
        if (hem.rejectData) {
            hCount->Fill(3);
            count_HEM++;
            continue;
        }
        hCutflow->Fill(3);
        if (makeChannelCutflow){
            hCutflowEle->Fill(3);
            hCutflowMu->Fill(3);
        }

        //--------------------------
        //Apply lumi Mask 
        //--------------------------
        if(!isMC){
            bool valLumi = eventFilter_->validLumi(tree->run_, tree->lumis_);
            if(!valLumi){
                count_BadLumi++;
                hCount->Fill(4);
                continue;
            }
        }
        hCutflow->Fill(4);
        if (makeChannelCutflow){
            hCutflowEle->Fill(4);
            hCutflowMu->Fill(4);
        }

        //--------------------------
        //Process events
        //--------------------------
        if( isMC && runSystJES ){
            const auto initialMET = tree->metBranches().view();
            const auto shifts = jetCorrector_->applyJEC(tree->jetBranches().view(), tree->jetPt_, tree->jetmuEF_, tree->rho_, systVar);
            const auto correctedMET = metCorrector_.propagate(initialMET, shifts);
            tree->MET_pt_ = correctedMET.pt;
            tree->MET_phi_ = correctedMET.phi;
        }
        selector->clearVectors();
        selector->processObjects(tree);
        const auto muons = tree->muonBranches().view();
        const auto electrons = tree->electronBranches().view();
        eventSelection_ = eventSelector_->select({
            static_cast<bool>(tree->passTrigMuTable9_), static_cast<bool>(tree->passTrigEleTable9_),
            tree->nGoodVtx_, tree->MET_pt_, muons, electrons, selector->muons, selector->electrons,
            selector->muonsLoose.size(), selector->electronsLoose.size()});
        for (size_t cut = 0; cut < eventSelection_.cutFlowMu.size(); ++cut) {
            const double bin = static_cast<double>(cut + 5);
            if (eventSelection_.cutFlowMu[cut] || eventSelection_.cutFlowEle[cut]) {
                hCutflow->Fill(bin);
            }
            if (makeChannelCutflow){
                if (eventSelection_.cutFlowEle[cut]){
                    hCutflowEle->Fill(bin);
                }
                if (eventSelection_.cutFlowMu[cut]){
                    hCutflowMu->Fill(bin);
                }
            }
        }
        if (tree->event_==eventNum){
        //if (debug){
            cout << "EventSelection:" << endl;
            cout << "  PassPresel e " << eventSelection_.passPreselEle << endl;
            cout << "  PassPresel mu" << eventSelection_.passPreselMu<< endl;
        }
        //--------------------------
        //Presel for loop
        //--------------------------
        if ( eventSelection_.passPreselEle || eventSelection_.passPreselMu || saveAllEntries) {
            InitVariables();
            FillEvent(year); 
            //--------------------------
            //Apply MC weight
            //--------------------------
            if(isMC) {
                const auto pileup = eventWeighter_->pileup(tree->nPUTrue_);
                _PUweight_Do = pileup.down;
                _PUweight = pileup.nominal;
                _PUweight_Up = pileup.up;

                _btagWeight_1a      = btagCorrector_->evaluate(tree->jetBranches().view(), selector->jets, selector->btagCut, BTagVariation::Central);
                _btagWeight_1a_b_Up = btagCorrector_->evaluate(tree->jetBranches().view(), selector->jets, selector->btagCut, BTagVariation::HeavyUp);
                _btagWeight_1a_b_Do = btagCorrector_->evaluate(tree->jetBranches().view(), selector->jets, selector->btagCut, BTagVariation::HeavyDown);
                _btagWeight_1a_l_Up = btagCorrector_->evaluate(tree->jetBranches().view(), selector->jets, selector->btagCut, BTagVariation::LightUp);
                _btagWeight_1a_l_Do = btagCorrector_->evaluate(tree->jetBranches().view(), selector->jets, selector->btagCut, BTagVariation::LightDown);
                if(_btagWeight_1a < 0){
                    cout<<"Btag Weight nominal:"<<_btagWeight_1a<<endl;
                    btagCorrector_->evaluate(tree->jetBranches().view(), selector->jets, selector->btagCut, BTagVariation::Central, true);}
                if(_btagWeight_1a_b_Up < 0){
                    cout<<"Weight Btag_b up: "<<_btagWeight_1a_b_Up<<endl;}
                if(_btagWeight_1a_b_Do < 0){
                    cout<<"Weight Btag_b down: "<<_btagWeight_1a_b_Do<<endl;}
                if(_btagWeight_1a_l_Up < 0){
                    cout<<"Weight Btag_l up: "<<_btagWeight_1a_l_Up<<endl;}
                if(_btagWeight_1a_l_Do < 0){
                    cout<<"Weight Btag_l down: "<<_btagWeight_1a_l_Do<<endl;}
                if (eventSelection_.passPreselMu) {
                    const int muIndex = selector->muons.at(0);
                    const auto nominal = muCorrector_->evaluate(tree->muEta_[muIndex], tree->muPt_[muIndex], MuonVariation::Nominal);
                    const auto down = muCorrector_->evaluate(tree->muEta_[muIndex], tree->muPt_[muIndex], MuonVariation::Down);
                    const auto up = muCorrector_->evaluate(tree->muEta_[muIndex], tree->muPt_[muIndex], MuonVariation::Up);
                    _muEffWeight = nominal.total;
                    _muEffWeight_Do = down.total;
                    _muEffWeight_Up = up.total;
                    _muEffWeight_Id = nominal.identification;
                    _muEffWeight_Id_Do = down.identification;
                    _muEffWeight_Id_Up = up.identification;
                    _muEffWeight_Iso = nominal.isolation;
                    _muEffWeight_Iso_Do = down.isolation;
                    _muEffWeight_Iso_Up = up.isolation;
                    _muEffWeight_Trig = nominal.trigger;
                    _muEffWeight_Trig_Do = down.trigger;
                    _muEffWeight_Trig_Up = up.trigger;
                }
                if (eventSelection_.passPreselEle) {
                    const int eleIndex = selector->electrons.at(0);
                    // Preserve the existing SC eta expression and SF product.
                    const double scEta = tree->eleEta_[eleIndex] + tree->eleDeltaEtaSC_[eleIndex];
                    const auto nominal = eleCorrector_->evaluate(tree->elePt_[eleIndex], scEta, ElectronVariation::Nominal);
                    const auto down = eleCorrector_->evaluate(tree->elePt_[eleIndex], scEta, ElectronVariation::Down);
                    const auto up = eleCorrector_->evaluate(tree->elePt_[eleIndex], scEta, ElectronVariation::Up);
                    _eleEffWeight = nominal.total;
                    _eleEffWeight_Do = down.total;
                    _eleEffWeight_Up = up.total;
                    _eleEffWeight_Id = nominal.identification;
                    _eleEffWeight_Id_Do = down.identification;
                    _eleEffWeight_Id_Up = up.identification;
                    _eleEffWeight_Reco = nominal.reconstruction;
                    _eleEffWeight_Reco_Do = down.reconstruction;
                    _eleEffWeight_Reco_Up = up.reconstruction;
                    _eleEffWeight_Trig = nominal.trigger;
                    _eleEffWeight_Trig_Do = down.trigger;
                    _eleEffWeight_Trig_Up = up.trigger;
                }
                //https://twiki.cern.ch/twiki/bin/viewauth/CMS/L1ECALPrefiringWeightRecipe
                if (eventWeighter_->appliesPrefire()) {
                    const auto prefire = eventWeighter_->prefire(tree->prefireDn_, tree->prefireNom_, tree->prefireUp_);
                    _prefireSF_Do = prefire.down;
                    _prefireSF = prefire.nominal;
                    _prefireSF_Up = prefire.up;
                }
            }//isMC 
        
            //--------------------------
            //Fill tree
            //--------------------------
            outputTree->Fill();
            if (tree->event_==eventNum){
                cout << "--------------------------------------------" << endl;
                cout << "Scale Factor Summary" << endl;
                cout << std::setprecision(10) << "  evtWeight="<<_evtWeight <<  _btagWeight_1a << "  eleEffWeight="<<_eleEffWeight<<"  muEffWeight="<<_muEffWeight;
                if (_phoEffWeight.size()>0){
                    cout <<"  phoEffWeight="<<_phoEffWeight.at(0);
                }
                cout << "  prefire="<<_prefireSF;
                cout << "  PUscale="<<_PUweight;
                cout<<endl;
            }
        }//presel loop
    }//event for loop
   
    //--------------------------
    //Write tree to the outfile
    //--------------------------
    if (isMC) cout << "Total number of overlap events removed from " << sampleType << ": " << count_overlap << endl;
    if(!isMC){
        std::cout << "Total number of HEM events removed from Data  = "<<count_HEM<<std::endl;
        std::cout << "Total number of events with bad lumi section  = "<<count_BadLumi<<std::endl;
    }
    outputFile->cd();
    std::cout<<"nEvents_Ntuple = "<<outputTree->GetEntries()<<endl;
    outputTree->Write();
    hEvents_->Write();
    hCount->Write();
    hCutflow->Write();
    if (makeChannelCutflow){
        hCutflowEle->Write();
        hCutflowMu->Write();
    }

   /* 
    TNamed gitCommit("Git_Commit", VERSION);
    TNamed gitTime("Git_Commit_Time", COMMITTIME);
    TNamed gitBranch("Git_Branch", BRANCH);
    TNamed gitStatus("Git_Status", STATUS);

    gitCommit.Write();
    gitTime.Write();
    gitBranch.Write();
    gitStatus.Write();
    */
    outputFile->Close();
}


void makeNtuple::FillEvent(std::string year){
    _run             = tree->run_;
    _event           = tree->event_;
    _lumis           = tree->lumis_;
    _isData	         = !isMC;
    _nGoodVtx        = tree->nGoodVtx_;
    if (isMC) _nPUTrue = tree->nPUTrue_;
    const auto normalized = sampleNormalizer_->evaluate(isMC ? tree->genWeight_ : 1.f,
        _inHEMVeto, eventFilter_->hemMCFraction());
    _genWeight = normalized.generator;
    _evtWeight = normalized.event;

    _pfMET		     = tree->MET_pt_;
    _pfMETPhi    	 = tree->MET_phi_;
    _nPho		     = selector->photons.size();
    _nLoosePho	     = selector->loosePhotons.size();
    _nPhoNoID	     = selector->photonsNoId.size();
    _nEle		     = selector->electrons.size();
    _nEleLoose       = selector->electronsLoose.size();
    _nMu		     = selector->muons.size();
    _nMuLoose        = selector->muonsLoose.size();
    
    _nJet            = selector->jets.size();
    _nFatJet         = selector->fatJets.size();
    _nBJet           = selector->bJets.size();

    double ht = 0.0;
    for( int i_jet = 0; i_jet < _nJet; i_jet++){
	    ht += tree->jetPt_[i_jet];
    }
    _HT = ht; 

    double lt = 0.0;
    for (int i_ele = 0; i_ele <_nEle; i_ele++){
        int eleInd = selector->electrons.at(i_ele);
        _elePt.push_back(tree->elePt_[eleInd]);
        _elePhi.push_back(tree->elePhi_[eleInd]);
        _eleEta.push_back(tree->eleEta_[eleInd]);
        _eleSCEta.push_back(tree->eleEta_[eleInd] + tree->eleDeltaEtaSC_[eleInd]);
        _elePFRelIso.push_back(tree->eleMiniPFRelIso_[eleInd]);
        lepVector.SetPtEtaPhiM(tree->elePt_[eleInd],
        		       tree->eleEta_[eleInd],
        		       tree->elePhi_[eleInd],
        		       tree->eleMass_[eleInd]);
        lepCharge=tree->eleCharge_[eleInd];
        lt += tree->elePt_[eleInd];
    }

    for (int i_mu = 0; i_mu <_nMu; i_mu++){
        int muInd = selector->muons.at(i_mu);
        _muPt.push_back(tree->muPt_[muInd]);
        _muPhi.push_back(tree->muPhi_[muInd]);
        _muEta.push_back(tree->muEta_[muInd]);
        _muTkRelIso.push_back(tree->muTkRelIso_[muInd]);
        
        lepVector.SetPtEtaPhiM(tree->muPt_[muInd],
        		       tree->muEta_[muInd],
        		       tree->muPhi_[muInd],
        		       tree->muMass_[muInd]);
        lepCharge=tree->muCharge_[muInd];
        lt += tree->muPt_[muInd];
    }
    _ST = ht + lt + tree->MET_pt_;
	
    if (dilepSel){
	if (_nMu==2) {
	    int muInd1 = selector->muons.at(0);
	    int muInd2 = selector->muons.at(1);

	    lepVector.SetPtEtaPhiM(tree->muPt_[muInd1],
				   tree->muEta_[muInd1],
				   tree->muPhi_[muInd1],
				   tree->muMass_[muInd1]);
	    lepVector2.SetPtEtaPhiM(tree->muPt_[muInd2],
				    tree->muEta_[muInd2],
				    tree->muPhi_[muInd2],
				    tree->muMass_[muInd2]);	
        _DilepMass = (lepVector+lepVector2).M();
        _DilepDelR = lepVector.DeltaR(lepVector2);
	}
	
	
	if (_nEle==2){
	    int eleInd1 = selector->electrons.at(0);
	    int eleInd2 = selector->electrons.at(1);
	    
	    lepVector.SetPtEtaPhiM(tree->elePt_[eleInd1],
				   tree->eleEta_[eleInd1],
				   tree->elePhi_[eleInd1],
				   tree->eleMass_[eleInd1]);
	    lepVector2.SetPtEtaPhiM(tree->elePt_[eleInd2],
				    tree->eleEta_[eleInd2],
				    tree->elePhi_[eleInd2],
				    tree->eleMass_[eleInd2]);
        _DilepMass = (lepVector+lepVector2).M();
        _DilepDelR = lepVector.DeltaR(lepVector2);
	}
    }
    
    //dipho Mass
    if (_nPho>1){
        //	std::cout<<_nPho<<std::endl;
        int phoInd1 = selector->photons.at(0);
        int phoInd2 = selector->photons.at(1);
        
        phoVector1.SetPtEtaPhiM(tree->phoEt_[phoInd1],
        			tree->phoEta_[phoInd1],
        			tree->phoPhi_[phoInd1],
        			0.0);
        phoVector2.SetPtEtaPhiM(tree->phoEt_[phoInd2],
        			tree->phoEta_[phoInd2],
        			tree->phoPhi_[phoInd2],
        			0.0);
    _DiphoMass = (phoVector1+phoVector2).M();
    }
	
    _passPresel_Ele  = eventSelection_.passPreselEle;
    _passPresel_Mu   = eventSelection_.passPreselMu;
    int parentPID = -1;
    phoVectors.clear();
    if (tree->event_==eventNum) {
	cout <<"Photon Info" << endl; 
    }
    for (int i_pho = 0; i_pho <_nPho; i_pho++){
        int phoInd = selector->photons.at(i_pho);
        _ST += tree->phoEt_[phoInd];
        phoVector.SetPtEtaPhiM(tree->phoEt_[phoInd],
        		       tree->phoEta_[phoInd],
        		       tree->phoPhi_[phoInd],
        		       0.0);
        phoVectors.push_back(phoVector);
        _phoEt.push_back(tree->phoEt_[phoInd]);
        _phoEta.push_back(tree->phoEta_[phoInd]);
        _phoPhi.push_back(tree->phoPhi_[phoInd]);
        _phoPFRelIso.push_back( tree->phoPFRelIso_[phoInd]);
        
        if (tree->isData_){
            _phoEffWeight.push_back(1.);
            _phoEffWeight_Do.push_back(1.);
            _phoEffWeight_Up.push_back(1.);
        } else {
            const auto nominal = phoCorrector_->evaluate(tree->phoEt_[phoInd], tree->phoEta_[phoInd], PhotonVariation::Nominal);
            const auto down = phoCorrector_->evaluate(tree->phoEt_[phoInd], tree->phoEta_[phoInd], PhotonVariation::Down);
            const auto up = phoCorrector_->evaluate(tree->phoEt_[phoInd], tree->phoEta_[phoInd], PhotonVariation::Up);
            _phoEffWeight.push_back(nominal.total);
            _phoEffWeight_Do.push_back(down.total);
            _phoEffWeight_Up.push_back(up.total);
            _phoEffWeight_Id.push_back(nominal.identification);
            _phoEffWeight_Id_Do.push_back(down.identification);
            _phoEffWeight_Id_Up.push_back(up.identification);
            _phoEffWeight_PS.push_back(nominal.pixelSeed);
            _phoEffWeight_PS_Do.push_back(down.pixelSeed);
            _phoEffWeight_PS_Up.push_back(up.pixelSeed);
            _phoEffWeight_CS.push_back(nominal.electronVeto);
            _phoEffWeight_CS_Do.push_back(down.electronVeto);
            _phoEffWeight_CS_Up.push_back(up.electronVeto);
        }
        _phoMassLepGamma.push_back( (phoVector+lepVector).M() );

        //Photon categorization
        bool isGenuine = false;
        bool isMisIDEle = false;
        bool isHadronicPhoton = false;
        bool isHadronicFake = false;
        bool isPUPhoton = false;
        int phoGenMatchInd = -1.;
        if (!tree->isData_){
            phoGenMatchInd = tree->phoGenPartIdx_[phoInd];
            _phoGenMatchInd.push_back(phoGenMatchInd);
            findPhotonCategory(phoInd, tree, &isGenuine, &isMisIDEle, &isHadronicPhoton, &isHadronicFake, &isPUPhoton,tree->event_==eventNum); //as we are using phogenmatch defined in nanontuple
            if (tree->event_==eventNum){
            cout << endl;
            cout << "        Genuine: "<<isGenuine << endl;
            cout << "        MisID:   "<<isMisIDEle << endl;
            cout << "        Hadronic:"<<isHadronicPhoton << endl;
            cout << "        Fake:    "<<isHadronicFake << endl;
            cout << "        PUPhoton:"<<isPUPhoton << endl;
            }
            _photonIsGenuine.push_back((int)isGenuine);
            _photonIsMisIDEle.push_back((int)isMisIDEle);
            _photonIsHadronicPhoton.push_back((int)isHadronicPhoton);
            _photonIsHadronicFake.push_back((int)(isHadronicFake || isPUPhoton));
            
        }//isMC
        _MPhotonLepton.push_back((phoVector+lepVector).M());
    }//phoLoop
   
    if (_phoMassLepGamma.size()>0){ 
        _phoMassLepGamma0 = _phoMassLepGamma[0];
    }
    if (_phoEt.size()>0){
        _phoEt0 = _phoEt[0];
    }
    if (_phoEffWeight.size()>0){
        _phoEffWeight0 = _phoEffWeight[0];    
            }

    for (int i_pho = 0; i_pho <_nLoosePho; i_pho++){
        int phoInd = selector->loosePhotons.at(i_pho);
        phoVector.SetPtEtaPhiM(tree->phoEt_[phoInd],
        		       tree->phoEta_[phoInd],
        		       tree->phoPhi_[phoInd],
        		       0.0);
        
        int phoGenMatchInd = -1.;
        if (!tree->isData_){
            phoGenMatchInd = tree->phoGenPartIdx_[phoInd];
        }
    }

    for (int i_pho = 0; i_pho <_nPhoNoID; i_pho++){
        int phoInd = selector->photonsNoId.at(i_pho);
        phoVector.SetPtEtaPhiM(tree->phoEt_[phoInd],
        		       tree->phoEta_[phoInd],
        		       tree->phoPhi_[phoInd],
        		       0.0);
        int phoGenMatchInd = -1.;
    }

    jetVectors.clear();
    fatJetVectors.clear();
    jetResolutionVectors.clear();
    jetBtagVectors.clear();
    for (int i_fatJet = 0; i_fatJet <_nFatJet; i_fatJet++){
        int fatJetInd = selector->fatJets.at(i_fatJet);
        auto tPt  = tree->fatJetPt_[fatJetInd];
        auto tEta = tree->fatJetEta_[fatJetInd];
        //std::cout<<tree->fatJetPt_[fatJetInd]<<std::endl;
        _fatJetPt.push_back(tPt);
        _fatJetEta.push_back(tEta);
        _fatJetPhi.push_back(tree->fatJetPhi_[fatJetInd]);
        _fatJetMass.push_back(tree->fatJetMass_[fatJetInd]);
        _fatJetMassSoftDrop.push_back(tree->fatJetMassSoftDrop_[fatJetInd]);
        fatJetVector.SetPtEtaPhiM(tPt, 
                tEta, 
                tree->fatJetPhi_[fatJetInd], 
                tree->fatJetMass_[fatJetInd]);
        fatJetVectors.push_back(fatJetVector);
    }
    TopTagScaleFactors topWeights;
    if (isMC) topWeights = topTagCorrector_->evaluate(tree->fatJetBranches().view(), selector->fatJets);
    _TopWeight_Do = topWeights.down;
    _TopWeight = topWeights.nominal;
    _TopWeight_Up = topWeights.up;

    if (_fatJetPt.size() > 0) {
        _fatJetPt0 = _fatJetPt[0];
    }
    if (_fatJetEta.size() > 0) {                                                                                                   
        _fatJetEta0 = _fatJetEta[0];
    }
    if (_fatJetMassSoftDrop.size() > 0) {                                                                                         
        _fatJetMassSoftDrop0 = _fatJetMassSoftDrop[0];
    }

    for (int i_jet = 0; i_jet <_nJet; i_jet++){
        int jetInd = selector->jets.at(i_jet);
        _jetPt.push_back(tree->jetPt_[jetInd]);
        _jetEta.push_back(tree->jetEta_[jetInd]);
        _jetPhi.push_back(tree->jetPhi_[jetInd]);
        _jetMass.push_back(tree->jetMass_[jetInd]);
        _jetQGL.push_back(tree->jetQGL_[jetInd]);
        _jetDeepB.push_back(tree->jetBtagDeepB_[jetInd]);
        _jetGenJetIdx.push_back(tree->jetGenJetIdx_[jetInd]);
        double resolution = selector->jetResolution.at(i_jet);
        _jetRes.push_back(resolution);
        _jerWeight.push_back(selector->jetSmear.at(i_jet));
	    if (runSystJES){
            _jesWeight.push_back(tree->jetmuEF_[jetInd]);
        }
        else{
            _jesWeight.push_back(1.0);
        }
        jetResolutionVectors.push_back(resolution);
        jetBtagVectors.push_back(tree->jetBtagDeepB_[jetInd]);
        jetVector.SetPtEtaPhiM(tree->jetPt_[jetInd], 
                tree->jetEta_[jetInd], 
                tree->jetPhi_[jetInd], 
                tree->jetMass_[jetInd]);
        jetVectors.push_back(jetVector);
        if (selector->jetIsTagged.at(i_jet)){
            bjetVectors.push_back(jetVector);
            bjetResVectors.push_back(resolution);
        } else {
            ljetVectors.push_back(jetVector);
            ljetResVectors.push_back(resolution);
        }
    }	
    // Assign values if jets are available
    if (_jetQGL.size() > 0) {
        _jetQGL0 = _jetQGL[0];
    }
    if (_jetQGL.size() > 1) {
        _jetQGL1 = _jetQGL[1];
    }

    if (_jetDeepB.size() > 0) {
        _jetDeepB0 = _jetDeepB[0];
    }
    if (_jetDeepB.size() > 1) {
        _jetDeepB1 = _jetDeepB[1];
    }

    const ReconstructionInput reconstructionInput{lepVector, tree->metBranches().view(),
        jetVectors, fatJetVectors, phoVectors, bjetVectors, jetResolutionVectors, jetBtagVectors};
    const auto reconstruction = massReconstructor_->reconstruct(reconstructionInput);
    _chi2 = reconstruction.chi2;
    _M_jj = reconstruction.dijetMass;
    _TopHad_mass = reconstruction.hadronicTopMass;
    _TopLep_mass = reconstruction.leptonicTopMass;
    _TopStarHad_mass = reconstruction.hadronicTMass;
    _TopStarLep_mass = reconstruction.leptonicTMass;
    _TopStar_mass = reconstruction.averageTMass;
    _tgtg_mass = reconstruction.pairMass;
    _tgtg_mass_diff = reconstruction.pairMassDifference;
    _Reco_eta_hadT = reconstruction.hadronicTEta;
    _Reco_pt_hadT = reconstruction.hadronicTPt;
    _Reco_phi_hadT = reconstruction.hadronicTPhi;
    _Reco_eta_lepT = reconstruction.leptonicTEta;
    _Reco_pt_lepT = reconstruction.leptonicTPt;
    _Reco_phi_lepT = reconstruction.leptonicTPhi;
    _Reco_dr_pho_tstarHad = reconstruction.photonToHadronicT;
    _Reco_dr_pho_tHad = reconstruction.photonToHadronicTop;
    _Reco_dr_pho_bHad = reconstruction.photonToHadronicB;
    _Reco_dr_pho_Wj1 = reconstruction.photonToWJet1;
    _Reco_dr_pho_Wj2 = reconstruction.photonToWJet2;
    _Reco_dr_pho_tstarLep = reconstruction.photonToLeptonicT;
    _Reco_dr_pho_tLep = reconstruction.photonToLeptonicTop;
    _Reco_dr_pho_gluon = reconstruction.photonToGluon;
    _Reco_dr_pho_bLep = reconstruction.photonToLeptonicB;
    _Reco_dr_pho_lep = reconstruction.photonToLepton;
    _Reco_dr_pho_nu = reconstruction.photonToNeutrino;
    _Reco_dr_gluon_tstarHad = reconstruction.gluonToHadronicT;
    _Reco_dr_gluon_tHad = reconstruction.gluonToHadronicTop;
    _Reco_dr_gluon_tstarLep = reconstruction.gluonToLeptonicT;
    _Reco_dr_gluon_tLep = reconstruction.gluonToLeptonicTop;
    _Reco_dr_tHad_tstarHad = reconstruction.hadronicTopToT;
    _Reco_dr_tLep_tstarLep = reconstruction.leptonicTopToT;
    _Reco_dr_tstarHad_tstarLep = reconstruction.hadronicTToLeptonicT;
    _Reco_angle_lepton_met = reconstruction.angleLeptonMET;
    _Reco_angle_pho_lepton = reconstruction.anglePhotonLepton;
    _Reco_angle_pho_met = reconstruction.anglePhotonMET;
    _Reco_angle_leadJet_met = reconstruction.angleLeadingJetMET;
    _Reco_angle_leadBjet_met = reconstruction.angleLeadingBJetMET;
    _WtransMass = reconstruction.wTransverseMass;
    ljetVectors.clear();
    bjetVectors.clear();
    ljetResVectors.clear();
    bjetResVectors.clear();
    
    GeneratorWeightInput weightInput{};
    if (isMC) weightInput.generatorWeight = tree->genWeight_;
    if (eventWeighter_->appliesGeneratorWeights()) {
        weightInput.scaleCount = tree->nLHEScaleWeight_;
        weightInput.pdfCount = tree->nLHEPdfWeight_;
        weightInput.showerCount = tree->nPSWeight_;
        weightInput.scale = tree->LHEScaleWeight_;
        weightInput.pdf = tree->LHEPdfWeight_;
        weightInput.shower = tree->PSWeight_;
        weightInput.scaleCapacity = std::size(tree->LHEScaleWeight_);
        weightInput.pdfCapacity = std::size(tree->LHEPdfWeight_);
        weightInput.showerCapacity = std::size(tree->PSWeight_);
    }
    if (eventWeighter_->appliesTopPtWeights()) {
        weightInput.particleCount = tree->nGenPart_;
        weightInput.particlePt = tree->GenPart_pt_;
        weightInput.particlePdgId = tree->GenPart_pdgId_;
        weightInput.particleStatusFlags = tree->GenPart_statusFlags_;
        weightInput.particleCapacity = std::size(tree->GenPart_pt_);
    }
    const auto weights = eventWeighter_->generator(weightInput);
    _TopPtWeight_Do = weights.topPt.down;
    _TopPtWeight = weights.topPt.nominal;
    _TopPtWeight_Up = weights.topPt.up;
    _q2weight_Up = weights.scale.up;
    _q2weight_Do = weights.scale.down;
    _q2weight_NN = weights.scaleNN;
    _q2weight_DD = weights.scaleDD;
    _q2weight_DN = weights.scaleDN;
    _q2weight_ND = weights.scaleND;
    _q2weight_NU = weights.scaleNU;
    _q2weight_UN = weights.scaleUN;
    _q2weight_UU = weights.scaleUU;
    _pdfweight_Up = weights.pdf.up;
    _pdfweight_Do = weights.pdf.down;
    _ISRweight_Up = weights.isr.up;
    _ISRweight_Do = weights.isr.down;
    _FSRweight_Up = weights.fsr.up;
    _FSRweight_Do = weights.fsr.down;
}

vector<bool> makeNtuple::passPhoMediumID(int phoInd){
    Int_t bitMap = tree->phoVidWPBitmap_[phoInd];
    vector<bool> cuts = parsePhotonVIDCuts(bitMap, 2);
    return cuts;

}

vector<bool> makeNtuple::passPhoTightID(int phoInd){
    Int_t bitMap = tree->phoVidWPBitmap_[phoInd];
    vector<bool> cuts = parsePhotonVIDCuts(bitMap, 3);
    return cuts;

}

void makeNtuple::findPhotonCategory(int phoInd, EventTree* tree, bool* genuine, bool *misIDele, bool *hadronicphoton, bool *hadronicfake, bool *puPhoton, bool verbose){ // to use official phoGenMatch

    *genuine        = false;
    *misIDele       = false;
    *hadronicphoton = false;
    *hadronicfake   = false;
    *puPhoton       = false;
    
    int mcMatchInd = tree->phoGenPartIdx_[phoInd];

    if (verbose){cout << phoInd << "  " << mcMatchInd << "  " << tree->phoEt_[phoInd] << "  " << tree->phoEta_[phoInd] << "  " << tree->phoPhi_[phoInd] << endl;}

    // If no match, look deeper
    if (mcMatchInd== -1) {
    vector<int> genParticleCone_pid;
    vector<int> genParticleCone_idx;
    
    if (verbose){cout << "    NPartons="<<tree->nGenPart_ << endl;}
    for( int genIdx = 0; genIdx < tree->nGenPart_; genIdx++){

        if (verbose){cout << "    " << genIdx << " " << tree->GenPart_pdgId_[genIdx] << " " << tree->GenPart_pt_[genIdx] << " " << tree->GenPart_eta_[genIdx] << " " << tree->GenPart_phi_[genIdx] <<  " "  << dR(tree->GenPart_eta_[genIdx],tree->GenPart_phi_[genIdx],tree->phoEta_[phoInd],tree->phoPhi_[phoInd]) << endl;}
        // skip gen particles < 5 GeV
        if (tree->GenPart_pt_[genIdx]< 5) continue;

        // skip gen neutrinos
        vector<int> excludedPdgIds= {12, -12, 14, -14, 16, -16};
        int genPID = tree->GenPart_pdgId_[genIdx];
        if(std::find(excludedPdgIds.begin(),excludedPdgIds.end(),genPID) != excludedPdgIds.end()) continue;

        // find all gen particles within 0.3 of the reco photon
        double dRValue = dR(tree->GenPart_eta_[genIdx],tree->GenPart_phi_[genIdx],tree->phoEta_[phoInd],tree->phoPhi_[phoInd]);
        if (dRValue<0.3){
        genParticleCone_idx.push_back(genIdx);
        genParticleCone_pid.push_back(genPID);
        }
    }
    if (genParticleCone_pid.size()==0){
        *puPhoton = true;
        return;
    }
    
    // if a photon (22) and a pi_0 (111) are in the cone, it's a hadronic photon 
    if(std::find(genParticleCone_pid.begin(),genParticleCone_pid.end(),111) != genParticleCone_pid.end() && 
       std::find(genParticleCone_pid.begin(),genParticleCone_pid.end(),22) != genParticleCone_pid.end()) {
        *hadronicphoton = true;
        return;
    }

    *hadronicfake = true;
    return;
    }

    int mcMatchPDGID = tree->GenPart_pdgId_[mcMatchInd];

    Int_t parentIdx = mcMatchInd;
    int maxPDGID = 0;
    int motherPDGID = 0;
    while (parentIdx != -1){
    motherPDGID = std::abs(tree->GenPart_pdgId_[parentIdx]);
    maxPDGID = std::max(maxPDGID,motherPDGID);
    parentIdx = tree->GenPart_genPartIdxMother_[parentIdx];
    }

    bool parentagePass = maxPDGID < 37;
    // bool parentagePass = (fabs(tree->mcMomPID->at(mcMatchInd))<37 || tree->mcMomPID->at(mcMatchInd) == -999);

    if (mcMatchPDGID==22){
    if (parentagePass){ 
        *genuine = true;
    }
    else {
        *hadronicphoton = true;
    }
    }
    else if ( abs(mcMatchPDGID ) == 11 ) {
    *misIDele = true;
    } 
    else {
    *hadronicfake = true;
    }
}


#endif
int main(int ac, char** av){

 /*
  if (std::string(av[1])=="git"){
    printf("Git Commit Number: %s\n", VERSION);
    printf("Git Commit Time: %s\n", COMMITTIME);
    printf("Git Branch: %s\n", BRANCH);
    printf("Git Status: %s\n", STATUS);
    bool gitStatus = std::string(STATUS)=="" ;
    if (!gitStatus){
      return 1;
    } else {
      return 0;
    }
  }
  */
  try {
      makeNtuple job(ac, av);
      return 0;
  } catch (const std::exception& error) {
      std::cerr << "ERROR: makeNtuple: " << error.what() << std::endl;
      return 1;
  }
}

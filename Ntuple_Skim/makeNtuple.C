#include "interface/makeNtuple.h"
#include <cstdlib>
#define makeNtuple_cxx

bool runSystJES = false;
bool runSystJER = false;
bool dilepSel;
bool semilepSel;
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
    pos = sampleType.find("__");
    if (pos != std::string::npos){
	systematicType = sampleType.substr(pos+2,sampleType.length());
	sampleType = sampleType.substr(0,pos);
    }
    
    eventWeighter_ = std::make_unique<EventWeighter>(config.eventWeights, sampleType, isMC);
    eventFilter_ = std::make_unique<EventFilter>(config.eventFilter, sampleType, isMC);
    const GeneratorReadRequirements generatorRequirements{eventFilter_->requiresLHEParticles(),
        eventWeighter_->appliesGeneratorWeights(), eventWeighter_->appliesTopPtWeights()};
    tree = std::make_unique<EventTree>(nFiles, false, year, !isMC, fileList, config, generatorRequirements);
    sampleNormalizer_ = std::make_unique<SampleNormalizer>(config.sampleNormalization, sampleType, isMC);
    if (eventNum > -1) {
	string cut = "event=="+eventStr;
	cout << "Selecting only entries with " << cut << endl;
	tree->chain = (TChain*) tree->chain->CopyTree(cut.c_str());
    }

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

    topTagCorrector_ = std::make_unique<TopTagCorrector>(config.topTagCorrections);

    selector = std::make_unique<Selector>();
    observables_ = std::make_unique<EventObservables>(config.eventObservables);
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

    // Required metadata is validated before creating the ROOT output.
    output_ = std::make_unique<NtupleOutput>(outputFileName, isSystematicRun, makeChannelCutflow);
    const auto lumiWeight = sampleNormalizer_->luminosityWeight();
    if (lumiWeight < 0) cout << "Negative Lumi Weight: " << lumiWeight << endl;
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
    cout << "Processing events "<<startEntry<< " to " << endEntry << endl;
    std::cout<<"nEvents_Skim = "<<endEntry<<endl;
    std::cout<<"---------------------------"<<std::endl;
    std::cout<<setw(10)<<"Progress"<<setw(10)<<"Time"<<std::endl;
    std::cout<<"---------------------------"<<std::endl;
    double totalTime = 0.0;
    for(Long64_t entry=startEntry; entry<endEntry; entry++){
        output_->countInput();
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
        const auto event = tree->eventBranches().view();
        
        //--------------------------
        //Apply overlap removal
        //--------------------------
        const bool isOverlapRemove = eventFilter_->rejectOverlap(*tree, tree->event_==eventNum);
        if(isOverlapRemove){
            count_overlap++;
            output_->reject(EventRejection::Overlap);
        	continue;
        }
        output_->passFilter(PassedFilter::Overlap);
        if (eventFilter_->rejectHighPtPhoton(*tree)) {
            output_->reject(EventRejection::HighPtPhoton);
            continue;
        }

        //--------------------------
        //Apply HEM veto
        //--------------------------
        const auto hem = eventFilter_->hem(*tree);
        if (hem.rejectData) {
            output_->reject(EventRejection::HEM);
            count_HEM++;
            continue;
        }
        output_->passFilter(PassedFilter::HEM);

        //--------------------------
        //Apply lumi Mask 
        //--------------------------
        if(!isMC){
            bool valLumi = eventFilter_->validLumi(event.run, event.luminosityBlock);
            if(!valLumi){
                count_BadLumi++;
                output_->reject(EventRejection::Luminosity);
                continue;
            }
        }
        output_->passFilter(PassedFilter::Luminosity);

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
        selector->processObjects(tree.get());
        const auto muons = tree->muonBranches().view();
        const auto electrons = tree->electronBranches().view();
        eventSelection_ = eventSelector_->select({
            static_cast<bool>(event.muonTriggerOR), static_cast<bool>(event.electronTriggerOR),
            event.goodVertices, tree->MET_pt_, muons, electrons, selector->muons, selector->electrons,
            selector->muonsLoose.size(), selector->electronsLoose.size()});
        output_->recordPreselection(eventSelection_);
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
            output_->resetEvent(hem.affected);
            fillSelectedEvent();
            auto& r = output_->record();
            //--------------------------
            //Apply MC weight
            //--------------------------
            if(isMC) {
                const auto pileup = eventWeighter_->pileup(event.trueInteractions);
                r.PUweight_Do = pileup.down;
                r.PUweight = pileup.nominal;
                r.PUweight_Up = pileup.up;

                r.btagWeight_1a      = btagCorrector_->evaluate(tree->jetBranches().view(), selector->jets, selector->btagCut, BTagVariation::Central);
                r.btagWeight_1a_b_Up = btagCorrector_->evaluate(tree->jetBranches().view(), selector->jets, selector->btagCut, BTagVariation::HeavyUp);
                r.btagWeight_1a_b_Do = btagCorrector_->evaluate(tree->jetBranches().view(), selector->jets, selector->btagCut, BTagVariation::HeavyDown);
                r.btagWeight_1a_l_Up = btagCorrector_->evaluate(tree->jetBranches().view(), selector->jets, selector->btagCut, BTagVariation::LightUp);
                r.btagWeight_1a_l_Do = btagCorrector_->evaluate(tree->jetBranches().view(), selector->jets, selector->btagCut, BTagVariation::LightDown);
                if(r.btagWeight_1a < 0){
                    cout<<"Btag Weight nominal:"<<r.btagWeight_1a<<endl;
                    btagCorrector_->evaluate(tree->jetBranches().view(), selector->jets, selector->btagCut, BTagVariation::Central, true);}
                if(r.btagWeight_1a_b_Up < 0){
                    cout<<"Weight Btag_b up: "<<r.btagWeight_1a_b_Up<<endl;}
                if(r.btagWeight_1a_b_Do < 0){
                    cout<<"Weight Btag_b down: "<<r.btagWeight_1a_b_Do<<endl;}
                if(r.btagWeight_1a_l_Up < 0){
                    cout<<"Weight Btag_l up: "<<r.btagWeight_1a_l_Up<<endl;}
                if(r.btagWeight_1a_l_Do < 0){
                    cout<<"Weight Btag_l down: "<<r.btagWeight_1a_l_Do<<endl;}
                if (eventSelection_.passPreselMu) {
                    const int muIndex = selector->muons.at(0);
                    const auto nominal = muCorrector_->evaluate(tree->muEta_[muIndex], tree->muPt_[muIndex], MuonVariation::Nominal);
                    const auto down = muCorrector_->evaluate(tree->muEta_[muIndex], tree->muPt_[muIndex], MuonVariation::Down);
                    const auto up = muCorrector_->evaluate(tree->muEta_[muIndex], tree->muPt_[muIndex], MuonVariation::Up);
                    r.muEffWeight = nominal.total;
                    r.muEffWeight_Do = down.total;
                    r.muEffWeight_Up = up.total;
                    r.muEffWeight_Id = nominal.identification;
                    r.muEffWeight_Id_Do = down.identification;
                    r.muEffWeight_Id_Up = up.identification;
                    r.muEffWeight_Iso = nominal.isolation;
                    r.muEffWeight_Iso_Do = down.isolation;
                    r.muEffWeight_Iso_Up = up.isolation;
                    r.muEffWeight_Trig = nominal.trigger;
                    r.muEffWeight_Trig_Do = down.trigger;
                    r.muEffWeight_Trig_Up = up.trigger;
                }
                if (eventSelection_.passPreselEle) {
                    const int eleIndex = selector->electrons.at(0);
                    // Preserve the existing SC eta expression and SF product.
                    const double scEta = tree->eleEta_[eleIndex] + tree->eleDeltaEtaSC_[eleIndex];
                    const auto nominal = eleCorrector_->evaluate(tree->elePt_[eleIndex], scEta, ElectronVariation::Nominal);
                    const auto down = eleCorrector_->evaluate(tree->elePt_[eleIndex], scEta, ElectronVariation::Down);
                    const auto up = eleCorrector_->evaluate(tree->elePt_[eleIndex], scEta, ElectronVariation::Up);
                    r.eleEffWeight = nominal.total;
                    r.eleEffWeight_Do = down.total;
                    r.eleEffWeight_Up = up.total;
                    r.eleEffWeight_Id = nominal.identification;
                    r.eleEffWeight_Id_Do = down.identification;
                    r.eleEffWeight_Id_Up = up.identification;
                    r.eleEffWeight_Reco = nominal.reconstruction;
                    r.eleEffWeight_Reco_Do = down.reconstruction;
                    r.eleEffWeight_Reco_Up = up.reconstruction;
                    r.eleEffWeight_Trig = nominal.trigger;
                    r.eleEffWeight_Trig_Do = down.trigger;
                    r.eleEffWeight_Trig_Up = up.trigger;
                }
                //https://twiki.cern.ch/twiki/bin/viewauth/CMS/L1ECALPrefiringWeightRecipe
                if (eventWeighter_->appliesPrefire()) {
                    const auto prefire = eventWeighter_->prefire(event.prefireDown, event.prefireNominal, event.prefireUp);
                    r.prefireSF_Do = prefire.down;
                    r.prefireSF = prefire.nominal;
                    r.prefireSF_Up = prefire.up;
                }
            }//isMC 
        
            //--------------------------
            //Fill tree
            //--------------------------
            output_->fill();
            if (tree->event_==eventNum){
                cout << "--------------------------------------------" << endl;
                cout << "Scale Factor Summary" << endl;
                cout << std::setprecision(10) << "  evtWeight="<<r.evtWeight <<  r.btagWeight_1a << "  eleEffWeight="<<r.eleEffWeight<<"  muEffWeight="<<r.muEffWeight;
                if (r.phoEffWeight.size()>0){
                    cout <<"  phoEffWeight="<<r.phoEffWeight.at(0);
                }
                cout << "  prefire="<<r.prefireSF;
                cout << "  PUscale="<<r.PUweight;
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
    std::cout << "nEvents_Ntuple = " << output_->entries() << endl;
    output_->finish();
}

void makeNtuple::fillSelectedEvent(){
    auto& r = output_->record();
    r.run             = tree->run_;
    r.event           = tree->event_;
    r.lumis           = tree->lumis_;
    r.isData	         = !isMC;
    r.nGoodVtx        = tree->nGoodVtx_;
    if (isMC) r.nPUTrue = tree->eventBranches().view().trueInteractions;
    const auto normalized = sampleNormalizer_->evaluate(tree->generatorBranches().weight(),
        r.inHEMVeto, eventFilter_->hemMCFraction());
    r.genWeight = normalized.generator;
    r.evtWeight = normalized.event;

    r.passPresel_Ele = eventSelection_.passPreselEle;
    r.passPresel_Mu = eventSelection_.passPreselMu;
    const EventObservablesInput input{tree->muonBranches().view(), tree->electronBranches().view(),
        tree->photonBranches().view(), tree->jetBranches().view(), tree->fatJetBranches().view(),
        tree->generatorBranches().particles(), tree->metBranches().view(),
        selector->muons, selector->electrons, selector->photons, selector->jets, selector->fatJets, selector->bJets,
        selector->jetResolution, selector->jetSmear, selector->jetIsTagged, selector->loosePhotons.size(),
        !isMC, dilepSel, runSystJES};
    const auto& kinematics = observables_->fill(input, r);

    for (int phoInd : selector->photons) {
        if (tree->isData_){
            r.phoEffWeight.push_back(1.);
            r.phoEffWeight_Do.push_back(1.);
            r.phoEffWeight_Up.push_back(1.);
        } else {
            const auto nominal = phoCorrector_->evaluate(tree->phoEt_[phoInd], tree->phoEta_[phoInd], PhotonVariation::Nominal);
            const auto down = phoCorrector_->evaluate(tree->phoEt_[phoInd], tree->phoEta_[phoInd], PhotonVariation::Down);
            const auto up = phoCorrector_->evaluate(tree->phoEt_[phoInd], tree->phoEta_[phoInd], PhotonVariation::Up);
            r.phoEffWeight.push_back(nominal.total);
            r.phoEffWeight_Do.push_back(down.total);
            r.phoEffWeight_Up.push_back(up.total);
            r.phoEffWeight_Id.push_back(nominal.identification);
            r.phoEffWeight_Id_Do.push_back(down.identification);
            r.phoEffWeight_Id_Up.push_back(up.identification);
            r.phoEffWeight_PS.push_back(nominal.pixelSeed);
            r.phoEffWeight_PS_Do.push_back(down.pixelSeed);
            r.phoEffWeight_PS_Up.push_back(up.pixelSeed);
            r.phoEffWeight_CS.push_back(nominal.electronVeto);
            r.phoEffWeight_CS_Do.push_back(down.electronVeto);
            r.phoEffWeight_CS_Up.push_back(up.electronVeto);
        }
    }
    if (!r.phoEffWeight.empty()) r.phoEffWeight0 = r.phoEffWeight[0];
    TopTagScaleFactors topWeights;
    if (isMC) topWeights = topTagCorrector_->evaluate(tree->fatJetBranches().view(), selector->fatJets);
    r.TopWeight_Do = topWeights.down;
    r.TopWeight = topWeights.nominal;
    r.TopWeight_Up = topWeights.up;

    const ReconstructionInput reconstructionInput{kinematics.lepton, tree->metBranches().view(),
        kinematics.jets, kinematics.fatJets, kinematics.photons, kinematics.bJets,
        kinematics.jetResolutions, kinematics.btagScores};
    r.setReconstruction(massReconstructor_->reconstruct(reconstructionInput));
    const auto weightInput = tree->generatorBranches().weightInput();
    const auto weights = eventWeighter_->generator(weightInput);
    r.TopPtWeight_Do = weights.topPt.down;
    r.TopPtWeight = weights.topPt.nominal;
    r.TopPtWeight_Up = weights.topPt.up;
    r.q2weight_Up = weights.scale.up;
    r.q2weight_Do = weights.scale.down;
    r.q2weight_NN = weights.scaleNN;
    r.q2weight_DD = weights.scaleDD;
    r.q2weight_DN = weights.scaleDN;
    r.q2weight_ND = weights.scaleND;
    r.q2weight_NU = weights.scaleNU;
    r.q2weight_UN = weights.scaleUN;
    r.q2weight_UU = weights.scaleUU;
    r.pdfweight_Up = weights.pdf.up;
    r.pdfweight_Do = weights.pdf.down;
    r.ISRweight_Up = weights.isr.up;
    r.ISRweight_Do = weights.isr.down;
    r.FSRweight_Up = weights.fsr.up;
    r.FSRweight_Do = weights.fsr.down;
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

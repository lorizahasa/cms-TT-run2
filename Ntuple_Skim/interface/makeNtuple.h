#ifndef makeNtuple_h
#define makeNtuple_h

#include <TROOT.h>
#include <TChain.h>
#include <TFile.h>
#include <TH2.h>
#include <TLorentzVector.h>
#include <iostream>
#include <algorithm>
#include <ctime>

#include "TRandom3.h"
#include "EventTree.h"
#include "EventBranches.h"
#include "GeneratorBranches.h"
#include "EventSelector.h"
#include "EventFilter.h"
#include "EventWeighter.h"
#include "SampleNormalizer.h"
#include "Selector.h"

#include "JetCorrector.h"
#include "BTagCorrector.h"
#include "FatJetCorrector.h"
#include "TopTagCorrector.h"
#include "METCorrector.h"
#include "MassReconstructor.h"
#include "NtupleOutput.h"
#include "EventObservables.h"

#include <iomanip>
#include <cmath>

//#include <boost/program_options.hpp>

// Header file for the classes stored in the TTree if any.
#include "vector"

#include "MuonCorrector.h"
#include "ElectronCorrector.h"
#include "PhotonCorrector.h"

#include "Utils.h"

#include "correction.h"
class makeNtuple {
 public :

    makeNtuple(int ac, char** av);

 private :

    std::unique_ptr<EventTree> tree;
    std::unique_ptr<EventSelector> eventSelector_;
    EventSelectionResult eventSelection_;
    std::unique_ptr<EventFilter> eventFilter_;
    std::unique_ptr<EventWeighter> eventWeighter_;
    std::unique_ptr<SampleNormalizer> sampleNormalizer_;
    std::unique_ptr<Selector> selector;
	
    bool isMC;

    std::unique_ptr<NtupleOutput> output_;
    std::unique_ptr<EventObservables> observables_;

    string sampleType;
    string systematicType;

    int eventNum = -1;

    bool isSystematicRun = true;

    std::unique_ptr<FatJetCorrector> fatJetCorrector_;
    std::unique_ptr<TopTagCorrector> topTagCorrector_;
    METCorrector metCorrector_;
    std::unique_ptr<MassReconstructor> massReconstructor_;
    std::unique_ptr<MuonCorrector> muCorrector_;
    std::unique_ptr<ElectronCorrector> eleCorrector_;
    std::unique_ptr<PhotonCorrector> phoCorrector_;

    std::unique_ptr<JetCorrector> jetCorrector_;
    std::unique_ptr<BTagCorrector> btagCorrector_;

    void fillSelectedEvent();
};

#endif

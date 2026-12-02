#include "../interface/NtupleOutput.h"
#include <TFile.h>
#include <TH1D.h>
#include <TH1F.h>
#include <TObject.h>

NtupleOutput::NtupleOutput(const std::string& path, bool systematicBranches, bool channelCutflows)
    : file_(TFile::Open(path.c_str(), "RECREATE")), systematicBranches_(systematicBranches), channelCutflows_(channelCutflows) {
    if (!file_ || file_->IsZombie() || !file_->IsWritable()) throw std::runtime_error("NtupleOutput: cannot create " + path);
    file_->cd();
    tree_ = new TTree("AnalysisTree", "AnalysisTree");
    tree_->SetDirectory(file_.get());
    tree_->SetCacheSize(50*1024*1024);
    record_.reset();
    createBranches();
    createHistograms();
}

NtupleOutput::~NtupleOutput() { if (file_ && file_->IsOpen()) file_->Close(); }

void NtupleOutput::requireOpen() const {
    if (finished_ || !file_ || !file_->IsOpen() || !file_->IsWritable())
        throw std::runtime_error("NtupleOutput: output is closed or not writable");
}

void NtupleOutput::resetEvent(bool inHEM) {
    requireOpen();
    record_.reset();
    record_.inHEMVeto = inHEM;
}

void NtupleOutput::createBranches() {

    branch("Event_run"      , &record_.run );
    branch("Event_number"   , &record_.event );
    branch("Event_lumi"     , &record_.lumis );
    branch("Event_is_data"  , &record_.isData );
    branch("PV_npvsGood"    , &record_.nGoodVtx );
    branch("Pileup_nTrueInt", &record_.nPUTrue );
    branch("Event_pass_presel_ele", &record_.passPresel_Ele );
    branch("Event_pass_presel_mu" , &record_.passPresel_Mu);
    branch("Event_pass_hem_veto"  , &record_.inHEMVeto );

    //Weights: nominal
    branch("Weight_lumi"    , &record_.evtWeight );
    branch("Weight_pu"      , &record_.PUweight );
    branch("Weight_ttag"      , &record_.TopWeight );
    branch("Weight_tpt"      , &record_.TopPtWeight );
    branch("Weight_prefire" , &record_.prefireSF );
    branch("Weight_btag" , &record_.btagWeight_1a );
    branch("Weight_mu"      , &record_.muEffWeight );
    branch("Weight_mu_id"   , &record_.muEffWeight_Id );
    branch("Weight_mu_iso"  , &record_.muEffWeight_Iso );
    branch("Weight_mu_trig" , &record_.muEffWeight_Trig );
    branch("Weight_ele"     , &record_.eleEffWeight );
    branch("Weight_ele_id" , &record_.eleEffWeight_Id );
    branch("Weight_ele_reco" , &record_.eleEffWeight_Reco );
    branch("Weight_ele_trig", &record_.eleEffWeight_Trig );
    branch("Weight_pho"     , &record_.phoEffWeight );
    branch("Weight_pho_leading"     , &record_.phoEffWeight0 );
    branch("Weight_pho_id"  , &record_.phoEffWeight_Id );
    branch("Weight_pho_ps", &record_.phoEffWeight_PS );
    branch("Weight_pho_cs", &record_.phoEffWeight_CS );
    branch("Weight_jer" , &record_.jerWeight);
    branch("Weight_jes" , &record_.jesWeight);
	branch("Weight_q2"          , &record_.q2weight_nominal );
	branch("Weight_gen"         , &record_.genWeight );
	branch("Weight_pdf"         , &record_.pdfWeight );
	branch("Weight_isr"         , &record_.ISRweight );
	branch("Weight_fsr"         , &record_.FSRweight );
    //Weights: up/down
    if (systematicBranches_){
	    branch("Weight_puUp"       , &record_.PUweight_Up );
	    branch("Weight_puDown"     , &record_.PUweight_Do );
	    branch("Weight_ttagUp"     , &record_.TopWeight_Up );
	    branch("Weight_ttagDown"   , &record_.TopWeight_Do );
	    branch("Weight_tptUp"      , &record_.TopPtWeight_Up );
	    branch("Weight_tptDown"    , &record_.TopPtWeight_Do );
	    branch("Weight_prefireUp"  , &record_.prefireSF_Up );
	    branch("Weight_prefireDown", &record_.prefireSF_Do );
	    branch("Weight_btag_bUp"   , &record_.btagWeight_1a_b_Up );
	    branch("Weight_btag_bDown" , &record_.btagWeight_1a_b_Do );
	    branch("Weight_btag_lUp"   , &record_.btagWeight_1a_l_Up );
	    branch("Weight_btag_lDown" , &record_.btagWeight_1a_l_Do );
	    branch("Weight_muUp"       , &record_.muEffWeight_Up);
	    branch("Weight_muDown"     , &record_.muEffWeight_Do);
	    branch("Weight_mu_idUp"    , &record_.muEffWeight_Id_Up );
	    branch("Weight_mu_idDown"  , &record_.muEffWeight_Id_Do );
	    branch("Weight_mu_isoUp"   , &record_.muEffWeight_Iso_Up );
	    branch("Weight_mu_isoDown" , &record_.muEffWeight_Iso_Do );
	    branch("Weight_mu_trigUp"  , &record_.muEffWeight_Trig_Up );
	    branch("Weight_mu_trigDown", &record_.muEffWeight_Trig_Do );
	    branch("Weight_eleUp"      , &record_.eleEffWeight_Up );
	    branch("Weight_eleDown"    , &record_.eleEffWeight_Do );
	    branch("Weight_ele_idUp", &record_.eleEffWeight_Id_Up );
	    branch("Weight_ele_idDown"     , &record_.eleEffWeight_Id_Do );
	    branch("Weight_ele_recoUp", &record_.eleEffWeight_Reco_Up );
	    branch("Weight_ele_recoDown"     , &record_.eleEffWeight_Reco_Do );
	    branch("Weight_ele_trigUp" , &record_.eleEffWeight_Trig_Up );
	    branch("Weight_ele_trigDown", &record_.eleEffWeight_Trig_Do );
	    branch("Weight_phoUp"      , &record_.phoEffWeight_Up );
	    branch("Weight_phoDown"    , &record_.phoEffWeight_Do );
	    branch("Weight_pho_idUp"   , &record_.phoEffWeight_Id_Up );
	    branch("Weight_pho_idDown" , &record_.phoEffWeight_Id_Do );
	    branch("Weight_pho_psUp"   , &record_.phoEffWeight_PS_Up);
	    branch("Weight_pho_psDown" , &record_.phoEffWeight_PS_Do);
	    branch("Weight_pho_csUp"   , &record_.phoEffWeight_CS_Up);
	    branch("Weight_pho_csDown" , &record_.phoEffWeight_CS_Do);
	    branch("Weight_q2Up"       , &record_.q2weight_Up );
	    branch("Weight_q2Down"     , &record_.q2weight_Do );
	    branch("Weight_pdfUp"      , &record_.pdfweight_Up );
        branch("Weight_q2_NN"          , &record_.q2weight_NN);
        branch("Weight_q2_UN"          , &record_.q2weight_UN);
        branch("Weight_q2_DN"          , &record_.q2weight_DN);
        branch("Weight_q2_NU"          , &record_.q2weight_NU);
        branch("Weight_q2_ND"          , &record_.q2weight_ND);
        branch("Weight_q2_DD"          , &record_.q2weight_DD);
        branch("Weight_q2_UU"          , &record_.q2weight_UU);
	    branch("Weight_pdfDown"    , &record_.pdfweight_Do );
	    branch("Weight_isrUp"      , &record_.ISRweight_Up );
	    branch("Weight_isrDown"    , &record_.ISRweight_Do );
	    branch("Weight_fsrUp"      , &record_.FSRweight_Up );
	    branch("Weight_fsrDown"    , &record_.FSRweight_Do );
    }
    //muons
    branch("Muon_size"    , &record_.nMu );
    branch("Muon_pt"   , &record_.muPt );
    branch("Muon_eta"  , &record_.muEta );
    branch("Muon_phi"  , &record_.muPhi );
    branch("Muon_iso"    , &record_.muTkRelIso );
    //electrons
    branch("Electron_size"   , &record_.nEle );
    branch("Electron_pt"  , &record_.elePt );
    branch("Electron_phi" , &record_.elePhi);
    branch("Electron_eta" , &record_.eleEta);
    branch("Electron_eta_sc"      , &record_.eleSCEta );
    branch("Electron_iso"   , &record_.elePFRelIso );
    //photons
    branch("Photon_size"  , &record_.nPho );
    branch("Photon_et" , &record_.phoEt );
    branch("Photon_et_leading" , &record_.phoEt0 );
    branch("Photon_eta", &record_.phoEta );
    branch("Photon_phi", &record_.phoPhi );
    branch("Photon_iso"   , &record_.phoPFRelIso );

    branch("Photon_genuine"             , &record_.photonIsGenuine            );
    branch("Photon_misid_ele"            , &record_.photonIsMisIDEle           );
    branch("Photon_hadronic_photon"        , &record_.photonIsHadronicPhoton     );
    branch("Photon_hadronic_fake"        , &record_.photonIsHadronicFake       );
    branch("Photon_loose_size"  , &record_.nLoosePho );

    //jets
    branch("Jet_size"   , &record_.nJet );
    branch("Jet_b_size"  , &record_.nBJet );
	branch("Jet_deep_b"  , &record_.jetDeepB );
	branch("Jet_deep_b0"  , &record_.jetDeepB0 );
	branch("Jet_deep_b1"  , &record_.jetDeepB1 );
    branch("Jet_pt"  , &record_.jetPt );
    branch("Jet_qgl"  , &record_.jetQGL );
    branch("Jet_qgl_0"  , &record_.jetQGL0 );
    branch("Jet_qgl_1"  , &record_.jetQGL1 );
    branch("Jet_eta" , &record_.jetEta);
    branch("Jet_phi" , &record_.jetPhi);
    branch("Jet_mass", &record_.jetMass );
    branch("Jet_res" , &record_.jetRes);
    //fat jets
    branch("FatJet_size", &record_.nFatJet);
    branch("FatJet_pt", &record_.fatJetPt);
    branch("FatJet_pt_0", &record_.fatJetPt0);
    branch("FatJet_eta", &record_.fatJetEta);
    branch("FatJet_eta_0", &record_.fatJetEta0);
    branch("FatJet_phi", &record_.fatJetPhi);
    branch("FatJet_mass", &record_.fatJetMass);
    branch("FatJet_msoftdrop", &record_.fatJetMassSoftDrop);
    branch("FatJet_msoftdrop_0", &record_.fatJetMassSoftDrop0);
    //Recondtructed variables
    branch("Reco_met" , &record_.pfMET );
    branch("Reco_met_phi"     , &record_.pfMETPhi );
    branch("Reco_mass_trans_w"   , &record_.WtransMass );
    branch("Reco_ht"     , &record_.HT );
    branch("Reco_st"     , &record_.ST );
    branch("Reco_chi2"  , &record_.chi2 );
    branch("Reco_mass_dipho"            , &record_.DiphoMass                );
    branch("Reco_mass_dilep"            , &record_.DilepMass                );
    branch("Reco_dr_dilep"              , &record_.DilepDelR                );

    branch("Reco_dr_pho_tstarHad"       , &record_.Reco_dr_pho_tstarHad     );
    branch("Reco_dr_pho_tHad"           , &record_.Reco_dr_pho_tHad         );
    branch("Reco_dr_pho_bHad"           , &record_.Reco_dr_pho_bHad         );
    branch("Reco_dr_pho_Wj1"            , &record_.Reco_dr_pho_Wj1          );
    branch("Reco_dr_pho_Wj2"            , &record_.Reco_dr_pho_Wj2          );
    branch("Reco_dr_pho_tstarLep"       , &record_.Reco_dr_pho_tstarLep     );
    branch("Reco_dr_pho_tLep"           , &record_.Reco_dr_pho_tLep         );
    branch("Reco_dr_pho_gluon"          , &record_.Reco_dr_pho_gluon        );
    branch("Reco_dr_pho_bLep"           , &record_.Reco_dr_pho_bLep         );
    branch("Reco_dr_pho_lep"            , &record_.Reco_dr_pho_lep          );
    branch("Reco_dr_pho_nu"             , &record_.Reco_dr_pho_nu           );
    branch("Reco_dr_gluon_tstarHad"     , &record_.Reco_dr_gluon_tstarHad   );
    branch("Reco_dr_gluon_tHad"         , &record_.Reco_dr_gluon_tHad       );
    branch("Reco_dr_gluon_tstarLep"     , &record_.Reco_dr_gluon_tstarLep   );
    branch("Reco_dr_gluon_tLep"         , &record_.Reco_dr_gluon_tLep       );
    branch("Reco_dr_tHad_tstarHad"      , &record_.Reco_dr_tHad_tstarHad    );
    branch("Reco_dr_tLep_tstarLep"      , &record_.Reco_dr_tLep_tstarLep    );
    branch("Reco_dr_tstarHad_tstarLep"  , &record_.Reco_dr_tstarHad_tstarLep);

    branch("Reco_eta_hadT"              , &record_.Reco_eta_hadT            );
    branch("Reco_pt_hadT"               , &record_.Reco_pt_hadT             );
    branch("Reco_phi_hadT"              , &record_.Reco_phi_hadT            );
    branch("Reco_eta_lepT"              , &record_.Reco_eta_lepT            );
    branch("Reco_pt_lepT"               , &record_.Reco_pt_lepT             );
    branch("Reco_phi_lepT"              , &record_.Reco_phi_lepT            );
    branch("Reco_mass_jj"  , &record_.M_jj );
    branch("Reco_mass_t_had"  , &record_.TopHad_mass );
    branch("Reco_mass_t_lep"  , &record_.TopLep_mass );
    branch("Reco_mass_hadT"     , &record_.TopStarHad_mass );
    branch("Reco_mass_lepT"     , &record_.TopStarLep_mass );
    branch("Reco_mass_T"     , &record_.TopStar_mass );
    branch("Reco_mass_TT"  , &record_.tgtg_mass );
    branch("Reco_mass_TT_diff"  , &record_.tgtg_mass_diff );
    branch("Reco_angle_pho_lepton"   , &record_.Reco_angle_pho_lepton );
    branch("Reco_angle_lepton_met"   , &record_.Reco_angle_lepton_met    );
    branch("Reco_angle_pho_met"   , &record_.Reco_angle_pho_met    );
    branch("Reco_angle_leadJet_met"   , &record_.Reco_angle_leadJet_met      );
    branch("Reco_angle_leadBjet_met"   , &record_.Reco_angle_leadBjet_met     );
    branch("Reco_mass_lgamma"   , &record_.phoMassLepGamma );
    branch("Reco_mass_lgamma_0"   , &record_.phoMassLepGamma0 );
    branch("Reco_mass_photon_lepton" , &record_.MPhotonLepton );
}

void NtupleOutput::createHistograms() {
    counts_ = new TH1F("hCount", "Cutflow", 5, 0.5, 5.5);
    counts_->GetXaxis()->SetBinLabel(1, "nSkim");
    counts_->GetXaxis()->SetBinLabel(2, "nOverlapRemoved");
    counts_->GetXaxis()->SetBinLabel(3, "nHemVetoed");
    counts_->GetXaxis()->SetBinLabel(4, "nLumiMasked");
    counts_->GetXaxis()->SetBinLabel(5, "highPtRemoved");

    cutflow_ = new TH1D("hCutflow", "Cumulative event cutflow", 8, 0.5, 8.5);
    cutflow_->GetXaxis()->SetBinLabel(1, "Input");
    cutflow_->GetXaxis()->SetBinLabel(2, "Overlap filter");
    cutflow_->GetXaxis()->SetBinLabel(3, "HEM veto");
    cutflow_->GetXaxis()->SetBinLabel(4, "Lumi mask");
    cutflow_->GetXaxis()->SetBinLabel(5, "Trigger + PV");
    cutflow_->GetXaxis()->SetBinLabel(6, "Tight lepton");
    cutflow_->GetXaxis()->SetBinLabel(7, "Loose lepton veto");
    cutflow_->GetXaxis()->SetBinLabel(8, "MET / selected");
    cutflow_->Sumw2();

    if (channelCutflows_){
        electronCutflow_ = new TH1D("hCutflowEle", "Cumulative Semilep electron-channel cutflow", 8, 0.5, 8.5);
        muonCutflow_ = new TH1D("hCutflowMu", "Cumulative Semilep muon-channel cutflow", 8, 0.5, 8.5);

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
            electronCutflow_->GetXaxis()->SetBinLabel(bin, channelCutflowLabels[bin - 1]);
            muonCutflow_->GetXaxis()->SetBinLabel(bin, channelCutflowLabels[bin - 1]);
        }
        electronCutflow_->Sumw2();
        muonCutflow_->Sumw2();
    }


    skim_ = new TH1F("nSkim", "nSkim", 5, -1.5, 3.5);
    counts_->SetDirectory(file_.get()); cutflow_->SetDirectory(file_.get()); skim_->SetDirectory(file_.get());
    if (channelCutflows_) { electronCutflow_->SetDirectory(file_.get()); muonCutflow_->SetDirectory(file_.get()); }
}

void NtupleOutput::countInput() {
    requireOpen();
    counts_->Fill(1); cutflow_->Fill(1);
    if (channelCutflows_) { electronCutflow_->Fill(1); muonCutflow_->Fill(1); }
    skim_->Fill(0);
}

void NtupleOutput::reject(EventRejection reason) {
    requireOpen();
    const int bin = static_cast<int>(reason);
    if (bin < 2 || bin > 5) throw std::runtime_error("NtupleOutput: invalid rejection counter");
    counts_->Fill(bin);
}

void NtupleOutput::passFilter(PassedFilter stage) {
    requireOpen();
    const int bin = static_cast<int>(stage);
    if (bin < 2 || bin > 4) throw std::runtime_error("NtupleOutput: invalid filter cutflow stage");
    cutflow_->Fill(bin);
    if (channelCutflows_) { electronCutflow_->Fill(bin); muonCutflow_->Fill(bin); }
}

void NtupleOutput::recordPreselection(const EventSelectionResult& selection) {
    requireOpen();
    for (std::size_t cut = 0; cut < selection.cutFlowMu.size(); ++cut) {
        const double bin = static_cast<double>(cut + 5);
        if (selection.cutFlowMu[cut] || selection.cutFlowEle[cut]) cutflow_->Fill(bin);
        if (channelCutflows_) {
            if (selection.cutFlowEle[cut]) electronCutflow_->Fill(bin);
            if (selection.cutFlowMu[cut]) muonCutflow_->Fill(bin);
        }
    }
}

void NtupleOutput::fill() {
    requireOpen();
    if (tree_->Fill() < 0) throw std::runtime_error("NtupleOutput: tree fill failed");
}

Long64_t NtupleOutput::entries() const { return finished_ ? writtenEntries_ : tree_->GetEntries(); }

void NtupleOutput::finish() {
    requireOpen();
    file_->cd();
    writtenEntries_ = tree_->GetEntries();
    const auto write = [](TObject* object) {
        if (object->Write() <= 0) throw std::runtime_error(std::string("NtupleOutput: failed to write ") + object->GetName());
    };
    write(tree_); write(skim_); write(counts_); write(cutflow_);
    if (channelCutflows_) { write(electronCutflow_); write(muonCutflow_); }
    file_->Flush();
    if (file_->TestBit(TFile::kWriteError)) throw std::runtime_error("NtupleOutput: ROOT file write error");
    file_->Close();
    if (file_->TestBit(TFile::kWriteError)) throw std::runtime_error("NtupleOutput: ROOT file close error");
    finished_ = true;
}

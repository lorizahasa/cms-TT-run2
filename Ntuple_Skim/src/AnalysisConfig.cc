#include "../interface/AnalysisConfig.h"
#include <nlohmann/json.hpp>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>
#include <stdexcept>

namespace {
using Json = nlohmann::json;

void keys(const Json& object, const std::set<std::string>& expected,
          const std::string& context) {
    if (!object.is_object()) throw std::runtime_error(context + ": expected an object");
    for (const auto& key : expected)
        if (!object.contains(key)) throw std::runtime_error(context + ": missing " + key);
    for (auto it = object.begin(); it != object.end(); ++it)
        if (!expected.count(it.key())) throw std::runtime_error(context + ": unknown key " + it.key());
}

Json read(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot open configuration " + path.string());
    try {
        Json data;
        input >> data;
        if (!data.at("schema_version").is_number_integer() || data.at("schema_version").get<int>() != 1)
            throw std::runtime_error("Unsupported schema_version");
        return data;
    } catch (const std::exception& error) {
        throw std::runtime_error(path.string() + ": " + error.what());
    }
}

void positive(double value, const std::string& name) {
    if (!std::isfinite(value) || value <= 0)
        throw std::runtime_error("Invalid positive configuration value: " + name);
}

int integer(const Json& value) {
    if (!value.is_number_integer()) throw std::runtime_error("ID codes must be integers");
    return value.get<int>();
}

std::vector<std::string> stringList(const Json& value, const std::string& context) {
    if (!value.is_array()) throw std::runtime_error(context + ": expected an array");
    std::vector<std::string> result;
    std::set<std::string> unique;
    for (const auto& item : value) {
        auto text = item.get<std::string>();
        if (text.empty() || !unique.insert(text).second) throw std::runtime_error(context + ": empty or duplicate value");
        result.push_back(std::move(text));
    }
    return result;
}

HistogramInput histogram(const Json& value, const std::string& context) {
    keys(value, {"file", "histogram"}, context);
    HistogramInput result{value.at("file").get<std::string>(),
                          value.at("histogram").get<std::string>()};
    if (result.file.empty() || result.histogram.empty())
        throw std::runtime_error(context + ": empty file or histogram name");
    return result;
}
}

AnalysisConfig AnalysisConfig::load(const std::string& directory, const std::string& era) {
    const std::set<std::string> eras{"2016Pre", "2016Post", "2017", "2018"};
    if (!eras.count(era)) throw std::runtime_error("Unsupported era: " + era);
    try {
        AnalysisConfig result;
        const auto base = std::filesystem::path(directory);
        const auto event = read(base / "EventSelector.json");
        keys(event, {"schema_version", "min_met_GeV", "max_loose_muons", "max_loose_electrons",
                     "dilepton_z_mass_GeV", "dilepton_mass_window_GeV"}, "EventSelector");
        result.eventSelection = {event.at("min_met_GeV").get<double>(),
            event.at("dilepton_z_mass_GeV").get<double>(), event.at("dilepton_mass_window_GeV").get<double>(),
            integer(event.at("max_loose_muons")), integer(event.at("max_loose_electrons"))};
        const auto& preselection = result.eventSelection;
        if (!std::isfinite(preselection.minMET) || preselection.minMET < 0 ||
            preselection.maxLooseMuons < 0 || preselection.maxLooseElectrons < 0)
            throw std::runtime_error("EventSelector: MET and loose-lepton limits must be nonnegative");
        positive(preselection.dileptonZMass, "EventSelector dilepton_z_mass_GeV");
        positive(preselection.dileptonMassWindow, "EventSelector dilepton_mass_window_GeV");
        const auto observables = read(base / "EventObservables.json");
        keys(observables, {"schema_version", "photon_origin"}, "EventObservables");
        const auto& origin = observables.at("photon_origin");
        keys(origin, {"min_particle_pt_GeV", "cone_delta_r", "max_ancestor_abs_pdg_exclusive",
                      "hadronic_meson_pdg", "excluded_particle_ids"}, "photon origin");
        auto& observableConfig = result.eventObservables;
        observableConfig.classificationMinPt = origin.at("min_particle_pt_GeV").get<double>();
        observableConfig.classificationCone = origin.at("cone_delta_r").get<double>();
        observableConfig.maxAncestorPdgExclusive = integer(origin.at("max_ancestor_abs_pdg_exclusive"));
        observableConfig.hadronicMesonPdg = integer(origin.at("hadronic_meson_pdg"));
        positive(observableConfig.classificationMinPt, "photon-origin minimum particle pT");
        positive(observableConfig.classificationCone, "photon-origin cone");
        if (observableConfig.maxAncestorPdgExclusive <= 0 || observableConfig.hadronicMesonPdg <= 0)
            throw std::runtime_error("Invalid photon-origin PDG thresholds");
        const auto& excluded = origin.at("excluded_particle_ids");
        if (!excluded.is_array()) throw std::runtime_error("Photon-origin excluded IDs must be an array");
        std::set<int> uniqueIds;
        for (const auto& value : excluded) {
            const int id = integer(value);
            if (!id || !uniqueIds.insert(id).second) throw std::runtime_error("Invalid/duplicate photon-origin excluded ID");
            observableConfig.excludedParticleIds.push_back(id);
        }
        const auto selection = read(base / "MuonSelector.json");
        keys(selection, {"schema_version", "prompt", "loose"}, "MuonSelector");
        const auto& p = selection.at("prompt");
        const auto& l = selection.at("loose");
        keys(p, {"min_pt_GeV", "max_abs_eta", "high_pt_id", "tk_iso_id",
                 "require_high_purity", "max_abs_dxy_cm", "max_abs_dz_cm"}, "prompt muon");
        keys(l, {"min_pt_GeV", "max_abs_eta", "tk_iso_id", "require_pf_candidate",
                 "require_tracker_or_global"}, "loose muon");
        result.muonSelection = {
            p.at("min_pt_GeV").get<double>(), p.at("max_abs_eta").get<double>(),
            p.at("max_abs_dxy_cm").get<double>(), p.at("max_abs_dz_cm").get<double>(),
            integer(p.at("high_pt_id")), integer(p.at("tk_iso_id")),
            p.at("require_high_purity").get<bool>(),
            l.at("min_pt_GeV").get<double>(), l.at("max_abs_eta").get<double>(),
            integer(l.at("tk_iso_id")), l.at("require_pf_candidate").get<bool>(),
            l.at("require_tracker_or_global").get<bool>()};
        const auto& s = result.muonSelection;
        positive(s.promptMinPt, "prompt min_pt_GeV");
        positive(s.promptMaxAbsEta, "prompt max_abs_eta");
        positive(s.maxAbsDxy, "max_abs_dxy_cm");
        positive(s.maxAbsDz, "max_abs_dz_cm");
        positive(s.looseMinPt, "loose min_pt_GeV");
        positive(s.looseMaxAbsEta, "loose max_abs_eta");
        if (s.looseMinPt > s.promptMinPt || s.highPtId < 0 || s.highPtId > 2 ||
            s.promptTkIsoId < 0 || s.promptTkIsoId > 2 || s.looseTkIsoId < 0 || s.looseTkIsoId > 2)
            throw std::runtime_error("Invalid muon selection thresholds or ID codes");

        const auto corrections = read(base / "MuonCorrector.json");
        keys(corrections, {"schema_version", "eras"}, "MuonCorrector");
        keys(corrections.at("eras"), eras, "MuonCorrector eras");
        const auto& c = corrections.at("eras").at(era);
        keys(c, {"identification", "isolation", "trigger"}, "MuonCorrector " + era);
        result.muonCorrections = {histogram(c.at("identification"), "muon identification"),
                                  histogram(c.at("isolation"), "muon isolation"),
                                  histogram(c.at("trigger"), "muon trigger")};

        const auto es = read(base / "ElectronSelector.json");
        keys(es, {"schema_version", "prompt_min_pt_GeV", "loose_min_pt_GeV", "max_abs_eta",
                  "gap_min_abs_sc_eta", "gap_max_abs_sc_eta"}, "ElectronSelector");
        result.electronSelection = {es.at("prompt_min_pt_GeV").get<double>(),
            es.at("loose_min_pt_GeV").get<double>(), es.at("max_abs_eta").get<double>(),
            es.at("gap_min_abs_sc_eta").get<double>(), es.at("gap_max_abs_sc_eta").get<double>()};
        const auto& e = result.electronSelection;
        positive(e.promptMinPt, "electron prompt_min_pt_GeV");
        positive(e.looseMinPt, "electron loose_min_pt_GeV");
        positive(e.maxAbsEta, "electron max_abs_eta");
        positive(e.gapMinAbsSCEta, "electron gap_min_abs_sc_eta");
        positive(e.gapMaxAbsSCEta, "electron gap_max_abs_sc_eta");
        if (e.looseMinPt > e.promptMinPt || e.gapMinAbsSCEta >= e.gapMaxAbsSCEta)
            throw std::runtime_error("Invalid electron selection thresholds");

        const auto ec = read(base / "ElectronCorrector.json");
        keys(ec, {"schema_version", "eras"}, "ElectronCorrector");
        keys(ec.at("eras"), eras, "ElectronCorrector eras");
        const auto& ce = ec.at("eras").at(era);
        keys(ce, {"identification", "reconstruction", "identification_working_point",
                  "trigger_pt_edges_GeV", "trigger", "vertex"}, "ElectronCorrector " + era);
        auto& out = result.electronCorrections;
        out.identification = histogram(ce.at("identification"), "electron identification");
        out.reconstruction = histogram(ce.at("reconstruction"), "electron reconstruction");
        out.identificationWorkingPoint = ce.at("identification_working_point").get<std::string>();
        if (out.identificationWorkingPoint.empty()) throw std::runtime_error("Empty electron SF working point");
        const auto& edges = ce.at("trigger_pt_edges_GeV");
        const auto& bins = ce.at("trigger");
        if (!edges.is_array() || edges.size() != 2 || !bins.is_array() || bins.size() != 3)
            throw std::runtime_error("Electron trigger requires two edges and three intervals");
        for (std::size_t i = 0; i < 2; ++i) {
            out.triggerPtEdges[i] = edges.at(i).get<double>();
            positive(out.triggerPtEdges[i], "electron trigger pT edge");
        }
        if (out.triggerPtEdges[0] >= out.triggerPtEdges[1]) throw std::runtime_error("Unordered electron trigger edges");
        for (std::size_t i = 0; i < 3; ++i) {
            keys(bins.at(i), {"nominal", "down", "up"}, "electron trigger interval");
            out.trigger[i] = {histogram(bins.at(i).at("nominal"), "electron trigger nominal"),
                             histogram(bins.at(i).at("down"), "electron trigger down"),
                             histogram(bins.at(i).at("up"), "electron trigger up")};
        }
        const auto& vertex = ce.at("vertex");
        keys(vertex, {"nominal", "down", "up"}, "electron trigger vertex correction");
        out.vertexNominal = vertex.at("nominal").get<double>();
        out.vertexDown = vertex.at("down").get<double>();
        out.vertexUp = vertex.at("up").get<double>();
        positive(out.vertexNominal, "electron vertex nominal");
        positive(out.vertexDown, "electron vertex down");
        positive(out.vertexUp, "electron vertex up");

        const auto ps = read(base / "PhotonSelector.json");
        keys(ps, {"schema_version", "min_pt_GeV", "max_abs_eta", "min_lepton_delta_r",
                  "reject_pixel_seed", "require_electron_veto", "loose_vid_level"}, "PhotonSelector");
        result.photonSelection = {ps.at("min_pt_GeV").get<double>(), ps.at("max_abs_eta").get<double>(),
            ps.at("min_lepton_delta_r").get<double>(), ps.at("reject_pixel_seed").get<bool>(),
            ps.at("require_electron_veto").get<bool>(), integer(ps.at("loose_vid_level"))};
        const auto& photon = result.photonSelection;
        positive(photon.minPt, "photon min_pt_GeV");
        positive(photon.maxAbsEta, "photon max_abs_eta");
        positive(photon.minLeptonDR, "photon min_lepton_delta_r");
        if (photon.looseVIDLevel < 1 || photon.looseVIDLevel > 3)
            throw std::runtime_error("Photon loose VID level must be 1, 2 or 3");

        const auto pc = read(base / "PhotonCorrector.json");
        keys(pc, {"schema_version", "eras", "veto_eta_boundary", "veto_barrel_bin", "veto_endcap_bin"}, "PhotonCorrector");
        keys(pc.at("eras"), eras, "PhotonCorrector eras");
        const auto& cp = pc.at("eras").at(era);
        keys(cp, {"identification", "pixel_seed", "electron_veto"}, "PhotonCorrector " + era);
        result.photonCorrections = {histogram(cp.at("identification"), "photon identification"),
            histogram(cp.at("pixel_seed"), "photon pixel-seed veto"),
            histogram(cp.at("electron_veto"), "photon electron veto"),
            pc.at("veto_eta_boundary").get<double>(), integer(pc.at("veto_barrel_bin")), integer(pc.at("veto_endcap_bin"))};
        positive(result.photonCorrections.vetoEtaBoundary, "photon veto_eta_boundary");
        if (result.photonCorrections.vetoBarrelBin < 1 || result.photonCorrections.vetoEndcapBin < 1)
            throw std::runtime_error("Photon veto histogram bins must be positive integers");

        const auto js = read(base / "JetSelector.json");
        keys(js, {"schema_version", "min_pt_GeV", "max_abs_eta", "min_jet_id", "min_pu_id",
                  "pu_id_max_pt_GeV", "min_lepton_delta_r", "min_photon_delta_r", "min_ak8_delta_r",
                  "max_multiplicity_exclusive", "btag_cuts"}, "JetSelector");
        keys(js.at("btag_cuts"), eras, "JetSelector btag cuts");
        result.jetSelection = {js.at("min_pt_GeV").get<double>(), js.at("max_abs_eta").get<double>(),
            js.at("pu_id_max_pt_GeV").get<double>(), js.at("min_lepton_delta_r").get<double>(),
            js.at("min_photon_delta_r").get<double>(), js.at("min_ak8_delta_r").get<double>(),
            js.at("btag_cuts").at(era).get<double>(), integer(js.at("min_jet_id")),
            integer(js.at("min_pu_id")), integer(js.at("max_multiplicity_exclusive"))};
        const auto& jet = result.jetSelection;
        for (double value : {jet.minPt, jet.maxAbsEta, jet.puIdMaxPt, jet.minLeptonDR, jet.minPhotonDR, jet.minAK8DR})
            positive(value, "jet selection threshold");
        if (!std::isfinite(jet.btagCut) || jet.btagCut < 0 || jet.btagCut > 1 || jet.minJetId < 0 ||
            jet.minPuId < 0 || jet.maxMultiplicityExclusive < 1 || jet.maxMultiplicityExclusive > 200)
            throw std::runtime_error("Invalid jet ID, b-tag cut or multiplicity limit");

        const auto jc = read(base / "JetCorrector.json");
        keys(jc, {"schema_version", "matching_delta_r", "matching_n_sigma", "jec_min_pt_GeV", "jec_max_abs_eta", "eras"}, "JetCorrector");
        keys(jc.at("eras"), eras, "JetCorrector eras");
        const auto& j = jc.at("eras").at(era);
        keys(j, {"file", "jec_compound", "jec_uncertainty_prefix", "jec_uncertainty_suffix", "jer_scale_factor", "jer_resolution"}, "JetCorrector " + era);
        const auto text = [](const Json& value) {
            auto s = value.get<std::string>();
            if (s.empty()) throw std::runtime_error("Empty correction reference");
            return s;
        };
        result.jetCorrections = {text(j.at("file")), text(j.at("jec_compound")),
            text(j.at("jec_uncertainty_prefix")), text(j.at("jec_uncertainty_suffix")),
            text(j.at("jer_scale_factor")), text(j.at("jer_resolution")),
            jc.at("matching_delta_r").get<double>(), jc.at("matching_n_sigma").get<double>(),
            jc.at("jec_min_pt_GeV").get<double>(), jc.at("jec_max_abs_eta").get<double>()};
        for (double value : {result.jetCorrections.matchingDR, result.jetCorrections.matchingNSigma,
                            result.jetCorrections.jecMinPt, result.jetCorrections.jecMaxAbsEta})
            positive(value, "jet correction threshold");

        const auto bc = read(base / "BTagCorrector.json");
        keys(bc, {"schema_version", "heavy_correction", "light_correction", "working_point", "max_sf_pt_GeV",
                  "max_efficiency_pt_GeV", "top_sample_tokens", "efficiency_histograms", "eras"}, "BTagCorrector");
        keys(bc.at("eras"), eras, "BTagCorrector eras");
        const auto& b = bc.at("eras").at(era);
        keys(b, {"file", "efficiency_file"}, "BTagCorrector " + era);
        auto& tag = result.btagCorrections;
        tag.file = text(b.at("file")); tag.efficiencyFile = text(b.at("efficiency_file"));
        tag.heavyCorrection = text(bc.at("heavy_correction")); tag.lightCorrection = text(bc.at("light_correction"));
        tag.workingPoint = text(bc.at("working_point"));
        tag.maxSFPt = bc.at("max_sf_pt_GeV").get<double>();
        tag.maxEfficiencyPt = bc.at("max_efficiency_pt_GeV").get<double>();
        positive(tag.maxSFPt, "b-tag max SF pT"); positive(tag.maxEfficiencyPt, "b-tag max efficiency pT");
        if (tag.maxEfficiencyPt > tag.maxSFPt) throw std::runtime_error("Efficiency pT clamp exceeds SF clamp");
        const auto& tokens = bc.at("top_sample_tokens");
        if (!tokens.is_array() || tokens.empty()) throw std::runtime_error("Expected nonempty b-tag sample token array");
        for (const auto& token : tokens) tag.topSampleTokens.push_back(text(token));
        const auto& groups = bc.at("efficiency_histograms");
        keys(groups, {"Top", "Other"}, "BTagCorrector efficiency groups");
        const auto histograms = [&](const std::string& group) {
            const auto& names = groups.at(group);
            keys(names, {"light", "c", "b"}, "BTagCorrector " + group);
            return std::array<std::string, 3>{text(names.at("light")), text(names.at("c")), text(names.at("b"))};
        };
        tag.topHistograms = histograms("Top"); tag.otherHistograms = histograms("Other");

        const auto fs = read(base / "FatJetSelector.json");
        keys(fs, {"schema_version", "min_pt_GeV", "max_abs_eta", "min_soft_drop_mass_GeV", "max_soft_drop_mass_GeV",
                  "min_jet_id", "min_lepton_delta_r", "min_photon_delta_r", "top_tag_cuts"}, "FatJetSelector");
        keys(fs.at("top_tag_cuts"), eras, "FatJetSelector top tag cuts");
        result.fatJetSelection = {fs.at("min_pt_GeV").get<double>(), fs.at("max_abs_eta").get<double>(),
            fs.at("min_soft_drop_mass_GeV").get<double>(), fs.at("max_soft_drop_mass_GeV").get<double>(),
            fs.at("top_tag_cuts").at(era).get<double>(), fs.at("min_lepton_delta_r").get<double>(),
            fs.at("min_photon_delta_r").get<double>(), integer(fs.at("min_jet_id"))};
        const auto& fat = result.fatJetSelection;
        for (double value : {fat.minPt, fat.maxAbsEta, fat.minSoftDropMass, fat.maxSoftDropMass, fat.minLeptonDR, fat.minPhotonDR})
            positive(value, "AK8 selection threshold");
        if (fat.minSoftDropMass > fat.maxSoftDropMass || !std::isfinite(fat.topTagCut) || fat.topTagCut < 0 || fat.topTagCut > 1 || fat.minJetId < 0)
            throw std::runtime_error("Invalid AK8 mass window, ID or tag cut");

        const auto fc = read(base / "FatJetCorrector.json");
        keys(fc, {"schema_version", "matching_delta_r", "matching_n_sigma", "eras"}, "FatJetCorrector");
        keys(fc.at("eras"), eras, "FatJetCorrector eras");
        const auto& f = fc.at("eras").at(era);
        keys(f, {"file", "jer_scale_factor", "jer_resolution"}, "FatJetCorrector " + era);
        result.fatJetCorrections = {text(f.at("file")), text(f.at("jer_scale_factor")), text(f.at("jer_resolution")),
            fc.at("matching_delta_r").get<double>(), fc.at("matching_n_sigma").get<double>()};
        positive(result.fatJetCorrections.matchingDR, "AK8 matching DR");
        positive(result.fatJetCorrections.matchingNSigma, "AK8 matching sigma");

        const auto tc = read(base / "TopTagCorrector.json");
        keys(tc, {"schema_version", "working_point", "max_pt_GeV", "high_pt_replacement_GeV", "eras"}, "TopTagCorrector");
        keys(tc.at("eras"), eras, "TopTagCorrector eras");
        const auto& t = tc.at("eras").at(era);
        keys(t, {"file", "correction"}, "TopTagCorrector " + era);
        result.topTagCorrections = {text(t.at("file")), text(t.at("correction")), text(tc.at("working_point")),
            tc.at("max_pt_GeV").get<double>(), tc.at("high_pt_replacement_GeV").get<double>()};
        positive(result.topTagCorrections.maxPt, "top-tag max pT");
        positive(result.topTagCorrections.highPtReplacement, "top-tag replacement pT");
        if (result.topTagCorrections.highPtReplacement > result.topTagCorrections.maxPt)
            throw std::runtime_error("Top-tag replacement pT exceeds clamp threshold");

        const auto reconstruction = read(base / "MassReconstruction.json");
        keys(reconstruction, {"schema_version", "top_mass_GeV", "w_mass_GeV", "mass_resolutions_GeV",
                              "resolved_jet_limit", "boosted_jet_limit", "neutrino_root_strategy", "neutrino_lepton_type"}, "MassReconstruction");
        const auto& sigmas = reconstruction.at("mass_resolutions_GeV");
        keys(sigmas, {"hadronic_top", "hadronic_w", "leptonic_top", "heavy_pair_difference"}, "reconstruction resolutions");
        result.massReconstruction = {reconstruction.at("top_mass_GeV").get<double>(), reconstruction.at("w_mass_GeV").get<double>(),
            sigmas.at("hadronic_top").get<double>(), sigmas.at("hadronic_w").get<double>(),
            sigmas.at("leptonic_top").get<double>(), sigmas.at("heavy_pair_difference").get<double>(),
            integer(reconstruction.at("resolved_jet_limit")), integer(reconstruction.at("boosted_jet_limit")),
            integer(reconstruction.at("neutrino_root_strategy")), text(reconstruction.at("neutrino_lepton_type"))};
        const auto& reco = result.massReconstruction;
        for (double value : {reco.topMass, reco.wMass, reco.sigmaHadronicTop, reco.sigmaHadronicW, reco.sigmaLeptonicTop, reco.sigmaHeavyDifference})
            positive(value, "mass reconstruction parameter");
        if (reco.resolvedJetLimit < 5 || reco.boostedJetLimit < 2 || reco.neutrinoRootStrategy < 0 || reco.neutrinoRootStrategy > 3 ||
            (reco.neutrinoLeptonType != "muon" && reco.neutrinoLeptonType != "electron" && reco.neutrinoLeptonType != "tau"))
            throw std::runtime_error("Invalid reconstruction jet limit or neutrino option");

        const auto filters = read(base / "EventFilter.json");
        keys(filters, {"schema_version", "eras", "hem", "overlap_rules", "inclusive_photon_stitching"}, "EventFilter");
        keys(filters.at("eras"), eras, "EventFilter eras");
        const auto& filterEra = filters.at("eras").at(era);
        keys(filterEra, {"lumi_mask", "apply_hem"}, "EventFilter " + era);
        auto& filter = result.eventFilter;
        filter.lumiMask = text(filterEra.at("lumi_mask"));
        filter.applyHEM = filterEra.at("apply_hem").get<bool>();
        const auto& hem = filters.at("hem");
        keys(hem, {"first_affected_run", "min_eta", "max_eta", "min_phi", "max_phi",
                   "min_electron_pt_GeV", "min_photon_pt_GeV", "mc_retained_fraction"}, "EventFilter HEM");
        const int firstRun = integer(hem.at("first_affected_run"));
        if (firstRun <= 0) throw std::runtime_error("Invalid HEM first run");
        filter.firstHEMRun = firstRun;
        filter.minEta = hem.at("min_eta").get<double>(); filter.maxEta = hem.at("max_eta").get<double>();
        filter.minPhi = hem.at("min_phi").get<double>(); filter.maxPhi = hem.at("max_phi").get<double>();
        filter.minElectronPt = hem.at("min_electron_pt_GeV").get<double>();
        filter.minPhotonPt = hem.at("min_photon_pt_GeV").get<double>();
        filter.hemMCFraction = hem.at("mc_retained_fraction").get<double>();
        for (double value : {filter.minEta,filter.maxEta,filter.minPhi,filter.maxPhi})
            if (!std::isfinite(value)) throw std::runtime_error("Nonfinite HEM boundary");
        positive(filter.minElectronPt, "HEM electron pT"); positive(filter.minPhotonPt, "HEM photon pT");
        positive(filter.hemMCFraction, "HEM MC fraction");
        if (filter.minEta >= filter.maxEta || filter.minPhi >= filter.maxPhi || filter.hemMCFraction > 1.)
            throw std::runtime_error("Invalid HEM interval or fraction");
        const auto& rules = filters.at("overlap_rules");
        if (!rules.is_array()) throw std::runtime_error("EventFilter overlap_rules must be an array");
        std::set<std::string> ruleNames;
        for (const auto& rule : rules) {
            keys(rule, {"name", "exact_samples", "contains_tokens", "keep_overlap", "algorithm",
                        "min_photon_pt_GeV", "max_abs_photon_eta", "min_delta_r"}, "overlap rule");
            OverlapRuleConfig value;
            value.name = text(rule.at("name"));
            if (!ruleNames.insert(value.name).second) throw std::runtime_error("Duplicate overlap rule " + value.name);
            value.exactSamples = stringList(rule.at("exact_samples"), "overlap exact samples");
            value.containsTokens = stringList(rule.at("contains_tokens"), "overlap sample tokens");
            if (value.exactSamples.empty() && value.containsTokens.empty()) throw std::runtime_error("Empty overlap sample selection");
            value.keepOverlap = rule.at("keep_overlap").get<bool>();
            const auto algorithm = text(rule.at("algorithm"));
            if (algorithm != "all" && algorithm != "exclude_top_decay") throw std::runtime_error("Unknown overlap algorithm " + algorithm);
            value.algorithm = algorithm == "all" ? OverlapAlgorithm::All : OverlapAlgorithm::ExcludeTopDecay;
            value.minPhotonPt = rule.at("min_photon_pt_GeV").get<double>();
            value.maxAbsPhotonEta = rule.at("max_abs_photon_eta").get<double>(); value.minDR = rule.at("min_delta_r").get<double>();
            positive(value.minPhotonPt, "overlap photon pT"); positive(value.maxAbsPhotonEta, "overlap eta"); positive(value.minDR, "overlap delta R");
            filter.overlapRules.push_back(std::move(value));
        }
        const auto& stitching = filters.at("inclusive_photon_stitching");
        keys(stitching, {"exact_samples", "remove_lhe_photon_at_or_above_GeV"}, "inclusive photon stitching");
        filter.inclusivePhotonSamples = stringList(stitching.at("exact_samples"), "inclusive photon samples");
        filter.stitchingMinPhotonPt = stitching.at("remove_lhe_photon_at_or_above_GeV").get<double>();
        positive(filter.stitchingMinPhotonPt, "inclusive photon stitching pT");

        const auto normalization = read(base / "SampleNormalizer.json");
        keys(normalization, {"schema_version", "luminosity_pb_inverse", "cross_sections_pb"}, "SampleNormalizer");
        keys(normalization.at("luminosity_pb_inverse"), eras, "normalization luminosities");
        for (const auto& value : normalization.at("luminosity_pb_inverse")) positive(value.get<double>(), "luminosity");
        result.sampleNormalization.luminosity = normalization.at("luminosity_pb_inverse").at(era).get<double>();
        const auto& xs = normalization.at("cross_sections_pb");
        if (!xs.is_object() || xs.empty()) throw std::runtime_error("Empty cross-section table");
        for (auto it = xs.begin(); it != xs.end(); ++it) {
            if (it.key().empty()) throw std::runtime_error("Empty sample name");
            const double value = it.value().get<double>();
            positive(value, "sample cross section " + it.key());
            result.sampleNormalization.crossSections.emplace(it.key(),value);
        }

        const auto weights = read(base / "EventWeighter.json");
        keys(weights, {"schema_version", "eras", "disable_generator_weight_tokens", "top_pt"}, "EventWeighter");
        keys(weights.at("eras"), eras, "EventWeighter eras");
        const auto& weightEra = weights.at("eras").at(era);
        keys(weightEra, {"pileup_file", "pileup_correction", "apply_prefire"}, "EventWeighter " + era);
        auto& weight = result.eventWeights;
        weight.pileupFile = text(weightEra.at("pileup_file")); weight.pileupCorrection = text(weightEra.at("pileup_correction"));
        weight.applyPrefire = weightEra.at("apply_prefire").get<bool>();
        weight.disableGeneratorTokens = stringList(weights.at("disable_generator_weight_tokens"), "generator exclusion tokens");
        const auto& top = weights.at("top_pt");
        keys(top, {"sample_tokens", "coefficient_a", "coefficient_b_per_GeV", "min_pt_GeV", "last_copy_status_bit"}, "top pT weight");
        weight.topPtSampleTokens = stringList(top.at("sample_tokens"), "top pT sample tokens");
        weight.topPtA = top.at("coefficient_a").get<double>(); weight.topPtB = top.at("coefficient_b_per_GeV").get<double>();
        weight.minTopPt = top.at("min_pt_GeV").get<double>(); weight.lastCopyStatusBit = integer(top.at("last_copy_status_bit"));
        positive(weight.minTopPt, "top pT weight threshold");
        if (!std::isfinite(weight.topPtA) || !std::isfinite(weight.topPtB) || weight.lastCopyStatusBit < 0 || weight.lastCopyStatusBit > 30)
            throw std::runtime_error("Invalid top pT weight coefficients/status bit");

        const auto branches = read(base / "Branches.json");
        keys(branches, {"schema_version", "muon", "electron", "photon", "jet", "fatjet", "met", "event", "generator"}, "Branches");
        const std::set<std::string> fields{"count", "charge", "pt", "eta", "phi", "mass",
            "medium_id", "tight_id", "high_pt_id", "high_purity", "tk_iso_id",
            "pf_rel_iso", "tk_rel_iso", "is_pf", "is_global", "is_tracker", "dxy", "dz"};
        keys(branches.at("muon"), fields, "muon branches");
        std::set<std::string> names;
        for (const auto& field : fields) {
            const auto& b = branches.at("muon").at(field);
            keys(b, {"name", "required"}, "muon branch " + field);
            BranchInput value{b.at("name").get<std::string>(), b.at("required").get<bool>()};
            if (value.name.empty() || !value.required || !names.insert(value.name).second)
                throw std::runtime_error("Muon branches must be required, nonempty and unique: " + field);
            result.muonBranches.emplace(field, std::move(value));
        }
        const std::set<std::string> electronFields{"count", "charge", "pt", "eta", "phi", "mass",
            "delta_eta_sc", "cut_based_id", "mini_pf_rel_iso", "mva_iso_wp80", "mva_iso_wpl"};
        keys(branches.at("electron"), electronFields, "electron branches");
        for (const auto& field : electronFields) {
            const auto& b = branches.at("electron").at(field);
            keys(b, {"name", "required"}, "electron branch " + field);
            BranchInput value{b.at("name").get<std::string>(), b.at("required").get<bool>()};
            if (value.name.empty() || !value.required || !names.insert(value.name).second)
                throw std::runtime_error("Electron branches must be required, nonempty and unique: " + field);
            result.electronBranches.emplace(field, std::move(value));
        }
        const std::set<std::string> photonFields{"count", "pt", "eta", "phi", "pf_rel_iso", "pf_rel_ch_iso",
            "cut_based_id", "vid_bitmap", "pixel_seed", "electron_veto", "mva_wp80", "gen_part_index"};
        keys(branches.at("photon"), photonFields, "photon branches");
        for (const auto& field : photonFields) {
            const auto& b = branches.at("photon").at(field);
            keys(b, {"name", "required"}, "photon branch " + field);
            BranchInput value{b.at("name").get<std::string>(), b.at("required").get<bool>()};
            if (value.name.empty() || !value.required || !names.insert(value.name).second)
                throw std::runtime_error("Photon branches must be required, nonempty and unique: " + field);
            result.photonBranches.emplace(field, std::move(value));
        }
        const std::set<std::string> jetFields{"count", "pt", "eta", "phi", "mass", "qgl", "raw_factor", "area",
            "mu_ef", "btag", "id", "pu_id", "hadron_flavor", "gen_jet_index"};
        keys(branches.at("jet"), jetFields, "jet branches");
        for (const auto& field : jetFields) {
            const auto& b = branches.at("jet").at(field);
            keys(b, {"name", "required"}, "jet branch " + field);
            BranchInput value{b.at("name").get<std::string>(), b.at("required").get<bool>()};
            if (value.name.empty() || !value.required || !names.insert(value.name).second)
                throw std::runtime_error("Jet branches must be required, nonempty and unique: " + field);
            result.jetBranches.emplace(field, std::move(value));
        }
        const std::set<std::string> fatJetFields{"count", "pt", "eta", "phi", "area", "mass", "soft_drop_mass",
            "id", "deep_tag_md", "deep_tag", "particle_net", "gen_jet_index", "hadron_flavor"};
        keys(branches.at("fatjet"), fatJetFields, "fatjet branches");
        for (const auto& field : fatJetFields) {
            const auto& value = branches.at("fatjet").at(field);
            keys(value, {"name", "required"}, "fatjet branch " + field);
            BranchInput input{text(value.at("name")), value.at("required").get<bool>()};
            if (!input.required || !names.insert(input.name).second)
                throw std::runtime_error("FatJet branches must be required and unique: " + field);
            result.fatJetBranches.emplace(field, std::move(input));
        }
        keys(branches.at("met"), {"pt", "phi"}, "MET branches");
        for (const std::string field : {"pt", "phi"}) {
            const auto& value = branches.at("met").at(field);
            keys(value, {"name", "required"}, "MET branch " + field);
            BranchInput input{text(value.at("name")), value.at("required").get<bool>()};
            if (!input.required || !names.insert(input.name).second)
                throw std::runtime_error("MET branches must be required and unique: " + field);
            result.metBranches.emplace(field, std::move(input));
        }
        const std::set<std::string> eventFields{"run", "event", "luminosity_block", "good_vertices",
            "muon_trigger_or", "electron_trigger_or", "rho", "pileup_count", "pileup_true",
            "prefire_down", "prefire_nominal", "prefire_up"};
        const std::set<std::string> generatorFields{"weight", "lhe_count", "lhe_pt", "lhe_pdg_id",
            "particle_count", "particle_pt", "particle_eta", "particle_phi", "particle_mass", "particle_mother",
            "particle_pdg_id", "particle_status", "particle_status_flags", "jet_count", "jet_pt", "jet_eta",
            "jet_phi", "jet_mass", "ak8_count", "ak8_pt", "ak8_eta", "ak8_phi", "ak8_mass",
            "scale_count", "scale_weights", "pdf_count", "pdf_weights", "shower_count", "shower_weights"};
        const auto branchGroup = [&](const std::string& group, const std::set<std::string>& fields,
                                     std::map<std::string, BranchInput>& output) {
            keys(branches.at(group), fields, group + " branches");
            for (const auto& field : fields) {
                const auto& value = branches.at(group).at(field);
                keys(value, {"name", "required"}, group + " branch " + field);
                BranchInput input{text(value.at("name")), value.at("required").get<bool>()};
                if (!input.required || !names.insert(input.name).second)
                    throw std::runtime_error(group + " branches must be required and unique: " + field);
                output.emplace(field, std::move(input));
            }
        };
        branchGroup("event", eventFields, result.eventBranches);
        branchGroup("generator", generatorFields, result.generatorBranches);
        return result;
    } catch (const std::exception& error) {
        throw std::runtime_error("Analysis configuration (" + era + ", " + directory + "): " + error.what());
    }
}

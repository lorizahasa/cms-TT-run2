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

        const auto branches = read(base / "Branches.json");
        keys(branches, {"schema_version", "muon", "electron", "photon"}, "Branches");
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
        return result;
    } catch (const std::exception& error) {
        throw std::runtime_error("Analysis configuration (" + era + ", " + directory + "): " + error.what());
    }
}

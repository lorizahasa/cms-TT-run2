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

        const auto branches = read(base / "Branches.json");
        keys(branches, {"schema_version", "muon"}, "Branches");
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
        return result;
    } catch (const std::exception& error) {
        throw std::runtime_error("Muon configuration (" + era + ", " + directory + "): " + error.what());
    }
}

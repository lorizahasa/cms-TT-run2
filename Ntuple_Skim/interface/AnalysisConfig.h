#ifndef NTUPLE_ANALYSIS_CONFIG_H
#define NTUPLE_ANALYSIS_CONFIG_H

#include <map>
#include <string>

struct MuonSelectionConfig {
    double promptMinPt, promptMaxAbsEta, maxAbsDxy, maxAbsDz;
    int highPtId, promptTkIsoId;
    bool requireHighPurity;
    double looseMinPt, looseMaxAbsEta;
    int looseTkIsoId;
    bool requireLoosePF, requireLooseTrackerOrGlobal;
};

struct HistogramInput {
    std::string file;
    std::string histogram;
};

struct MuonCorrectionConfig {
    HistogramInput identification, isolation, trigger;
};

struct BranchInput {
    std::string name;
    bool required;
};
using MuonBranchConfig = std::map<std::string, BranchInput>;

// Parse configuration once; physics calculations never look up JSON keys.
struct AnalysisConfig {
    MuonSelectionConfig muonSelection;
    MuonCorrectionConfig muonCorrections;
    MuonBranchConfig muonBranches;
    static AnalysisConfig load(const std::string& directory, const std::string& era);
};

#endif

#ifndef NTUPLE_ANALYSIS_CONFIG_H
#define NTUPLE_ANALYSIS_CONFIG_H

#include <map>
#include <array>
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

struct ElectronSelectionConfig {
    double promptMinPt, looseMinPt, maxAbsEta, gapMinAbsSCEta, gapMaxAbsSCEta;
};

struct ElectronTriggerBin {
    HistogramInput nominal, down, up;
};

struct ElectronCorrectionConfig {
    HistogramInput identification, reconstruction;
    std::array<double, 2> triggerPtEdges;
    std::array<ElectronTriggerBin, 3> trigger;
    double vertexNominal, vertexDown, vertexUp;
    std::string identificationWorkingPoint;
};

struct MuonCorrectionConfig {
    HistogramInput identification, isolation, trigger;
};

struct PhotonSelectionConfig {
    double minPt, maxAbsEta, minLeptonDR;
    bool rejectPixelSeed, requireElectronVeto;
    int looseVIDLevel;
};

struct PhotonCorrectionConfig {
    HistogramInput identification, pixelSeed, electronVeto;
    double vetoEtaBoundary;
    int vetoBarrelBin, vetoEndcapBin;
};

struct BranchInput {
    std::string name;
    bool required;
};
using MuonBranchConfig = std::map<std::string, BranchInput>;
using ElectronBranchConfig = std::map<std::string, BranchInput>;
using PhotonBranchConfig = std::map<std::string, BranchInput>;

// Parse configuration once; physics calculations never look up JSON keys.
struct AnalysisConfig {
    MuonSelectionConfig muonSelection;
    MuonCorrectionConfig muonCorrections;
    MuonBranchConfig muonBranches;
    ElectronSelectionConfig electronSelection;
    ElectronCorrectionConfig electronCorrections;
    ElectronBranchConfig electronBranches;
    PhotonSelectionConfig photonSelection;
    PhotonCorrectionConfig photonCorrections;
    PhotonBranchConfig photonBranches;
    static AnalysisConfig load(const std::string& directory, const std::string& era);
};

#endif

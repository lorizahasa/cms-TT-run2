#ifndef NTUPLE_ANALYSIS_CONFIG_H
#define NTUPLE_ANALYSIS_CONFIG_H

#include <map>
#include <array>
#include <string>
#include <vector>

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

struct JetSelectionConfig {
    double minPt, maxAbsEta, puIdMaxPt, minLeptonDR, minPhotonDR, minAK8DR, btagCut;
    int minJetId, minPuId, maxMultiplicityExclusive;
};

struct JetCorrectionConfig {
    std::string file, jecCompound, jecUncertaintyPrefix, jecUncertaintySuffix;
    std::string jerScaleFactor, jerResolution;
    double matchingDR, matchingNSigma, jecMinPt, jecMaxAbsEta;
};

struct BTagCorrectionConfig {
    std::string file, efficiencyFile, heavyCorrection, lightCorrection, workingPoint;
    double maxSFPt, maxEfficiencyPt;
    std::vector<std::string> topSampleTokens;
    std::array<std::string, 3> topHistograms, otherHistograms; // light, c, b
};

struct FatJetSelectionConfig {
    double minPt, maxAbsEta, minSoftDropMass, maxSoftDropMass, topTagCut, minLeptonDR, minPhotonDR;
    int minJetId;
};
struct FatJetCorrectionConfig {
    std::string file, jerScaleFactor, jerResolution;
    double matchingDR, matchingNSigma;
};
struct TopTagCorrectionConfig {
    std::string file, correction, workingPoint;
    double maxPt, highPtReplacement;
};

struct MassReconstructionConfig {
    double topMass, wMass, sigmaHadronicTop, sigmaHadronicW, sigmaLeptonicTop, sigmaHeavyDifference;
    int resolvedJetLimit, boostedJetLimit, neutrinoRootStrategy;
    std::string neutrinoLeptonType;
};

struct EventSelectionConfig {
    double minMET, dileptonZMass, dileptonMassWindow;
    int maxLooseMuons, maxLooseElectrons;
};

struct EventObservablesConfig {
    double classificationMinPt, classificationCone;
    int maxAncestorPdgExclusive, hadronicMesonPdg;
    std::vector<int> excludedParticleIds;
};

enum class OverlapAlgorithm { All, ExcludeTopDecay };
struct OverlapRuleConfig {
    std::string name;
    std::vector<std::string> exactSamples, containsTokens;
    bool keepOverlap;
    OverlapAlgorithm algorithm;
    double minPhotonPt, maxAbsPhotonEta, minDR;
};
struct EventFilterConfig {
    std::string lumiMask;
    bool applyHEM;
    unsigned firstHEMRun;
    double minEta, maxEta, minPhi, maxPhi, minElectronPt, minPhotonPt, hemMCFraction;
    std::vector<OverlapRuleConfig> overlapRules;
    std::vector<std::string> inclusivePhotonSamples;
    double stitchingMinPhotonPt;
};
struct SampleNormalizationConfig {
    double luminosity;
    std::map<std::string, double> crossSections;
};
struct EventWeightConfig {
    std::string pileupFile, pileupCorrection;
    bool applyPrefire;
    std::vector<std::string> disableGeneratorTokens, topPtSampleTokens;
    double topPtA, topPtB, minTopPt;
    int lastCopyStatusBit;
};

struct BranchInput {
    std::string name;
    bool required;
};
using MuonBranchConfig = std::map<std::string, BranchInput>;
using ElectronBranchConfig = std::map<std::string, BranchInput>;
using PhotonBranchConfig = std::map<std::string, BranchInput>;
using JetBranchConfig = std::map<std::string, BranchInput>;
using FatJetBranchConfig = std::map<std::string, BranchInput>;
using METBranchConfig = std::map<std::string, BranchInput>;
using EventBranchConfig = std::map<std::string, BranchInput>;
using GeneratorBranchConfig = std::map<std::string, BranchInput>;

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
    JetSelectionConfig jetSelection;
    JetBranchConfig jetBranches;
    JetCorrectionConfig jetCorrections;
    BTagCorrectionConfig btagCorrections;
    FatJetSelectionConfig fatJetSelection;
    FatJetCorrectionConfig fatJetCorrections;
    TopTagCorrectionConfig topTagCorrections;
    FatJetBranchConfig fatJetBranches;
    METBranchConfig metBranches;
    EventBranchConfig eventBranches;
    GeneratorBranchConfig generatorBranches;
    MassReconstructionConfig massReconstruction;
    EventSelectionConfig eventSelection;
    EventObservablesConfig eventObservables;
    EventFilterConfig eventFilter;
    SampleNormalizationConfig sampleNormalization;
    EventWeightConfig eventWeights;
    static AnalysisConfig load(const std::string& directory, const std::string& era);
};

#endif

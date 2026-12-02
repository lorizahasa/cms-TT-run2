#ifndef NTUPLE_OUTPUT_H
#define NTUPLE_OUTPUT_H

#include "NtupleRecord.h"
#include "EventSelector.h"
#include <memory>
#include <stdexcept>
#include <string>
#include <TTree.h>
class TFile;
class TH1D;
class TH1F;

enum class EventRejection { Overlap = 2, HEM = 3, Luminosity = 4, HighPtPhoton = 5 };
enum class PassedFilter { Overlap = 2, HEM = 3, Luminosity = 4 };

class NtupleOutput {
public:
    NtupleOutput(const std::string& path, bool systematicBranches, bool channelCutflows);
    ~NtupleOutput();
    NtupleOutput(const NtupleOutput&) = delete;
    NtupleOutput& operator=(const NtupleOutput&) = delete;
    NtupleRecord& record() { return record_; }
    void resetEvent(bool inHEM);
    void countInput();
    void reject(EventRejection reason);
    void passFilter(PassedFilter stage);
    void recordPreselection(const EventSelectionResult& selection);
    void fill();
    Long64_t entries() const;
    void finish();
private:
    void requireOpen() const;
    void createBranches();
    void createHistograms();
    template <typename T> void branch(const char* name, T* address) {
        if (!tree_->Branch(name, address)) throw std::runtime_error(std::string("NtupleOutput: cannot create branch ") + name);
    }
    NtupleRecord record_{};
    // The file owns ROOT objects; pointers below are observers, not owners.
    std::unique_ptr<TFile> file_;
    TTree* tree_{nullptr};
    TH1F *counts_{nullptr}, *skim_{nullptr};
    TH1D *cutflow_{nullptr}, *electronCutflow_{nullptr}, *muonCutflow_{nullptr};
    const bool systematicBranches_, channelCutflows_;
    bool finished_{false};
    Long64_t writtenEntries_{0};
};
#endif

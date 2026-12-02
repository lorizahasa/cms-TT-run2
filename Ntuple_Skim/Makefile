
ROOT_I := -I$(shell root-config --incdir)
ROOT_L := $(shell root-config --libs)
CORR_A := $(shell correction config --cflags --ldflags --rpath)
JSON_I := -I$(shell scram tool tag json INCLUDE)
CXX := g++
CXXFLAGS := -std=c++17
BUILD_FLAGS := $(CORR_A) $(ROOT_I) $(JSON_I) -D STANDALONE

# Keep the original build optimization level for the first physics comparison.
OBJECTS := src/EventTree.o src/Selector.o src/EventSelector.o \
           src/AnalysisConfig.o src/MuonBranches.o src/MuonSelector.o src/MuonCorrector.o \
           src/ElectronBranches.o src/ElectronSelector.o src/ElectronCorrector.o \
           src/PhotonBranches.o src/PhotonSelector.o src/PhotonCorrector.o \
           src/JetBranches.o src/JetSelector.o src/JetCorrector.o src/BTagCorrector.o \
           src/FatJetBranches.o src/FatJetSelector.o src/FatJetCorrector.o src/TopTagCorrector.o \
           src/METBranches.o src/METCorrector.o src/MassReconstructor.o \
           src/METzCalculator.o src/TopEventCombinatorics.o \
           src/EventFilter.o src/SampleNormalizer.o src/EventWeighter.o \
           src/OverlapRemove.o src/Utils.o src/EventBranches.o src/GeneratorBranches.o \
           src/NtupleRecord.o src/NtupleOutput.o src/EventObservables.o
LOCAL_HEADERS := $(wildcard interface/*.h)

.PHONY: all clean
all: makeNtuple

src/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) $(BUILD_FLAGS) -MMD -MP -o $@ -c $<

src/%.o: src/%.cc
	$(CXX) $(CXXFLAGS) $(BUILD_FLAGS) -MMD -MP -o $@ -c $<

makeNtuple: $(OBJECTS) makeNtuple.C Makefile $(LOCAL_HEADERS)
	$(CXX) $(CXXFLAGS) $(BUILD_FLAGS) -o $@ makeNtuple.C $(OBJECTS) $(ROOT_L)

-include $(OBJECTS:.o=.d)

clean:
	rm -f makeNtuple makeNtuple.d src/*.o src/*.d

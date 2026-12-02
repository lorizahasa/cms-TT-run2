Object configuration: staged Ntuple SRP restructuring

MuonSelector.json contains selection thresholds, ID codes and requirements.
MuonCorrector.json contains the ROOT file/object references for each era.
ElectronSelector.json contains the prompt/loose thresholds and SC eta gap.
ElectronCorrector.json contains the ID/reconstruction/trigger maps, trigger
pT boundaries and trigger-vertex correction for each era.
PhotonSelector.json contains photon preselection and loose VID settings.
PhotonCorrector.json contains the ID/pixel-seed/electron-veto correction maps
and the veto eta boundary/bin convention.
JetSelector.json contains AK4 quality/kinematic/overlap cuts and era b-tag cuts.
JetCorrector.json contains JME correction references and matching thresholds.
BTagCorrector.json contains SF keys, efficiency groups and pT clamps.
FatJetSelector.json contains AK8 quality/mass/kinematic/overlap/tag cuts.
FatJetCorrector.json contains the existing AK8 smearing references and matching.
TopTagCorrector.json contains the ParticleNet SF input, working point and clamp.
MET pt/phi input names are in the met group of Branches.json.
MassReconstruction.json contains masses, fixed resolutions, jet limits and
the existing neutrino-solver options.
EventSelector.json contains the MET threshold, loose-lepton veto limits and
dilepton Z-mass window. Single-lepton/dilepton mode follows the existing CLI.
EventFilter.json contains ordered overlap/sample rules, inclusive-photon
stitching, HEM boundaries/fraction and certification-file references per era.
SampleNormalizer.json contains luminosities and the existing cross sections.
EventWeighter.json contains pileup inputs, prefire applicability, top-pT
coefficients/sample groups and the existing generator-weight exclusions.
EventObservables.json contains the existing photon-origin cone, pT, ancestor
and excluded-particle settings. Observable calculations have no correction inputs.
Branches.json contains input names grouped by object, event and generator.
C++ retains branch types, selection algorithms and correction calculations.
Official correction inputs in weight/ are not copied into these JSON files.

AnalysisConfig loads and validates the files once at startup. Unknown keys,
unsupported eras, wrong types and missing values are errors. Configured fields
are required; the reader does not invent defaults for missing branches.
Photon gen_part_index is required only in MC and is not bound in data.
AK4 hadron_flavor and gen_jet_index follow the same MC-only rule.
AK8 hadron_flavor and gen_jet_index are also MC-only.
MET pt and phi are required Float_t scalars in both data and MC.
Transverse momentum is in GeV and impact parameters are in cm.

Run from Ntuple_Skim, as required by the existing relative calibration paths.
The default configuration directory is config/. NTUPLE_CONFIG_DIR can select
another directory for controlled studies. Include config/ with any production
package. Do not edit a configuration snapshot used by a saved comparison run.

MuonBranches validates names, types and array counts on each file transition.
It reads nMuon before the payload to protect the existing fixed-size storage.
Its read-only MuonView is passed to MuonSelector. EventTree still owns the old
arrays as a transitional adapter. ElectronBranches follows the same pattern,
checks the input-file schema and reads nElectron before any payload. It also
rejects unexpected extra array dimensions. Event/generator readers follow the
same storage-adapter pattern, as described below.

PhotonBranches uses the same count-before-payload and schema checks. The photon
view exposes a null genPartIndex for data. EventTree retains the existing arrays;
there is no independent second copy of the event payload.

PhotonSelector accepts the selected electron/muon indices and read-only views.
It preserves the MVA WP80 nominal ID, pT >= 20 GeV, abs(eta) <= 1.4442, pixel-seed
rejection, electron veto and delta R >= 0.4. The loose collection independently
requires the existing medium VID H/E, neutral-hadron and photon-isolation bits;
it can overlap the nominal collection. Distance vectors retain the original
photon-major/lepton-index order, including photons failing preselection.

PhotonCorrector returns named total/ID/pixel-seed/electron-veto factors from
owned histograms. ID uses signed eta and the original last-bin low-edge clamp.
The veto maps use bin 1 for abs(eta) < 1.5, otherwise bin 4. Empty bins retain
zero weights, unlike the legacy lepton unity fallback. Up/down shifts retain
the original simultaneous component variations and multiplication order.
Data retain unity total photon weights and empty component-weight vectors.
Photon calibration provenance is the same EgammaUL2016To2018 recommendation
link listed below; file/object names and calibration contents are unchanged.

JetBranches guards the AK4 storage capacity of 200 before payload reads.
JetSelector separately preserves the historical nJet < 200 selection guard:
exactly 200 input jets are readable but none enter this selection. Quality/PU
ID uses pT before smearing; the final 30 GeV threshold uses corrected double
precision pT, before storage rounding. Overlap distances retain all-jet order.
The public skipAk4Ak8Dr switch retains its existing behavior.

JetCorrector owns the JME correction set and applies the existing AK4 JEC/JER
algorithms. JEC still runs before object selection and returns the affected
jet momentum shifts while preserving the legacy Jet_muEF diagnostic.
METCorrector applies their recoil. AK8 still runs before AK4 with the same shared
TRandom3 generator, event/run/luminosity-block seed and draw order. Disabling
AK4 smearing retains the old random-draw behavior. AK8 correction handling is
now in FatJetCorrector; its configured references retain the same input keys.

BTagCorrector owns the detached efficiency maps and correction set. TTbar and
TTGamma samples retain the Top maps; all others, including signal, retain Other.
Both 2016 periods retain the shared 2016 efficiency file. SF/efficiency pT clamps
remain 1000/799 GeV. The event weight remains pData/pMC, with a zero result for
pMC == 0; signed weights are not clipped. Tagging remains a strict score > cut.
The existing DeepB score/DeepJet SF pairing and JME prescriptions are preserved
for the later physics review documented in fixed_bug.txt.

JME/BTV input provenance retained from the original code:
https://gitlab.cern.ch/cms-nanoAOD/jsonpog-integration/-/tree/master/POG/JME
https://twiki.cern.ch/twiki/bin/view/CMS/BtagRecommendation

FatJetBranches checks AK8 schema/count shape at file transitions and guards
capacity 200 before payload reads. FatJetSelector retains pT >= 350 GeV,
abs(eta) <= 2.4, the inclusive 105--210 GeV soft-drop mass window, jet ID >= 1,
year-dependent inclusive ParticleNet score cuts and delta R >= 0.8 from selected
leptons/photons. It uses corrected double precision pT before ROOT-array rounding.
Exactly 200 input AK8 jets remain selectable, unlike the separate AK4 guard.

FatJetCorrector retains scale-factor-before-resolution evaluation, the existing
AK4-based references, matching delta R < 0.2 and three-sigma pT compatibility.
It uses the same generator passed by Selector; AK8 still consumes draws before
AK4. Only pT is changed, as before; mass and soft-drop mass remain untouched.
JetTypes.h contains shared plain views/results, without owning event data.

TopTagCorrector multiplies down/nominal/up SFs over all selected AK8 jets in
their existing order, using signed eta and working point 0p5. Values above
1200 GeV are replaced by 1199 GeV; the exact-1200 boundary exception remains
documented in fixed_bug.txt for the later physics pass. Empty events and data
retain unity weights. Kinematic output values are not clamped for SF evaluation.
The original top-tag input reference is retained here:
https://indico.cern.ch/event/1152827/contributions/4840404/attachments/2428856/4162159/ParticleNet_SFs_ULNanoV9_JMAR_25April2022_PK.pdf

METBranches validates scalar type/shape on input-file transitions and exposes
the current two-value MET state. EventTree retains storage during this staged
extraction. METCorrector adds each eligible jet's old massless four-momentum
and subtracts its corrected one, in the original jet order, using the same
TLorentzVector operations and final Float_t rounding. It preserves the vector
round trip even for an empty shift list. Jet eligibility still comes from
JetCorrector.json, before the object-selection cuts.

There is no separate METCorrector.json: this deterministic propagation adds
no independent settings or calibration inputs. The call remains restricted
to the existing MC JEC-variation path. Nominal/data MET, JER/AK8 handling,
unclustered-energy treatment, ST and neutrino reconstruction are not changed.

MassReconstructor coordinates the existing TopEventCombinatorics and
METzCalculator. Inputs are selected object vectors, MET and aligned jet
resolution/tag arrays; output is a named result with status, assignments,
masses, chi2 and angular observables. Assignment indices refer to the supplied
selected-vector order; inactive indices are -1. ROOT branch names/types stay
in the existing output layer. Float_t result fields preserve old rounding,
including the mass average. Failed fits retain -9 mass/fit sentinels while
the usual transverse mass/available-object angles are still calculated.

Resolved reconstruction retains the first-five AK4 limit; boosted retains
the first-two AK4 limit and tests the existing AK8/photon collections. The
permutation order, b-tag priorities, strict chi2 tie handling and both neutrino
roots are unchanged. Configured resolutions remain 34/24/30/230 GeV for the
hadronic top/W, leptonic top and heavy-mass difference; masses are 172.5/80.4 GeV.
The original resolution reference in TopEventCombinatorics is retained:
https://arxiv.org/pdf/1711.10949.pdf

Three known behaviors are deliberately preserved until the physics pass:
integer storage of the chosen neutrino pz, the common muon-mass hypothesis
in both channels, and one boosted photon-to-top distance using the last
successful resolved assignment. The latter has explicitly named compatibility
members in MassReconstructor; it has not been silently reset or corrected.
See OPEN-R entries in fixed_bug.txt before changing these prescriptions.

MuonCorrector owns detached TH2F/TH2D histograms, closes input calibration files,
and returns named total/ID/isolation/trigger factors for nominal/up/down.
The existing last-bin extrapolation and empty-bin behavior are preserved;
their physics applicability remains a separate calibration question.

ElectronSelector preserves MVA Fall17 V2 Iso WP80 for prompt electrons and
WPL for loose electrons. Track eta determines acceptance; eta+deltaEtaSC
determines the excluded transition gap. Gap endpoints are excluded, while
the pT and acceptance-eta thresholds are inclusive.

ElectronCorrector owns detached TH1/TH2 maps and returns named total, ID,
reconstruction and trigger factors. It uses signed SC eta and preserves the
original last-bin/empty-bin rules. The low/mid/high trigger intervals are
pT <= 120, 120 < pT <= 200 and pT > 200 GeV. For 2017 only, the total weight
also includes 0.991/0.990/0.992 for nominal/down/up; component outputs do not.

Two pre-existing physics questions are deliberately preserved for a separate
change: the ID SF files are cutBasedTight although selection uses MVA WP80;
the trigger variation reads an Up/Down histogram and adds/subtracts its bin
error. identification_working_point records the SF input label, not a new
selection switch. See the open findings in fixed_bug.txt before changing them.

Provenance retained from the original electron setup:
ID/reconstruction and trigger-vertex recommendations:
https://twiki.cern.ch/twiki/bin/view/CMS/EgammaUL2016To2018
The old setup also cites the W-prime trigger-SF study (the custom ElecTriggerSF
files actually used here retain their existing names and contents):
https://indico.cern.ch/event/1146225/contributions/4835158/attachments/2429997/4160813/HLTSFsWprime%20.pdf

Classes throw contextual errors. main catches them and returns failure.
The local/Condor runner propagates failures and validates completed outputs;
see ../README.md and ../condor/README.txt for production commands and reports.
Use fixed_bug.txt for behavior-changing fixes and their measured effects.

EventSelector evaluates channel preselection from already selected objects;
it neither runs object selection nor reads ROOT branches or fills histograms.
Each call returns fresh channel flags and four cumulative cutflow decisions:
Table 9 trigger OR plus nonzero good-PV count, exact tight-lepton multiplicity
(including the same-flavor charge/Z-window test in dilepton mode), the extra
loose/opposite-flavor lepton veto, and MET >= 20 GeV. Single-lepton mode requires
one tight lepton; dilepton mode requires two. Both modes retain the existing
MET and veto tests. The coordinator still processes objects before trigger/PV
selection, preserving jet smearing/RNG order, and owns histogram filling.

Old EventPick nJet/nBJet/nPhoton/nLepton settings, year and title were unused;
they are not carried forward as misleading configuration fields. No jet,
b-tag or photon selection has been added at this preselection stage. Filtering
and event weights are now separate components described below; topology cuts
and ROOT output mapping retain their existing behavior. Pair mass arithmetic,
inclusive mass-window/MET boundaries and nonzero trigger/PV tests are unchanged.
The legacy charge-product > 0 rejection is retained, rather than adding a new
nonzero-charge requirement. Invalid dilepton indices now throw contextual errors.

EventFilter selects overlap rules once for the sample, then delegates to the
unchanged overlap algorithms. Rule order and exact-versus-substring matching
are retained, including samples matching multiple rules. The coordinator keeps
the order overlap -> overlap cutflow bin -> inclusive-photon stitching -> HEM
-> luminosity mask -> JEC/MET -> object processing -> channel preselection.
The inclusive TTGamma stitch still rejects LHE photons at pT >= 100 GeV; it
does not introduce an additional acceptance cut on the dedicated pT samples.

HEM still inspects all input electrons/photons with pT >= 15 GeV and all input
AK4 jets without a new pT/ID requirement, before JEC/object selection. Eta/phi
boundaries are strict. It is enabled only for 2018; affected data at run >=
319077 are vetoed and affected MC receive the same 0.3518 factor. The event
flag still records affected geometry, including data before that run boundary.
The certification reader uses nlohmann instead of Boost, retaining inclusive
lumi intervals and rejection of unknown runs. Malformed files fail at startup.

SampleNormalizer owns full-sample count/sumw reading and normalization. Every
job receives the complete input list, including files outside its assigned
split; no deduplication or selected-event denominator is introduced. Metadata
still come from ROOT hGenEventCount/hGenEventSumw, not the skim normalization
JSON. Cross-section values were exported from the original compiled table
with round-trip precision; signal samples retain their existing 1 pb setting.
The old ReaderLumiSF.h/ReaderLumiMask.h are inactive historical references.

The luminosity factor sigma*L/genEventCount is rounded to Float_t as before.
The generator factor genWeight/(genEventSumw/genEventCount) is rounded separately,
then multiplied by the luminosity factor; HEM multiplication follows. This
order is retained rather than algebraically reassociating sigma*L*genWeight/sumw.
Weight_lumi continues to include generator normalization and HEM. Weight_gen
remains a separate diagnostic branch. PU, object and theory factors retain
their own branches; no extra combined event weight is introduced. Data are
unity, and the exact Test/TestAll/TestFull metadata bypass remains available.

EventWeighter owns pileup evaluation and event-level prefire/top-pT/LHE-scale/
PDF/shower formulas. Prefire is applicable only to 2016Pre/2016Post/2017 MC;
data and 2018 never read the unused prefire values. Generator inputs are only
read for enabled sample groups. Exclusions and top-pT sample classification
are no longer object-selector responsibilities. Top-pT nominal/down remain
unity and up remains the square of the old top-pT factor; no new nominal
top-pT correction has been enabled. Scale/PDF/shower operation order and Float_t
rounding remain unchanged. The empty-PDF and fifth-shower-slot behaviors are
explicitly preserved and logged under OPEN-W in fixed_bug.txt.

Normalization and weight errors now have component/sample/file context and
propagate to main's nonzero exit. Calculation view checks and the generator
reader's pre-read count guards protect their respective boundaries. ROOT schema
and downstream usage of the separate stored weights have not been changed.

EventBranches owns binding/schema checks for run/event/luminosity block,
Table 9 trigger ORs, good-PV count, rho, pileup and prefire inputs. EventView
returns typed values without owning event storage. PU is read only for MC;
prefire is required only when enabled by EventWeighter's era configuration
(2016Pre/2016Post/2017 MC). Data and 2018 expose inactive prefire as unity,
without querying a missing branch. These values are not replacements for
missing inputs in a mode where the correction is active: that is an error.

GeneratorBranches owns MC generator weight, LHE particles, generator particles,
AK4/AK8 generator jets and scale/PDF/shower inputs. EventTree retains the same
fixed arrays, without a second payload copy. GeneratorParticleView and
LHEParticleView expose read-only particle inputs; weightInput supplies the
existing EventWeighter view. Data expose empty/null generator views and unity
generator weight, without reading simulation branches.

Particle and generator-jet groups remain MC inputs. LHE particles are required
only for the inclusive-photon stitch. Theory arrays are required only for
sample groups whose theory weights are enabled. Top-pT views follow the same
existing sample classification. Disabled groups remain absent from the view;
the reader does not invent a physics correction when a required group is missing.
An unused MC branch may be absent without a ROOT missing-branch warning.

BranchReaderChecks shares scalar/array schema validation between these two
readers. It checks leaf type, a single exact scalar or counted-array shape,
the expected counter and branch entry completeness at each file transition.
All seven enabled generator counts are read and checked against the original
400-slot capacities before any array payload. Empty collections and exactly
400 entries remain valid; overflow aborts the job rather than dropping events.
Mother indices must be -1 or refer to an existing particle, and ancestry must
be acyclic. This is structural validation, with no status/parentage physics cut.
EventTree now reports failed payload reads and returns ROOT's byte count from
GetEntry, instead of the unrelated total number of tree entries.

Legacy PSWeight[4] backing storage is deliberately not reset or synthesized
when nPSWeight == 4. Its physics correction remains OPEN-W02. EventObservables
now owns photon classification and checks its match/ancestry indices, as
described below; the generator readers retain the original algorithms.

NtupleRecord is plain storage for the 179 possible output fields and their
original types/defaults. Its C++ member names do not define the ROOT interface:
NtupleOutput retains the exact legacy branch strings and their order. Reset
clears vectors without discarding their capacity, restores old sentinels/unity
weights, and resetEvent explicitly supplies the current HEM flag afterward.
Unused unbranched fields, VID helpers, charge bookkeeping and the unbranched
Jet_genJetIdx copy are no longer output responsibilities.

NtupleOutput owns the ROOT file/tree, record, bookkeeping histograms, branch
creation, filling and explicit successful finalization. ROOT objects belong to
the file, and the record outlives their branch addresses. The writer cannot be
copied or moved. It preserves the systematic-branch switch, optional channel
cutflows, histogram classes/binning/labels/Sumw2 settings and write order.
Errors in opening/filling/writing/closing the output propagate to main. Closing
resources on an exception does not mark a job as successfully finalized.

EventObservables fills the plain record from selected object views, without
ROOT file/tree access or evaluating correction factors. It calculates HT/ST,
dilepton/diphoton/lepton-photon quantities, object output kinematics, photon
origin labels and the four-vectors needed by MassReconstructor. Working vectors
reuse capacity between events. The coordinator keeps correction evaluation,
normalization and reconstruction calls; the record only maps their results.
Photon-origin matching retains the same five underlying labels, with fake and
pileup photons combined in the existing hadronic-fake output branch. Invalid
selected/matching indices and unaligned jet metadata fail explicitly.

Two known behaviors are retained: HT sums the first N input jet pT values,
where N is the selected-jet count; diagnostic events with no selected lepton
can reuse the last lepton four-vector. They are logged under OPEN-O for the
later physics pass. Lepton loop order, mass/ST arithmetic, Float_t rounding,
photon classification and failed-reconstruction sentinels remain unchanged.
The local/Condor workflow is maintained separately from the output classes;
see ../README.md for the common runner and frozen production packaging.

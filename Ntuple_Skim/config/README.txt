Lepton configuration: staged Ntuple SRP restructuring

MuonSelector.json contains selection thresholds, ID codes and requirements.
MuonCorrector.json contains the ROOT file/object references for each era.
ElectronSelector.json contains the prompt/loose thresholds and SC eta gap.
ElectronCorrector.json contains the ID/reconstruction/trigger maps, trigger
pT boundaries and trigger-vertex correction for each era.
Branches.json contains the required muon/electron input names, grouped by object.
C++ retains branch types, selection algorithms and correction calculations.
Official correction inputs in weight/ are not copied into these JSON files.

AnalysisConfig loads and validates the files once at startup. Unknown keys,
unsupported eras, wrong types and missing values are errors. Current lepton
branches are required; the reader does not invent defaults for missing fields.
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
rejects unexpected extra array dimensions. Other object readers are not refactored.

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
Other legacy error paths and the Condor workflow still need their own updates.
Use fixed_bug.txt for behavior-changing fixes and their measured effects.

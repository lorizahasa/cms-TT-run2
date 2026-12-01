Object configuration: staged Ntuple SRP restructuring

MuonSelector.json contains selection thresholds, ID codes and requirements.
MuonCorrector.json contains the ROOT file/object references for each era.
ElectronSelector.json contains the prompt/loose thresholds and SC eta gap.
ElectronCorrector.json contains the ID/reconstruction/trigger maps, trigger
pT boundaries and trigger-vertex correction for each era.
PhotonSelector.json contains photon preselection and loose VID settings.
PhotonCorrector.json contains the ID/pixel-seed/electron-veto correction maps
and the veto eta boundary/bin convention.
Branches.json contains the required muon/electron/photon names, grouped by object.
C++ retains branch types, selection algorithms and correction calculations.
Official correction inputs in weight/ are not copied into these JSON files.

AnalysisConfig loads and validates the files once at startup. Unknown keys,
unsupported eras, wrong types and missing values are errors. Configured fields
are required; the reader does not invent defaults for missing branches.
Photon gen_part_index is required only in MC and is not bound in data.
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
rejects unexpected extra array dimensions. Jet and generator-particle readers
still use their legacy implementation.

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

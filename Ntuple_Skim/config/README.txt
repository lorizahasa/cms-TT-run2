Muon configuration: first stage of the Ntuple SRP restructuring

MuonSelector.json contains selection thresholds, ID codes and requirements.
MuonCorrector.json contains the ROOT file/object references for each era.
Branches.json contains the required muon input names, grouped by object.
C++ retains branch types, selection algorithms and correction calculations.
Official correction inputs in weight/ are not copied into these JSON files.

AnalysisConfig loads and validates the files once at startup. Unknown keys,
unsupported eras, wrong types and missing values are errors. Current muon
branches are required; the reader does not invent defaults for missing fields.
Transverse momentum is in GeV and impact parameters are in cm.

Run from Ntuple_Skim, as required by the existing relative calibration paths.
The default configuration directory is config/. NTUPLE_CONFIG_DIR can select
another directory for controlled studies. Include config/ with any production
package. Do not edit a configuration snapshot used by a saved comparison run.

MuonBranches validates names, types and array counts on each file transition.
It reads nMuon before the payload to protect the existing fixed-size storage.
Its read-only MuonView is passed to MuonSelector. EventTree still owns the old
arrays as a transitional adapter; the other object readers are not refactored.

MuonCorrector owns detached TH2F/TH2D histograms, closes input calibration files,
and returns named total/ID/isolation/trigger factors for nominal/up/down.
The existing last-bin extrapolation and empty-bin behavior are preserved;
their physics applicability remains a separate calibration question.

Classes throw contextual errors. main catches them and returns failure.
Old non-muon error paths and the Condor workflow still need their own updates.
Use fixed_bug.txt for behavior-changing fixes and their measured effects.

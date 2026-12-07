# Running AcquRoot and AcquMC 

## AcquMC

../acqu/build/bin/AcquMC data.AcquMC/MCinput_......dat

The input file contains information about the reaction that will be generated. 

## AcquROOT 

Configuration chain: `../build/AcquROOT data/Offline-CBTagg.dat`

Run this command from `acqu_user/`; the relative `data/`, `root/`, `log/`, and
`output/` paths below are interpreted relative to that working directory.

```bash
cd /home/ostrick/A2/acqu/acqu_user
../build/AcquROOT data/Offline-CBTagg.dat
```

The command-line parser defaults to **online mode** unless `--offline` or
`--rootfile` is present.  Thus, despite the master file's `Offline` name, this
exact command reads offline raw files through a local `TA2DataServer`; it does
not use AcquROOT's ROOT-tree `OfflineLoop()`.  Do not add `--offline` expecting
equivalent behaviour: that mode expects `Tree-File:` input, which this master
file does not define.

The active configuration hierarchy is:

```text
data/Offline-CBTagg.dat
├── Analysis: TA2UserAnalysis
├── ServerSetup: data/Server-CBTagg.dat
│   └── TA2DataServer
│       └── one File/Mk2 input stream
│           └── /rundata/2025-07_He/CBTagg_32331.dat.xz
│               ... CBTagg_32339.dat.xz (nine runs in order)
└── AnalysisSetup: data/Analysis-CBTagg-Goat.dat
    ├── multihit raw-channel decoding
    ├── rate monitor: data/monitor/Rate-CBTaggTAPS.dat
    ├── trigger patterns: data/monitor/Trig-Pattern.dat
    ├── apparatus TAGG: TA2Tagger
    │   └── data/Apparatus-Tagger855.dat
    │       └── detector FPD: TA2Ladder
    │           └── data/FPD_855_new.dat
    ├── apparatus CB: TA2CentralApparatus
    │   └── data/Apparatus-CentApp.dat
    │       ├── detector NaI: TA2CalArray
    │       │   └── data/Detector-NaI.dat
    │       ├── detector PID: TA2PlasticPID
    │       │   └── data/Detector-PID.dat
    │       └── detector CylMWPC: TA2CylMwpc
    │           └── data/AR-Analysis-CB-MWPC-2018.dat
    ├── apparatus BeamPolMon: TA2BeamPolMon
    │   └── data/Apparatus-BeamPolMon.dat
    │       └── detector PairSpec: TA2PairSpec
    │           └── data/Detector-PairSpec.dat
    └── physics Phys: TA2GoAT
        └── data/Physics-GoAT.dat
```

### Meaning of each stage

- `Offline-CBTagg.dat` is the AcquROOT master setup.  It selects raw-data
  processing, the `TA2UserAnalysis` factory, server and analysis setup files,
  raw event branch sizes (relevant to saved/ROOT-formatted raw events), and
  `./output` as the general ROOT-output directory.  `BatchDir: ./log` only
  takes effect with `--batch`.
- `Server-CBTagg.dat` creates one local-file Mk2 stream with 524288-byte
  records, 32 buffers, no byte swap, and event marker ID 400.  The active input
  is run 32331 through 32339 from `/rundata/2025-07_He/`.  `0 0` after each
  filename means process the complete file.  Although the master configuration
  is called "Offline", this server is active for the exact command above.
- `Analysis-CBTagg-Goat.dat` defines multihit TDC/SADC decoding, monitoring,
  the apparatus object graph, apparatus-level reconstruction, and the GoAT
  physics/output stage.  `Initialise:` finalises the object graph after all
  apparatus and physics objects have been declared.
- `Rate-CBTaggTAPS.dat` derives 38 rate quantities from scaler channels.
  Some names retain `TAPS`, although the TAPS apparatus itself is disabled.
- `Trig-Pattern.dat` decodes four bit patterns: `Trigger`, `Multiplicity`,
  `MAMIHelicity`, and `TaggHelicity`.
- `Apparatus-Tagger855.dat` models the 855 MeV tagger magnet and constructs
  its 328-channel focal-plane ladder.  `FPD_855_new.dat` maps raw ADC/TDC
  channels to tagger elements, calibrates their times and photon energies,
  and defines prompt/random timing windows.
- `Apparatus-CentApp.dat` reconstructs the central detector from the 720-crystal
  NaI calorimeter, 24-element plastic PID, and two cylindrical MWPCs.  Their
  child files contain channel mappings, calibrations, geometry, NaI neighbour
  tables for clustering, and MWPC layer/intersection parameters.  The central
  apparatus then combines calorimeter clusters, PID hits, and MWPC tracks into
  reconstructed particles and vertices.
- `Apparatus-BeamPolMon.dat` constructs the pair-spectrometer scaler monitor.
  It does not reconstruct a calorimeter; its `PairSpec` child supplies open,
  prompt-gated, and delayed-gated scaler arrays.
- `Physics-GoAT.dat` enables `TA2GoAT`, writes per-run analysis ROOT files under
  `./output`, uses the basename prefix `Acqu`, and decodes beam helicity from
  ADC/bit-pattern index 7 with pattern `H I H L`.  CaLib database corrections
  are disabled in this configuration, so the static detector-file
  calibrations are used.

### Event and output flow

```text
compressed Mk2 raw run
  -> TA2DataServer record stream
  -> TAcquRoot raw ADC/scaler/event decoding
  -> multihit decoding and monitor/bit-pattern handling
  -> TAGG + CB(NaI, PID, MWPC) + BeamPolMon reconstruction
  -> TA2GoAT event collection and helicity decoding
  -> output/Acqu_<header-input-name>.root
```

GoAT constructs one output file when the analysis is initialised, using the
input name stored in the first raw-file header: it removes any path, replaces
`.dat` with `.root`, and prepends `Acqu_`.  With the expected header name this
is `output/Acqu_CBTagg_32331.root`; verify it from the startup message `Root
file saved to ...`, because the name comes from the embedded Mk2 header rather
than directly from `Server-CBTagg.dat`.  The same GoAT file receives events
from all nine configured input runs; GoAT does not implement a per-input-file
reopen here.  It creates `tracks`, `tagger`, `trigger`, `setupParameters`,
`vertex`, `scalers`, and `pairSpec` trees when the corresponding data are
available.  `linPol`, `moeller`, `mcTruth`, and TAPS-dependent content are
absent here.  The optional `detectorHits` tree is also absent because no active
detector file enables `DetectorHits:`.

The analysis executes `root/macros/PeriodMacro.C::PeriodMacro()` every 100000
events.  There is a verified configuration/code mismatch in the three active
`Finish:` lines: `TA2DataManager` stores only one `fFinishCmd`, so each line
overwrites the previous command.  All three macro files are loaded, but only
the last procedure, `FinishWorker.C::Finish()`, is called.  Consequently
`FinishBatch()` and `dumpLadder()` are not executed.  `FinishWorker.C` formerly
called `gSystem->Exit(0)` at this point, which terminated the process before
`TA2DataManager::Finish()` could recurse into its children.  That exit has been
removed: the macro now returns normally, allowing `TA2GoAT::Finish()` to write
its trees and explicitly close the GoAT ROOT file.  The overwritten finish
commands remain a configuration/code mismatch; three `Finish:` lines still do
not implement intended three-step finish behaviour.


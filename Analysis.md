# AcquRoot workspace notes

This file documents the AcquRoot job most recently run from `acqu_user/`. It is
intended as a map for future agents: verify the `acqu_user/data` symlink and the
active `TreeFile:` before assuming that these exact files are still selected.

## Active run at the time of inspection

- Working directory: `acqu_user/`
- Executable: `../build/bin/AcquRoot`
- Effective invocation: `../build/bin/AcquRoot --batch data/MC-CBTaggTAPS.dat`
- `data` is a symlink to `data.2025`.
- Processing mode: offline `MC`; input tree name: `h12`.
- Input: `/home/ostrick/A2/Simulation/Geant-Out/Geant-4He-pi0A2copy1.root`
- Output directory: `/home/ostrick/A2/Simulation/AcquROOT-Out/`, also reachable
  through the `acqu_user/output` symlink.
- Event output: `Acqu_Geant-4He-pi0A2copy1.root` (about 240 MB).
- Histogram output: `ARHist_Geant-4He-pi0A2copy1.root` (about 0.9 MB).
- Input and current main output trees contain 1,971,584 events.
- Logs: `acqu_user/AcquRoot.log` contains input/branch setup;
  `acqu_user/Analysis.log` contains analysis-class setup and warnings.

The output name comes from `Physics-GoAT.dat`: `RootTree-File-Name: Acqu` plus
the input basename. `FinishBatch.C` similarly prefixes the input basename with
`ARHist`. In batch mode `BatchDir`/`Directory` override the relative
`RootTree-Output-Folder`.

## Configuration chain

```text
MC-CBTaggTAPS.dat
`-- Analysis-MC.dat                 (TA2UserAnalysis)
    |-- Apparatus-Tagger855.dat     (TAGG / TA2Tagger)
    |   `-- FPD_855_new.dat         (FPD / TA2Ladder)
    |-- Apparatus-CentApp.dat       (CB / TA2CentralApparatus)
    |   |-- Detector-NaI.dat        (NaI / TA2CalArray)
    |   |-- Detector-PID.dat        (PID / TA2PlasticPID)
    |   `-- AR-Analysis-CB-MWPC-2018.dat (CylMWPC / TA2CylMwpc)
    `-- Physics-GoAT.dat            (Phys / TA2GoAT)
```

TAPS is present in the filename but its `Apparatus:` line in `Analysis-MC.dat`
is commented out. The current job therefore reconstructs the tagger and central
apparatus only. CaLib database overrides are also commented out, so calibration
comes from the local detector files.

## Top-level input parameters

`MC-CBTaggTAPS.dat` controls ROOT input and the analysis class:

- `Name: h12 32 MC`: read tree `h12`, allocate 32 configured branch buffers,
  and use MC processing. MC mode implies offline operation.
- `Branch: name bytes`: bind that named ROOT branch to a byte buffer. Buffers
  are indexed according to `acqu_core/AcquRoot/src/MCBranchID.h`; ROOT branch
  lookup itself is by name, so physical order in the file is unimportant.
- `TreeFile`: input ROOT path.
- `BatchDir` and `Directory`: log/histogram and ROOT-output destination.
- `SetADC: 40000 640 12`: manually declare 40,000 ADC indices, 640 scalers,
  and 12-bit ADC data because a Geant tree has no Acqu hardware header.
- `Analysis: TA2UserAnalysis` and `AnalysisSetup: Analysis-MC.dat`: select the
  analysis driver and its configuration.

Configured input branch meanings (buffer sizes are capacities, not event
lengths):

| Branches | Meaning |
| --- | --- |
| `npart`, `idpart` | generated-particle count and particle IDs |
| `dircos`, `plab`, `elab` | particle direction cosines, momentum, and total/lab energy |
| `vertex`, `beam` | generated vertex (3 floats) and five-value beam record |
| `nhits`, `icryst`, `ecryst`, `tcryst` | CB crystal-hit count, crystal indices, deposited energies, and times |
| `enai`, `etot`, `eleak` | summed NaI energy, total deposited energy, and leakage energy |
| `vhits`, `iveto`, `eveto`, `tveto` | PID/veto-hit count, element indices, energies, and times |
| `ntaps`, `ictaps`, `ectapsl`, `ectapfs`, `tctaps` | TAPS count/index, long/short-gate energy, and time |
| `nvtaps`, `ivtaps`, `evtaps` | TAPS veto count/index/energy |
| `nmwpc`, `imwpc`, `mposx/y/z`, `emwpc` | MWPC hit count/index, position, and energy |

The source `h12` tree has 49 branches. Besides the configured historical set it
contains `klab`, particle-origin fields (`pcryst`, `pctaps`, `pveto`,
`pvtaps`), and He3/TPC/pi0 hit fields. These extras are currently unbound and
ignored. In particular, `TA2GoAT` creates its `mcTruth` tree only when `npart`,
`plab`, `beam`, `klab`, `dircos`, and `vertex` are all configured. Since `klab`
is omitted here, this output has no `mcTruth` tree.

The input file's `A2Geant4 Metadata` says it was produced with A2Geant4 0.3.1,
CB/PID/MWPC enabled, TAPS disabled, a 5 cm liquid-He4 target, and 1,971,584
tracked events. Energies are conventionally MeV, times ns, positions mm, and
the GoAT output angles are degrees.

## Analysis and detector parameters

`Analysis-MC.dat`:

- `MultiADC` declares multihit channel ranges and multiplicities. These entries
  make experimental detector configurations usable with MC: tagger/CATCH TDC
  ranges, 3-sum iSADC ranges, MWPC TDCs, and Moeller pseudo-ADC channels.
- `Apparatus` constructs TAGG and CB; the TAPS line is disabled.
- `Reconstruct-Analysis` enables apparatus reconstruction.
- `Physics-Analysis: Phys TA2GoAT Physics-GoAT.dat` enables the high-level
  output writer.
- `Period: 10000 ... PeriodMacro()` runs a progress macro every 10,000 events.
- `Finish: ... FinishBatch()` saves all registered display histograms after the
  full run.

Tagger (`Apparatus-Tagger855.dat`, `FPD_855_new.dat`):

- `Magnet: 1.022653 855.0` supplies field/NMR calibration and an 855 MeV beam.
- The focal-plane detector has 328 elements, time and position information,
  128-hit multihit capacity, prompt window -40 to 40 ns, and random window
  -200 to -100 ns.
- Each `Element:` line maps a TDC/scaler channel and supplies time limits,
  offset, gain, electron energy calibration, and energy width.

Central apparatus (`Apparatus-CentApp.dat`):

- `ParticleID: 64` allocates the particle-ID table.
- `AngleLimits: 20 50 15 60 50` are angular matching tolerances for the listed
  MWPC/NaI/PID correlations, in degrees. `TA2CentralApparatus` converts them to
  radians internally despite the stale configuration-file comment.
- `TrackLimits: 10 70 500 -500` sets maximum tracks, maximum pseudo-vertex
  radius, and z limits.

NaI (`Detector-NaI.dat`):

- `Size: 720 1 1 1`: 720 crystals with energy, time, and position enabled.
- `Energy-Scale: 1.09`: global reconstructed-energy multiplier.
- MC smearing: `Energy-Resolution: 0.04 0.750 1`, `Time-Resolution: 3.0 1`,
  `Theta-Resolution: 5`, and `Phi-Resolution: 2.0`.
- `Max-Cluster: 32 15`: at most 32 clusters, with a 15 MeV seed/cluster
  threshold. `Next-Neighbour` lines encode the 720-crystal adjacency graph.
- `Data-Cut ... CutCluster` defines the named cluster cut used by the
  `.CutCluster` angular histogram.
- `Element:` lines map ADC/TDC channels and provide low/high cuts, pedestal,
  energy gain, time offset/gain, and crystal coordinates.

PID (`Detector-PID.dat`): 24 elements with energy/time/position enabled. Its
`Element:` fields are ADC number, energy limits, pedestal and MeV/channel, TDC
number, time limits, offset and ns/channel, then radius/theta/phi.

MWPC (`AR-Analysis-CB-MWPC-2018.dat`): 860 logical elements in six layers and
two chambers. Chamber 1 has wire/strip layers 0 and 3; chamber 2 has layers
1, 2, 4, and 5. The wire layers have 232/296 channels and the four strip layers
69/77/89/97. `Chamber-Parameter`, `Cyl-Wire`, `Cyl-Strip`, and `Intersection`
control geometry, cluster matching, tracking, and vertex reconstruction.

GoAT (`Physics-GoAT.dat`):

- `Reconstruct` enables its event processing.
- `RootTree-Output-Folder` and `RootTree-File-Name` control tree naming.
- `Beam-Helicity: 7 H I H L` reads ADC 7; each following symbol describes a
  bit as required high/low or inhibit. This is meaningful for data, but causes
  the current MC warning noted below.
- `Save-Tagged-Energy` is disabled. Photon energies are therefore not stored in
  the per-event `tagger` tree; use `setupParameters/TaggerPhotonEnergy` indexed
  by `taggedChannel`, or enable the option.
- A `Display` line has the form `1D variable nbins low high [index]`, or `2D`
  followed by two such variable specifications. `-1` means all elements of a
  multi-valued variable. AcquRoot names 2D spectra as `Y_v_X`.

## Event ROOT output

`Acqu_Geant-4He-pi0A2copy1.root` contains the following current-cycle trees:

- `tracks` (1,971,584 entries, 21 branches):
  - `nTracks`; per-track `clusterEnergy`, `theta`, `phi`, `time`, `clusterSize`,
    `centralCrystal`, `centralVeto`, and detector membership bit mask
    `detectors`.
  - Per-track charged-detector response: `vetoEnergy`, `MWPC0Energy`, and
    `MWPC1Energy`.
  - Reconstructed `pseudoVertexX/Y/Z` and MWPC intersection positions
    `MWPC0PosX/Y/Z`, `MWPC1PosX/Y/Z`.
  - Missing values are normalized by GoAT: energies/times become zero and
    missing central detector indices become -1. Angles are degrees.
- `tagger` (1,971,584 entries): `nTagged`, `taggedChannel[nTagged]`, and
  `taggedTime[nTagged]`. There is no `taggedEnergy` because its option is off.
- `trigger` (1,971,584 entries): reconstructed CB `energySum`, trigger
  `multiplicity`, decoded `helicity`, error arrays (`nErrors`, module ID/index,
  code), and trigger-pattern arrays. MC multiplicity is a rough software model:
  a 45-sector CB count with a 5 MeV discriminator.
- `vertex` (1,971,584 entries): `nVertex` and `vertexX/Y/Z[nVertex]` for
  reconstructed multi-track vertices.
- `setupParameters` (one entry, 29 branches): a reproducibility snapshot of
  tagger, NaI, and PID channel counts, thresholds, gains, offsets, tagger
  electron/photon energies, widths, PID phi values, and clustering settings.
  Observed scalar values are `nTagger=328`, `nNaI=720`, `nPID=24`,
  `NaIMaxClusters=32`, `NaIClusterThr=15`, and `NaIGlobalScale=1.09`.

There are also diagnostic directories in this file:

- `CheckCB`: six dE-E and PID/NaI phi-correlation histograms, inclusive,
  exactly-one-PID, and pi0-selected variants.
- `CheckTAPS`: four TAPS/Veto dE-E and phi histograms; all empty because TAPS
  is disabled.
- `CheckHitPatterns`: event-number versus detector-channel stability plots.
  CB and PID hit plots are populated; raw ADC/TDC and TAPS/Veto plots are empty
  because `RawHits`/`DetectorHits` or those apparatuses are disabled.

The file has two `tracks` key cycles because the tree was autosaved before its
final write. Always retrieve `tracks` without an explicit cycle to get the
current cycle (`tracks;8`, 1,971,584 entries), not backup `tracks;7`.

## Histogram ROOT output

`ARHist_Geant-4He-pi0A2copy1.root` contains 166 top-level spectra: 124 1D and
42 2D. They group by prefix as follows: FPD 14, TAGG 1, NaI 24, PID 6, CylMWPC
83, CB 22, and Phys 16.

Histogram naming and interpretation:

- `FPD_*`: tagger focal-plane hit multiplicities, channel occupancy, prompt and
  random timing, electron energy, scalers, doubles, and channel-versus-time.
  MC has prompt hits but no random or scaler entries.
- `TAGG_Nhit`: reconstructed tagger-hit multiplicity per event.
- `NaI_*`: CB crystal multiplicity/occupancy, total and per-hit energy/time,
  cluster energy/size, cluster angular maps, cut-selected angular maps, and
  channel-versus-energy/time. `ClustersAll/Energy/Single_*` are specialized CB
  display maps and are empty in this run.
- `PID_*`: PID multiplicity/occupancy, summed energy, time, and channel versus
  energy/time.
- `CylMWPC_*`: total and per-layer hits; cluster center/length/start/count;
  wire-strip intersections and residuals; tracks and intersection residuals;
  pseudo-vertices; two-track vertices; and track-distance/energy diagnostics.
- `CB_*`: combined central-apparatus multiplicities, charged/neutral track
  counts, MWPC-NaI/PID angular matching, NaI-versus-PID dE-E, track angles,
  pseudo-vertices, and reconstructed vertices.
- `Phys_*`: the compact GoAT overview configured in `Physics-GoAT.dat`:
  particle multiplicity, cluster energy, theta/phi/time, tagger multiplicity,
  energy/channel/time, veto and two MWPC energies, vertex coordinates, and
  trigger energy sum.

Histogram `entries` count calls to `Fill`, while `integral` counts only content
inside the configured axis range; discrepancies indicate underflow/overflow,
not necessarily lost events. Multiplicity histograms are normally filled once
per event; hit/track spectra are filled once per object.

## Known warnings and caveats from this run

- `FPD_855_new.dat` requests `Doubles` and a `TimeOR`-versus-`Doubles` plot,
  but `TA2Ladder` reports `Doubles` as an unknown variable. `FPD_NDoubles` is
  valid; do not assume the missing `Doubles` plots were produced.
- NaI and PID request raw ADC/TDC multiplicity/hit variables while `RawHits:` is
  commented out. The corresponding `Display` lines produce unknown-variable
  warnings and no histograms.
- MWPC reports null variables for two requested `TrackTheta`/`TrackPhi` loads,
  although other MWPC and CB track histograms are present. Treat those warnings
  as configuration/API mismatches when changing the display list.
- Every event in `trigger` currently has `nErrors=1`, `errorCode=9`, module ID
  and index zero. Code 9 is emitted when a configured helicity inhibit bit is
  set. For MC, ADC 7 does not carry meaningful beam-helicity data; disable
  `Beam-Helicity` for MC or explicitly ignore code 9 in downstream work.
- No `detectorHits` tree is written because all active detector files have
  `DetectorHits:` commented out. No `mcTruth` tree is written because `klab` is
  not bound. No scaler/LinPol/PairSpec/Moeller trees are expected in MC mode.
- Do not infer detector activation from filenames. Read uncommented
  `Apparatus:` and `Detector:` lines.

## Useful inspection commands

ROOT is installed outside `PATH` in this environment. Load both ROOT and the
local display dictionary when reading histogram files containing `TH2CB`:

```bash
env LD_LIBRARY_PATH=/home/ostrick/A2/acqu/build/lib:/opt/root_install/lib \
  /opt/root_install/bin/root -l \
  /home/ostrick/A2/Simulation/AcquROOT-Out/Acqu_Geant-4He-pi0A2copy1.root
```

Inside ROOT, run `gSystem->Load("liba2display")` before deserializing `TH2CB`.
Useful commands are `file->ls()`, `tree->Print()`, `tree->Scan(...)`, and
`hist->GetEntries()`. The bundled `rootls` currently fails unless ROOT's Python
module path is configured, so the ROOT CLI is the reliable inspector.

When editing active configuration, work through `acqu_user/data` only after
checking `readlink -f acqu_user/data`; archived campaign directories are
historical references, not part of this run.

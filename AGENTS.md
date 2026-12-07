# AGENTS.md

## Project overview
The project contains tools to analyse raw data taken by the A2 collaboration at the tagged photon facility of the Mainz Microtron.
Typically the energy of bremsstrahlungs photons are measured by detection the post-bremsstrahlungs electron in a dipole spectrometer (tagger).
The photons hit different experiment specific targets.
The main detector is an electromagnetic calorimeter (Crystal Ball) consisting of NaI crystals. Electromagnetic showers of scattered photons are reconstructed. In addition, charged particles are detected  in a cylindrical wire-chamber and a barred of thin plastic scintillators (PID).
The forward direction is covered by BaF2(PbW0) detectors with thin scintillators in front of them (TAPS). This detector is currently not used.

The project contains:
- acqu_core/ contains the main code that contains general things which are not unique to a special analysis project 

acqu_core/
├── AcquDAQ : DAQ software, not used in this context
│   ├── data
│   ├── macros
│   ├── src
│   └── vme
├── AcquMC: simple event generator that produced input for a2geant4
│   ├── macros
│   └── src
├── AcquRoot : the most important part in this project. Reads experimental raw data, does some basic reconstruction and writes results into ROOT files
│   ├── macros
│   └── src
├── ezcaRoot
│   └── src
└── scripts
 
 - acqu_user/ contains the files and code that are modified for each experiment and analysis project 

acqu_user/
├── AcquMC-Output -> Link to write AcquMC Output
├── data -> data.2025
├── data.2025
├── data.2026
├── data.AcquMC
├── data.TaggEff
├── data.TPC
├── includes
├── log
├── output -> Link to write AcquROOT output
└── root
    ├── macros
    ├── src
    └── src-mc



- Calib/ Tools to perform energy and time calibrations as well as alignment


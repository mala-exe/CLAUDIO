# VELVET

VST3 synth for FL Studio, built by GitHub Actions (`.github/workflows/build.yml`).

Status: phase 1 (skeleton) done; UI for PLAY, SOUNDS and EDIT in place with the 160 factory sounds loadable.
Engine tests: `g++ -O2 -std=c++17 -ISource Tests/test_engine.cpp -o t && ./t`.
Factory sounds table: `Presets/sounds.txt` -> `python3 Tools/gen_presets.py`.
Fonts: Bitter and DM Sans, SIL OFL (licences in `Assets/fonts`).

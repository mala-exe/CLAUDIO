# VOCAL AI (working name)

Vocal effect VST3 for FL Studio (Windows): analyzes the voice, lists problems, fixes them, runs spoken commands.
Status: **phase 1 of 6** - interface only. Audio passes through unchanged.

## Install (Windows)
1. Open the latest run in GitHub > Actions and download the artifact `VOCALAI-VST3`.
2. Copy `VOCAL AI.vst3` to `C:\Program Files\Common Files\VST3`.
3. In FL Studio rescan plugins (Options > Manage plugins > Find installed plugins).

## What works now
- Layout 920x620 as the approved mockup, embedded fonts, real IN/OUT meters.
- All module parameters exist (host automation, saved in the FL project), presets, A/B, Undo, host Bypass.
- Pass-through is bit-exact for block sizes 1, 64, 480, 3000 (tested).

## Placeholders (not real yet)
- Waveform, Analyze, TO FIX list and the detected key are **demo data**. Real analysis: phase 3.
- TALK shows its states only. Voice commands: phase 5.
- No effect processing yet: phase 2 (engine), phase 4 (TUNE).

## Build / test locally (Linux, for the offscreen tool)
```
cmake -S . -B build -G Ninja -DVOCALAI_BUILD_TOOLS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target VocalAIShot
xvfb-run -a build/VocalAIShot_artefacts/Release/VocalAIShot out/   # self-test + screenshots
```

## Licenses
- JUCE 8.0.4: AGPLv3 or commercial. Distributing this plugin with the free JUCE license means releasing the source under AGPLv3. To be decided before any distribution.
- Instrument Sans, IBM Plex Mono: SIL OFL 1.1 (see `assets/fonts/`).

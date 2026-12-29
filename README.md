# Rastamanchik

A reggae/dub-inspired virtual instrument with a dark roots-and-gold interface, synthesized basses and leads, and 228 generated patch variations. Built by **screamsouljah & sinnydreamboy**.

## Features

- VST3 instrument and standalone target (JUCE 8)
- Two detuned oscillators, sub oscillator, low-pass filter, resonance and saturation
- Attack, decay, sustain and release controls
- 228 named patch slots; patches are generated from deterministic parameter variations
- Chorus, dub delay and reverb controls, all set to zero/off in factory patch defaults
- No bundled audio samples

## Build on GitHub Actions (Windows)

You do not need CMake or a C++ compiler installed locally. The workflow at `.github/workflows/build.yml` uses a GitHub-hosted Windows runner, fetches JUCE 8.0.8, and builds the VST3 and Standalone targets.

1. Upload the complete contents of this folder to a GitHub repository, keeping the `.github/workflows/build.yml` path intact.
2. In the repository, open **Actions** and enable workflows if GitHub asks.
3. Open **Build Rastamanchik**. It runs automatically after a push; to start it manually, choose **Run workflow**.
4. Open the completed run and download the `Rastamanchik-VST3-Windows` artifact. The separate Standalone build is in `Rastamanchik-Standalone-Windows`.

A green check means the workflow completed successfully. It does not certify compatibility with every DAW; test the downloaded VST3 in your host.

## Use

Load the built VST3 in a compatible host and send MIDI. Pick a patch from the PATCH menu. Oscillator shape is selected in the upper-right menu. The instrument has no factory audio samples; it synthesizes sound.

FX controls: set Chorus, Dub Send or Reverb Mix above zero to use that effect. FX are zero in the initial state and when selecting a factory patch. The small CHORUS / DUB DELAY / REVERB buttons are intended as convenient toggles for those mix controls.

## Current implementation note

This is an initial source project, not a precompiled installer. The 228 patches are procedural parameter variations rather than hand-authored sound-bank files. Build and test in your target DAW before release. Contributions and issue reports are welcome.

## License

JUCE is fetched separately under its own license. Choose and add a license for this project before distributing binaries or accepting external contributions.

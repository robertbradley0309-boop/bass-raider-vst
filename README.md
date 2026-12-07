# BASS RAIDER

BASS RAIDER is a JUCE-based VST3 instrument for Windows, designed for original UK garage, bassline, house, and rave sounds.

## Project status

The project is in Stage 4. JUCE 9.0.7 and the source tree are on `E:\BASS_RAIDER`. The Windows x64 VST3 has compiled on GitHub Actions and passed pluginval 1.0.4 at strictness level 5, with GUI tests skipped on the headless runner. The current Release VST3 includes four per-voice LFOs, 16 working modulation routes, six distortion types, chorus, phaser, flanger, delay, reverb, and compression. CI verified MIDI voice modes, filter routes, audible LFO pitch modulation and distortion, finite effect-chain output, and passed pluginval 1.0.4 at strictness 5 (GUI tests skipped on the headless runner). The validated bundle is saved at `E:\BASS_RAIDER\build\github-artifact-47947597103\`; [view the successful Windows run](https://github.com/robertbradley0309-boop/bass-raider-vst/actions/runs/47947597103). The local PC does not have the MSVC toolchain installed; Visual Studio's C++ workload preflight reported 5.93 GB required on C: with recommended components, or 1.2 GB for the required-only workload.

## Build prerequisites

- Windows 10/11 x64
- Visual Studio 2022 or later with **Desktop development with C++**
- CMake 3.22 or later

## Build

From a Visual Studio Developer PowerShell or a regular terminal with the Visual Studio C++ workload installed:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target BASS_RAIDER_VST3
```

The VST3 bundle is created below `build/BASS_RAIDER_artefacts/Release/VST3/`.

## Remote Windows build and validation

The `.github/workflows/windows-vst3.yml` workflow builds the VST3 on a GitHub-hosted Windows runner, runs the MIDI/audio smoke test, validates the VST3 with pluginval, and uploads the bundle and logs as workflow artifacts. [View the latest workflow runs](https://github.com/robertbradley0309-boop/bass-raider-vst/actions).

## JUCE licence

This project is being developed under AGPLv3, as selected by the project owner. JUCE's framework is dual-licensed under AGPLv3 and the JUCE commercial licence. Distributing an AGPLv3 build requires making the corresponding source available under the AGPLv3 terms. Read `JUCE-9.0.7/LICENSE.md` and the official [JUCE 9 licence](https://juce.com/legal/juce-9-licence/) before distribution.

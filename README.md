# BASS RAIDER

BASS RAIDER is a JUCE-based VST3 instrument for Windows, designed for original UK garage, bassline, house, and rave sounds.

## Project status

The project is in Stage 1. JUCE 9.0.7 and the project source are on `E:\BASS_RAIDER`. A Release x64 Windows VST3 has been compiled on GitHub Actions and downloaded to the local build directory. Plugin validation is pending. The local PC still lacks the MSVC toolchain; Visual Studio's C++ workload preflight reported 5.93 GB required on C: with recommended components, or 1.2 GB for the required-only workload.

## Build prerequisites

- Windows 10/11 x64
- Visual Studio Community 2026 with **Desktop development with C++**
- CMake 3.22 or later

## Build

From a Visual Studio Developer PowerShell or a regular terminal with the Visual Studio C++ workload installed:

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release --target BASS_RAIDER_VST3
```

The VST3 bundle is created below `build/BASS_RAIDER_artefacts/Release/VST3/`.

## Remote Windows build and validation

The `.github/workflows/windows-vst3.yml` workflow builds the VST3 on a GitHub-hosted Windows runner, validates it with pluginval, and uploads the bundle and logs as workflow artifacts. The first build succeeded; pluginval was added for the next run. [View the first build](https://github.com/robertbradley0309-boop/bass-raider-vst/actions/runs/47933775797).

## JUCE licence

This project is being developed under AGPLv3, as selected by the project owner. JUCE's framework is dual-licensed under AGPLv3 and the JUCE commercial licence. Distributing an AGPLv3 build requires making the corresponding source available under the AGPLv3 terms. Read `JUCE-9.0.7/LICENSE.md` and the official [JUCE 9 licence](https://juce.com/legal/juce-9-licence/) before distribution.


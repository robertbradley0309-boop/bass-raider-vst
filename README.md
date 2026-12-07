# BASS RAIDER

BASS RAIDER is a JUCE-based VST3 instrument for Windows, designed for original UK garage, bassline, house, and rave sounds.

## Project status

The project is in Stage 1. JUCE 9.0.7 and the project source are on `E:\BASS_RAIDER`. No VST3 binary is available yet; the source has not been compiled. Visual Studio's C++ workload preflight reported 5.93 GB required on C: with recommended components, or 1.2 GB for the required-only workload. C: currently has about 1.09 GB free. The E: location holds the source, JUCE tree, downloads, and build directory, but it does not remove Windows' C: requirement for Visual Studio components.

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

## Remote Windows build

The `.github/workflows/windows-vst3.yml` workflow builds the VST3 on a GitHub-hosted Windows runner and uploads it as a workflow artifact. To use it, push this source tree to a GitHub repository, then open **Actions → Windows VST3 build → Run workflow**. This provides an MSVC build environment without installing Visual Studio on the local C: drive. The workflow has not been run yet.

## JUCE licence

This project is being developed under AGPLv3, as selected by the project owner. JUCE's framework is dual-licensed under AGPLv3 and the JUCE commercial licence. Distributing an AGPLv3 build requires making the corresponding source available under the AGPLv3 terms. Read `JUCE-9.0.7/LICENSE.md` and the official [JUCE 9 licence](https://juce.com/legal/juce-9-licence/) before distribution.


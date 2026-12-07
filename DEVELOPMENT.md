# Development checklist

## Verified

- [x] Inspect the workspace and establish `E:\BASS_RAIDER` as the source/build location.
- [x] Add JUCE 9.0.7 and a CMake Windows VST3 instrument target with fixed product and manufacturer identifiers.
- [x] Add stable APVTS parameters for four independent oscillators, master tune/gain, voice settings, two filters, filter routing, and amp/filter envelopes.
- [x] Implement 32 synth voices, poly/mono/legato/unison-mono modes, configurable polyphony, note stealing, glide, velocity, pitch bend, sustain, mod wheel, and aftertouch handling.
- [x] Implement sine, stateful triangle, polyBLEP saw/square/pulse, white noise, and detuned supersaw playback.
- [x] Implement oscillator tuning, phase, pulse width, unison, detune, pan, and stereo spread controls.
- [x] Implement smoothed per-voice state-variable low-pass, band-pass, and high-pass filters; second filter; serial/parallel routing; filter ADSR; and filter bypass crossfades.
- [x] Implement APVTS plugin state save/restore and a custom white/orange editor.
- [x] Build the x64 Release VST3 on a GitHub-hosted Windows 2022 runner.
- [x] Pass pluginval 1.0.4 at strictness level 5 (GUI checks skipped on the headless runner).
- [x] Pass the automated MIDI/audio smoke test for all four voice modes and four filter routes, checking finite audible output and filter-routing state restoration.
- [x] Download the validated VST3 to `E:\BASS_RAIDER\build\github-artifact-47941899767\`.
- [x] Download the pluginval log to `E:\BASS_RAIDER\build\pluginval-logs-47941899767\`.

## In progress / remaining

- [ ] Stage 3: four tempo-aware LFOs and a 16-slot modulation matrix.
- [ ] Stage 3: wavetable playback, built-in tables, WAV import/conversion, and position modulation.
- [ ] Stage 4: functional effects rack and DSP checks.
- [ ] Stage 5: 100 designed factory presets plus user preset save/load/import/export and browser.
- [ ] Stage 6: complete resizable multi-page GUI, interactive displays, preset browser, and virtual keyboard.
- [ ] Stage 7: validate automation, tempo sync, multiple instances, and state restoration in FL Studio if available.
- [ ] Stage 8: final install and use documentation and delivery.

## Build environment

The local PC does not have an MSVC/Windows SDK toolchain installed. The Visual Studio C++ workload preflight reported 1.2 GB free space needed on C: for required components (5.93 GB recommended); about 1.09 GB was available. The project and downloaded build outputs are on E:. Building and validation currently run on GitHub Actions using Visual Studio 2022 on Windows 2022. The workflow builds the VST3, runs the MIDI/audio smoke test, runs pluginval, and uploads artifacts.

JUCE was selected under AGPLv3 at the owner's direction. Review `JUCE-9.0.7/LICENSE.md` and the project `LICENSE` before distribution.

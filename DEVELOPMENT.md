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
- [x] Add four per-voice LFOs with sine, triangle, saw up/down, square, sample-and-hold, rate, phase, amount, retrigger, and unipolar options.
- [x] Add 16 real modulation routes for LFOs, amp/filter envelopes, velocity, mod wheel, aftertouch, note number, and random to oscillator pitch/level/pulse width, filter cutoff/resonance, and pan.
- [x] Add functional distortion (six types), chorus, delay, reverb, phaser, flanger, and compressor processors with APVTS controls.
- [x] Build the x64 Release VST3 on a GitHub-hosted Windows 2022 runner.
- [x] Pass pluginval 1.0.4 at strictness level 5 (GUI checks skipped on the headless runner).
- [x] Pass the automated MIDI/audio smoke test for all four voice modes and filter routes, finite audible output, state restoration, and render comparisons proving LFO pitch modulation and distortion change audio, plus finite output through chorus, phaser, flanger, delay, reverb, and compressor.
- [x] Pass pluginval strictness 5 with the LFO, modulation, and effect parameters exposed to the host (211 parameter tests).
- [x] Download the validated VST3 to `E:\BASS_RAIDER\build\github-artifact-47947597103\`.
- [x] Download the pluginval log to `E:\BASS_RAIDER\build\pluginval-logs-47947597103\`.

## In progress / remaining

- [ ] Stage 3 remaining: host-tempo sync/divisions for LFOs, and visible/editable LFO and modulation-matrix pages.
- [ ] Stage 3 remaining: wavetable playback, built-in tables, WAV import/conversion, and position modulation.
- [ ] Stage 4 remaining: parametric EQ, stereo width, filter effect, effect reorder controls, and deeper audio/CPU checks.
- [ ] Stage 5: 100 designed factory presets plus user preset save/load/import/export and browser.
- [ ] Stage 6: complete resizable multi-page GUI, interactive displays, preset browser, and virtual keyboard.
- [ ] Stage 7: validate automation, tempo sync, multiple instances, and state restoration in FL Studio if available.
- [ ] Stage 8: final install and use documentation and delivery.

## Build environment

The local PC does not have an MSVC/Windows SDK toolchain installed. The Visual Studio C++ workload preflight reported 1.2 GB free space needed on C: for required components (5.93 GB recommended); about 1.09 GB was available. The project and downloaded build outputs are on E:. Building and validation currently run on GitHub Actions using Visual Studio 2022 on Windows 2022. The workflow builds the VST3, runs the MIDI/audio smoke test, runs pluginval, and uploads artifacts.

JUCE was selected under AGPLv3 at the owner's direction. Review `JUCE-9.0.7/LICENSE.md` and the project `LICENSE` before distribution.

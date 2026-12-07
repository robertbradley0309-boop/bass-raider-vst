# Development checklist

## Implemented in source, not yet compiled or validated

- [x] Inspect the workspace; it contained only empty `outputs/` and `work/` folders.
- [x] Use `E:\BASS_RAIDER` for source and build outputs, as requested.
- [x] Select JUCE AGPLv3 for the project.
- [x] Add JUCE 9.0.7 and a CMake VST3 instrument target with a fixed manufacturer/product code.
- [x] Add stable APVTS IDs and host-visible parameters for four oscillators, filter, amp envelope, tuning, velocity, and output level.
- [x] Add a 32-voice pool with MIDI note on/off, velocity, pitch wheel, sustain controller, aftertouch capture, and note stealing.
- [x] Add sine, triangle, polyBLEP saw/square/pulse, white noise, and detuned supersaw oscillator modes.
- [x] Replace the raw triangle waveform with a per-unison stateful integrator driven by a polyBLEP square wave to reduce high-frequency aliasing.
- [x] Smooth filter bypass changes with a 10 ms dry/wet crossfade to avoid abrupt switching.
- [x] Add oscillator level, pan, octave, semitone, fine tuning, phase, pulse width, unison, detune, and stereo spread parameters.
- [x] Add smoothed 12 dB state-variable low-pass, band-pass, and high-pass filtering.
- [x] Add a per-voice amp ADSR, output-gain smoothing, plugin state save/restore, and a custom white/orange editor.
- [x] Put downloaded installers and the JUCE archive under `E:\DevTools\Installers` to preserve them while freeing C: space.
- [x] Commit the project and push it to the user-provided GitHub repository for Windows-hosted builds.
- [x] Configure and compile the initial Release VST3 on a GitHub-hosted Windows 2022 runner (run 1).
- [x] Download the built x64 Windows VST3 bundle to `E:\BASS_RAIDER\build\github-artifact-47933775797\`.

## Not implemented yet

- [ ] Stage 1: run pluginval validation on the initial plugin; the validation step is now in CI and awaits its first run.
- [ ] Stage 2: mono/legato modes, configurable voice limit, glide, filter envelope, filter 2, and extended MIDI expression routing.
- [ ] Stage 3: four LFOs, working modulation matrix, wavetable import/playback, and filter routing.
- [ ] Stage 4: effects rack and processing checks.
- [ ] Stage 5: 100 designed factory presets plus user preset management.
- [ ] Stage 6: full page navigation, preset browser, and virtual keyboard.
- [ ] Stage 7: Release build and FL Studio integration checks.
- [ ] Stage 8: final documentation and delivery.

## Current build blocker

- The full recommended Visual Studio Community C++ workload preflight requires 5.93 GB free on C:.
- The required-only C++ workload preflight requires 1.2 GB free on C:.
- C: currently has about 1.09 GB free; E: has about 491.43 GB free.
- The local CMake Visual Studio generator confirms there is no installed Visual Studio instance. The GitHub Actions Windows runner successfully compiled the plugin, so development and validation can continue remotely.
- No Windows SDK, MSVC compiler, or WSL Linux distribution is currently detected. JUCE 9 does not support MinGW, so a Windows VST3 still requires an MSVC-compatible Windows toolchain.
- The GitHub Actions workflow now configures with Visual Studio 2022, builds the VST3, validates it with pluginval at strictness level 5, and uploads the binary and test logs. The first run compiled successfully; pluginval was added after that run and has not run yet.
- CMake 4.4.5 and Git 2.56.1 are installed under `E:\DevTools`.
- Stage 1 compiles successfully in Release on Windows 2022. The recent triangle and filter-bypass DSP changes are included in that build, but runtime and pluginval verification remain pending.

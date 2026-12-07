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

## Not implemented yet

- [ ] Stage 1: compile and validate the initial plugin.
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
- The CMake Visual Studio generator confirms there is no installed Visual Studio instance, so no compiler is available yet.
- No Windows SDK, MSVC compiler, or WSL Linux distribution is currently detected. JUCE 9 does not support MinGW, so a Windows VST3 still requires an MSVC-compatible Windows toolchain.
- Added a GitHub Actions Windows 2022 workflow that configures with Visual Studio 2022, builds the VST3, and uploads the bundle. It can be run once the source is pushed to a GitHub repository; the source has not been uploaded and the workflow has not been executed.
- CMake 4.4.5 and Git 2.56.1 are installed under `E:\DevTools`.
- Stage 1 remains uncompiled; the recent triangle and filter-bypass DSP changes are source-reviewed only. The build cannot reach compilation until a supported toolchain is available.

# Development checklist

## Current verified progress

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
- [x] Run pluginval 1.0.4 at strictness 5 on Windows 2022 (run 2). Loading, audio processing at 44.1/48/96 kHz and block sizes 64–1024, state, automation, and bus tests passed.
- [x] Download the pluginval log to `E:\BASS_RAIDER\build\pluginval-logs-47935572198\`.
- [x] Add poly/mono/legato/unison-mono voice modes, configurable poly voice limit, and portamento glide; the corrected implementation compiled and passed pluginval on run 4.
- [x] Download the Stage 2 Windows VST3 to `E:\BASS_RAIDER\build\github-artifact-47938460418\` and its pluginval log to `E:\BASS_RAIDER\build\pluginval-logs-47938460418\`.

## Not implemented yet

- [x] Stage 1: compile and validate the initial plugin with pluginval strictness 5 (GUI tests skipped on the headless CI runner).
- [x] Stage 2 foundation: polyphonic voice pool, four oscillators, basic filter, amp ADSR, and MIDI note/controller handling; build and pluginval passed.
- [x] Stage 2 extended voice management: poly/mono/legato/unison-mono modes, configurable poly voice limit, and portamento glide; compiled and pluginval passed.
- [ ] Stage 2 remaining: compile/pluginval verify the new second filter, smoothed serial/parallel routing, filter ADSR, mod-wheel vibrato, and aftertouch-to-cutoff routing.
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
- The GitHub Actions workflow configures with Visual Studio 2022, builds the VST3, validates it with pluginval at strictness level 5, and uploads the binary and test logs. Run 1 built successfully; run 2 built and passed pluginval.
- CMake 4.4.5 and Git 2.56.1 are installed under `E:\DevTools`.
- Stage 1 and the current Stage 2 voice-management changes compile successfully in Release on Windows 2022 and pass pluginval strictness 5. GUI tests were skipped by pluginval on the headless runner; FL Studio integration remains pending.

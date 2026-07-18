# Grand Prophet 2

Grand Prophet 2 by LUSKII is a polyphonic semi-modular analog-modelled synthesizer in active development. The current `0.8.0` build adds global Mod Wheel-to-Filter Cutoff patching, broadcast across active voices, alongside the first normalled Filter Envelope route. Audio routing beyond these bounded paths, effects, presets, and the production UI are still in development.

## Requirements

- Git with submodule support
- CMake 3.25 or later
- JUCE submodule initialized with `git submodule update --init --recursive`
- macOS: Xcode 26.1 or later for the current development environment
- Windows: Visual Studio 2022 with C++ desktop tools

## Build And Test

On macOS:

```bash
cmake --preset macos-arm64-debug
cmake --build --preset macos-arm64-debug --parallel 4
ctest --preset macos-arm64-debug
```

To produce universal release artifacts:

```bash
cmake --preset macos-universal-release
cmake --build --preset macos-universal-release --parallel 2
ctest --preset macos-universal-release
```

To run the reproducible six-voice stress benchmark on macOS:

```bash
cmake --build --preset macos-universal-release --target GrandProphet2Stress --parallel 2
build/macos-universal-release/GrandProphet2Stress_artefacts/Release/GrandProphet2Stress
```

On Windows:

```powershell
cmake --preset windows-x64-release
cmake --build --preset windows-x64-release --parallel 2
ctest --preset windows-x64-release
```

## Development Host Install

After a macOS build, install the current VST3 and AU bundles to the user plug-in locations:

```bash
./scripts/install-dev-macos.sh
```

The build defaults to not copying plug-ins into system folders. The script is intentionally explicit because DAW scans affect global user state.

## Current Validation

- `GrandProphet2Tests` checks parameter stability, state round-trip/rejection, waveform distinction, low-pass response, extreme-setting finite output, envelope release, smoothed gain behavior, six-voice chord/stealing/release behavior, and performance-mode transitions, sustain, repeated notes, and rapid MIDI.
- The M2 stress benchmark renders a six-voice dual-oscillator, driven, resonant preset at 96 kHz with 64-sample blocks. Baseline on an Apple M4 Pro: `13.67x` real time in universal Release.
- CI validates VST3 with pluginval 1.0.4 and AU with `auval` on macOS.
- M0 manual validation is FL Studio 2026: scan VST3, play notes, automate gain, save, and reopen the project.

See [ard.md](ard.md) for architectural decisions, milestone status, and session handoff requirements.

# GRAND P2

GRAND P2 by LUSKII is a polyphonic semi-modular analog-modelled synthesizer in active development. The current `0.14.0` build adds a dedicated, cable-first patch panel, a complete audible effects surface, 84 factory presets, and a light technical-manual interface with illustrated analog controls, embedded Instrument Sans typography, original LUSKII side branding, and restrained cyan, green, yellow, and coral signal sections. The former step-sequencer UI has been removed; legacy sequence state remains readable so older sessions still open safely. Release signing and host-lab validation remain intentionally credentialed release steps.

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

- `GrandProphet2Tests` checks parameter stability, state round-trip/rejection, all 84 factory recipes for case-insensitive name and sound-state uniqueness, valid restored cables, non-silent rendering and protected output, patch routing and undo, waveform distinction, low-pass response, effect bypass/tails, envelope release, smoothed gain behavior, six-voice chord/stealing/release behavior, performance-mode transitions, sustain, repeated notes, rapid MIDI, host-tempo/seek/stop behavior, arpeggiation, and safe restoration of legacy session state.
- The M2 stress benchmark renders a six-voice dual-oscillator, driven, resonant preset at 96 kHz with 64-sample blocks. Baseline on an Apple M4 Pro: `13.67x` real time in universal Release.
- CI validates VST3 with pluginval 1.0.4 and AU with `auval` on macOS.
- M0 manual validation is FL Studio 2026: scan VST3, play notes, automate gain, save, and reopen the project.

See [ard.md](ard.md) for architectural decisions, milestone status, and session handoff requirements.

Release, compatibility, and privacy procedures are in [docs/RELEASE.md](docs/RELEASE.md), [docs/COMPATIBILITY.md](docs/COMPATIBILITY.md), and [docs/PRIVACY.md](docs/PRIVACY.md).

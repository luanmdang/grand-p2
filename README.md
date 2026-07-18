# Grand Prophet 2

Grand Prophet 2 by LUSKII is a polyphonic semi-modular analog-modelled synthesizer in active development. The current build is an M0 foundation instrument used to validate plug-in formats, MIDI, state, and project tooling. It is not the production synthesizer voice.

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

- `GrandProphet2Tests` checks parameter stability, state round-trip/rejection, audio generation, and smoothed gain behavior.
- CI validates VST3 with pluginval 1.0.4 and AU with `auval` on macOS.
- M0 manual validation is FL Studio 2026: scan VST3, play notes, automate gain, save, and reopen the project.

See [ard.md](ard.md) for architectural decisions, milestone status, and session handoff requirements.

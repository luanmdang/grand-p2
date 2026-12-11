# GRAND P2

**A six-voice, semi-modular analog-modeled synthesizer by LUSKII.**

Meet GRAND P2. Play a chord with two drifting oscillators per voice, push it through a transistor-style ladder filter, then drag a cable from the mod wheel to the echo tone. The synth has a wired signal path so you can play right away, with a patch panel for changing how the sound moves.

- **macOS** · VST3, AU, Standalone
- **Windows** · VST3, Standalone

[![Download GRAND P2 from GitHub Releases](https://img.shields.io/badge/Download-GRAND%20P2-147987?style=for-the-badge)](https://github.com/luanmdang/grand-prophet-2/releases)

[Build from source](#build-from-source) · [Explore the factory programs](docs/FACTORY_PRESETS.md)

![GRAND P2 in a DAW with Switched On Brass loaded and three modulation cables connected.](docs/images/grand-p2.png)

*The GRAND P2 editor in the 0.14.0 build.*

## The instrument

- **Two oscillators per voice.** Mix triangle, sawtooth, and variable-width pulse waves with an octave-down square sub and noise. Shape oscillator 1 or hard-sync oscillator 2 for sharper harmonics.
- **Two filters, three routings.** Run the resonant low-pass and high-pass in either order or blend them in parallel. Use envelope amount, key tracking, and feedback to shape the response.
- **A 16-slot patch panel.** Drag visible cables and set the depth of each route. Use oscillator 2 at audio rate to modulate oscillator 1's pitch, or route the mod wheel to the tone of the delay. Presets and saved sessions recall their patch cables.
- **Controls for playing live.** Switch between poly, mono, legato, and unison. Set glide and stereo voice spread, or run the tempo-synced arpeggiator with latch, octave range, gate, and swing.
- **Onboard stereo effects.** Add width with ensemble chorus, send echoes across the stereo field with ping-pong delay, or let notes ring into plate reverb. Bus drive and a look-ahead limiter sit at the output.

## How the analog model works

The oscillators drift independently and continuously. Turn up Drift and the pitch moves by small amounts over time, even while you hold a chord. Saw, pulse, and sub waveforms use PolyBLEP to reduce digital aliasing at waveform edges.

The default low-pass is a four-stage transistor ladder model. Each stage saturates, so turning up voice drive changes how the filter responds. The ladder runs at 2× oversampling to reduce aliasing from that nonlinear behavior.

The filter and amplifier envelopes use exponential curves modeled on analog resistor-capacitor charging and discharging. On a retrigger, they start from their current level, so you can play repeated notes without resetting the contour to zero.

## 31 hand-voiced factory programs

Start with *Acid Bass* for a mod-wheel filter sweep, *Switched On Brass* for a lead, or *Moroder Sequence* for an ascending arpeggio with ping-pong echo. The bank also covers pads, keys, drones, and effects. Choose *Init* to start with an empty patch panel. [View the full program list.](docs/FACTORY_PRESETS.md)

## Build from source

GRAND P2 is in active development. Build it locally to try it. See the [compatibility matrix](docs/COMPATIBILITY.md) for platform requirements and validation status.

### Requirements

- Git with submodule support
- CMake 3.25 or later
- JUCE submodule initialized with `git submodule update --init --recursive`
- macOS: Xcode 26.1 or later for the current development environment
- Windows: Visual Studio 2022 with C++ desktop tools

### Build and test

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

### Install into a macOS DAW

After a macOS build, install the current VST3 and AU bundles to the user plug-in locations:

```bash
./scripts/install-dev-macos.sh
```

The build defaults to not copying plug-ins into system folders. The script is intentionally explicit because DAW scans affect global user state.

### Development and release notes

The test suite covers preset rendering and recall, patch routing, voice allocation, effects, host transport, and legacy session state. CI runs pluginval for VST3 on macOS and Windows and `auval` for AU on macOS. The six-voice stress benchmark uses a driven, resonant patch at 96 kHz with 64-sample blocks.

[Architecture and milestones](ard.md) · [Release procedure](docs/RELEASE.md) · [Privacy](docs/PRIVACY.md)

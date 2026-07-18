# GRAND P2 - Architecture and Requirements Document

> Persistent project context for GRAND P2 by LUSKII.

## Document Control

- Last updated: 2026-07-17
- Document version: 2.4.0
- Project phase: M8 in progress - compatibility and release preparation
- Current milestone: M8 - Compatibility And Release
- Current task: M8.3 - Complete the manual supported-host matrix
- Maintainers: LUSKII and contributing agents

## How To Use This Document

This file is the project's durable source of truth across sessions.

Every agent working on the project must:

1. Read this document before proposing or changing architecture.
2. Work on one bounded task from the current milestone at a time.
3. Avoid implementing later milestones unless the current task requires a small prerequisite.
4. Record material design decisions in the Decision Log.
5. Update milestone status, Current Focus, and Session Handoff after meaningful work.
6. Document discovered constraints, failed approaches, and unresolved questions.
7. Keep implementation details in code and focused technical docs; keep this file at the product and system architecture level.

Decision states:

- `Confirmed`: explicitly agreed product direction.
- `Accepted`: engineering decision selected for implementation.
- `Proposed`: preferred direction that still needs confirmation or validation.
- `Deferred`: intentionally postponed.
- `Superseded`: retained for history but no longer active.

Task states:

- `[ ]` Not started
- `[~]` In progress
- `[x]` Complete
- `[!]` Blocked, with the blocker written beside it

## Product Definition

### Identity

- Product name: **GRAND P2**
- Artist/developer brand: **LUSKII**
- Product type: Polyphonic semi-modular analog-modelled software synthesizer
- Primary experience: A playable fixed-path synthesizer that can be rerouted and cross-modulated with virtual patch cables

The product is inspired by the immediacy and patchability of a semi-modular monosynth and the polyphony and modulation depth of a classic polyphonic analog synthesizer. It must develop its own sound, panel organization, visual identity, presets, and terminology rather than present itself as a direct software clone.

The product name is confirmed as an internal working name. Brand and trademark clearance is required before commercial release.

### Product Goals

1. Sound convincing before any effects are enabled.
2. Be immediately useful without patch cables.
3. Make patching understandable to musicians who have not used modular hardware.
4. Support meaningful audio-rate and per-voice modulation.
5. Recall patches reliably in presets and DAW sessions.
6. Run predictably across supported sample rates, buffer sizes, hosts, and CPU architectures.
7. Expose important controls to DAW automation without destabilizing parameter identity between versions.
8. Present a refined hardware-inspired interface that remains readable on laptop displays.

### Non-Goals For Version 1

- A general-purpose modular environment with user-created modules
- Exact component-level emulation of a specific existing synthesizer
- Sample playback, granular synthesis, or wavetable import
- An effects version of the plug-in
- Mobile platforms
- Network features, accounts, subscriptions, or cloud preset storage
- AAX or hardware DSP support in the first development target
- Supporting every historical plug-in format or unsupported DAW version

## Compatibility Targets

### Initial Release Targets

| Platform | Architecture | Formats | Status |
| --- | --- | --- | --- |
| macOS | Apple Silicon | VST3, AU, Standalone | Accepted |
| macOS | Intel | VST3, AU, Standalone | Accepted |
| Windows | x86-64 | VST3, Standalone | Accepted |

### Later Targets

| Format | Purpose | Status |
| --- | --- | --- |
| AAX | Pro Tools | Deferred until core product is stable |
| CLAP | Hosts with CLAP support | Deferred |
| LV2 | Linux hosts | Deferred |

"Compatible with all DAWs" means covering the major current plug-in formats and maintaining a tested host matrix. It does not mean promising compatibility with every host version, operating system, or legacy format.

Minimum initial host validation matrix:

- Ableton Live on macOS and Windows
- FL Studio on macOS and Windows
- Logic Pro on macOS through AU
- Reaper on macOS and Windows
- At least one additional strict VST3 host
- Standalone application on macOS and Windows

## Experience Principles

### Sound

- The dry oscillator/filter/amplifier path is the product, not a precursor to the effects.
- Nonlinear behavior should respond to gain staging rather than add a static layer of noise.
- Analog variation must be controllable and deterministic when a project is reopened.
- Modulation should remain musical at subtle values and intentional at extreme values.
- Default gain staging must leave adequate headroom for polyphony, resonance, and patch feedback.

### Patching

- No cables is a valid, complete patch.
- The user should be able to predict whether a cable adds to or replaces an internal route.
- Invalid connections should be prevented or clearly explained by the interface.
- Cable state must survive preset recall, undo/redo, and host session reload.
- Complex patches need an alternate text/matrix representation.

### Interface

- Modules are visually distinct without copying another manufacturer's trade dress.
- Values remain readable at the minimum supported window size.
- The interface is resizable and supports high-density displays.
- Common performance controls require no menu navigation.
- Cable rendering must not obscure knob values or prevent precise editing.
- Animation and visual meters must never run on the audio thread.

## Sound Engine Requirements

All items in this section are proposed until validated in a playable prototype.

### Voice Architecture

- Six voices by default
- Poly, mono, legato, unison, and chord play modes
- Configurable voice allocation: oldest, newest, lowest, highest, and round-robin where applicable
- Constant-time and constant-rate glide
- Per-voice pan spread
- Per-voice deterministic tuning and component variation
- Sustain pedal, pitch bend, velocity, mod wheel, and channel aftertouch
- MPE deferred until normal MIDI behavior and automation are stable

### Oscillator Section

Two primary oscillators per voice:

- Triangle, saw, and pulse families with continuous shape control
- Octave, semitone, fine tune, and pulse width
- Hard sync
- Oscillator 2 low-frequency mode
- Linear and exponential frequency modulation on selected routes
- Audio-rate shape and pulse-width modulation
- Sub oscillator derived from oscillator 1
- White and pink noise sources
- Anti-aliased output across the supported pitch range

Proposed implementation direction:

- Band-limited oscillator technique selected through listening and aliasing tests
- Phase behavior defined explicitly for free-running and retrigger modes
- Oscillator randomness seeded into saved state when it affects repeatability

### Mixer

- Oscillator 1 level
- Oscillator 2 level
- Sub oscillator level
- Noise level
- Feedback or external utility signal level
- Nonlinear pre-filter drive with calibrated headroom

### Filter Section

- Filter A: nonlinear resonant 24 dB/octave low-pass ladder-style topology
- Filter B: resonant 12 dB/octave high-pass topology
- Serial A-to-B, serial B-to-A, and parallel routing
- Keyboard tracking
- Bipolar envelope amount
- Audio-rate cutoff modulation from supported sources
- Stable resonance and self-oscillation behavior across sample rates
- Optional oversampling limited to nonlinear or alias-prone sections where it produces an audible benefit

### Envelopes And Modulators

- Filter ADSR
- Amplifier ADSR
- Loopable auxiliary AD envelope
- Per-voice LFO
- Global LFO
- Triangle, saw, reverse saw, square, sample-and-hold, and smooth random LFO shapes
- Free-running, note-retrigger, and transport-synchronized modes
- Bipolar modulation depths where musically appropriate

### Poly Mod

The dedicated fast modulation section should allow:

- Oscillator 2 and filter envelope as primary sources
- Oscillator 1 pitch, shape, and pulse width as destinations
- Filter A and Filter B cutoff as destinations
- Positive and negative depth
- Audio-rate processing for oscillator-derived routes

### Effects

Version 1 candidates:

- Spring-style reverb
- Stereo bucket-brigade-style delay
- Chorus
- Analog drive/distortion

Effects are bypassable and must not be required for the factory Init preset to sound finished. Final effect count and routing will be set after the dry voice is validated.

### Performance Tools

- Arpeggiator with latch, direction, octave range, gate, swing, and transport sync
- Up to 64 sequencer steps
- Polyphonic notes per step
- At least two parameter or modulation lanes
- Probability and ratcheting are stretch goals, not foundation requirements

## Patch System Contract

### Fixed Normalled Path

The default signal path is:

`Oscillators/Noise -> Mixer/Drive -> Filter Routing -> Amplifier -> Effects -> Output`

Default control routes include keyboard pitch to oscillators, filter envelope to filter cutoff, amplifier envelope to VCA, and performance inputs to their conventional destinations.

### Connection Behavior

- Connecting a cable to a break-normal input replaces its default route.
- A deliberate alternate gesture adds to the default route without breaking it.
- An output can feed multiple inputs without consuming a separate mult module.
- Each connection has source, destination, bipolar depth, and smoothing metadata.
- Disconnecting the last replacing cable restores the normalled route.
- Cable creation and deletion participate in undo/redo.

The exact alternate gesture must be discoverable through visual feedback and documented outside the main performance surface.

### Signal Domains

Every port declares a domain:

- `AudioPerVoice`: per-voice audio-rate signal
- `ControlPerVoice`: per-voice control signal
- `ControlGlobal`: one global control value broadcast where allowed
- `GatePerVoice`: per-voice event/gate signal
- `GateGlobal`: global clock or transport event

Connections are allowed only when their domains have a defined conversion. Global control may broadcast to voices. Per-voice signals must not be silently collapsed into a global signal.

### Patch Slots

Initial proposal: 16 fixed, serialized patch slots.

Each slot contains:

- Stable slot identifier
- Source port identifier
- Destination port identifier
- Bipolar depth
- Add or replace behavior
- Smoothing mode or rate class
- Enabled state
- UI color and optional display metadata

Fixed slots make patch state, host automation, migration, and preset recall tractable. The graphical cable interface is a view and editor for these slots, not a separate source of truth.

### Rate Classes

- Audio-rate routes process at sample rate.
- Fast control routes process at an explicitly chosen subdivision with interpolation.
- Slow controls may process per block with smoothing.
- Route rate is determined by source/destination capability, not only by what is cheapest.

### Feedback

General zero-delay cycles are not supported in the first version. Intentional feedback must pass through a dedicated feedback utility with a defined minimum delay. The graph compiler must reject or safely break unsupported cycles without crashing or producing unbounded output.

### Initial Port Candidates

Sources:

- Oscillator 1 and 2 audio
- Sub oscillator and noise
- Filter A and B outputs
- Filter, amplifier, and auxiliary envelopes
- LFO wave outputs
- Sample and hold
- Note pitch, gate, velocity, aftertouch, and mod wheel
- Sequencer modulation lanes
- Feedback utility output

Destinations:

- Oscillator pitch, shape, pulse width, FM amount, and sync
- Mixer source levels
- Filter cutoff, resonance, drive, and routing-related modulation where safe
- Envelope times and amounts
- VCA level and pan
- LFO rate
- Effect parameters
- Feedback utility input

The final port list will be reduced to routes that are useful, testable, and understandable.

## Software Architecture

### Technology Direction

- Language: C++20 or the latest common subset supported by the chosen toolchain
- Framework: JUCE with CMake is proposed
- Build configuration: CMake presets for supported platforms and build types
- DSP and UI separated from plug-in-format wrappers
- Automated tests runnable without opening a DAW

JUCE licensing and the product's intended distribution model must be resolved before framework acceptance.

### Module Boundaries

Proposed source layout:

```text
Source/
  Plugin/          Host wrappers, processor, editor, parameter registration
  Engine/          Synth engine, voices, rendering, MIDI interpretation
  DSP/             Oscillators, filters, envelopes, modulation, effects
  Patch/           Port registry, patch slots, graph validation and execution
  Parameters/      Stable IDs, ranges, text conversion, migration
  State/           Presets, serialization, schema versions
  UI/              Components, layout, patch cables, accessibility
  Utilities/       Real-time-safe helpers, math, diagnostics
Tests/
  Unit/
  DSP/
  State/
  Integration/
```

Exact folders may change during scaffolding, but the ownership boundaries should remain clear.

### Real-Time Safety

The audio callback must not:

- Allocate or free heap memory
- Lock a mutex
- Perform file, network, logging, or UI operations
- Build or mutate a patch graph directly
- Depend on host block size being constant

State and graph changes must be prepared away from the audio thread and transferred using bounded, real-time-safe mechanisms. DSP state must handle sample-rate and block-size changes explicitly.

### Parameters And Automation

- Parameter IDs are permanent once released.
- UI labels may change without changing IDs.
- Ranges, skew, units, defaults, and text conversion are centralized.
- Continuous parameters are smoothed at the appropriate DSP boundary.
- Discrete topology changes are applied safely at block or graph boundaries.
- Dynamic cable endpoints are represented through fixed patch slot parameters and serialized state.
- Host automation remains authoritative when automation and direct UI editing conflict.

### State And Presets

- State uses an explicit schema version.
- Loading performs migration from older supported schemas.
- Unknown future fields are ignored safely where possible.
- Presets include all audible engine state, patch slots, sequencer data, and deterministic variation seeds.
- UI-only transient state is excluded unless it materially improves session recall.
- Init preset behavior is specified and tested.
- Corrupt or incomplete state must fail safely without damaging the current project.

### UI Architecture

Primary panel groups:

1. Preset and global performance bar
2. Oscillators and mixer
3. Filters
4. Envelopes and modulation
5. Sequencer/arpeggiator
6. Patch bay
7. Effects and output

Patch UI requirements:

- Drag from output to compatible input
- Compatible-target highlighting
- Selected-route highlighting
- Full, dimmed, selected-only, and hidden cable views
- Precise inspector for amount and polarity
- Alternate matrix/list editor backed by the same patch slot model
- Stable cable rendering cost independent of audio processing

The final visual design requires a dedicated reference and wireframe pass before polished UI implementation.

## Quality Requirements

### DSP Validation

- No NaN or infinity propagation under randomized parameters and MIDI
- No uncontrolled output when resonance, drive, or feedback is maximized
- Defined behavior at 44.1, 48, 88.2, 96, and 192 kHz where supported
- Defined behavior across common buffer sizes, including non-power-of-two sizes
- Oscillator aliasing measurements and listening tests
- Filter frequency, resonance, and sample-rate consistency tests
- Envelope timing tolerance tests
- Deterministic state-recall tests
- Silence, denormal, and tail behavior tests

### Plug-In Validation

- Plug-in scanner validation for every shipped binary
- Parameter automation write/read tests
- Preset and DAW-session round-trip tests
- Offline and real-time render comparison within documented tolerances
- Sample-rate and buffer-size transition tests
- UI resize and high-DPI tests
- Host transport, tempo, bypass, suspend, and resume tests
- Installation, update, and uninstall tests on clean systems

### Performance Budgets

Budgets will be measured during M1 and accepted before broadening the engine.

- No audio-thread allocation after preparation
- CPU target measured using a defined six-voice stress preset
- Memory target measured per plug-in instance
- UI idle and cable-animation costs measured separately from DSP
- Oversampling defaults selected from evidence, not assumed globally

M2 stress baseline:

- Preset: six Poly voices; oscillator 1 triangle at -3 dB; oscillator 2 saw at -3 dB and +7 semitones with hard sync; sub at -9 dB; noise at -18 dB; drive 4.0; 12 kHz cutoff; 0.85 resonance; active filter envelope/key tracking; 0.8 pan spread; 12 cents drift.
- Render: 10 seconds at 96 kHz with 64-sample blocks.
- macOS baseline, 2026-07-17: Apple M4 Pro, universal Release build with LTO, `13.67x` real time; Debug ARM64 build, `5.80x` real time. Output remained finite with a 0.462 peak.
- Allocation evidence: voice pool and performance held-note/sustain state are fixed-size; the benchmark performs no explicit dynamic allocation inside the rendering loop. A platform allocation profiler remains required before release.

## Milestones

Only the current milestone should be decomposed further during implementation. Later milestones describe intent and may change after listening tests.

### M0 - Project Foundation

Exit condition: a minimal instrument plug-in and standalone application build reproducibly, pass a smoke test, and establish stable project conventions.

- [x] M0.1 Confirm JUCE, its license, C++ standard, CMake version, and initial formats
- [x] M0.2 Create repository structure and minimal CMake/JUCE targets
- [x] M0.3 Define formatting, warnings, assertions, and dependency policy
- [x] M0.4 Create stable parameter registration skeleton and state schema version 1
- [x] M0.5 Add a minimal MIDI-to-sine instrument for wrapper validation
- [x] M0.6 Add unit-test target and one audio-render smoke test
- [~] M0.7 Validate Standalone, VST3, and AU where available - automated macOS checks pass; FL Studio manual smoke test remains
- [x] M0.8 Record baseline build instructions and known environment constraints

### M1 - Monophonic Dry Voice

Exit condition: one voice provides a musically convincing oscillator-to-filter-to-amplifier path with tests and a minimal control surface.

- [x] M1.1 Implement MIDI note, pitch bend, velocity, and gate state
- [x] M1.2 Implement oscillator 1 with anti-aliased core shapes
- [x] M1.3 Add oscillator 2, tuning, pulse width, and hard sync
- [x] M1.4 Add sub oscillator, noise, mixer gain staging, and headroom tests
- [x] M1.5 Implement amplifier ADSR and release tests
- [x] M1.6 Prototype a low-pass filter candidate and add a response test
- [~] M1.7 Accept one low-pass topology and add drive/resonance safeguards - implementation is stable; listening review remains
- [x] M1.8 Implement filter ADSR, keyboard tracking, and modulation amount
- [x] M1.9 Add minimal engineering UI for all current parameters
- [~] M1.10 Capture CPU, aliasing, output-level, and sample-rate baselines

### M2 - Polyphonic Engine

Exit condition: six voices play reliably with predictable allocation, unison behavior, deterministic variation, and acceptable CPU usage.

- [x] M2.1 Separate reusable voice DSP from voice allocation
- [x] M2.2 Implement six-voice allocation and note stealing
- [x] M2.3 Add mono, legato, glide, and unison modes
- [x] M2.4 Add voice pan spread and deterministic drift
- [x] M2.5 Test sustain, repeated notes, overlapping notes, and rapid MIDI
- [x] M2.6 Measure and optimize the defined stress preset

### M3 - Patch Engine

Exit condition: 16 patch slots safely support recalled per-voice and global modulation, including selected audio-rate routes and defined feedback behavior.

- [x] M3.1 Finalize port identifiers, domains, and compatibility rules
- [x] M3.2 Implement serialized fixed patch slots
- [x] M3.3 Implement normalled add/replace behavior
- [x] M3.4 Implement global-to-voice control routing
- [x] M3.5 Implement per-voice control routing
- [x] M3.6 Implement selected audio-rate routes
- [x] M3.7 Add graph validation and unsupported-cycle rejection
- [x] M3.8 Add dedicated feedback utility
- [x] M3.9 Add patch state, migration, automation, and undo tests
- [x] M3.10 Add basic cable and matrix editors

### M4 - Complete Voice And Modulation

Exit condition: the agreed voice architecture, dual filters, LFOs, auxiliary envelope, and Poly Mod operate through both direct controls and the patch engine.

- [x] M4.1 Implement and validate the high-pass filter
- [x] M4.2 Implement serial, reverse-serial, and parallel filter routing
- [x] M4.3 Add per-voice LFO
- [x] M4.4 Add global LFO and transport synchronization
- [x] M4.5 Add auxiliary loopable AD envelope
- [x] M4.6 Add dedicated Poly Mod controls and fast routes
- [x] M4.7 Finalize version 1 patch ports

### M5 - Performance Tools

Exit condition: the arpeggiator and sequencer synchronize reliably, save their state, and interact correctly with host transport and automation.

- [x] M5.1 Implement shared musical clock and transport model
- [x] M5.2 Implement arpeggiator core modes
- [x] M5.3 Implement sequencer note data model and playback
- [x] M5.4 Add modulation lanes
- [x] M5.5 Add editing UI and preset state
- [x] M5.6 Test tempo changes, looping, seek, stop/start, and offline render

### M6 - Effects And Output

Exit condition: the selected effect chain adds character without hiding dry-engine problems and behaves correctly during bypass, tails, and state recall.

- [x] M6.1 Finalize effect list and ordering model through prototypes
- [x] M6.2 Implement spring-style reverb
- [x] M6.3 Implement stereo delay
- [x] M6.4 Implement chorus if retained after review
- [x] M6.5 Implement output drive, level, metering, and soft protection
- [x] M6.6 Validate tails, bypass, mono compatibility, and automation

### M7 - Production Interface And Presets

Exit condition: the resizable production UI is complete, accessible, performant, and accompanied by a representative factory preset library.

- [~] M7.1 Approve visual direction and interaction wireframes — technical-panel direction is implemented; canonical logo/icon approval remains a brand decision.
  - Define a distinctive GRAND P2 design language before production UI work: a precision-instrument panel with a deliberate palette, typography, module hierarchy, modulation/patch colour system, and restrained animation.
  - Create and approve the canonical GRAND P2 wordmark, logo variants, app/plug-in icons, and all branded visual assets during this visual-direction pass. Treat these assets as a production deliverable before the polished UI and factory-preset artwork are generated.
  - Explore two to three visual directions with moodboards and prototype screens, including generated raster concepts where useful for panel materials, subtle textures, decorative motifs, and branding exploration.
  - Keep functional UI elements—knobs, switches, patch points, cable rendering, meters, labels, focus states, and layout—code-native or vector-based for sharp scaling, responsive layouts, accessibility, and consistent DAW behavior.
  - Specify interaction wireframes for direct parameter editing, modulation visibility, patch creation/editing, selection, invalid-route feedback, undo/redo, and keyboard accessibility before final styling.

  **Approved GRAND P2 design-language brief**

  - **Overall character:** Build an original “technical field manual made into an instrument panel”: warm paper-white surfaces, crisp drafted outlines, measured whitespace, friendly pastel function zones, and tactile hardware controls. Complex synthesis must feel legible and approachable rather than dense, glossy, or futuristic.
  - **Originality boundary:** Use the reference only for its printed-manual construction, pastel hardware coding, and clarity. Do not reproduce its panel geometry, module order, product mark, type treatment, logo, iconography, exact palette, cable arrangement, or other identifiable trade dress. GRAND P2 needs its own wordmark, chassis proportions, naming, module composition, visual assets, and control details.
  - **Panel structure:** Use a rigid responsive modular grid with narrow, consistent gutters. Frame the UI as one instrument shell containing a global/preset information bar, performance and sequence controls, synthesis/modulation modules, patching, a strong identity strip, and—where useful—a visual keyboard/performance zone. Major zones should read as printed cards inside one chassis, never floating glass panels.
  - **Surface and outlines:** Default to warm off-white, not clinical white. Use near-black charcoal rules and text; define 1 px and 2 px outline tokens; use thin dividers, boxed captions, small technical tags, and almost no drop shadow. Depth comes from geometry, nested borders, control overlap, and optional very-low-opacity paper/ink texture—not gradients, chrome, or photorealism.
  - **Functional palette:** Keep most of the UI monochrome; use muted flat pastels only to identify function. Starting family: performance/arp/sequencer butter yellow; oscillators pale cyan; filters sage; envelopes soft lavender; modulation powder peach; mixer/utilities warm white; effects/output muted terracotta. Final values must meet contrast and color-vision accessibility requirements while remaining uniquely GRAND P2.
  - **Typography:** Pair compact uppercase module labels with a neutral highly legible sans-serif for values and explanatory text. Module titles are bold, concise, and tightly spaced; knob labels are small uppercase utility text; instructional copy is left-aligned technical annotation. Create a proprietary GRAND P2 wordmark during M7.1—never borrow an outlined or branded treatment from the reference.
  - **Knobs:** Use one tactile construction: charcoal ridged/scalloped outer skirt, ivory cap, high-contrast pointer, and fine radial ticks. Primary controls such as cutoff, resonance, master level, and performance macros receive larger scale and wider tick arcs. Use a signature warm pointer accent such as burnt orange, not the reference’s exact red treatment.
  - **Buttons, switches, and sliders:** Make controls graphic and hardware-like: simple molded geometry, black labels, crisp outlines, clear on/off indication, and minimal decoration. Build reusable GRAND P2 knobs, toggles, momentary buttons, switches, patch jacks, faders, module cards, and meters. Avoid faux-metal, glossy plastic, heavy bevels, and skeuomorphic chrome.
  - **Patch points and cables:** Patching is a first-class visual layer. Jacks are small, high-contrast, consistently aligned, and immediately labelled. Use original domain colors: deep blue for audio-rate, green for per-voice control, amber for global control, and coral for gate/event. Cables are smooth physical arcs rendered behind controls/labels but above module surfaces; endpoint emphasis is limited to selection and edit feedback. The matrix/list editor remains the accessible precise alternative.
  - **Illustrative hardware language:** Use drafted chassis seams, thin key outlines, calibration ticks, index marks, and small utility annotations to suggest analog hardware without presenting a product photograph. Any keyboard, shell, or panel illustration stays vector/code-native and follows GRAND P2 proportions.
  - **Asset-generation boundary:** Generated raster assets may support warm paper grain, restrained print/ink imperfections, abstract panel motifs, decorative textures, original GRAND P2 wordmark exploration, icon concepts, and preset/onboarding artwork. All interactive UI—controls, type, patch points, cables, keyboard, meters, focus states, and layout—must stay code-native or vector-based.
  - **Production brief:** “An original semi-modular synth interface presented as a premium technical field manual: warm paper-white surface, crisp charcoal drafted outlines, disciplined modular grid, muted pastel functional zones, ivory-and-charcoal controls, a single warm pointer accent, and expressive color-coded patch cables.”

  **Reference-analysis completion checklist — every visual requirement to carry into M7.1**

  - **Core feeling:** The reference reads as a clean black-and-white service-manual page used as the base layer, then made friendly through almost educational color coding. It uses thin technical outlines, generous whitespace, and highly legible labels. Knobs and buttons feel physical through simple geometry, high contrast, and small mechanical details rather than glossy rendering. The result is approachable and premium: complex synthesis is made visually understandable. GRAND P2 must carry this clarity and tactility without copying the reference’s exact panel layout, typography, modules, logo treatment, or identifiable hardware arrangement.
  - **Reference structural layout:** Treat the panel like a printed hardware schematic: white/warm-off-white background; a heavy outer instrument frame; interior modules inside black-outlined rectangular cards; concise uppercase module titles centred at the top; a rigid grid with narrow consistent gutters; large black title strips as strong horizontal anchors; and a keyboard below that acts as a second major graphic zone rather than an accessory.
  - **Required GRAND P2 hierarchy:** `Instrument shell -> information/preset/patch-note area -> main synthesis modules (performance/sequencing, modulation, oscillators, mixer/utilities, filters, envelopes, output/effects) -> black identity strip -> keyboard/performance controls`. The plug-in must use this disciplined hierarchy while reserving additional space for modulation, patching, dual filters, and performance tools.
  - **Reference palette observations:** The reference keeps most of the panel monochrome and uses color only to identify function: warm paper-white background, near-black charcoal outline/text, muted pastel module fills, white knob faces with black skirts/outer rings and red pointers, patch points with white centres and softly colored rings, and saturated primary cables that contrast the panel. Its approximate functional grouping is performance/arp/sequencer pale yellow; oscillators powder blue; filter soft green; effects dusty coral/pink; general routing/mixer white with black outline; modulation white/neutral with colored jacks.
  - **Required GRAND P2 palette:** Use the original translated family—performance butter yellow; oscillators pale cyan; filters sage green; envelopes soft lavender; modulation powder peach; mixer/utility warm white; effects/output muted terracotta. Colors must be flat, slightly desaturated, printed-looking, and neither neon nor glossy.
  - **Borders and manual-page treatment:** Use thin black outlines throughout; corners only slightly rounded if at all; paper-card modules instead of glass-panel modules; black rules, short underlines, and boxed captions for labels/dividers; almost no shadow; and drafted outlines even for keyboard/chassis illustration. Required tokens and materials are 1 px and 2 px outlines, warm-white card surfaces, no gradients except extremely subtle material texture, fine paper grain or photocopy/screen-print texture at very low opacity, and small registration-like details such as serial marks, tiny captions, divider rules, and index ticks.
  - **Typography reference and translation:** The reference combines industrial condensed sans-serif labels, technical annotation text, larger clean grotesk display type, and small uppercase utility labels. Preserve its hierarchy: compact uppercase bold tightly spaced module titles; tiny knob labels placed close to controls; small readable left-aligned utilitarian technical notes; and large geometric product lettering on a strong black banner. GRAND P2 must use one strong condensed/semi-condensed uppercase face for sections, a highly legible neutral sans-serif for values/explanation, a custom GRAND P2 wordmark, and black-ink-like sparse, precise, purposeful printed-hardware text. Do not create an outlined wordmark resembling the reference’s branding.
  - **Knob reference and translation:** The reference knob system is black scalloped/ridged outer rings, white circular faces, bold red pointer wedges/lines, and fine radial tick marks around major controls. Large controls receive larger tick arcs and more breathing room, while small controls retain the same construction for unity. GRAND P2 must translate this to charcoal ridged knob skirts, ivory caps, a signature warm pointer such as burnt orange, oversized treatments for filter cutoff, resonance, main mix, and macro performance controls, plus high-DPI vector-drawn tick marks and indicators.
  - **Buttons, switches, and sliders:** The reference uses molded circular/rectangular hardware buttons; graphic toggle/switch areas with black labels, red indication, and simple white/colored controls; linear slider rails with minimal handles and index marks; and black outlines that unify all control types. GRAND P2 requires the component family `P2Knob`, `P2Toggle`, `P2MomentaryButton`, `P2Switch`, `P2PatchJack`, `P2Fader`, and `P2ModuleCard`. Avoid faux-metal textures, fake 3D chrome, and realism; retain print-like clarity.
  - **Patch points and cables:** The reference makes patching a major visual feature: small high-contrast consistently placed points; colored jack rings that communicate signal/destination family; tiny black tags immediately beside jacks; cables thick enough to read yet thin enough not to conceal controls; strong blue/green/coral-red cable colors on paper white; and smooth expressive physical arcs instead of rigid orthogonal routing. GRAND P2 must use deep blue audio-rate, green per-voice control, amber global control, and coral gate/event cables; render them behind controls/labels but above module surfaces; add subtle endpoint glow/highlight only during active patch editing; and preserve the matrix/list view for accessibility and dense editing.
  - **Illustration and chassis language:** Non-interactive regions are drafted product illustration: keyboard keys use thin precise outlines, enclosure uses perspective lines and small mechanical seams, photorealistic shadows are absent, and the full panel reads as a refined instruction-sheet rendering of a physical device. GRAND P2 should suggest analog hardware this way without ever presenting itself as a literal hardware photograph.
  - **Asset-generation direction:** At M7.1, generated assets are limited to warm paper grain, subtle printed-ink imperfections, original GRAND P2 wordmark exploration, abstract panel motifs, small iconography/badge concepts, and background textures for preset cards or onboarding. Code-native/vector UI is mandatory for knobs, switches, sliders, patch jacks, cables, module cards, typography, metering, keyboard, and focus/accessibility states so the interface remains crisp, responsive, and editable at every scale.
  - **Asset/logo checkpoint:** The above is a required production design specification, not inspiration-only notes. The canonical GRAND P2 wordmark, logo variants, app/plug-in icons, and branded asset family must be approved under M7.1 before polished UI styling, factory-preset artwork, or public-facing visual assets are generated.
- [~] M7.2 Build reusable control and module components — native module/control styling is implemented; formal component extraction remains desirable.
- [x] M7.3 Implement responsive panel layout and resizing
- [x] M7.4 Complete cable rendering and route inspector
- [x] M7.5 Complete matrix/list patch editor
- [x] M7.6 Add preset browser, tags, favorites, and Init
- [x] M7.7 Build and level-match factory presets
- [~] M7.8 Perform accessibility, high-DPI, and minimum-size review — automated construction/minimum-size checks pass; manual assistive-technology and high-DPI review remains required.

### M8 - Compatibility And Release

Exit condition: signed installers pass the supported-host matrix and the release has reproducible artifacts, documentation, and rollback capability.

- [~] M8.1 Freeze parameter IDs and preset schema for 1.0 — append-only policy and schema-4 validation are documented; final release freeze requires approval.
- [x] M8.2 Run automated plug-in validators — v0.13.0 passed the complete test suite, pluginval strictness 5, and Apple auval from the installed universal development bundles.
- [~] M8.3 Complete host/OS/architecture compatibility matrix — documented matrix and CI coverage are present; manual DAW matrix is pending.
- [~] M8.4 Add crash diagnostics that respect user privacy — privacy contract and in-process non-identifying meter diagnostics are complete; a consented crash-report integration requires release-service approval.
- [~] M8.5 Build macOS signing/notarization pipeline — credential-gated script is ready.
- [~] M8.6 Build Windows signing and installer pipeline — credential-gated script is ready.
- [~] M8.7 Test clean install, update, downgrade policy, and uninstall — documented release gate awaits clean systems.
- [x] M8.8 Complete user documentation and release notes
- [~] M8.9 Produce and archive release artifacts — CI archives unsigned artifacts; signed archive requires signing authority.

## Decision Log

### D-001 - Semi-Modular Product Model

- Date: 2026-07-17
- Status: Confirmed
- Decision: The instrument has a complete normalled signal path plus a virtual patch system.
- Reason: It must be immediately playable while preserving hardware-like experimentation.
- Consequence: The patch layer extends and overrides a fixed architecture rather than becoming an unrestricted modular host.

### D-002 - Polyphonic Character

- Date: 2026-07-17
- Status: Proposed
- Decision: Use six primary voices with mono and unison modes.
- Reason: Six voices aligns the product concept with manageable first-version CPU and UI complexity.
- Validation: Confirm through stress tests and musical evaluation during M2.

### D-003 - Fixed Patch Slots

- Date: 2026-07-17
- Status: Proposed
- Decision: Represent visible cables with 16 fixed, serialized patch slots.
- Reason: Stable slots simplify host automation, preset migration, undo, and real-time graph updates.
- Validation: Prototype representative patches before freezing the slot count.

### D-004 - Initial Plug-In Formats

- Date: 2026-07-17
- Status: Accepted
- Decision: Ship VST3 and Standalone on Windows/macOS, plus AU on macOS. Defer AAX and CLAP.
- Reason: This covers the initial named DAWs without bringing AAX release requirements into core DSP development.
- Consequence: macOS builds are universal (`arm64` and `x86_64`) with a macOS 13.0 deployment target; Windows builds target x86-64.

### D-005 - Framework

- Date: 2026-07-17
- Status: Accepted
- Decision: Use JUCE 8.0.13 as a pinned Git submodule with CMake 3.25+ and C++20.
- Reason: One codebase supports the required desktop plug-in wrappers, standalone builds, UI, and host integration. The JUCE source is dual-licensed under AGPLv3 and JUCE's commercial licence; this closed-source project proceeds under the applicable JUCE 8 commercial tier.
- Consequence: Reconfirm commercial-tier eligibility and terms before any public or paid distribution. Do not switch to AGPL without explicitly changing the distribution model.

### D-007 - Stable VST3 Identity Policy

- Date: 2026-07-17
- Status: Accepted
- Decision: Keep VST3 parameter identities independent of VST2 by setting `JUCE_VST3_CAN_REPLACE_VST2=0`.
- Reason: GRAND P2 has never shipped as VST2. Stable textual parameter IDs and version hints are the source of automation compatibility, with no unnecessary VST2 migration contract.
- Consequence: Never rename or recycle registered parameter IDs. Add state migrations for any future schema changes.

### D-008 - M1 Low-Pass Prototype

- Date: 2026-07-17
- Status: Proposed
- Decision: Use JUCE's zero-delay State Variable TPT low-pass filter for the M1 monophonic prototype.
- Reason: It remains stable while cutoff changes at audio rate and allows filter-envelope/key-tracking validation before selecting the production 24 dB ladder-style topology.
- Validation: Compare it with ladder candidates through blind listening, cutoff/resonance measurements, and CPU/aliasing baselines before accepting it for M1 or superseding it in M4.

### D-009 - Six-Voice Deterministic Variation

- Date: 2026-07-17
- Status: Accepted
- Decision: The M2 engine uses six reusable voice instances allocated by JUCE's synthesiser, with deterministic per-note/per-voice drift and pan spread.
- Reason: This adds width and analog variation while remaining reproducible in DAW sessions and avoiding audio-thread allocation.
- Consequence: Drift is seeded from the voice index and MIDI note, not wall-clock randomness. Mono/legato/glide and unison require an explicit allocation layer in M2.3 rather than changing this deterministic contract.

### D-010 - Fixed-Size Performance Allocation

- Date: 2026-07-17
- Status: Accepted
- Decision: Poly mode delegates to JUCE's normal six-voice allocator. Mono, legato, and unison use a fixed 16-channel by 128-note held-note table; legato retargets the existing primary voice without restarting its envelopes, and unison starts the six voice pool with equal-power level compensation.
- Reason: This keeps the established polyphonic behavior intact while making performance-mode state deterministic and allocation-free on the audio thread.
- Consequence: Sustain-pedal and rapid/repeated-note coverage is now part of the M2 test suite; performance cost is measured separately in M2.6.

### D-011 - M2 Stress Benchmark Contract

- Date: 2026-07-17
- Status: Accepted
- Decision: Use `GrandProphet2Stress` as the reproducible CPU baseline: a 10-second six-voice, dual-oscillator, driven/resonant render at 96 kHz and 64-sample blocks.
- Reason: It exercises the current maximum polyphony and the expensive oscillator/mixer/filter path while remaining stable across local and CI builds.
- Consequence: Release real-time factor and finite output are reported by the benchmark; the metric is recorded per machine rather than enforced as a CI speed threshold.

### D-012 - M3 Patch-Port Contract

- Date: 2026-07-17
- Status: Accepted
- Decision: Patch endpoints use stable textual IDs and typed enum IDs, with direction, signal domain, rate, and normalled-input behavior declared in one production registry. Valid connections must satisfy domain compatibility and an explicit route allowlist.
- Reason: A fixed contract keeps patch-slot serialization, DSP routing, cable UI, and state migration aligned without letting unimplemented routes become accidentally available.
- Consequence: Global control may broadcast to per-voice control inputs; selected per-voice audio sources may feed selected per-voice control inputs. Per-voice signals never collapse into global destinations, and patch cables cannot use an input as a source or an output as a destination.

### D-013 - M3 Fixed Patch-Slot State

- Date: 2026-07-17
- Status: Accepted
- Decision: The plug-in owns 16 fixed patch slots outside the parameter layout. Each slot stores active state, stable textual source/destination IDs, bipolar amount, and additive/replace-normal mode; only contract-valid slots can be set or restored.
- Reason: This makes cables recallable now while avoiding a premature 80-plus-parameter automation surface before the host/UI behavior is defined.
- Consequence: State schema 2 contains exactly 16 slot records. Schema 1 sessions migrate to empty slots. Malformed schema 2 slot state rejects the entire state load without modifying the current processor state. Patch-slot mutations remain message/state-thread operations; M3.3 introduced the separate audio-thread-safe routing snapshot that DSP consumes.

### D-014 - M3 Normalled Route Runtime

- Date: 2026-07-17
- Status: Accepted
- Decision: M3.3 compiles active slots into a lock-free, packed runtime snapshot. Its first audible route is Filter Envelope to Filter Cutoff: additive slots sum with the existing filter-envelope amount; replace-normal slots suppress that normalled amount while still allowing additive slots to sum.
- Reason: This proves the cable model changes sound without exposing `ValueTree` or heap-backed graph state to the audio callback.
- Consequence: The audio thread performs one atomic snapshot read per block and receives plain voice settings. The snapshot is intentionally narrow and must be generalized in M3.4/M3.5 before more routes are activated.

### D-015 - M3 Global Mod-Wheel Route

- Date: 2026-07-17
- Status: Accepted
- Decision: CC1 is retained as one atomic global performance value and Mod Wheel-to-Filter Cutoff slot depths are compiled separately from the lock-free normalled-route snapshot. Every voice reads the same value at its block boundary.
- Reason: Global performance input needs no per-voice state, and keeping the dynamic source separate avoids heap-backed graph access or a wider non-lock-free snapshot.
- Consequence: Mod Wheel-to-Filter Cutoff is additive because this version has no existing mod-wheel normal to suppress; a `replace` slot for that route has the same audible result. Broader destination-normal replacement semantics remain deferred to M3.5/M3.7.

### D-016 - M3 Per-Voice Velocity Route

- Date: 2026-07-17
- Status: Accepted
- Decision: Velocity-to-Amplifier-Level is a per-voice replace-normal route. When active, its depth multiplies each voice's note-on velocity; without a cable, the existing velocity response is unchanged.
- Reason: This validates a voice-local patch source without changing the established no-cable instrument behavior.
- Consequence: The amplifier-level input retains its `replaceNormal` contract. A zero-depth cable silences the velocity contribution; multiple routes sum their depths before clamping the final amplitude.

### D-017 - M3 Audio-Rate Oscillator Route

- Date: 2026-07-17
- Status: Accepted
- Decision: Oscillator 2 audio may modulate Filter Cutoff at sample rate. The summed cable depth is clamped to [-1, 1], producing at most a +/-2-octave excursion per sample.
- Reason: This provides a musically useful fast-modulation route while bounding cutoff excursions and avoiding a dynamic patch graph in the audio callback.
- Consequence: The route is per voice, evaluated after oscillator 2 advances, and is limited to the explicit allowlist. Future audio-rate routes require the same finite-output and audible-difference coverage.

### D-018 - M3 Patch Graph Validation

- Date: 2026-07-17
- Status: Accepted
- Decision: Every patch-bank update is validated as a complete proposed slot set before it is committed or restored. Active cables map to a fixed DSP-node dependency graph, which rejects cycles; unsupported or malformed cable endpoints remain invalid before graph construction.
- Reason: Patch safety must hold for recalled states and future cable additions, not just one interactive slot edit. The graph check is allocation-free and never runs on the audio callback.
- Consequence: The current explicit route allowlist remains feed-forward. Future routes must declare source and destination node ownership, and a cyclic dependency is rejected before any runtime route snapshot is published.

### D-019 - M3 Dedicated Feedback Utility

- Date: 2026-07-17
- Status: Accepted
- Decision: Filter feedback is a direct `filter.feedback` control, limited to [-0.70, 0.70]. Each voice feeds its prior low-pass output through a fixed one-sample delay, soft-bounds the stored value, and resets that state when a voice starts or stops.
- Reason: Intentional feedback needs a musical, deterministic path without admitting arbitrary zero-delay cycles into the cable graph.
- Consequence: Feedback is host-automatable and visible in the Filter module. At zero depth it bypasses the feedback path exactly; positive and negative maximum depths are covered by finite-output and audible-difference regression tests.

### D-020 - M3 Patch Automation And State Migration

- Date: 2026-07-17
- Status: Accepted
- Decision: Each of the 16 patch slots has a stable bipolar host parameter ID for its depth. The audio thread combines those atomics with an atomically published structural slot configuration; schema 3 persists both forms, while schema 2 migrates serialized cable depths into the new parameter values.
- Reason: Host automation needs stable parameter identity, but the audio callback must not read mutable patch-bank or `ValueTree` data.
- Consequence: Endpoint, mode, and active state remain structural patch data; amount is automatable. Whole-slot edits are undoable, and tests cover automation, schema-2 migration, state recall, and undo/redo.

### D-021 - M3 Patch Bay Editor

- Date: 2026-07-17
- Status: Accepted
- Decision: The initial patch editor uses 16 selectable slots with source, destination, active, add/replace, and host-attached depth controls. Structural edits route through the processor undo manager; slot selection exposes active cables directly without a free-form drawing canvas.
- Reason: A constrained matrix is reliable across DAW editor lifecycles and preserves the explicit compatibility contract while still enabling Grandmother-style cable routing.
- Consequence: Invalid active connections are rejected and the editor refreshes to the last valid cable. A visual free-form cable canvas remains a later UX enhancement, not a DSP or state-model dependency.

### D-022 - M4 Dual Filter Topology

- Date: 2026-07-17
- Status: Accepted
- Decision: The voice now has a low-pass stage followed by an independently controlled high-pass stage. Routing modes are serial, reverse serial with bounded interstage saturation, and equal-mix parallel; serial is the default.
- Reason: The high-pass stage broadens the subtractive architecture while explicit routing modes create useful tonal families without changing existing patch behavior by default.
- Consequence: High-pass cutoff, routing, and existing filter controls are stable host parameters. Response, topology distinction, and finite output are regression tested.

### D-023 - M4 Per-Voice LFO

- Date: 2026-07-17
- Status: Accepted
- Decision: Each voice owns a note-reset sine LFO with direct rate, pitch-depth, and filter-depth controls. Pitch depth is bipolar in semitones; filter depth is bipolar in octaves.
- Reason: Per-voice LFO phase produces naturally independent modulation in polyphony while remaining deterministic and allocation-free.
- Consequence: The LFO is currently controlled directly through host parameters and the existing editor. The global synchronized LFO is complete; patch-source exposure is reserved for the M4.7 patch-port finalization.

### D-024 - M4 Global LFO Transport Sync

- Date: 2026-07-17
- Status: Accepted
- Decision: A shared sine LFO provides direct pitch and filter depths. In sync mode it locks one cycle to each host quarter note from PPQ position and BPM, with sample-time and free-rate fallbacks when timing data is unavailable.
- Reason: A global source needs predictable phase across all active voices and must remain useful in hosts that expose incomplete transport state.
- Consequence: The global LFO never reads transport state from a voice. The processor resolves phase once per block; voice rendering derives the per-sample shared phase from that block start.

### D-025 - M4 Auxiliary AD Envelope

- Date: 2026-07-17
- Status: Accepted
- Decision: Each voice owns a bounded linear auxiliary AD envelope with 1 ms to 5 s attack and decay, optional gate-held looping, and direct bipolar pitch and filter depths.
- Reason: A dedicated per-voice contour supplies rhythmic movement before the patch-port contract is expanded, while keeping the DSP state fixed-size and deterministic.
- Consequence: New notes retrigger the contour; loop restarts only after it reaches zero while its note gate remains held. Note release disables future loop cycles but allows an in-progress AD contour to finish. Its cable source/destination exposure remains deferred to M4.7.

### D-026 - M4 Poly Mod And Oscillator Shape

- Date: 2026-07-17
- Status: Accepted
- Decision: Poly Mod uses oscillator 2 and the filter envelope as per-voice sources with bounded bipolar direct depths for oscillator-1 pitch, pulse width, continuous shape, and both filter cutoffs. Oscillator-2-to-oscillator-1 paths read the prior oscillator-2 sample, defining a one-sample feedback-free delay.
- Reason: The bounded source/destination matrix provides audible audio-rate behavior without disrupting hard-sync ordering or introducing a general zero-delay graph.
- Consequence: Oscillator 1 now has a continuous bounded shape morph from the selected waveform toward its adjacent triangle/saw/pulse family. Pulse width remains independently controllable. All direct depths are host-automatable and finite-output tested.

### D-027 - M4 Patch-Port Finalization

- Date: 2026-07-17
- Status: Accepted
- Decision: Version-1 patch ports expose 20 stable endpoints. Auxiliary Envelope, Voice LFO, and Global LFO join existing oscillator-2 audio and filter-envelope sources; oscillator-1 shape and high-pass cutoff join the implemented destinations.
- Reason: The port set now covers every M4 modulation source and both direct/cable modulation paths while retaining the fixed 16-slot, graph-validated safety model.
- Consequence: The audio callback compiles bounded modulation amounts from the lock-free structural slot configuration and atomic depth parameters once per block. Patch routes are limited to explicitly rendered pitch, pulse-width, shape, low-pass, and high-pass targets.

### D-028 - M5 Shared Performance Clock And Pattern State

- Date: 2026-07-17
- Status: Accepted
- Decision: Arpeggiator and sequencer share a block-level musical clock that consumes host BPM, PPQ, and play state when supplied, otherwise advances at a deterministic 120 BPM fallback. Both tools use a sixteenth-note grid with bounded swing and gate timing; PPQ discontinuities and transport transitions explicitly release generated notes and restart scheduling.
- Reason: A single real-time-safe timing source prevents arpeggiator/sequencer drift and makes looping, seek, stop/start, and offline processing predictable.
- Consequence: The arpeggiator supports up, down, up/down, and deterministic random traversal across one to four octaves, with optional latch. The sequencer stores up to 64 fixed-size steps, each holding up to four MIDI notes plus pitch-semitone and filter-octave lanes. Step data is atomically packed for safe UI/audio access; schema 4 serializes and validates all pattern data. The first editor exposes a compact 16-step on/off grid while the complete four-note/lane format remains recallable through state and processor APIs.

### D-029 - M6 Effects And Output Chain

- Date: 2026-07-17
- Status: Accepted
- Decision: The post-voice chain is chorus, stereo ping-pong delay, spring-style reverb, then output drive and a bounded ceiling. Every stage has a bypass parameter and the Init preset leaves all effects disabled.
- Reason: This order preserves the dry synth as the primary instrument while supporting wide modulation, rhythmic echoes, and a shared space without uncontrolled feedback.
- Consequence: Effect memories allocate only during prepare, output peak/RMS is retained only in process memory for the UI, and the maximum reported tail is eight seconds. Regression coverage requires bypass transparency, finite output, ceiling protection, and audible tails.

### D-030 - M7 Factory Preset And Panel Baseline

- Date: 2026-07-17
- Status: Accepted
- Decision: The first factory bank is four deterministic recipes—Init, Brass Atlas, Neon Spring, and Sequence Study—presented through a preset selector with tag/favourite affordances. The panel uses warm paper surfaces, charcoal technical outlines, functional pastel modules, live output metering, and domain-coloured patch curves.
- Reason: A small, repeatable bank proves preset recall and makes the performance/effect additions immediately audible without introducing a file-system preset format before release compatibility is frozen.
- Consequence: Selecting a factory preset resets patch slots and the sequence to its documented default pattern. User-preset files, searchable tags, and canonical branding assets remain release-design work rather than hidden state mutations.

### D-006 - Product Name

- Date: 2026-07-17
- Status: Confirmed for development
- Decision: Use GRAND P2 by LUSKII as the project identity.
- Consequence: Complete brand and trademark review before commercial release or public marketing.

## Open Questions

These questions are recorded but should be answered only when their milestone needs them.

- Is six voices final, or should users be able to select a higher voice count?
- Is JUCE licensing compatible with the intended commercial or free distribution model?
- Which macOS and Windows versions will be supported at 1.0?
- Which oscillator and ladder-filter algorithms best meet the sound and CPU targets?
- Should patch amounts be automatable individually for all 16 slots?
- Which inputs break their normalled connection, and which always sum?
- What is the maximum accepted latency introduced by oversampling or effect processing?
- Are user preset files intended to be portable across operating systems?
- What UI reference was intended by "a refined version of this," and is that reference available locally?
- Will the product need copy protection, a serial number, or no licensing system?

## Current Focus

The user explicitly directed work through M2 before the remaining M0 FL Studio manual check and M1 listening evidence. Keep both checks open and run them against the current build.

M3 is complete in the `0.9.0` build: `PatchPort` owns stable endpoint IDs, domains, rates, normalled-input modes, and explicit route allowlists. `PatchSlotBank` provides 16 strictly validated, schema-3 serialized slots with schema-1/2 migration, whole-graph validation, host-automatable cable depths, undoable structural edits, and a basic patch-bay editor. The runtime supports normalled, global, per-voice, selected audio-rate modulation, and bounded dedicated feedback. M4 is complete in the `0.11.0` build: dual filters, local/global LFOs, loopable auxiliary AD, bounded Poly Mod, continuous oscillator-1 shape, and 20 finalized modulation ports all operate through direct controls and the patch engine. M5 is complete in the `0.12.0` build. M6 is complete in the `0.13.0` build with bypassable chorus, delay, spring-style reverb, output drive/protection, metering, and regression coverage. M7/M8 repository work now includes the production panel baseline, factory recipes, compatibility/privacy/release documentation, CI validation, and credential-gated signing scripts.

Next bounded task: **M8.3 release validation.** Run the manual host matrix on the supported DAWs/operating systems, then use the credentialed signing/notarization pipeline; approve canonical visual assets before claiming M7/M8 exit conditions.

## Session Handoff

### Last Session

- Initialized the Git repository and pinned JUCE `8.0.13` at commit `7c9d3783b127263d72bb65fe0a7e2dc8a02a7ac2` as `ThirdParty/JUCE`.
- Added CMake presets for macOS ARM64 Debug, macOS universal Release, and Windows x86-64 Release, plus a macOS/Windows GitHub Actions workflow.
- Implemented the M0 diagnostic MIDI-to-sine instrument, a single stable `master.outputGainDb` parameter, versioned state schema 1, and a minimal resizable diagnostic editor.
- Added automated tests for parameter identity, state rejection/round-trip, MIDI audio generation at multiple sample rates and block sizes, and gain automation.
- Validated macOS universal Release: all automated tests pass; the Standalone executable completed a three-second process smoke test; VST3 passes pluginval 1.0.4 at strictness 5; AU passes Apple's `auval`; VST3, AU, and Standalone binaries contain `arm64` and `x86_64` slices and pass deep strict code-signature verification.
- Installed current ARM64 Debug VST3 and AU bundles to `~/Library/Audio/Plug-Ins` using `scripts/install-dev-macos.sh`.
- GitHub Actions passed macOS universal and Windows x86-64 build, test, pluginval, and AU validation for the M0 commit.
- Implemented M1 `0.2.0`: a monophonic MIDI voice with anti-aliased triangle/saw/pulse oscillators, oscillator-2 tuning and hard sync, sub/noise mixer, calibrated drive, state-variable low-pass filter, filter/amp ADSRs, stable module-scoped parameter IDs, engineering UI, and focused DSP tests.
- Implemented M2 `0.3.0` initial increment: six concurrently allocated voices, note stealing, deterministic per-voice drift, pan spread, UI controls, and chord/stealing/release tests.
- Implemented M2 `0.4.0` performance increment: stable play-mode and glide parameters, Poly/Mono/Legato/Unison allocation, fixed-size held-note tracking, envelope-preserving legato, equal-power unison compensation, UI controls, and focused behavior tests.
- Implemented M2 `0.5.0` MIDI increment: sustain-pedal behavior, repeated-note reference counts, and rapid-MIDI coverage for the custom performance allocator.
- Completed M2: `GrandProphet2Stress` defines a 10-second six-voice 96 kHz/64-sample stress contract. On the Apple M4 Pro baseline, universal Release with LTO renders at `13.67x` real time with finite output; the fixed-size voice and performance state has no explicit render-loop allocation.
- Completed M3.1: Added the production `PatchPort` registry with 15 initial stable endpoints, typed signal domains/rates/directions, normalled input modes, and an explicit allowlist covering current performance, oscillator, envelope, filter, amplifier, pan, and hard-sync routes. The test suite validates IDs, uniqueness, normalled behavior, global-to-voice broadcast, audio-rate eligibility, gate paths, unsupported routes, and direction rejection.
- Completed M3.2: Added 16 fixed `PatchSlot` records to schema 2 state, with textual port identities, bipolar amount, add/replace-normal mode, strict state validation, and schema 1 migration to empty slots. This is intentionally not yet read by DSP.
- Completed M3.3: Added a lock-free packed patch-route snapshot. Filter Envelope-to-Filter Cutoff now renders as an additive or replace-normal cable, with no audio-thread access to serialized state and focused audible behavior tests.
- Completed M3.4: Added global CC1 tracking and an atomic Mod Wheel-to-Filter Cutoff depth. The route broadcasts to active voices and has focused rendering coverage.
- Completed M3.5: Added a per-voice Velocity-to-Amplifier-Level replace-normal route, retaining direct no-cable velocity and covering both behaviors in rendering tests.
- Completed M3.6: Added sample-rate Oscillator 2-to-Filter Cutoff modulation with +/-2-octave bounds and finite-output/audible-difference coverage.
- Completed M3.7: Added whole-bank dependency validation, including allocation-free cycle detection before structural routes are published.
- Completed M3.8: Added a bounded one-sample low-pass feedback utility, a direct host parameter, UI control, and maximum-depth finite-output coverage.
- Completed M3.9: Added 16 stable host automation parameters for patch depth, atomic runtime structural configuration, schema-2 migration, and undo/redo coverage for structural cable edits.
- Completed M3.10: Added the first patch-bay editor with 16 slots, validated endpoint selection, active/add-replace state, automated depth attachment, and undo/redo controls.
- Completed M4.5: Added a fixed-size, per-voice linear auxiliary AD envelope with 1 ms to 5 s attack/decay bounds, loop-while-gate-held behavior, direct bipolar pitch/filter depths, a dedicated editor module, and finite-output/loop continuation coverage. The editor now uses a four-column module layout to accommodate the envelope cleanly.
- Completed M4.6: Added direct, bipolar Poly Mod depths from oscillator 2 and filter envelope to oscillator-1 pitch, pulse width, continuous shape, and low-/high-pass cutoff. Oscillator-2 modulation of oscillator 1 has a defined one-sample delay; all routes are bounded and tested for finite, audible output.
- Completed M4.7: Finalized 20 stable M4 patch ports and implemented patch-engine rendering for Auxiliary Envelope, Voice LFO, and Global LFO sources plus oscillator-1 shape and high-pass destinations. M4 cable tests cover contract validation, audible modulation, and finite output.
- Completed M5: Added a shared real-time-safe musical clock, host PPQ/BPM/play-state synchronization with fallback timing, transport-jump note release, four-direction latch-capable arpeggiation, and a 64-step four-note sequencer with pitch/filter modulation lanes. Added ten stable performance parameters, schema 4 validated pattern state, compact 16-step editor controls, and focused tempo/seek/stop/offline-render tests.
- Completed M6: Added fixed-memory chorus, ping-pong delay, spring-style reverb, drive, ceiling protection, and output metering to the post-voice chain; all effects default to bypass and focused bypass/tail/protection tests pass.
- Advanced M7/M8: Added the technical-panel visual baseline, coloured patch curves, preset selector/favourite/tag surface, four deterministic factory recipes, release/compatibility/privacy documentation, and macOS/Windows credential-gated signing scripts. Remaining M7/M8 exit work requires brand approval, signing credentials, clean machines, and manual DAW validation.

### Resume Instructions

1. Read this document and inspect the workspace for changes made after its Last updated date.
2. Confirm the Current Focus still matches completed work.
3. Run the credentialed M8 signing/notarization and manual DAW compatibility matrix. Obtain canonical brand-asset approval before closing M7. Then return to M1.7/M1.10 evidence collection and the outstanding FL Studio manual smoke test.
4. Keep the task within its stated exit condition.
5. Update this handoff, relevant decisions, task states, and Last updated before ending the session.

### Known Blockers

- FL Studio 2026 manual scan/play/automation/save-reopen validation is pending.
- Manual listening, aliasing, and CPU baselines for M1 have not yet been recorded.
- The intended UI reference image or artifact is not present in the workspace.

## Document History

| Version | Date | Summary |
| --- | --- | --- |
| 0.1.0 | 2026-07-17 | Initial product requirements, architecture direction, milestone plan, decisions, and session handoff |
| 0.2.0 | 2026-07-17 | Implemented M0 foundation, accepted framework and wrapper decisions, and recorded local validation and remaining host checks |
| 0.3.0 | 2026-07-17 | Implemented M1 monophonic dry-voice prototype, parameter/UI contract, DSP tests, and low-pass prototype decision |
| 0.4.0 | 2026-07-17 | Implemented initial M2 six-voice allocation, deterministic variation, pan spread, and allocation tests |
| 0.5.0 | 2026-07-17 | Implemented M2 performance allocation, play modes, glide, unison compensation, and behavior tests |
| 0.6.0 | 2026-07-17 | Implemented M2 performance MIDI edge-case handling and test coverage |
| 0.7.0 | 2026-07-17 | Completed M2 stress contract, baseline measurement, and cross-platform benchmark build coverage |
| 0.8.0 | 2026-07-17 | Completed M3.1 stable patch-port registry, explicit compatibility policy, normalled-input contract, and tests |
| 0.9.0 | 2026-07-17 | Completed M3.2 fixed serialized patch slots, schema 2 migration, validation, and state tests |
| 1.0.0 | 2026-07-17 | Completed M3.3 lock-free runtime snapshot and audible normalled Filter Envelope-to-Filter Cutoff route |
| 1.1.0 | 2026-07-17 | Completed M3.4 global Mod Wheel-to-Filter Cutoff broadcast routing and tests |
| 1.2.0 | 2026-07-17 | Completed M3.5 per-voice Velocity-to-Amplifier-Level replace-normal routing and tests |
| 1.3.0 | 2026-07-17 | Completed M3.6 bounded audio-rate Oscillator 2-to-Filter Cutoff routing and tests |
| 1.4.0 | 2026-07-17 | Completed M3.7 whole-bank graph validation and cycle detection |
| 1.5.0 | 2026-07-17 | Completed M3.8 bounded one-sample filter feedback utility and tests |
| 1.6.0 | 2026-07-17 | Completed M3.9 patch-depth automation, schema migration, and undo tests |
| 1.7.0 | 2026-07-17 | Completed M3.10 patch-bay matrix editor and M3 exit condition |
| 1.8.0 | 2026-07-17 | Completed M4.1 high-pass filter, M4.2 routing modes, and M4.3 per-voice LFO |
| 1.9.0 | 2026-07-17 | Completed M4.4 global LFO with host transport synchronization |
| 1.9.1 | 2026-07-17 | Aligned the M4 handoff with the approved milestone sequence; M4.5 is the auxiliary loopable AD envelope |
| 2.0.0 | 2026-07-17 | Completed M4.5 loopable auxiliary AD envelope, direct modulation controls, editor module, and finite-output coverage |
| 2.1.0 | 2026-07-17 | Completed M4 Poly Mod, continuous oscillator shape, and finalized 20-port patch contract |
| 2.1.1 | 2026-07-17 | Renamed the product to GRAND P2 and made approved logo/asset creation an explicit M7.1 deliverable |
| 2.2.0 | 2026-07-17 | Completed M5 shared performance clock, arpeggiator, sequencer, lanes, state, editor, and transport/offline coverage |
| 2.2.1 | 2026-07-17 | Recorded the complete GRAND P2 technical-manual visual brief, originality boundary, UI component language, patch palette, and asset-generation rules for M7.1 |
| 2.2.2 | 2026-07-17 | Added the exhaustive point-by-point GRAND P2 reference-analysis checklist so every approved visual requirement is binding for M7.1 |
| 2.4.0 | 2026-07-17 | Completed M6 effects/output; added M7 factory-preset/panel baseline and M8 release, privacy, compatibility, and signing preparation |

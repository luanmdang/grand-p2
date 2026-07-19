# Factory presets

GRAND P2 ships with 31 curated factory programs. The bank replaces the earlier
84-program library: instead of procedurally expanded recipes, every preset is
an explicit, hand-voiced parameter set with its patch cables stored alongside,
tuned against the plate reverb, analog delay, ensemble chorus, and look-ahead
limiter introduced in the premium-polish milestone.

The bank is curated from two sources:

- **The community Moog Grandmother patch library** — every community-rated
  patch was imported and converted (23 patches).
- **Legendary-synth tributes** — patches closely modeled on classic analog
  machines: Moog Taurus and Minimoog-style basses, the TB-303, the CS-80
  (Blade Runner), Oberheim OB-Xa, Wendy Carlos-style Moog brass, the Alpha
  Juno rave hoover, and Berlin School sequencer drones. All are "inspired by"
  voicings; no trademarked emulation is claimed.

## Program map

| Program | Category | Preset | Notes |
| --- | --- | --- | --- |
| 01 | Utility | Init | All defaults, no cables |
| 02–09 | Bass | Thick Bass, Taurus Bass, Acid Bass, Gritty Bass, Deep House Bass, Sub Drone, Wobbly Bass, Moog FM Bass | Mono modes, glide, drive; Acid Bass wires MOD WHEEL → CUTOFF, Wobbly Bass wires GLOBAL LFO → CUTOFF, Moog FM Bass wires OSC2 AUDIO → OSC1 PITCH |
| 10–17 | Lead | Bright Saw Lead, Hollow Square Lead, Vibrato Lead, Sync Lead, Blade Runner Lead, Oberheim Lead, Switched On Brass, Rave Hoover | Sync Lead and Rave Hoover use hard sync with an envelope-driven sync dive; Rave Hoover plays in unison mode |
| 18–22 | Pad | Ethereal Pad, Slow Swell, Lake Echo, Berlin School, Aqueous | Slow LFO cutoff breathing, wide pan spread, plate reverb and long delays |
| 23–27 | Keys | Buzzy Keys, Hollow Organ, Mellow Rhodes, Vox Organ, Roygbiv | Velocity → VCA (replace mode) on Buzzy Keys and Mellow Rhodes; Roygbiv adds LFO pulse-width motion |
| 28 | Arp / Seq | Moroder Sequence | Built-in arpeggiator (up, 2 octaves) with ping-pong delay |
| 29–31 | FX | White Wind, Alien Voice, Laser Zap | Noise-based weather, looping-envelope pitch modulation |

Nineteen of the 31 programs restore at least one visible patch cable.

## Grandmother conversion reference

Values were converted from the Grandmother library's normalized knobs to
GRAND P2's real-world units, then adjusted by ear:

| Grandmother field | GRAND P2 parameter | Conversion |
| --- | --- | --- |
| Octave 32′/16′/8′/4′/2′ | `osc*.octave` | −2 / −1 / 0 / +1 / +2 |
| Waveform triangle / sawtooth / square / narrowPulse | `osc*.waveform` (+ `pulseWidth`) | 0 / 1 / 2 (PW 0.5) / 2 (PW ≈ 0.15–0.18) |
| Osc 2 frequency knob | `osc2.semitone` + `osc2.fineCents` | ±7 st span around center |
| Mixer level 0–1 | `osc*.levelDb` etc. | ≤ 0.02 → −60 dB, else `20·log10(v) − 4` trim |
| Filter cutoff 0–1 | `filter.cutoffHz` | `20 · 10^(3v)` Hz (log 20 Hz–20 kHz) |
| Resonance 0–1 | `filter.resonance` | `v · 0.9` |
| KBD tracking off / half / 1:1 | `filter.keyTracking` | 0 / 0.5 / 1 |
| ADSR knobs 0–1 | `*.…Seconds` | ≈ `5 · v^2.5` s, then voiced by ear |
| VCA mode drone | amp envelope | sustain 1.0, slow attack, release ≥ 0.5 s |
| Mod rate 0–1 | LFO rate | `0.05 · 600^v` Hz |
| Reverb mix | `effects.reverb.mix` | `v · 0.85`, enabled above 0.05 |

Cable routing approximations (constrained to GRAND P2's supported routes):

| Grandmother cable | GRAND P2 route |
| --- | --- |
| MOD WAVE → CUTOFF | GLOBAL LFO → FILTER CUTOFF |
| MOD WAVE → OSC PITCH / PWM | VOICE LFO → OSC1 PITCH / PULSE WIDTH |
| MOD S/H → anything | Looping AUX ENVELOPE → same destination (no S&H source exists) |
| ±ENV → destination | FILTER ENVELOPE → destination (negative amount for −ENV) |
| KB VEL → VCA | VELOCITY → AMP LEVEL (replace mode) |
| KB VEL → CUTOFF | Unsupported route: approximated with envelope amount + velocity → VCA |
| OSC WAVE → LIN FM / PITCH | OSC2 AUDIO → OSC1 PITCH (osc 2 is the audio-rate source) |
| ATT chains | Attenuation folded into the cable's stored depth |
| GATE → ENV TRIG | Dropped (implicit in this engine) |

## Session compatibility

Saved sessions restore their full parameter state and patch cables from the
session data regardless of the factory bank, so old projects keep their exact
sound. A stored program index outside the new 31-program range falls back to
program 1 (Init) for the browser highlight only; the audio is unaffected. The
state schema version is unchanged (5).

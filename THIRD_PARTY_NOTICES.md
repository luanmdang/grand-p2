# Third-Party Notices

## JUCE 8.0.13

GRAND P2 uses JUCE 8.0.13, pinned at commit `7c9d3783b127263d72bb65fe0a7e2dc8a02a7ac2` in `ThirdParty/JUCE`.

JUCE is dual licensed. This project is intended to use the JUCE Starter commercial license while it remains eligible. Before external distribution, confirm current eligibility and license terms at <https://juce.com/legal/juce-8-licence/>.

## Instrument Sans

GRAND P2 embeds Instrument Sans Regular, Medium, SemiBold, and Bold. Instrument Sans was designed by Rodrigo Fuenzalida with direction from Jordan Egstad and is distributed under the SIL Open Font License, Version 1.1.

The bundled license is available at `Source/Assets/Fonts/OFL-InstrumentSans.txt`. Upstream source: <https://github.com/Instrument/instrument-sans>.

## pluginval 1.0.4

CI downloads pluginval 1.0.4 only for validation. It is not bundled with GRAND P2.

- macOS archive SHA-256: `3c4c533bda0c5059eea3ddaea752d757ee2025041f0f47e6bcb0e87f6082b29f`
- Windows archive SHA-256: `c08e61ce3b96db41636f8ec7e76f4c7e2c13ebdac7fa1b5a1f52b4f32ec715ab`

## Surge XT (ported DSP algorithms)

`Source/LadderFilter.h` contains a scalar port of the Huovilainen-model vintage
ladder filter from the Surge Synthesizer Team's Surge XT
(<https://github.com/surge-synthesizer/surge>,
`src/common/dsp/filters/VintageLadders.cpp`), which in turn builds on
Antti Huovilainen's non-linear Moog ladder model (DAFx-04) and the
moogladders reference collection. Surge XT is licensed under the
GNU General Public License v3.0 or later.

Because GRAND P2 incorporates this GPL-licensed code, GRAND P2 as a whole is
distributed under the GNU General Public License v3.0 (see `LICENSE`).
Corresponding source must accompany binary distributions.

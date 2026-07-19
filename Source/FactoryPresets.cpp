#include "FactoryPresets.h"

#include "ParameterIds.h"

#include <array>

namespace gp2
{
namespace
{
namespace id = gp2::parameter;
using FP = FactoryPresetParameter;
using Cable = FactoryPresetPatch;
constexpr auto additive = PatchConnectionMode::additive;
constexpr auto replaceNormal = PatchConnectionMode::replaceNormal;

// The bank is curated from the community Moog Grandmother patch library
// (every community-rated patch) plus tributes to legendary analog machines.
// Values were converted from the Grandmother's normalized knobs to this
// engine's real-world units and then voiced by hand against the plate
// reverb, analog delay, and ensemble chorus.

// ---- Bass ----------------------------------------------------------------

constexpr std::array thickBassParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1LevelDb, -4.0f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2Octave, -1.0f },
    FP { id::osc2FineCents, -28.0f },    FP { id::osc2LevelDb, -9.0f },
    FP { id::subLevelDb, -18.0f },
    FP { id::filterCutoffHz, 300.0f },   FP { id::filterResonance, 0.22f },
    FP { id::filterKeyTracking, 0.5f },  FP { id::filterEnvelopeAmount, 0.7f },
    FP { id::filterAttackSeconds, 0.005f }, FP { id::filterDecaySeconds, 0.45f },
    FP { id::filterSustain, 0.25f },     FP { id::filterReleaseSeconds, 0.3f },
    FP { id::ampAttackSeconds, 0.003f }, FP { id::ampDecaySeconds, 0.4f },
    FP { id::ampSustain, 0.6f },         FP { id::ampReleaseSeconds, 0.18f },
    FP { id::voicePlayMode, 1.0f },      FP { id::voiceGlideSeconds, 0.02f },
    FP { id::voicePanSpread, 0.15f },    FP { id::voiceDriftCents, 2.5f },
    FP { id::outputDrive, 1.7f },
};

constexpr std::array taurusBassParams {
    FP { id::osc1Waveform, 0.0f },       FP { id::osc1Octave, -2.0f },
    FP { id::osc1LevelDb, -3.0f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2Octave, -2.0f },
    FP { id::osc2LevelDb, -11.0f },
    FP { id::drive, 1.6f },
    FP { id::filterCutoffHz, 130.0f },   FP { id::filterResonance, 0.13f },
    FP { id::filterKeyTracking, 0.0f },  FP { id::filterEnvelopeAmount, 0.5f },
    FP { id::filterAttackSeconds, 0.003f }, FP { id::filterDecaySeconds, 0.5f },
    FP { id::filterSustain, 0.3f },      FP { id::filterReleaseSeconds, 0.4f },
    FP { id::ampAttackSeconds, 0.002f }, FP { id::ampDecaySeconds, 0.5f },
    FP { id::ampSustain, 0.75f },        FP { id::ampReleaseSeconds, 0.25f },
    FP { id::voicePlayMode, 1.0f },      FP { id::voiceGlideSeconds, 0.05f },
    FP { id::voicePanSpread, 0.1f },     FP { id::voiceDriftCents, 2.0f },
    FP { id::outputDrive, 2.2f },
};

constexpr std::array acidBassParams {
    FP { id::osc1Waveform, 2.0f },       FP { id::osc1PulseWidth, 0.17f },
    FP { id::osc1LevelDb, -4.0f },
    FP { id::filterCutoffHz, 150.0f },   FP { id::filterResonance, 0.72f },
    FP { id::filterKeyTracking, 0.0f },  FP { id::filterEnvelopeAmount, 0.85f },
    FP { id::filterAttackSeconds, 0.001f }, FP { id::filterDecaySeconds, 0.28f },
    FP { id::filterSustain, 0.0f },      FP { id::filterReleaseSeconds, 0.1f },
    FP { id::ampAttackSeconds, 0.001f }, FP { id::ampDecaySeconds, 0.3f },
    FP { id::ampSustain, 0.35f },        FP { id::ampReleaseSeconds, 0.08f },
    FP { id::voicePlayMode, 1.0f },      FP { id::voiceGlideSeconds, 0.06f },
    FP { id::voicePanSpread, 0.1f },
    FP { id::outputDrive, 2.4f },
    FP { id::delayEnabled, 1.0f },       FP { id::delayMix, 0.16f },
    FP { id::delayTimeSeconds, 0.17f },  FP { id::delayFeedback, 0.3f },
    FP { id::delayTone, 0.7f },
};

constexpr std::array acidBassPatches {
    Cable { PatchPortId::modWheel, PatchPortId::filterCutoff, 0.5f, additive },
};

constexpr std::array grittyBassParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1LevelDb, -3.5f },
    FP { id::osc2Waveform, 2.0f },       FP { id::osc2FineCents, 14.0f },
    FP { id::osc2LevelDb, -4.5f },
    FP { id::noiseLevelDb, -22.0f },     FP { id::drive, 3.2f },
    FP { id::filterCutoffHz, 480.0f },   FP { id::filterResonance, 0.25f },
    FP { id::filterKeyTracking, 0.5f },  FP { id::filterEnvelopeAmount, 0.5f },
    FP { id::filterDecaySeconds, 0.3f }, FP { id::filterSustain, 0.4f },
    FP { id::ampAttackSeconds, 0.001f }, FP { id::ampDecaySeconds, 0.25f },
    FP { id::ampSustain, 0.8f },         FP { id::ampReleaseSeconds, 0.1f },
    FP { id::voicePlayMode, 1.0f },      FP { id::voicePanSpread, 0.15f },
    FP { id::outputDrive, 2.8f },
};

constexpr std::array deepHouseBassParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1Octave, -1.0f },
    FP { id::osc1LevelDb, -4.0f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2Octave, -1.0f },
    FP { id::osc2FineCents, -14.0f },    FP { id::osc2LevelDb, -17.0f },
    FP { id::filterCutoffHz, 170.0f },   FP { id::filterResonance, 0.15f },
    FP { id::filterKeyTracking, 0.5f },  FP { id::filterEnvelopeAmount, 0.5f },
    FP { id::filterAttackSeconds, 0.002f }, FP { id::filterDecaySeconds, 0.35f },
    FP { id::filterSustain, 0.15f },     FP { id::filterReleaseSeconds, 0.2f },
    FP { id::ampAttackSeconds, 0.001f }, FP { id::ampDecaySeconds, 0.5f },
    FP { id::ampSustain, 0.65f },        FP { id::ampReleaseSeconds, 0.12f },
    FP { id::voicePlayMode, 1.0f },      FP { id::voicePanSpread, 0.1f },
    FP { id::outputDrive, 1.5f },
};

constexpr std::array subDroneParams {
    FP { id::osc1Waveform, 0.0f },       FP { id::osc1Octave, -2.0f },
    FP { id::osc1LevelDb, -3.0f },
    FP { id::osc2Waveform, 0.0f },       FP { id::osc2Octave, -2.0f },
    FP { id::osc2FineCents, 4.0f },      FP { id::osc2LevelDb, -13.0f },
    FP { id::subLevelDb, -10.0f },
    FP { id::filterCutoffHz, 110.0f },   FP { id::filterResonance, 0.08f },
    FP { id::filterKeyTracking, 0.0f },  FP { id::filterEnvelopeAmount, 0.2f },
    FP { id::ampAttackSeconds, 0.06f },  FP { id::ampDecaySeconds, 0.4f },
    FP { id::ampSustain, 0.9f },         FP { id::ampReleaseSeconds, 0.5f },
    FP { id::voicePanSpread, 0.2f },
    FP { id::outputDrive, 1.3f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.13f },
    FP { id::reverbTime, 0.5f },         FP { id::reverbTone, 0.4f },
};

constexpr std::array wobblyBassParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1LevelDb, -4.5f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2Octave, -1.0f },
    FP { id::osc2FineCents, -14.0f },    FP { id::osc2LevelDb, -11.0f },
    FP { id::filterCutoffHz, 200.0f },   FP { id::filterResonance, 0.35f },
    FP { id::filterKeyTracking, 0.5f },  FP { id::filterEnvelopeAmount, 0.4f },
    FP { id::ampAttackSeconds, 0.002f }, FP { id::ampDecaySeconds, 0.3f },
    FP { id::ampSustain, 0.7f },         FP { id::ampReleaseSeconds, 0.12f },
    FP { id::globalLfoRateHz, 3.2f },
    FP { id::voicePlayMode, 1.0f },      FP { id::voicePanSpread, 0.15f },
    FP { id::outputDrive, 1.9f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.1f },
    FP { id::reverbTime, 0.45f },
};

constexpr std::array wobblyBassPatches {
    Cable { PatchPortId::globalLfo, PatchPortId::filterCutoff, 0.55f, additive },
};

constexpr std::array moogFmBassParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1Octave, -2.0f },
    FP { id::osc1LevelDb, -4.0f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2Octave, -1.0f },
    FP { id::filterCutoffHz, 200.0f },   FP { id::filterResonance, 0.18f },
    FP { id::filterKeyTracking, 0.0f },  FP { id::filterEnvelopeAmount, 0.6f },
    FP { id::filterAttackSeconds, 0.001f }, FP { id::filterDecaySeconds, 0.3f },
    FP { id::filterSustain, 0.1f },      FP { id::filterReleaseSeconds, 0.15f },
    FP { id::ampAttackSeconds, 0.001f }, FP { id::ampDecaySeconds, 0.35f },
    FP { id::ampSustain, 0.3f },         FP { id::ampReleaseSeconds, 0.1f },
    FP { id::voicePlayMode, 1.0f },      FP { id::voicePanSpread, 0.1f },
    FP { id::outputDrive, 2.0f },
};

constexpr std::array moogFmBassPatches {
    Cable { PatchPortId::oscillator2Audio, PatchPortId::oscillator1Pitch, 0.55f, additive },
};

// ---- Lead ----------------------------------------------------------------

constexpr std::array brightSawLeadParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1Octave, 1.0f },
    FP { id::osc1LevelDb, -4.5f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2Octave, 1.0f },
    FP { id::osc2FineCents, -14.0f },    FP { id::osc2LevelDb, -13.0f },
    FP { id::filterCutoffHz, 3800.0f },  FP { id::filterResonance, 0.13f },
    FP { id::filterKeyTracking, 1.0f },  FP { id::filterEnvelopeAmount, 0.3f },
    FP { id::ampAttackSeconds, 0.002f }, FP { id::ampDecaySeconds, 0.25f },
    FP { id::ampSustain, 0.8f },         FP { id::ampReleaseSeconds, 0.15f },
    FP { id::voicePanSpread, 0.3f },
    FP { id::delayEnabled, 1.0f },       FP { id::delayMix, 0.22f },
    FP { id::delayTimeSeconds, 0.3f },   FP { id::delayFeedback, 0.32f },
    FP { id::delayTone, 0.6f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.12f },
    FP { id::reverbTime, 0.45f },
};

constexpr std::array brightSawLeadPatches {
    Cable { PatchPortId::modWheel, PatchPortId::filterCutoff, 0.4f, additive },
};

constexpr std::array hollowSquareLeadParams {
    FP { id::osc1Waveform, 2.0f },       FP { id::osc1LevelDb, -5.0f },
    FP { id::osc2Waveform, 2.0f },       FP { id::osc2FineCents, 3.0f },
    FP { id::osc2LevelDb, -9.0f },
    FP { id::filterCutoffHz, 950.0f },   FP { id::filterResonance, 0.18f },
    FP { id::filterKeyTracking, 1.0f },  FP { id::filterEnvelopeAmount, 0.25f },
    FP { id::ampAttackSeconds, 0.002f }, FP { id::ampDecaySeconds, 0.2f },
    FP { id::ampSustain, 0.75f },        FP { id::ampReleaseSeconds, 0.15f },
    FP { id::voicePanSpread, 0.25f },
    FP { id::outputDrive, 1.3f },
    FP { id::delayEnabled, 1.0f },       FP { id::delayMix, 0.18f },
    FP { id::delayTimeSeconds, 0.14f },  FP { id::delayFeedback, 0.18f },
    FP { id::delayTone, 0.55f },         FP { id::delayPingPong, 0.0f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.1f },
};

constexpr std::array vibratoLeadParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1LevelDb, -4.0f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2FineCents, -14.0f },
    FP { id::osc2LevelDb, -17.0f },
    FP { id::filterCutoffHz, 1900.0f },  FP { id::filterResonance, 0.18f },
    FP { id::filterKeyTracking, 1.0f },  FP { id::filterEnvelopeAmount, 0.3f },
    FP { id::ampAttackSeconds, 0.003f }, FP { id::ampDecaySeconds, 0.2f },
    FP { id::ampSustain, 0.85f },        FP { id::ampReleaseSeconds, 0.18f },
    FP { id::voiceLfoRateHz, 5.6f },     FP { id::voiceLfoPitchSemitones, 0.3f },
    FP { id::voicePlayMode, 2.0f },      FP { id::voiceGlideSeconds, 0.03f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.13f },
    FP { id::reverbTime, 0.45f },
};

constexpr std::array syncLeadParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1LevelDb, -60.0f },
    FP { id::osc2HardSync, 1.0f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2Octave, 1.0f },
    FP { id::osc2Semitone, 3.0f },       FP { id::osc2FineCents, -20.0f },
    FP { id::osc2LevelDb, -4.0f },
    FP { id::filterCutoffHz, 1400.0f },  FP { id::filterResonance, 0.27f },
    FP { id::filterKeyTracking, 1.0f },  FP { id::filterEnvelopeAmount, 0.4f },
    FP { id::filterDecaySeconds, 0.35f }, FP { id::filterSustain, 0.2f },
    FP { id::ampAttackSeconds, 0.001f }, FP { id::ampDecaySeconds, 0.2f },
    FP { id::ampSustain, 0.85f },        FP { id::ampReleaseSeconds, 0.1f },
    FP { id::voicePanSpread, 0.3f },
    FP { id::outputDrive, 1.6f },
    FP { id::delayEnabled, 1.0f },       FP { id::delayMix, 0.15f },
    FP { id::delayTimeSeconds, 0.22f },  FP { id::delayFeedback, 0.25f },
};

constexpr std::array syncLeadPatches {
    // A small downward master-pitch sweep against the fixed slave is the
    // classic sync dive.
    Cable { PatchPortId::filterEnvelope, PatchPortId::oscillator1Pitch, -0.22f, additive },
};

constexpr std::array bladeRunnerLeadParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1LevelDb, -6.0f },
    FP { id::osc2Waveform, 0.0f },       FP { id::osc2FineCents, -28.0f },
    FP { id::osc2LevelDb, -7.0f },
    FP { id::filterCutoffHz, 750.0f },   FP { id::filterResonance, 0.2f },
    FP { id::filterKeyTracking, 1.0f },  FP { id::filterEnvelopeAmount, 0.4f },
    FP { id::filterAttackSeconds, 0.15f }, FP { id::filterDecaySeconds, 0.6f },
    FP { id::filterSustain, 0.5f },      FP { id::filterReleaseSeconds, 0.8f },
    FP { id::ampAttackSeconds, 0.12f },  FP { id::ampDecaySeconds, 0.4f },
    FP { id::ampSustain, 0.8f },         FP { id::ampReleaseSeconds, 0.9f },
    FP { id::voiceLfoRateHz, 0.4f },     FP { id::voiceLfoPitchSemitones, 0.12f },
    FP { id::voicePanSpread, 0.6f },     FP { id::voiceDriftCents, 5.0f },
    FP { id::chorusEnabled, 1.0f },      FP { id::chorusMix, 0.2f },
    FP { id::chorusRateHz, 0.3f },       FP { id::chorusDepth, 0.25f },
    FP { id::delayEnabled, 1.0f },       FP { id::delayMix, 0.3f },
    FP { id::delayTimeSeconds, 0.42f },  FP { id::delayFeedback, 0.4f },
    FP { id::delayTone, 0.5f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.5f },
    FP { id::reverbTime, 0.75f },        FP { id::reverbTone, 0.55f },
};

constexpr std::array bladeRunnerLeadPatches {
    Cable { PatchPortId::modWheel, PatchPortId::filterCutoff, 0.45f, additive },
};

constexpr std::array oberheimLeadParams {
    FP { id::osc1Waveform, 2.0f },       FP { id::osc1LevelDb, -5.0f },
    FP { id::osc2Waveform, 2.0f },       FP { id::osc2PulseWidth, 0.18f },
    FP { id::osc2FineCents, -42.0f },    FP { id::osc2LevelDb, -6.5f },
    FP { id::filterCutoffHz, 1200.0f },  FP { id::filterResonance, 0.18f },
    FP { id::filterKeyTracking, 1.0f },  FP { id::filterEnvelopeAmount, 0.35f },
    FP { id::ampAttackSeconds, 0.005f }, FP { id::ampDecaySeconds, 0.3f },
    FP { id::ampSustain, 0.75f },        FP { id::ampReleaseSeconds, 0.25f },
    FP { id::voiceLfoRateHz, 0.8f },     FP { id::voicePanSpread, 0.5f },
    FP { id::chorusEnabled, 1.0f },      FP { id::chorusMix, 0.3f },
    FP { id::chorusRateHz, 0.5f },       FP { id::chorusDepth, 0.35f },
    FP { id::outputDrive, 1.5f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.14f },
};

constexpr std::array oberheimLeadPatches {
    Cable { PatchPortId::voiceLfo, PatchPortId::oscillator1PulseWidth, 0.3f, additive },
};

constexpr std::array switchedOnBrassParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1LevelDb, -4.0f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2FineCents, 8.0f },
    FP { id::osc2LevelDb, -9.0f },
    FP { id::filterCutoffHz, 950.0f },   FP { id::filterResonance, 0.3f },
    FP { id::filterKeyTracking, 1.0f },  FP { id::filterEnvelopeAmount, 0.6f },
    FP { id::filterAttackSeconds, 0.02f }, FP { id::filterDecaySeconds, 0.35f },
    FP { id::filterSustain, 0.4f },      FP { id::filterReleaseSeconds, 0.2f },
    FP { id::ampAttackSeconds, 0.03f },  FP { id::ampDecaySeconds, 0.3f },
    FP { id::ampSustain, 0.6f },         FP { id::ampReleaseSeconds, 0.2f },
    FP { id::globalLfoRateHz, 0.9f },
    FP { id::voicePanSpread, 0.3f },
    FP { id::outputDrive, 1.8f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.1f },
    FP { id::reverbTime, 0.4f },
};

constexpr std::array switchedOnBrassPatches {
    Cable { PatchPortId::globalLfo, PatchPortId::filterCutoff, 0.28f, additive },
};

constexpr std::array raveHooverParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1LevelDb, -60.0f },
    FP { id::osc2HardSync, 1.0f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2Octave, 1.0f },
    FP { id::osc2Semitone, 1.0f },       FP { id::osc2FineCents, 12.0f },
    FP { id::osc2LevelDb, -3.5f },
    FP { id::filterCutoffHz, 480.0f },   FP { id::filterResonance, 0.42f },
    FP { id::filterKeyTracking, 1.0f },  FP { id::filterEnvelopeAmount, 0.65f },
    FP { id::filterAttackSeconds, 0.005f }, FP { id::filterDecaySeconds, 0.5f },
    FP { id::filterSustain, 0.35f },     FP { id::filterReleaseSeconds, 0.3f },
    FP { id::ampAttackSeconds, 0.002f }, FP { id::ampDecaySeconds, 0.3f },
    FP { id::ampSustain, 0.55f },        FP { id::ampReleaseSeconds, 0.15f },
    FP { id::voicePlayMode, 3.0f },      FP { id::unisonDetuneCents, 22.0f },
    FP { id::outputDrive, 2.1f },
    FP { id::delayEnabled, 1.0f },       FP { id::delayMix, 0.2f },
    FP { id::delayTimeSeconds, 0.28f },  FP { id::delayFeedback, 0.45f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.12f },
    FP { id::reverbTime, 0.5f },
};

constexpr std::array raveHooverPatches {
    Cable { PatchPortId::filterEnvelope, PatchPortId::oscillator1Pitch, -0.3f, additive },
};

// ---- Pad -----------------------------------------------------------------

constexpr std::array etherealPadParams {
    FP { id::osc1Waveform, 0.0f },       FP { id::osc1LevelDb, -6.0f },
    FP { id::osc2Waveform, 0.0f },       FP { id::osc2FineCents, -14.0f },
    FP { id::osc2LevelDb, -6.0f },
    FP { id::filterCutoffHz, 400.0f },   FP { id::filterResonance, 0.18f },
    FP { id::filterKeyTracking, 0.5f },  FP { id::filterEnvelopeAmount, 0.3f },
    FP { id::filterAttackSeconds, 0.8f }, FP { id::filterDecaySeconds, 1.2f },
    FP { id::filterSustain, 0.6f },      FP { id::filterReleaseSeconds, 2.0f },
    FP { id::ampAttackSeconds, 0.6f },   FP { id::ampDecaySeconds, 0.5f },
    FP { id::ampSustain, 0.85f },        FP { id::ampReleaseSeconds, 2.2f },
    FP { id::globalLfoRateHz, 0.11f },
    FP { id::voicePanSpread, 0.9f },     FP { id::voiceDriftCents, 6.0f },
    FP { id::chorusEnabled, 1.0f },      FP { id::chorusMix, 0.3f },
    FP { id::chorusRateHz, 0.3f },       FP { id::chorusDepth, 0.4f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.45f },
    FP { id::reverbTime, 0.68f },        FP { id::reverbTone, 0.6f },
};

constexpr std::array etherealPadPatches {
    Cable { PatchPortId::globalLfo, PatchPortId::filterCutoff, 0.32f, additive },
};

constexpr std::array slowSwellParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1LevelDb, -5.0f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2FineCents, -42.0f },
    FP { id::osc2LevelDb, -5.0f },
    FP { id::filterCutoffHz, 480.0f },   FP { id::filterResonance, 0.09f },
    FP { id::filterKeyTracking, 0.5f },  FP { id::filterEnvelopeAmount, 0.4f },
    FP { id::filterAttackSeconds, 2.0f }, FP { id::filterDecaySeconds, 0.6f },
    FP { id::filterSustain, 0.7f },      FP { id::filterReleaseSeconds, 2.2f },
    FP { id::ampAttackSeconds, 2.1f },   FP { id::ampDecaySeconds, 0.4f },
    FP { id::ampSustain, 0.8f },         FP { id::ampReleaseSeconds, 2.2f },
    FP { id::voicePanSpread, 0.85f },    FP { id::voiceDriftCents, 5.0f },
    FP { id::chorusEnabled, 1.0f },      FP { id::chorusMix, 0.25f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.4f },
    FP { id::reverbTime, 0.7f },
};

constexpr std::array lakeEchoParams {
    FP { id::osc1Waveform, 0.0f },       FP { id::osc1LevelDb, -6.0f },
    FP { id::osc2Waveform, 0.0f },       FP { id::osc2FineCents, -14.0f },
    FP { id::osc2LevelDb, -7.5f },
    FP { id::filterCutoffHz, 420.0f },   FP { id::filterResonance, 0.05f },
    FP { id::filterKeyTracking, 0.5f },  FP { id::filterEnvelopeAmount, 0.2f },
    FP { id::ampAttackSeconds, 1.4f },   FP { id::ampDecaySeconds, 0.9f },
    FP { id::ampSustain, 0.85f },        FP { id::ampReleaseSeconds, 4.2f },
    FP { id::globalLfoRateHz, 0.07f },
    FP { id::voicePanSpread, 0.9f },     FP { id::voiceDriftCents, 4.0f },
    FP { id::delayEnabled, 1.0f },       FP { id::delayMix, 0.32f },
    FP { id::delayTimeSeconds, 0.55f },  FP { id::delayFeedback, 0.45f },
    FP { id::delayTone, 0.45f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.6f },
    FP { id::reverbTime, 0.8f },         FP { id::reverbTone, 0.5f },
};

constexpr std::array lakeEchoPatches {
    Cable { PatchPortId::globalLfo, PatchPortId::filterCutoff, 0.2f, additive },
};

constexpr std::array berlinSchoolParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1Octave, -1.0f },
    FP { id::osc1LevelDb, -6.0f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2Semitone, -1.0f },
    FP { id::osc2FineCents, 30.0f },     FP { id::osc2LevelDb, -6.0f },
    FP { id::filterCutoffHz, 200.0f },   FP { id::filterResonance, 0.27f },
    FP { id::filterKeyTracking, 0.0f },  FP { id::filterEnvelopeAmount, 0.15f },
    FP { id::ampAttackSeconds, 0.5f },   FP { id::ampDecaySeconds, 0.9f },
    FP { id::ampSustain, 0.9f },         FP { id::ampReleaseSeconds, 3.5f },
    FP { id::globalLfoRateHz, 0.08f },
    FP { id::voicePanSpread, 0.7f },     FP { id::voiceDriftCents, 4.5f },
    FP { id::outputDrive, 1.3f },
    FP { id::delayEnabled, 1.0f },       FP { id::delayMix, 0.28f },
    FP { id::delayTimeSeconds, 0.5f },   FP { id::delayFeedback, 0.5f },
    FP { id::delayTone, 0.5f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.35f },
    FP { id::reverbTime, 0.6f },
};

constexpr std::array berlinSchoolPatches {
    Cable { PatchPortId::globalLfo, PatchPortId::filterCutoff, 0.4f, additive },
};

constexpr std::array aqueousParams {
    FP { id::osc1Waveform, 0.0f },       FP { id::osc1LevelDb, -6.0f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2FineCents, -28.0f },
    FP { id::osc2LevelDb, -9.0f },
    FP { id::filterCutoffHz, 600.0f },   FP { id::filterResonance, 0.09f },
    FP { id::filterKeyTracking, 0.5f },  FP { id::filterEnvelopeAmount, 0.35f },
    FP { id::filterAttackSeconds, 0.1f }, FP { id::filterDecaySeconds, 0.8f },
    FP { id::filterSustain, 0.5f },      FP { id::filterReleaseSeconds, 1.2f },
    FP { id::ampAttackSeconds, 0.09f },  FP { id::ampDecaySeconds, 0.5f },
    FP { id::ampSustain, 0.7f },         FP { id::ampReleaseSeconds, 1.6f },
    FP { id::globalLfoRateHz, 0.09f },
    FP { id::voicePanSpread, 0.8f },     FP { id::voiceDriftCents, 5.5f },
    FP { id::chorusEnabled, 1.0f },      FP { id::chorusMix, 0.28f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.4f },
    FP { id::reverbTime, 0.62f },        FP { id::reverbTone, 0.55f },
};

constexpr std::array aqueousPatches {
    Cable { PatchPortId::globalLfo, PatchPortId::filterCutoff, 0.25f, additive },
};

// ---- Keys ----------------------------------------------------------------

constexpr std::array buzzyKeysParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1LevelDb, -6.0f },
    FP { id::osc2Waveform, 2.0f },       FP { id::osc2PulseWidth, 0.17f },
    FP { id::osc2LevelDb, -9.0f },
    FP { id::filterCutoffHz, 500.0f },   FP { id::filterResonance, 0.27f },
    FP { id::filterKeyTracking, 1.0f },  FP { id::filterEnvelopeAmount, 0.6f },
    FP { id::filterAttackSeconds, 0.001f }, FP { id::filterDecaySeconds, 0.35f },
    FP { id::filterSustain, 0.25f },     FP { id::filterReleaseSeconds, 0.2f },
    FP { id::ampAttackSeconds, 0.001f }, FP { id::ampDecaySeconds, 0.3f },
    FP { id::ampSustain, 0.5f },         FP { id::ampReleaseSeconds, 0.2f },
    FP { id::outputDrive, 1.35f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.1f },
    FP { id::reverbTime, 0.4f },
};

constexpr std::array buzzyKeysPatches {
    Cable { PatchPortId::velocity, PatchPortId::amplifierLevel, 0.55f, replaceNormal },
};

constexpr std::array hollowOrganParams {
    FP { id::osc1Waveform, 2.0f },       FP { id::osc1LevelDb, -5.0f },
    FP { id::osc2Waveform, 2.0f },       FP { id::osc2Octave, 1.0f },
    FP { id::osc2LevelDb, -9.0f },
    FP { id::filterCutoffHz, 1900.0f },  FP { id::filterResonance, 0.09f },
    FP { id::filterKeyTracking, 1.0f },  FP { id::filterEnvelopeAmount, 0.0f },
    FP { id::ampAttackSeconds, 0.002f }, FP { id::ampDecaySeconds, 0.05f },
    FP { id::ampSustain, 1.0f },         FP { id::ampReleaseSeconds, 0.03f },
    FP { id::chorusEnabled, 1.0f },      FP { id::chorusMix, 0.22f },
    FP { id::chorusRateHz, 0.6f },       FP { id::chorusDepth, 0.3f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.16f },
    FP { id::reverbTime, 0.5f },
};

constexpr std::array mellowRhodesParams {
    FP { id::osc1Waveform, 0.0f },       FP { id::osc1LevelDb, -5.5f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2FineCents, -14.0f },
    FP { id::osc2LevelDb, -12.0f },
    FP { id::filterCutoffHz, 700.0f },   FP { id::filterResonance, 0.13f },
    FP { id::filterKeyTracking, 0.5f },  FP { id::filterEnvelopeAmount, 0.4f },
    FP { id::filterAttackSeconds, 0.001f }, FP { id::filterDecaySeconds, 0.6f },
    FP { id::filterSustain, 0.2f },      FP { id::filterReleaseSeconds, 0.35f },
    FP { id::ampAttackSeconds, 0.002f }, FP { id::ampDecaySeconds, 0.7f },
    FP { id::ampSustain, 0.4f },         FP { id::ampReleaseSeconds, 0.4f },
    FP { id::chorusEnabled, 1.0f },      FP { id::chorusMix, 0.3f },
    FP { id::chorusRateHz, 0.4f },       FP { id::chorusDepth, 0.35f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.22f },
    FP { id::reverbTime, 0.5f },
};

constexpr std::array mellowRhodesPatches {
    Cable { PatchPortId::velocity, PatchPortId::amplifierLevel, 0.5f, replaceNormal },
};

constexpr std::array voxOrganParams {
    FP { id::osc1Waveform, 2.0f },       FP { id::osc1PulseWidth, 0.15f },
    FP { id::osc1LevelDb, -5.5f },
    FP { id::osc2Waveform, 2.0f },       FP { id::osc2PulseWidth, 0.15f },
    FP { id::osc2Octave, 1.0f },         FP { id::osc2LevelDb, -10.0f },
    FP { id::filterCutoffHz, 3000.0f },  FP { id::filterResonance, 0.09f },
    FP { id::filterKeyTracking, 1.0f },  FP { id::filterEnvelopeAmount, 0.0f },
    FP { id::ampAttackSeconds, 0.001f }, FP { id::ampDecaySeconds, 0.05f },
    FP { id::ampSustain, 1.0f },         FP { id::ampReleaseSeconds, 0.02f },
    FP { id::chorusEnabled, 1.0f },      FP { id::chorusMix, 0.2f },
    FP { id::chorusRateHz, 0.9f },       FP { id::chorusDepth, 0.25f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.12f },
    FP { id::reverbTime, 0.4f },
};

constexpr std::array roygbivParams {
    FP { id::osc1Waveform, 2.0f },       FP { id::osc1LevelDb, -5.5f },
    FP { id::osc2Waveform, 2.0f },       FP { id::osc2Semitone, -1.0f },
    FP { id::osc2FineCents, 44.0f },     FP { id::osc2LevelDb, -5.5f },
    FP { id::filterCutoffHz, 700.0f },   FP { id::filterResonance, 0.11f },
    FP { id::filterKeyTracking, 0.5f },  FP { id::filterEnvelopeAmount, 0.35f },
    FP { id::filterAttackSeconds, 0.005f }, FP { id::filterDecaySeconds, 0.5f },
    FP { id::filterSustain, 0.4f },      FP { id::filterReleaseSeconds, 0.4f },
    FP { id::ampAttackSeconds, 0.004f }, FP { id::ampDecaySeconds, 0.6f },
    FP { id::ampSustain, 0.65f },        FP { id::ampReleaseSeconds, 0.5f },
    FP { id::voiceLfoRateHz, 0.5f },
    FP { id::voicePanSpread, 0.7f },     FP { id::voiceDriftCents, 8.0f },
    FP { id::chorusEnabled, 1.0f },      FP { id::chorusMix, 0.3f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.3f },
    FP { id::reverbTime, 0.55f },        FP { id::reverbTone, 0.45f },
};

constexpr std::array roygbivPatches {
    Cable { PatchPortId::voiceLfo, PatchPortId::oscillator1PulseWidth, 0.3f, additive },
};

// ---- Arp / Seq -----------------------------------------------------------

constexpr std::array moroderSequenceParams {
    FP { id::osc1Waveform, 1.0f },       FP { id::osc1LevelDb, -4.0f },
    FP { id::osc2Waveform, 1.0f },       FP { id::osc2LevelDb, -22.0f },
    FP { id::filterCutoffHz, 700.0f },   FP { id::filterResonance, 0.27f },
    FP { id::filterKeyTracking, 0.5f },  FP { id::filterEnvelopeAmount, 0.55f },
    FP { id::filterAttackSeconds, 0.001f }, FP { id::filterDecaySeconds, 0.22f },
    FP { id::filterSustain, 0.1f },      FP { id::filterReleaseSeconds, 0.12f },
    FP { id::ampAttackSeconds, 0.001f }, FP { id::ampDecaySeconds, 0.28f },
    FP { id::ampSustain, 0.5f },         FP { id::ampReleaseSeconds, 0.1f },
    FP { id::voicePlayMode, 1.0f },      FP { id::voiceGlideSeconds, 0.01f },
    FP { id::arpeggiatorEnabled, 1.0f }, FP { id::arpeggiatorOctaves, 2.0f },
    FP { id::arpeggiatorGate, 0.5f },
    FP { id::outputDrive, 1.6f },
    FP { id::delayEnabled, 1.0f },       FP { id::delayMix, 0.3f },
    FP { id::delayTimeSeconds, 0.26f },  FP { id::delayFeedback, 0.45f },
    FP { id::delayTone, 0.6f },
};

// ---- FX / Texture --------------------------------------------------------

constexpr std::array whiteWindParams {
    FP { id::osc1LevelDb, -60.0f },
    FP { id::noiseLevelDb, -4.0f },
    FP { id::filterCutoffHz, 260.0f },   FP { id::filterResonance, 0.27f },
    FP { id::filterKeyTracking, 0.0f },  FP { id::filterEnvelopeAmount, 0.5f },
    FP { id::filterAttackSeconds, 1.0f }, FP { id::filterDecaySeconds, 1.5f },
    FP { id::filterSustain, 0.7f },      FP { id::filterReleaseSeconds, 2.0f },
    FP { id::ampAttackSeconds, 0.9f },   FP { id::ampDecaySeconds, 1.0f },
    FP { id::ampSustain, 0.7f },         FP { id::ampReleaseSeconds, 2.1f },
    FP { id::globalLfoRateHz, 0.07f },
    FP { id::voicePanSpread, 0.95f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.35f },
    FP { id::reverbTime, 0.65f },
};

constexpr std::array whiteWindPatches {
    Cable { PatchPortId::globalLfo, PatchPortId::filterCutoff, 0.5f, additive },
};

constexpr std::array alienVoiceParams {
    FP { id::osc1Waveform, 2.0f },       FP { id::osc1PulseWidth, 0.18f },
    FP { id::osc1LevelDb, -6.0f },
    FP { id::osc2Waveform, 2.0f },       FP { id::osc2FineCents, 28.0f },
    FP { id::osc2LevelDb, -9.0f },
    FP { id::filterCutoffHz, 700.0f },   FP { id::filterResonance, 0.4f },
    FP { id::filterKeyTracking, 0.0f },  FP { id::filterEnvelopeAmount, 0.3f },
    FP { id::ampAttackSeconds, 0.002f }, FP { id::ampDecaySeconds, 0.25f },
    FP { id::ampSustain, 0.6f },         FP { id::ampReleaseSeconds, 0.12f },
    FP { id::auxEnvelopeLoop, 1.0f },
    FP { id::auxEnvelopeAttackSeconds, 0.012f },
    FP { id::auxEnvelopeDecaySeconds, 0.14f },
    FP { id::outputDrive, 1.4f },
    FP { id::reverbEnabled, 1.0f },      FP { id::reverbMix, 0.16f },
    FP { id::reverbTime, 0.45f },
};

constexpr std::array alienVoicePatches {
    // Looping auxiliary envelope stands in for the Grandmother's
    // sample-and-hold pitch modulation.
    Cable { PatchPortId::auxiliaryEnvelope, PatchPortId::oscillator1Pitch, 0.45f, additive },
};

constexpr std::array laserZapParams {
    FP { id::osc1Waveform, 2.0f },       FP { id::osc1Octave, 1.0f },
    FP { id::osc1LevelDb, -4.0f },
    FP { id::filterCutoffHz, 2600.0f },  FP { id::filterResonance, 0.36f },
    FP { id::filterKeyTracking, 0.0f },  FP { id::filterEnvelopeAmount, 0.3f },
    FP { id::ampAttackSeconds, 0.001f }, FP { id::ampDecaySeconds, 0.25f },
    FP { id::ampSustain, 0.0f },         FP { id::ampReleaseSeconds, 0.08f },
    FP { id::auxEnvelopeLoop, 1.0f },
    FP { id::auxEnvelopeAttackSeconds, 0.001f },
    FP { id::auxEnvelopeDecaySeconds, 0.16f },
    FP { id::delayEnabled, 1.0f },       FP { id::delayMix, 0.18f },
    FP { id::delayTimeSeconds, 0.22f },  FP { id::delayFeedback, 0.35f },
};

constexpr std::array laserZapPatches {
    Cable { PatchPortId::auxiliaryEnvelope, PatchPortId::oscillator1Pitch, -0.7f, additive },
};

constexpr std::array factoryPresets {
    FactoryPreset { "Init", "Utility", {}, {} },

    FactoryPreset { "Thick Bass", "Bass", thickBassParams, {} },
    FactoryPreset { "Taurus Bass", "Bass", taurusBassParams, {} },
    FactoryPreset { "Acid Bass", "Bass", acidBassParams, acidBassPatches },
    FactoryPreset { "Gritty Bass", "Bass", grittyBassParams, {} },
    FactoryPreset { "Deep House Bass", "Bass", deepHouseBassParams, {} },
    FactoryPreset { "Sub Drone", "Bass", subDroneParams, {} },
    FactoryPreset { "Wobbly Bass", "Bass", wobblyBassParams, wobblyBassPatches },
    FactoryPreset { "Moog FM Bass", "Bass", moogFmBassParams, moogFmBassPatches },

    FactoryPreset { "Bright Saw Lead", "Lead", brightSawLeadParams, brightSawLeadPatches },
    FactoryPreset { "Hollow Square Lead", "Lead", hollowSquareLeadParams, {} },
    FactoryPreset { "Vibrato Lead", "Lead", vibratoLeadParams, {} },
    FactoryPreset { "Sync Lead", "Lead", syncLeadParams, syncLeadPatches },
    FactoryPreset { "Blade Runner Lead", "Lead", bladeRunnerLeadParams, bladeRunnerLeadPatches },
    FactoryPreset { "Oberheim Lead", "Lead", oberheimLeadParams, oberheimLeadPatches },
    FactoryPreset { "Switched On Brass", "Lead", switchedOnBrassParams, switchedOnBrassPatches },
    FactoryPreset { "Rave Hoover", "Lead", raveHooverParams, raveHooverPatches },

    FactoryPreset { "Ethereal Pad", "Pad", etherealPadParams, etherealPadPatches },
    FactoryPreset { "Slow Swell", "Pad", slowSwellParams, {} },
    FactoryPreset { "Lake Echo", "Pad", lakeEchoParams, lakeEchoPatches },
    FactoryPreset { "Berlin School", "Pad", berlinSchoolParams, berlinSchoolPatches },
    FactoryPreset { "Aqueous", "Pad", aqueousParams, aqueousPatches },

    FactoryPreset { "Buzzy Keys", "Keys", buzzyKeysParams, buzzyKeysPatches },
    FactoryPreset { "Hollow Organ", "Keys", hollowOrganParams, {} },
    FactoryPreset { "Mellow Rhodes", "Keys", mellowRhodesParams, mellowRhodesPatches },
    FactoryPreset { "Vox Organ", "Keys", voxOrganParams, {} },
    FactoryPreset { "Roygbiv", "Keys", roygbivParams, roygbivPatches },

    FactoryPreset { "Moroder Sequence", "Arp / Seq", moroderSequenceParams, {} },

    FactoryPreset { "White Wind", "FX", whiteWindParams, whiteWindPatches },
    FactoryPreset { "Alien Voice", "FX", alienVoiceParams, alienVoicePatches },
    FactoryPreset { "Laser Zap", "FX", laserZapParams, laserZapPatches },
};

static_assert(factoryPresets.size() == static_cast<size_t>(factoryPresetCount),
              "Factory preset table and count constant must agree");
} // namespace

std::span<const FactoryPreset> getFactoryPresets() noexcept
{
    return factoryPresets;
}
} // namespace gp2

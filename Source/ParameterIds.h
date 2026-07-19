#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <memory>

namespace gp2::parameter
{
inline constexpr auto stateRoot = "GrandProphet2State";
inline constexpr auto schemaVersion = "schemaVersion";
inline constexpr auto pluginVersion = "pluginVersion";
inline constexpr auto patchSlots = "patchSlots";
inline constexpr std::array patchSlotAmountIds {
    "patch.slot01.amount", "patch.slot02.amount", "patch.slot03.amount", "patch.slot04.amount",
    "patch.slot05.amount", "patch.slot06.amount", "patch.slot07.amount", "patch.slot08.amount",
    "patch.slot09.amount", "patch.slot10.amount", "patch.slot11.amount", "patch.slot12.amount",
    "patch.slot13.amount", "patch.slot14.amount", "patch.slot15.amount", "patch.slot16.amount",
};

constexpr const char* patchSlotAmountId(int index) noexcept
{
    return index >= 0 && index < static_cast<int>(patchSlotAmountIds.size())
        ? patchSlotAmountIds[static_cast<size_t>(index)]
        : nullptr;
}

inline constexpr auto outputGainDb = "master.outputGainDb";

inline constexpr auto osc1Waveform = "osc1.waveform";
inline constexpr auto osc1Octave = "osc1.octave";
inline constexpr auto osc1Semitone = "osc1.semitone";
inline constexpr auto osc1FineCents = "osc1.fineCents";
inline constexpr auto osc1PulseWidth = "osc1.pulseWidth";
inline constexpr auto osc1Shape = "osc1.shape";
inline constexpr auto osc1LevelDb = "osc1.levelDb";

inline constexpr auto osc2Waveform = "osc2.waveform";
inline constexpr auto osc2Octave = "osc2.octave";
inline constexpr auto osc2Semitone = "osc2.semitone";
inline constexpr auto osc2FineCents = "osc2.fineCents";
inline constexpr auto osc2PulseWidth = "osc2.pulseWidth";
inline constexpr auto osc2LevelDb = "osc2.levelDb";
inline constexpr auto osc2LowFrequency = "osc2.lowFrequency";
inline constexpr auto osc2LowFrequencyRateHz = "osc2.lowFrequencyRateHz";
inline constexpr auto osc2HardSync = "osc2.hardSync";

inline constexpr auto subLevelDb = "mixer.subLevelDb";
inline constexpr auto noiseLevelDb = "mixer.noiseLevelDb";
inline constexpr auto drive = "mixer.drive";

inline constexpr auto filterCutoffHz = "filter.cutoffHz";
inline constexpr auto highPassCutoffHz = "filter.highPassCutoffHz";
inline constexpr auto filterResonance = "filter.resonance";
inline constexpr auto filterModel = "filter.model";
inline constexpr auto filterRouting = "filter.routing";
inline constexpr auto filterFeedback = "filter.feedback";
inline constexpr auto filterEnvelopeAmount = "filter.envelopeAmount";
inline constexpr auto filterKeyTracking = "filter.keyTracking";
inline constexpr auto filterAttackSeconds = "filter.attackSeconds";
inline constexpr auto filterDecaySeconds = "filter.decaySeconds";
inline constexpr auto filterSustain = "filter.sustain";
inline constexpr auto filterReleaseSeconds = "filter.releaseSeconds";

inline constexpr auto ampAttackSeconds = "amp.attackSeconds";
inline constexpr auto ampDecaySeconds = "amp.decaySeconds";
inline constexpr auto ampSustain = "amp.sustain";
inline constexpr auto ampReleaseSeconds = "amp.releaseSeconds";

inline constexpr auto voicePanSpread = "voice.panSpread";
inline constexpr auto voiceDriftCents = "voice.driftCents";
inline constexpr auto unisonVoices = "voice.unisonVoices";
inline constexpr auto unisonDetuneCents = "voice.unisonDetuneCents";
inline constexpr auto voicePlayMode = "voice.playMode";
inline constexpr auto voiceGlideSeconds = "voice.glideSeconds";
inline constexpr auto voiceLfoRateHz = "mod.voiceLfoRateHz";
inline constexpr auto voiceLfoPitchSemitones = "mod.voiceLfoPitchSemitones";
inline constexpr auto voiceLfoFilterAmount = "mod.voiceLfoFilterAmount";
inline constexpr auto globalLfoRateHz = "mod.globalLfoRateHz";
inline constexpr auto globalLfoSync = "mod.globalLfoSync";
inline constexpr auto globalLfoPitchSemitones = "mod.globalLfoPitchSemitones";
inline constexpr auto globalLfoFilterAmount = "mod.globalLfoFilterAmount";
inline constexpr auto auxEnvelopeAttackSeconds = "mod.auxEnvelopeAttackSeconds";
inline constexpr auto auxEnvelopeDecaySeconds = "mod.auxEnvelopeDecaySeconds";
inline constexpr auto auxEnvelopeLoop = "mod.auxEnvelopeLoop";
inline constexpr auto auxEnvelopePitchSemitones = "mod.auxEnvelopePitchSemitones";
inline constexpr auto auxEnvelopeFilterAmount = "mod.auxEnvelopeFilterAmount";
inline constexpr auto polyModOscillator2PitchSemitones = "mod.poly.oscillator2PitchSemitones";
inline constexpr auto polyModOscillator2PulseWidth = "mod.poly.oscillator2PulseWidth";
inline constexpr auto polyModOscillator2Shape = "mod.poly.oscillator2Shape";
inline constexpr auto polyModOscillator2LowPassAmount = "mod.poly.oscillator2LowPassAmount";
inline constexpr auto polyModOscillator2HighPassAmount = "mod.poly.oscillator2HighPassAmount";
inline constexpr auto polyModFilterEnvelopePitchSemitones = "mod.poly.filterEnvelopePitchSemitones";
inline constexpr auto polyModFilterEnvelopePulseWidth = "mod.poly.filterEnvelopePulseWidth";
inline constexpr auto polyModFilterEnvelopeShape = "mod.poly.filterEnvelopeShape";
inline constexpr auto polyModFilterEnvelopeLowPassAmount = "mod.poly.filterEnvelopeLowPassAmount";
inline constexpr auto polyModFilterEnvelopeHighPassAmount = "mod.poly.filterEnvelopeHighPassAmount";

inline constexpr auto arpeggiatorEnabled = "performance.arpeggiator.enabled";
inline constexpr auto arpeggiatorLatch = "performance.arpeggiator.latch";
inline constexpr auto arpeggiatorDirection = "performance.arpeggiator.direction";
inline constexpr auto arpeggiatorOctaves = "performance.arpeggiator.octaves";
inline constexpr auto arpeggiatorGate = "performance.arpeggiator.gate";
inline constexpr auto arpeggiatorSwing = "performance.arpeggiator.swing";
inline constexpr auto sequencerEnabled = "performance.sequencer.enabled";
inline constexpr auto sequencerLength = "performance.sequencer.length";
inline constexpr auto sequencerGate = "performance.sequencer.gate";
inline constexpr auto sequencerSwing = "performance.sequencer.swing";

inline constexpr auto chorusEnabled = "effects.chorus.enabled";
inline constexpr auto chorusMix = "effects.chorus.mix";
inline constexpr auto chorusRateHz = "effects.chorus.rateHz";
inline constexpr auto chorusDepth = "effects.chorus.depth";
inline constexpr auto delayEnabled = "effects.delay.enabled";
inline constexpr auto delayMix = "effects.delay.mix";
inline constexpr auto delayTimeSeconds = "effects.delay.timeSeconds";
inline constexpr auto delayFeedback = "effects.delay.feedback";
inline constexpr auto delayTone = "effects.delay.tone";
inline constexpr auto delayPingPong = "effects.delay.pingPong";
inline constexpr auto reverbEnabled = "effects.reverb.enabled";
inline constexpr auto reverbMix = "effects.reverb.mix";
inline constexpr auto reverbTime = "effects.reverb.time";
inline constexpr auto reverbTone = "effects.reverb.tone";
inline constexpr auto outputDrive = "output.drive";
inline constexpr auto outputCeilingDb = "output.ceilingDb";

inline constexpr int currentStateSchemaVersion = 5;
inline constexpr int outputGainVersionHint = 1;

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { outputGainDb, outputGainVersionHint },
        "Output Gain",
        juce::NormalisableRange<float> { -60.0f, 0.0f, 0.01f },
        -6.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    const auto waveformChoices = juce::StringArray { "Triangle", "Saw", "Pulse" };
    const auto addWaveform = [&layout, &waveformChoices](const char* id, const char* name)
    {
        layout.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { id, 1 }, name, waveformChoices, 1));
    };

    const auto addFloat = [&layout](const char* id,
                                    const juce::String& name,
                                    juce::NormalisableRange<float> range,
                                    float defaultValue,
                                    const char* label = "")
    {
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { id, 1 },
            name,
            range,
            defaultValue,
            juce::AudioParameterFloatAttributes().withLabel(label)));
    };

    const auto addBool = [&layout](const char* id, const char* name, bool defaultValue)
    {
        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { id, 1 }, name, defaultValue));
    };

    addWaveform(osc1Waveform, "Oscillator 1 Waveform");
    addFloat(osc1Octave, "Oscillator 1 Octave", { -2.0f, 2.0f, 1.0f }, 0.0f, "oct");
    addFloat(osc1Semitone, "Oscillator 1 Semitone", { -12.0f, 12.0f, 1.0f }, 0.0f, "st");
    addFloat(osc1FineCents, "Oscillator 1 Fine", { -100.0f, 100.0f, 0.1f }, 0.0f, "ct");
    addFloat(osc1PulseWidth, "Oscillator 1 Pulse Width", { 0.05f, 0.95f, 0.001f }, 0.5f);
    addFloat(osc1Shape, "Oscillator 1 Shape", { -1.0f, 1.0f, 0.001f }, 0.0f);
    addFloat(osc1LevelDb, "Oscillator 1 Level", { -60.0f, 0.0f, 0.01f }, -8.0f, "dB");

    addWaveform(osc2Waveform, "Oscillator 2 Waveform");
    addFloat(osc2Octave, "Oscillator 2 Octave", { -2.0f, 2.0f, 1.0f }, 0.0f, "oct");
    addFloat(osc2Semitone, "Oscillator 2 Semitone", { -12.0f, 12.0f, 1.0f }, 0.0f, "st");
    addFloat(osc2FineCents, "Oscillator 2 Fine", { -100.0f, 100.0f, 0.1f }, 0.0f, "ct");
    addFloat(osc2PulseWidth, "Oscillator 2 Pulse Width", { 0.05f, 0.95f, 0.001f }, 0.5f);
    addFloat(osc2LevelDb, "Oscillator 2 Level", { -60.0f, 0.0f, 0.01f }, -60.0f, "dB");
    addBool(osc2LowFrequency, "Oscillator 2 Low Frequency", false);
    addFloat(osc2LowFrequencyRateHz, "Oscillator 2 Low Frequency Rate", { 0.05f, 30.0f, 0.01f }, 2.0f, "Hz");
    addBool(osc2HardSync, "Oscillator 2 Hard Sync", false);

    addFloat(subLevelDb, "Sub Oscillator Level", { -60.0f, 0.0f, 0.01f }, -60.0f, "dB");
    addFloat(noiseLevelDb, "Noise Level", { -60.0f, 0.0f, 0.01f }, -60.0f, "dB");
    addFloat(drive, "Mixer Drive", { 1.0f, 4.0f, 0.01f }, 1.0f);

    addFloat(filterCutoffHz,
             "Filter Cutoff",
             { 20.0f, 20000.0f, 0.0f, 0.25f },
             6500.0f,
             "Hz");
    addFloat(filterResonance, "Filter Resonance", { 0.0f, 0.95f, 0.001f }, 0.05f);
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { filterModel, 1 },
        "Filter Model",
        juce::StringArray { "Ladder 24dB", "SVF 12dB" },
        0));
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { filterRouting, 1 },
        "Filter Routing",
        juce::StringArray { "Serial", "Reverse Serial", "Parallel" },
        0));
    addFloat(highPassCutoffHz,
             "High-Pass Cutoff",
             { 20.0f, 20000.0f, 0.0f, 0.25f },
             20.0f,
             "Hz");
    addFloat(filterFeedback, "Filter Feedback", { -0.70f, 0.70f, 0.001f }, 0.0f);
    addFloat(filterEnvelopeAmount, "Filter Envelope Amount", { -1.0f, 1.0f, 0.001f }, 0.35f);
    addFloat(filterKeyTracking, "Filter Key Tracking", { 0.0f, 1.0f, 0.001f }, 0.5f);
    addFloat(filterAttackSeconds, "Filter Attack", { 0.001f, 5.0f, 0.001f, 0.35f }, 0.02f, "s");
    addFloat(filterDecaySeconds, "Filter Decay", { 0.001f, 5.0f, 0.001f, 0.35f }, 0.18f, "s");
    addFloat(filterSustain, "Filter Sustain", { 0.0f, 1.0f, 0.001f }, 0.0f);
    addFloat(filterReleaseSeconds, "Filter Release", { 0.001f, 5.0f, 0.001f, 0.35f }, 0.25f, "s");

    addFloat(ampAttackSeconds, "Amplifier Attack", { 0.001f, 5.0f, 0.001f, 0.35f }, 0.01f, "s");
    addFloat(ampDecaySeconds, "Amplifier Decay", { 0.001f, 5.0f, 0.001f, 0.35f }, 0.12f, "s");
    addFloat(ampSustain, "Amplifier Sustain", { 0.0f, 1.0f, 0.001f }, 0.8f);
    addFloat(ampReleaseSeconds, "Amplifier Release", { 0.001f, 5.0f, 0.001f, 0.35f }, 0.3f, "s");

    addFloat(voicePanSpread, "Voice Pan Spread", { 0.0f, 1.0f, 0.001f }, 0.65f);
    addFloat(voiceDriftCents, "Voice Drift", { 0.0f, 20.0f, 0.01f }, 3.0f, "ct");
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { voicePlayMode, 1 },
        "Play Mode",
        juce::StringArray { "Poly", "Mono", "Legato", "Unison" },
        0));
    addFloat(voiceGlideSeconds, "Glide", { 0.0f, 2.0f, 0.001f }, 0.0f, "s");
    addFloat(unisonVoices, "Unison Voices", { 2.0f, 6.0f, 1.0f }, 6.0f);
    addFloat(unisonDetuneCents, "Unison Detune", { 0.0f, 50.0f, 0.1f }, 10.0f, "ct");
    addFloat(voiceLfoRateHz, "Voice LFO Rate", { 0.05f, 30.0f, 0.01f }, 2.0f, "Hz");
    addFloat(voiceLfoPitchSemitones, "Voice LFO Pitch", { -12.0f, 12.0f, 0.001f }, 0.0f, "st");
    addFloat(voiceLfoFilterAmount, "Voice LFO Filter", { -1.0f, 1.0f, 0.001f }, 0.0f);
    addFloat(globalLfoRateHz, "Global LFO Rate", { 0.05f, 30.0f, 0.01f }, 1.0f, "Hz");
    addBool(globalLfoSync, "Global LFO Sync", false);
    addFloat(globalLfoPitchSemitones, "Global LFO Pitch", { -12.0f, 12.0f, 0.001f }, 0.0f, "st");
    addFloat(globalLfoFilterAmount, "Global LFO Filter", { -1.0f, 1.0f, 0.001f }, 0.0f);
    addFloat(auxEnvelopeAttackSeconds,
             "Auxiliary Envelope Attack",
             { 0.001f, 5.0f, 0.001f, 0.35f },
             0.02f,
             "s");
    addFloat(auxEnvelopeDecaySeconds,
             "Auxiliary Envelope Decay",
             { 0.001f, 5.0f, 0.001f, 0.35f },
             0.25f,
             "s");
    addBool(auxEnvelopeLoop, "Auxiliary Envelope Loop", false);
    addFloat(auxEnvelopePitchSemitones,
             "Auxiliary Envelope Pitch",
             { -12.0f, 12.0f, 0.001f },
             0.0f,
             "st");
    addFloat(auxEnvelopeFilterAmount, "Auxiliary Envelope Filter", { -1.0f, 1.0f, 0.001f }, 0.0f);
    addFloat(polyModOscillator2PitchSemitones,
             "Poly Mod Oscillator 2 Pitch",
             { -12.0f, 12.0f, 0.001f },
             0.0f,
             "st");
    addFloat(polyModOscillator2PulseWidth,
             "Poly Mod Oscillator 2 Pulse Width",
             { -0.45f, 0.45f, 0.001f },
             0.0f);
    addFloat(polyModOscillator2Shape,
             "Poly Mod Oscillator 2 Shape",
             { -1.0f, 1.0f, 0.001f },
             0.0f);
    addFloat(polyModOscillator2LowPassAmount,
             "Poly Mod Oscillator 2 Low-Pass",
             { -1.0f, 1.0f, 0.001f },
             0.0f);
    addFloat(polyModOscillator2HighPassAmount,
             "Poly Mod Oscillator 2 High-Pass",
             { -1.0f, 1.0f, 0.001f },
             0.0f);
    addFloat(polyModFilterEnvelopePitchSemitones,
             "Poly Mod Filter Envelope Pitch",
             { -12.0f, 12.0f, 0.001f },
             0.0f,
             "st");
    addFloat(polyModFilterEnvelopePulseWidth,
             "Poly Mod Filter Envelope Pulse Width",
             { -0.45f, 0.45f, 0.001f },
             0.0f);
    addFloat(polyModFilterEnvelopeShape,
             "Poly Mod Filter Envelope Shape",
             { -1.0f, 1.0f, 0.001f },
             0.0f);
    addFloat(polyModFilterEnvelopeLowPassAmount,
             "Poly Mod Filter Envelope Low-Pass",
             { -1.0f, 1.0f, 0.001f },
             0.0f);
    addFloat(polyModFilterEnvelopeHighPassAmount,
             "Poly Mod Filter Envelope High-Pass",
             { -1.0f, 1.0f, 0.001f },
             0.0f);

    addBool(arpeggiatorEnabled, "Arpeggiator Enabled", false);
    addBool(arpeggiatorLatch, "Arpeggiator Latch", false);
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { arpeggiatorDirection, 1 },
        "Arpeggiator Direction",
        juce::StringArray { "Up", "Down", "Up Down", "Random" },
        0));
    addFloat(arpeggiatorOctaves, "Arpeggiator Octaves", { 1.0f, 4.0f, 1.0f }, 1.0f);
    addFloat(arpeggiatorGate, "Arpeggiator Gate", { 0.05f, 1.0f, 0.001f }, 0.55f);
    addFloat(arpeggiatorSwing, "Arpeggiator Swing", { 0.0f, 0.5f, 0.001f }, 0.0f);
    addBool(sequencerEnabled, "Sequencer Enabled", false);
    addFloat(sequencerLength, "Sequencer Length", { 1.0f, 64.0f, 1.0f }, 16.0f, " steps");
    addFloat(sequencerGate, "Sequencer Gate", { 0.05f, 1.0f, 0.001f }, 0.55f);
    addFloat(sequencerSwing, "Sequencer Swing", { 0.0f, 0.5f, 0.001f }, 0.0f);

    addBool(chorusEnabled, "Chorus Enabled", false);
    addFloat(chorusMix, "Chorus Mix", { 0.0f, 1.0f, 0.001f }, 0.25f);
    addFloat(chorusRateHz, "Chorus Rate", { 0.05f, 8.0f, 0.001f }, 0.35f, "Hz");
    addFloat(chorusDepth, "Chorus Depth", { 0.0f, 1.0f, 0.001f }, 0.35f);
    addBool(delayEnabled, "Delay Enabled", false);
    addFloat(delayMix, "Delay Mix", { 0.0f, 1.0f, 0.001f }, 0.24f);
    addFloat(delayTimeSeconds, "Delay Time", { 0.03f, 1.8f, 0.001f }, 0.38f, "s");
    addFloat(delayFeedback, "Delay Feedback", { 0.0f, 0.92f, 0.001f }, 0.35f);
    addFloat(delayTone, "Delay Tone", { 0.0f, 1.0f, 0.001f }, 0.65f);
    addBool(delayPingPong, "Delay Ping Pong", true);
    addBool(reverbEnabled, "Reverb Enabled", false);
    addFloat(reverbMix, "Reverb Mix", { 0.0f, 0.85f, 0.001f }, 0.22f);
    addFloat(reverbTime, "Reverb Time", { 0.05f, 0.92f, 0.001f }, 0.45f);
    addFloat(reverbTone, "Reverb Tone", { 0.0f, 1.0f, 0.001f }, 0.6f);
    addFloat(outputDrive, "Output Drive", { 1.0f, 8.0f, 0.001f }, 1.0f);
    addFloat(outputCeilingDb, "Output Ceiling", { -18.0f, 0.0f, 0.01f }, -0.3f, "dB");

    for (int index = 0; index < static_cast<int>(patchSlotAmountIds.size()); ++index)
        addFloat(patchSlotAmountId(index),
                 "Patch Slot " + juce::String(index + 1) + " Amount",
                 { -1.0f, 1.0f, 0.001f },
                 0.0f);

    return layout;
}
} // namespace gp2::parameter

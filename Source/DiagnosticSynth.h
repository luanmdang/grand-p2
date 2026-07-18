#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <limits>
#include <memory>

namespace gp2
{
enum class OscillatorWaveform : int
{
    triangle,
    saw,
    pulse
};

enum class VoicePlayMode : int
{
    poly,
    mono,
    legato,
    unison
};

enum class FilterRoutingMode : int
{
    serial,
    reverseSerial,
    parallel
};

struct DryVoiceSettings
{
    OscillatorWaveform osc1Waveform = OscillatorWaveform::saw;
    float osc1Octave = 0.0f;
    float osc1Semitone = 0.0f;
    float osc1FineCents = 0.0f;
    float osc1PulseWidth = 0.5f;
    float osc1LevelDb = -8.0f;

    OscillatorWaveform osc2Waveform = OscillatorWaveform::saw;
    float osc2Octave = 0.0f;
    float osc2Semitone = 0.0f;
    float osc2FineCents = 0.0f;
    float osc2PulseWidth = 0.5f;
    float osc2LevelDb = -60.0f;
    bool osc2LowFrequency = false;
    float osc2LowFrequencyRateHz = 2.0f;
    bool osc2HardSync = false;

    float subLevelDb = -60.0f;
    float noiseLevelDb = -60.0f;
    float drive = 1.0f;

    float filterCutoffHz = 6500.0f;
    float highPassCutoffHz = 20.0f;
    float filterResonance = 0.05f;
    FilterRoutingMode filterRouting = FilterRoutingMode::serial;
    float filterFeedback = 0.0f;
    float filterEnvelopeAmount = 0.35f;
    float filterEnvelopeCutoffAdditiveAmount = 0.0f;
    float filterEnvelopeCutoffReplaceAmount = std::numeric_limits<float>::quiet_NaN();
    float modWheel = 0.0f;
    float modWheelCutoffAmount = 0.0f;
    float velocityAmpAmount = std::numeric_limits<float>::quiet_NaN();
    float oscillator2AudioCutoffAmount = 0.0f;
    float filterKeyTracking = 0.5f;
    float voiceLfoRateHz = 2.0f;
    float voiceLfoPitchSemitones = 0.0f;
    float voiceLfoFilterAmount = 0.0f;
    float globalLfoRateHz = 1.0f;
    float globalLfoPitchSemitones = 0.0f;
    float globalLfoFilterAmount = 0.0f;
    float globalLfoPhase = 0.0f;
    juce::ADSR::Parameters filterEnvelope { 0.02f, 0.18f, 0.0f, 0.25f };
    juce::ADSR::Parameters ampEnvelope { 0.01f, 0.12f, 0.8f, 0.3f };
    float voicePanSpread = 0.65f;
    float voiceDriftCents = 3.0f;
    VoicePlayMode voicePlayMode = VoicePlayMode::poly;
    float voiceGlideSeconds = 0.0f;
    float voiceOutputGain = 1.0f;
};

class MonophonicSound final : public juce::SynthesiserSound
{
public:
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

class MonophonicVoice final : public juce::SynthesiserVoice
{
public:
    explicit MonophonicVoice(int voiceIndexToUse);

    bool canPlaySound(juce::SynthesiserSound* sound) override;
    void startNote(int midiNoteNumber,
                   float velocity,
                   juce::SynthesiserSound* sound,
                   int currentPitchWheelPosition) override;
    void stopNote(float velocity, bool allowTailOff) override;
    void pitchWheelMoved(int newPitchWheelValue) override;
    void controllerMoved(int controllerNumber, int newControllerValue) override;
    void renderNextBlock(juce::AudioBuffer<float>& outputBuffer,
                         int startSample,
                         int numSamples) override;
    void setCurrentPlaybackSampleRate(double newRate) override;

    void setSettings(const DryVoiceSettings& newSettings);
    void retargetNote(int midiNoteNumber, float velocity, int currentPitchWheelPosition);

private:
    class Oscillator
    {
    public:
        bool advance(double frequencyHz,
                     double sampleRate,
                     OscillatorWaveform waveform,
                     float pulseWidth,
                     float& sample) noexcept;
        void reset() noexcept { phase = 0.0; }
        double getPhase() const noexcept { return phase; }

    private:
        double phase = 0.0;
    };

    class OneSampleFeedback
    {
    public:
        float addDelayedSample(int channel, float input, float depth) const noexcept;
        void pushSample(int channel, float sample) noexcept;
        void reset() noexcept { delayedSamples.fill(0.0f); }

    private:
        std::array<float, 2> delayedSamples {};
    };

    void updateEnvelopeParameters();
    double getOscillatorFrequency(double midiPitch, float octave, float semitone, float fineCents) const;
    void setPitchTarget(int midiNoteNumber, float velocity, int currentPitchWheelPosition);
    float nextNoise() noexcept;

    DryVoiceSettings settings;
    juce::ADSR ampEnvelope;
    juce::ADSR filterEnvelope;
    juce::dsp::StateVariableTPTFilter<float> lowPassFilter;
    juce::dsp::StateVariableTPTFilter<float> highPassFilter;
    OneSampleFeedback filterFeedback;
    Oscillator oscillator1;
    Oscillator oscillator2;
    float noteLevel = 0.0f;
    float currentDriftCents = 0.0f;
    int midiNote = 69;
    int pitchWheel = 8192;
    int voiceIndex = 0;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> midiPitch;
    double lastMidiPitch = 69.0;
    bool hasLastMidiPitch = false;
    float configuredGlideSeconds = 0.0f;
    double voiceLfoPhase = 0.0;
    std::uint32_t noiseState = 0x4c55534bu;
};

class PerformanceSynthesiser;

class PolyphonicSynth
{
public:
    PolyphonicSynth();
    ~PolyphonicSynth();

    void prepare(double sampleRate);
    void setSettings(const DryVoiceSettings& settings);
    void render(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi);

private:
    std::unique_ptr<PerformanceSynthesiser> synth;
    std::array<MonophonicVoice*, 6> voices {};
};
} // namespace gp2

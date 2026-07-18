#pragma once

#include <juce_dsp/juce_dsp.h>

#include <atomic>
#include <array>
#include <vector>

namespace gp2
{
struct EffectsSettings
{
    bool chorusEnabled = false;
    float chorusMix = 0.25f;
    float chorusRateHz = 0.35f;
    float chorusDepth = 0.35f;
    bool delayEnabled = false;
    float delayMix = 0.24f;
    float delayTimeSeconds = 0.38f;
    float delayFeedback = 0.35f;
    float delayTone = 0.65f;
    bool delayPingPong = true;
    bool reverbEnabled = false;
    float reverbMix = 0.22f;
    float reverbTime = 0.45f;
    float reverbTone = 0.6f;
    float outputDrive = 1.0f;
    float outputCeilingDb = -0.3f;
    float globalLfoPhase = 0.0f;
    float globalLfoRateHz = 1.0f;
    float modWheel = 0.0f;
    std::array<float, 11> globalLfoPatchAmounts {};
    std::array<float, 11> modWheelPatchAmounts {};
};

struct OutputMeterFrame
{
    float peak = 0.0f;
    float rms = 0.0f;
};

class EffectsProcessor
{
public:
    void prepare(double sampleRate, int maximumBlockSize);
    void reset();
    OutputMeterFrame process(juce::AudioBuffer<float>& buffer, const EffectsSettings& settings) noexcept;
    double getMaximumTailSeconds() const noexcept { return 8.0; }

private:
    class StereoDelayMemory
    {
    public:
        void prepare(int size);
        void reset() noexcept;
        float read(int channel, float delaySamples) const noexcept;
        void write(int channel, float sample) noexcept;
        void advance() noexcept;

    private:
        std::vector<float> samples[2];
        int writeIndex = 0;
    } delayMemory, chorusMemory;

    double sampleRate = 44100.0;
    double chorusPhase = 0.0;
    float delayToneState[2] {};
    juce::dsp::Reverb reverb;
};
} // namespace gp2

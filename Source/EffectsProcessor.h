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

    // Final output stage: DC blocker, look-ahead limiter, and a hard safety
    // ceiling. Runs after the master gain so limiting is the genuine last
    // stage of the chain.
    OutputMeterFrame processMasterBus(juce::AudioBuffer<float>& buffer, float ceilingDb) noexcept;
    double getMaximumTailSeconds() const noexcept { return 8.0; }
    int getLatencySamples() const noexcept { return lookaheadSamples; }

private:
    class StereoDelayMemory
    {
    public:
        void prepare(int size);
        void reset() noexcept;
        float read(int channel, float delaySamples) const noexcept;
        // 4-point Hermite read for modulated taps: keeps highs intact where
        // linear interpolation would dull and alias them.
        float readCubic(int channel, float delaySamples) const noexcept;
        void write(int channel, float sample) noexcept;
        void advance() noexcept;

    private:
        std::vector<float> samples[2];
        int writeIndex = 0;
    } delayMemory, chorusMemory;

    // Plate reverb after Dattorro, "Effect Design, Part 1: Reverberator and
    // Other Filters", JAES 1997. Independent implementation from the paper's
    // topology and constants; no third-party code involved.
    class PlateReverb
    {
    public:
        void prepare(double sampleRate);
        void reset() noexcept;
        void processSample(float inLeft, float inRight,
                           float decay, float damping, float bandwidth,
                           float predelaySeconds,
                           float& outLeft, float& outRight) noexcept;

    private:
        class Line
        {
        public:
            void prepare(int lengthSamples);
            void reset() noexcept;
            // Tap relative to the most recent write; 0 = newest sample.
            float tap(int offset) const noexcept;
            float tapLinear(float offset) const noexcept;
            void push(float sample) noexcept;

        private:
            std::vector<float> data;
            int writeIndex = 0;
        };

        float scaled(int lengthAt29761Hz) const noexcept;

        double sampleRate = 44100.0;
        Line predelayLine;
        Line inputDiffusion[4];
        int inputDiffusionLength[4] {};
        Line tankAllpassA[2];
        int tankAllpassALength[2] {};
        Line tankDelayA[2];
        int tankDelayALength[2] {};
        Line tankAllpassB[2];
        int tankAllpassBLength[2] {};
        Line tankDelayB[2];
        int tankDelayBLength[2] {};
        float bandwidthState = 0.0f;
        float dampingState[2] {};
        double excursionPhase = 0.0;
        double excursionIncrement = 0.0;
        float excursionDepth = 0.0f;
    } plate;

    static float sanitize(float value) noexcept
    {
        return std::isfinite(value) ? value : 0.0f;
    }

    // Gentle saturator for the delay feedback loop: transparent at normal
    // levels, bounds runaway build-up at roughly +9 dBFS.
    static float softLimit(float value) noexcept
    {
        return std::tanh(value * 0.35f) * (1.0f / 0.35f);
    }

    float smooth(float& state, float target, float coefficient) const noexcept
    {
        state += coefficient * (target - state);
        return state;
    }

    double sampleRate = 44100.0;
    double chorusPhase = 0.0;
    double chorusPhaseB = 0.0;
    double chorusPhaseC = 0.0;
    float delayToneState[2] {};
    float delayHighpassState[2] {};
    float dcInputState[2] {};
    float dcOutputState[2] {};
    float dcCoefficient = 0.998f;
    float fastCoefficient = 0.01f;
    float slowCoefficient = 0.001f;
    bool smoothersPrimed = false;
    float smoothedChorusMix = 0.0f;
    float smoothedChorusRate = 0.35f;
    float smoothedChorusDepth = 0.35f;
    float smoothedDelayMix = 0.0f;
    float smoothedDelaySamples = 0.0f;
    float smoothedDelayFeedback = 0.0f;
    float smoothedDelayTone = 0.65f;
    float smoothedReverbMix = 0.0f;
    float smoothedReverbTime = 0.45f;
    float smoothedReverbTone = 0.6f;
    float smoothedOutputDrive = 1.0f;

    // Look-ahead limiter: a sliding-window minimum over the next two
    // milliseconds of required gain (monotonic deque, preallocated), so the
    // envelope reaches a transient's attenuation before the delayed audio
    // emerges — transients are turned down instead of clipped.
    std::vector<float> limiterDelay[2];
    std::vector<float> limiterMinValue;
    std::vector<int> limiterMinIndex;
    int limiterDequeHead = 0;
    int limiterDequeTail = 0;
    int limiterSampleCounter = 0;
    int limiterWriteIndex = 0;
    int lookaheadSamples = 0;
    float limiterEnvelope = 1.0f;
    float limiterAttackCoefficient = 0.1f;
    float limiterReleaseCoefficient = 0.001f;
};
} // namespace gp2

#include "EffectsProcessor.h"

#include <algorithm>
#include <cmath>

namespace gp2
{
namespace
{
// Reference sample rate for the Dattorro plate constants; every delay length
// and output tap is scaled from this rate to the running one.
constexpr double plateReferenceRate = 29761.0;
} // namespace

void EffectsProcessor::StereoDelayMemory::prepare(int size)
{
    const auto safeSize = juce::jmax(8, size);

    for (auto& channel : samples)
        channel.assign(static_cast<size_t>(safeSize), 0.0f);

    writeIndex = 0;
}

void EffectsProcessor::StereoDelayMemory::reset() noexcept
{
    for (auto& channel : samples)
        std::fill(channel.begin(), channel.end(), 0.0f);

    writeIndex = 0;
}

float EffectsProcessor::StereoDelayMemory::read(int channel, float delaySamples) const noexcept
{
    const auto& memory = samples[static_cast<size_t>(juce::jlimit(0, 1, channel))];

    if (memory.empty())
        return 0.0f;

    const auto size = static_cast<int>(memory.size());
    auto readPosition = static_cast<float>(writeIndex) - juce::jlimit(1.0f,
                                                                        static_cast<float>(size - 1),
                                                                        delaySamples);

    while (readPosition < 0.0f)
        readPosition += static_cast<float>(size);

    const auto indexA = static_cast<int>(readPosition) % size;
    const auto indexB = (indexA + 1) % size;
    return memory[static_cast<size_t>(indexA)]
           + (memory[static_cast<size_t>(indexB)] - memory[static_cast<size_t>(indexA)])
                 * (readPosition - static_cast<float>(indexA));
}

float EffectsProcessor::StereoDelayMemory::readCubic(int channel, float delaySamples) const noexcept
{
    const auto& memory = samples[static_cast<size_t>(juce::jlimit(0, 1, channel))];

    if (memory.empty())
        return 0.0f;

    const auto size = static_cast<int>(memory.size());
    auto readPosition = static_cast<float>(writeIndex)
                        - juce::jlimit(2.0f, static_cast<float>(size - 3), delaySamples);

    while (readPosition < 0.0f)
        readPosition += static_cast<float>(size);

    const auto index1 = static_cast<int>(readPosition) % size;
    const auto fraction = readPosition - std::floor(readPosition);
    const auto index0 = (index1 + size - 1) % size;
    const auto index2 = (index1 + 1) % size;
    const auto index3 = (index1 + 2) % size;
    const auto sample0 = memory[static_cast<size_t>(index0)];
    const auto sample1 = memory[static_cast<size_t>(index1)];
    const auto sample2 = memory[static_cast<size_t>(index2)];
    const auto sample3 = memory[static_cast<size_t>(index3)];
    // 4-point Catmull-Rom Hermite interpolation.
    return sample1
           + 0.5f * fraction
                 * (sample2 - sample0
                    + fraction
                          * (2.0f * sample0 - 5.0f * sample1 + 4.0f * sample2 - sample3
                             + fraction * (3.0f * (sample1 - sample2) + sample3 - sample0)));
}

void EffectsProcessor::StereoDelayMemory::write(int channel, float sample) noexcept
{
    auto& memory = samples[static_cast<size_t>(juce::jlimit(0, 1, channel))];

    if (memory.empty())
        return;

    memory[static_cast<size_t>(writeIndex)] = sample;
}

void EffectsProcessor::StereoDelayMemory::advance() noexcept
{
    if (! samples[0].empty())
        writeIndex = (writeIndex + 1) % static_cast<int>(samples[0].size());
}

void EffectsProcessor::PlateReverb::Line::prepare(int lengthSamples)
{
    data.assign(static_cast<size_t>(juce::jmax(4, lengthSamples)), 0.0f);
    writeIndex = 0;
}

void EffectsProcessor::PlateReverb::Line::reset() noexcept
{
    std::fill(data.begin(), data.end(), 0.0f);
    writeIndex = 0;
}

float EffectsProcessor::PlateReverb::Line::tap(int offset) const noexcept
{
    const auto size = static_cast<int>(data.size());
    const auto index = (writeIndex - 1 - juce::jlimit(0, size - 1, offset) + 2 * size) % size;
    return data[static_cast<size_t>(index)];
}

float EffectsProcessor::PlateReverb::Line::tapLinear(float offset) const noexcept
{
    const auto size = static_cast<int>(data.size());
    const auto clamped = juce::jlimit(0.0f, static_cast<float>(size - 2), offset);
    const auto whole = static_cast<int>(clamped);
    const auto fraction = clamped - static_cast<float>(whole);
    const auto sampleA = tap(whole);
    const auto sampleB = tap(whole + 1);
    return sampleA + (sampleB - sampleA) * fraction;
}

void EffectsProcessor::PlateReverb::Line::push(float sample) noexcept
{
    data[static_cast<size_t>(writeIndex)] = sample;
    writeIndex = (writeIndex + 1) % static_cast<int>(data.size());
}

float EffectsProcessor::PlateReverb::scaled(int lengthAt29761Hz) const noexcept
{
    return static_cast<float>(lengthAt29761Hz * sampleRate / plateReferenceRate);
}

void EffectsProcessor::PlateReverb::prepare(double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;

    predelayLine.prepare(static_cast<int>(std::ceil(sampleRate * 0.03)) + 4);

    constexpr int diffusionLengths[4] { 142, 107, 379, 277 };
    for (int index = 0; index < 4; ++index)
    {
        inputDiffusionLength[index] = juce::roundToInt(scaled(diffusionLengths[index]));
        inputDiffusion[index].prepare(inputDiffusionLength[index] + 2);
    }

    constexpr int allpassALengths[2] { 672, 908 };
    constexpr int delayALengths[2] { 4453, 4217 };
    constexpr int allpassBLengths[2] { 1800, 2656 };
    constexpr int delayBLengths[2] { 3720, 3163 };
    excursionDepth = scaled(16);

    for (int half = 0; half < 2; ++half)
    {
        tankAllpassALength[half] = juce::roundToInt(scaled(allpassALengths[half]));
        tankAllpassA[half].prepare(tankAllpassALength[half]
                                   + juce::roundToInt(excursionDepth) + 4);
        tankDelayALength[half] = juce::roundToInt(scaled(delayALengths[half]));
        tankDelayA[half].prepare(tankDelayALength[half] + 2);
        tankAllpassBLength[half] = juce::roundToInt(scaled(allpassBLengths[half]));
        tankAllpassB[half].prepare(tankAllpassBLength[half] + 2);
        tankDelayBLength[half] = juce::roundToInt(scaled(delayBLengths[half]));
        tankDelayB[half].prepare(tankDelayBLength[half] + 2);
    }

    // Slow sinusoidal excursion of the first tank allpasses chorusing the
    // tail; this is what keeps long decays from sounding metallic.
    excursionIncrement = juce::MathConstants<double>::twoPi * 0.55 / sampleRate;
    reset();
}

void EffectsProcessor::PlateReverb::reset() noexcept
{
    predelayLine.reset();
    for (auto& line : inputDiffusion)
        line.reset();
    for (int half = 0; half < 2; ++half)
    {
        tankAllpassA[half].reset();
        tankDelayA[half].reset();
        tankAllpassB[half].reset();
        tankDelayB[half].reset();
        dampingState[half] = 0.0f;
    }
    bandwidthState = 0.0f;
    excursionPhase = 0.0;
}

void EffectsProcessor::PlateReverb::processSample(float inLeft, float inRight,
                                                  float decay, float damping, float bandwidth,
                                                  float predelaySeconds,
                                                  float& outLeft, float& outRight) noexcept
{
    const auto monoInput = 0.5f * (inLeft + inRight);
    predelayLine.push(std::isfinite(monoInput) ? monoInput : 0.0f);
    const auto predelayOffset = juce::jlimit(
        0.0f,
        static_cast<float>(std::ceil(sampleRate * 0.03)),
        predelaySeconds * static_cast<float>(sampleRate));
    auto signal = predelayLine.tapLinear(predelayOffset);

    bandwidthState += bandwidth * (signal - bandwidthState);
    signal = bandwidthState;

    constexpr float inputDiffusionGains[4] { 0.750f, 0.750f, 0.625f, 0.625f };
    for (int index = 0; index < 4; ++index)
    {
        const auto delayed = inputDiffusion[index].tap(inputDiffusionLength[index] - 1);
        const auto gain = inputDiffusionGains[index];
        const auto feed = signal - gain * delayed;
        inputDiffusion[index].push(feed);
        signal = delayed + gain * feed;
    }

    excursionPhase += excursionIncrement;
    if (excursionPhase >= juce::MathConstants<double>::twoPi)
        excursionPhase -= juce::MathConstants<double>::twoPi;
    const auto excursionA = static_cast<float>(std::sin(excursionPhase)) * excursionDepth;
    const auto excursionB = static_cast<float>(std::cos(excursionPhase)) * excursionDepth;

    constexpr float decayDiffusion1 = 0.70f;
    constexpr float decayDiffusion2 = 0.50f;

    float branchOut[2] {};
    for (int half = 0; half < 2; ++half)
    {
        const auto other = 1 - half;
        auto branch = signal + decay * tankDelayB[other].tap(tankDelayBLength[other] - 1);

        // Modulated tank allpass.
        const auto excursion = half == 0 ? excursionA : excursionB;
        const auto modOffset = static_cast<float>(tankAllpassALength[half] - 1) + excursion;
        const auto delayedA = tankAllpassA[half].tapLinear(modOffset);
        const auto feedA = branch - decayDiffusion1 * delayedA;
        tankAllpassA[half].push(feedA);
        branch = delayedA + decayDiffusion1 * feedA;

        tankDelayA[half].push(branch);
        branch = tankDelayA[half].tap(tankDelayALength[half] - 1);

        dampingState[half] = branch + (dampingState[half] - branch) * damping;
        branch = dampingState[half] * decay;

        const auto delayedB = tankAllpassB[half].tap(tankAllpassBLength[half] - 1);
        const auto feedB = branch - decayDiffusion2 * delayedB;
        tankAllpassB[half].push(feedB);
        branch = delayedB + decayDiffusion2 * feedB;

        tankDelayB[half].push(branch);
        branchOut[half] = branch;
    }
    juce::ignoreUnused(branchOut);

    // Output tap network from the paper (left = index 0, right = index 1).
    const auto tapScale = [this](int length) noexcept
    { return juce::roundToInt(scaled(length)); };

    outLeft = 0.6f
              * (tankDelayA[1].tap(tapScale(266)) + tankDelayA[1].tap(tapScale(2974))
                 - tankAllpassB[1].tap(tapScale(1913)) + tankDelayB[1].tap(tapScale(1996))
                 - tankDelayA[0].tap(tapScale(1990)) - tankAllpassB[0].tap(tapScale(187))
                 - tankDelayB[0].tap(tapScale(1066)));
    outRight = 0.6f
               * (tankDelayA[0].tap(tapScale(353)) + tankDelayA[0].tap(tapScale(3627))
                  - tankAllpassB[0].tap(tapScale(1228)) + tankDelayB[0].tap(tapScale(2673))
                  - tankDelayA[1].tap(tapScale(2111)) - tankAllpassB[1].tap(tapScale(335))
                  - tankDelayB[1].tap(tapScale(121)));

    if (! std::isfinite(outLeft) || ! std::isfinite(outRight))
    {
        reset();
        outLeft = 0.0f;
        outRight = 0.0f;
    }
}

void EffectsProcessor::prepare(double newSampleRate, int maximumBlockSize)
{
    juce::ignoreUnused(maximumBlockSize);
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    const auto delaySize = static_cast<int>(std::ceil(sampleRate * 2.1));
    delayMemory.prepare(delaySize);
    chorusMemory.prepare(static_cast<int>(std::ceil(sampleRate * 0.08)));
    plate.prepare(sampleRate);
    dcCoefficient = static_cast<float>(
        std::exp(-juce::MathConstants<double>::twoPi * 12.0 / sampleRate));
    fastCoefficient = static_cast<float>(1.0 - std::exp(-1.0 / (0.015 * sampleRate)));
    slowCoefficient = static_cast<float>(1.0 - std::exp(-1.0 / (0.12 * sampleRate)));

    lookaheadSamples = juce::jmax(1, juce::roundToInt(0.002 * sampleRate));
    for (auto& channel : limiterDelay)
        channel.assign(static_cast<size_t>(lookaheadSamples), 0.0f);
    limiterMinValue.assign(static_cast<size_t>(lookaheadSamples + 1), 1.0f);
    limiterMinIndex.assign(static_cast<size_t>(lookaheadSamples + 1), 0);
    limiterAttackCoefficient = static_cast<float>(1.0 - std::exp(-1.0 / (0.0004 * sampleRate)));
    limiterReleaseCoefficient = static_cast<float>(1.0 - std::exp(-1.0 / (0.12 * sampleRate)));
    reset();
}

void EffectsProcessor::reset()
{
    delayMemory.reset();
    chorusMemory.reset();
    delayToneState[0] = 0.0f;
    delayToneState[1] = 0.0f;
    delayHighpassState[0] = 0.0f;
    delayHighpassState[1] = 0.0f;
    chorusPhase = 0.0;
    chorusPhaseB = 0.0;
    chorusPhaseC = 0.0;
    plate.reset();
    for (auto& channel : limiterDelay)
        std::fill(channel.begin(), channel.end(), 0.0f);
    limiterWriteIndex = 0;
    limiterDequeHead = 0;
    limiterDequeTail = 0;
    limiterSampleCounter = 0;
    limiterEnvelope = 1.0f;
    dcInputState[0] = dcInputState[1] = 0.0f;
    dcOutputState[0] = dcOutputState[1] = 0.0f;
    smoothersPrimed = false;
}

OutputMeterFrame EffectsProcessor::process(juce::AudioBuffer<float>& buffer,
                                            const EffectsSettings& settings) noexcept
{
    const auto numChannels = juce::jmin(2, buffer.getNumChannels());
    const auto numSamples = buffer.getNumSamples();

    if (numChannels == 0 || numSamples == 0)
        return {};

    const auto modulated = [&settings](float value, float minimum, float maximum, int index, float lfo) noexcept
    {
        const auto range = maximum - minimum;
        const auto safeValue = std::isfinite(value) ? value : minimum;
        const auto safeLfo = std::isfinite(lfo) ? lfo : 0.0f;
        const auto normalised = juce::jlimit(0.0f, 1.0f, (safeValue - minimum) / range);
        const auto patchAmount = settings.globalLfoPatchAmounts[static_cast<size_t>(index)];
        const auto wheelAmount = settings.modWheelPatchAmounts[static_cast<size_t>(index)];
        const auto depth = juce::jlimit(-1.0f, 1.0f, std::isfinite(patchAmount) ? patchAmount : 0.0f);
        const auto wheelDepth = juce::jlimit(-1.0f, 1.0f, std::isfinite(wheelAmount) ? wheelAmount : 0.0f);
        const auto wheel = std::isfinite(settings.modWheel) ? settings.modWheel : 0.0f;
        return minimum + juce::jlimit(0.0f, 1.0f, normalised + safeLfo * depth * 0.5f
                                                    + wheel * wheelDepth * 0.5f) * range;
    };
    auto effectLfoPhase = static_cast<double>(std::isfinite(settings.globalLfoPhase)
                                                   ? settings.globalLfoPhase : 0.0f)
                          * juce::MathConstants<double>::twoPi;
    const auto effectLfoIncrement = juce::MathConstants<double>::twoPi
                                    * juce::jlimit(0.01f, 20.0f, std::isfinite(settings.globalLfoRateHz)
                                                                       ? settings.globalLfoRateHz : 1.0f) / sampleRate;

    if (! smoothersPrimed)
    {
        // Snap every smoother to its first target so enabling the plugin does
        // not fade in, and bypassed settings stay bit-exact.
        const auto initialLfo = static_cast<float>(std::sin(effectLfoPhase));
        smoothedChorusMix = settings.chorusEnabled
                                ? modulated(settings.chorusMix, 0.0f, 1.0f, 0, initialLfo) : 0.0f;
        smoothedChorusRate = modulated(settings.chorusRateHz, 0.05f, 8.0f, 1, initialLfo);
        smoothedChorusDepth = modulated(settings.chorusDepth, 0.0f, 1.0f, 2, initialLfo);
        smoothedDelayMix = settings.delayEnabled
                               ? modulated(settings.delayMix, 0.0f, 1.0f, 3, initialLfo) : 0.0f;
        smoothedDelaySamples = modulated(settings.delayTimeSeconds, 0.03f, 1.8f, 4, initialLfo)
                               * static_cast<float>(sampleRate);
        smoothedDelayFeedback = settings.delayEnabled
                                    ? modulated(settings.delayFeedback, 0.0f, 0.92f, 5, initialLfo)
                                    : 0.0f;
        smoothedDelayTone = modulated(settings.delayTone, 0.0f, 1.0f, 6, initialLfo);
        smoothedReverbMix = settings.reverbEnabled
                                ? modulated(settings.reverbMix, 0.0f, 0.85f, 7, initialLfo) : 0.0f;
        smoothedReverbTime = modulated(settings.reverbTime, 0.05f, 0.92f, 8, initialLfo);
        smoothedReverbTone = modulated(settings.reverbTone, 0.0f, 1.0f, 9, initialLfo);
        smoothedOutputDrive = modulated(settings.outputDrive, 1.0f, 8.0f, 10, initialLfo);
        smoothersPrimed = true;
    }

    const auto reverbLfoPhaseStart = effectLfoPhase;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto effectLfo = static_cast<float>(std::sin(effectLfoPhase));
        effectLfoPhase += effectLfoIncrement;
        if (effectLfoPhase >= juce::MathConstants<double>::twoPi)
            effectLfoPhase -= juce::MathConstants<double>::twoPi;
        const auto chorusMix = smooth(smoothedChorusMix,
                                      settings.chorusEnabled
                                          ? modulated(settings.chorusMix, 0.0f, 1.0f, 0, effectLfo)
                                          : 0.0f,
                                      fastCoefficient);
        const auto chorusRate = smooth(smoothedChorusRate,
                                       modulated(settings.chorusRateHz, 0.05f, 8.0f, 1, effectLfo),
                                       fastCoefficient);
        const auto chorusDepth = smooth(smoothedChorusDepth,
                                        modulated(settings.chorusDepth, 0.0f, 1.0f, 2, effectLfo),
                                        fastCoefficient);
        const auto delayMix = smooth(smoothedDelayMix,
                                     settings.delayEnabled
                                         ? modulated(settings.delayMix, 0.0f, 1.0f, 3, effectLfo)
                                         : 0.0f,
                                     fastCoefficient);
        // Delay time glides slowly (tape-style) instead of jumping, so
        // automation cannot cause read-position clicks.
        const auto delaySamples = smooth(smoothedDelaySamples,
                                         modulated(settings.delayTimeSeconds, 0.03f, 1.8f, 4, effectLfo)
                                             * static_cast<float>(sampleRate),
                                         slowCoefficient);
        const auto feedback = smooth(smoothedDelayFeedback,
                                     settings.delayEnabled
                                         ? modulated(settings.delayFeedback, 0.0f, 0.92f, 5, effectLfo)
                                         : 0.0f,
                                     fastCoefficient);
        const auto delayTone = smooth(smoothedDelayTone,
                                      modulated(settings.delayTone, 0.0f, 1.0f, 6, effectLfo),
                                      fastCoefficient);
        const auto toneCoefficient = 0.03f + delayTone * 0.72f;
        // Above the tone knob's midpoint the feedback path also thins lows,
        // so bright repeats stay clear instead of accumulating mud.
        const auto highpassAmount = juce::jmax(0.0f, delayTone - 0.55f) / 0.45f;
        const auto highpassCoefficient = static_cast<float>(
            1.0 - std::exp(-juce::MathConstants<double>::twoPi * 160.0 / sampleRate));
        const auto chorusIncrement = juce::MathConstants<double>::twoPi * chorusRate / sampleRate;
        chorusPhase += chorusIncrement;
        chorusPhaseB += chorusIncrement * 1.31;
        chorusPhaseC += chorusIncrement * 0.83;

        if (chorusPhase >= juce::MathConstants<double>::twoPi)
            chorusPhase -= juce::MathConstants<double>::twoPi;

        if (chorusPhaseB >= juce::MathConstants<double>::twoPi)
            chorusPhaseB -= juce::MathConstants<double>::twoPi;

        if (chorusPhaseC >= juce::MathConstants<double>::twoPi)
            chorusPhaseC -= juce::MathConstants<double>::twoPi;

        float channelSamples[2] {};

        for (int channel = 0; channel < numChannels; ++channel)
        {
            // Three-voice ensemble chorus: independent LFOs per tap and
            // anti-phase modulation between channels for stereo width. The
            // first tap sits slightly earlier on the right channel for a
            // gentle through-zero-style shimmer.
            const auto channelOffset = channel == 0 ? 0.0 : juce::MathConstants<double>::pi;
            const auto lfoA = 0.5f + 0.5f * static_cast<float>(std::sin(chorusPhase + channelOffset));
            const auto lfoB = 0.5f
                              + 0.5f
                                    * static_cast<float>(
                                        std::sin(chorusPhaseB + channelOffset + 1.7));
            const auto lfoC = 0.5f
                              + 0.5f
                                    * static_cast<float>(
                                        std::sin(chorusPhaseC + channelOffset + 3.9));
            const auto baseA = channel == 0 ? 0.0073f : 0.0069f;
            const auto delayA = (baseA + lfoA * chorusDepth * 0.011f)
                                * static_cast<float>(sampleRate);
            const auto delayB = (0.0116f + lfoB * chorusDepth * 0.007f)
                                * static_cast<float>(sampleRate);
            const auto delayC = (0.0159f + lfoC * chorusDepth * 0.004f)
                                * static_cast<float>(sampleRate);
            const auto input = sanitize(buffer.getSample(channel, sample));
            const auto wet = chorusMemory.readCubic(channel, delayA) * 0.45f
                             + chorusMemory.readCubic(channel, delayB) * 0.31f
                             + chorusMemory.readCubic(channel, delayC) * 0.24f;
            chorusMemory.write(channel, input);
            channelSamples[channel] = input + (wet - input) * chorusMix;
        }
        chorusMemory.advance();

        const auto delayedLeft = delayMemory.readCubic(0, delaySamples);
        const auto delayedRight = delayMemory.readCubic(1, delaySamples * 1.07f);
        delayToneState[0] += toneCoefficient * (delayedLeft - delayToneState[0]);
        delayToneState[1] += toneCoefficient * (delayedRight - delayToneState[1]);
        delayHighpassState[0] += highpassCoefficient * (delayToneState[0] - delayHighpassState[0]);
        delayHighpassState[1] += highpassCoefficient * (delayToneState[1] - delayHighpassState[1]);
        const auto feedbackLeft = delayToneState[0] - delayHighpassState[0] * highpassAmount;
        const auto feedbackRight = delayToneState[1] - delayHighpassState[1] * highpassAmount;
        // Saturate and sanitize everything written into the delay line: high
        // feedback self-limits instead of exploding, and a stray NaN/Inf can
        // never lodge itself in the memory.
        delayMemory.write(0,
                          sanitize(softLimit(channelSamples[0]
                                             + feedback
                                                   * (settings.delayPingPong ? feedbackRight
                                                                             : feedbackLeft))));
        delayMemory.write(1,
                          sanitize(softLimit((numChannels > 1 ? channelSamples[1]
                                                              : channelSamples[0])
                                             + feedback
                                                   * (settings.delayPingPong ? feedbackLeft
                                                                             : feedbackRight))));
        delayMemory.advance();

        buffer.setSample(0, sample, channelSamples[0] + (delayedLeft - channelSamples[0]) * delayMix);

        if (numChannels > 1)
            buffer.setSample(1,
                             sample,
                             channelSamples[1] + (delayedRight - channelSamples[1]) * delayMix);
    }

    if (settings.reverbEnabled)
    {
        auto reverbLfoPhase = reverbLfoPhaseStart;

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const auto reverbLfo = static_cast<float>(std::sin(reverbLfoPhase));
            reverbLfoPhase += effectLfoIncrement;
            if (reverbLfoPhase >= juce::MathConstants<double>::twoPi)
                reverbLfoPhase -= juce::MathConstants<double>::twoPi;

            const auto mix = smooth(smoothedReverbMix,
                                    modulated(settings.reverbMix, 0.0f, 0.85f, 7, reverbLfo),
                                    fastCoefficient);
            const auto time = smooth(smoothedReverbTime,
                                     modulated(settings.reverbTime, 0.05f, 0.92f, 8, reverbLfo),
                                     fastCoefficient);
            const auto tone = smooth(smoothedReverbTone,
                                     modulated(settings.reverbTone, 0.0f, 1.0f, 9, reverbLfo),
                                     fastCoefficient);
            // Maximum decay 0.84^2 per half-loop keeps RT60 within the
            // published 8-second maximum tail.
            const auto decay = 0.30f + time * 0.60f;
            const auto damping = (1.0f - tone) * 0.55f;
            const auto bandwidth = 0.25f + tone * 0.74f;
            const auto predelaySeconds = 0.002f + time * 0.018f;

            const auto inLeft = sanitize(buffer.getSample(0, sample));
            const auto inRight = numChannels > 1 ? sanitize(buffer.getSample(1, sample)) : inLeft;
            float wetLeft = 0.0f;
            float wetRight = 0.0f;
            plate.processSample(inLeft, inRight, decay, damping, bandwidth, predelaySeconds,
                                wetLeft, wetRight);

            const auto dryLevel = 1.0f - mix * 0.35f;
            buffer.setSample(0, sample, inLeft * dryLevel + wetLeft * mix);
            if (numChannels > 1)
                buffer.setSample(1, sample, inRight * dryLevel + wetRight * mix);
        }
    }

    const auto driveTarget = modulated(settings.outputDrive, 1.0f, 8.0f, 10,
                                       static_cast<float>(std::sin(effectLfoPhase)));
    const auto drive = smooth(smoothedOutputDrive, driveTarget, fastCoefficient);
    const auto driveNormaliser = std::tanh(juce::jmax(1.0f, drive));
    auto peak = 0.0f;
    auto squareSum = 0.0;

    for (int channel = 0; channel < numChannels; ++channel)
        for (int sample = 0; sample < numSamples; ++sample)
        {
            const auto input = sanitize(buffer.getSample(channel, sample));
            const auto driven = drive > 1.0001f ? std::tanh(input * drive) / driveNormaliser : input;
            buffer.setSample(channel, sample, driven);
            peak = juce::jmax(peak, std::abs(driven));
            squareSum += static_cast<double>(driven) * driven;
        }

    return { peak, static_cast<float>(std::sqrt(squareSum / (numSamples * numChannels))) };
}

OutputMeterFrame EffectsProcessor::processMasterBus(juce::AudioBuffer<float>& buffer,
                                                    float ceilingDb) noexcept
{
    const auto numChannels = juce::jmin(2, buffer.getNumChannels());
    const auto numSamples = buffer.getNumSamples();

    if (numChannels == 0 || numSamples == 0)
        return {};

    const auto safeCeilingDb = juce::jlimit(-18.0f,
                                            0.0f,
                                            std::isfinite(ceilingDb) ? ceilingDb : -0.3f);
    const auto ceiling = juce::Decibels::decibelsToGain(safeCeilingDb);

    for (int channel = 0; channel < numChannels; ++channel)
    {
        auto* data = buffer.getWritePointer(channel);
        const auto index = static_cast<size_t>(channel);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const auto input = sanitize(data[sample]);
            const auto blocked = input - dcInputState[index]
                                 + dcCoefficient * dcOutputState[index];
            dcInputState[index] = input;
            dcOutputState[index] = blocked;
            data[sample] = blocked;
        }
    }

    auto peak = 0.0f;
    auto squareSum = 0.0;
    auto* left = buffer.getWritePointer(0);
    auto* right = numChannels > 1 ? buffer.getWritePointer(1) : nullptr;
    const auto delayLength = static_cast<int>(limiterDelay[0].size());

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto inLeft = sanitize(left[sample]);
        const auto inRight = right != nullptr ? sanitize(right[sample]) : inLeft;

        // The gain computer runs on the incoming (not yet delayed) signal.
        // A sliding-window minimum holds each peak's required gain for the
        // whole look-ahead interval, so the envelope reaches the attenuation
        // before the transient emerges from the delay.
        const auto inputPeak = juce::jmax(std::abs(inLeft), std::abs(inRight));
        const auto targetGain = inputPeak > ceiling ? ceiling / inputPeak : 1.0f;
        const auto dequeCapacity = static_cast<int>(limiterMinValue.size());
        while (limiterDequeTail > limiterDequeHead
               && limiterMinValue[static_cast<size_t>((limiterDequeTail - 1) % dequeCapacity)]
                      >= targetGain)
            --limiterDequeTail;
        limiterMinValue[static_cast<size_t>(limiterDequeTail % dequeCapacity)] = targetGain;
        limiterMinIndex[static_cast<size_t>(limiterDequeTail % dequeCapacity)] = limiterSampleCounter;
        ++limiterDequeTail;
        while (limiterMinIndex[static_cast<size_t>(limiterDequeHead % dequeCapacity)]
               <= limiterSampleCounter - delayLength)
            ++limiterDequeHead;
        ++limiterSampleCounter;
        if (limiterSampleCounter >= (1 << 30))
        {
            // Rebase the monotonic counters long before int overflow; the
            // deque only ever spans the look-ahead window.
            const auto rebase = limiterSampleCounter - 2 * delayLength;
            limiterSampleCounter -= rebase;
            for (auto& storedIndex : limiterMinIndex)
                storedIndex -= rebase;
            const auto span = limiterDequeTail - limiterDequeHead;
            limiterDequeHead %= dequeCapacity;
            limiterDequeTail = limiterDequeHead + span;
        }
        const auto gainFloor = limiterMinValue[static_cast<size_t>(limiterDequeHead % dequeCapacity)];
        const auto coefficient = gainFloor < limiterEnvelope ? limiterAttackCoefficient
                                                             : limiterReleaseCoefficient;
        limiterEnvelope += coefficient * (gainFloor - limiterEnvelope);

        const auto writeSlot = static_cast<size_t>(limiterWriteIndex);
        const auto delayedLeft = limiterDelay[0][writeSlot];
        const auto delayedRight = limiterDelay[1][writeSlot];
        limiterDelay[0][writeSlot] = inLeft;
        limiterDelay[1][writeSlot] = inRight;
        limiterWriteIndex = (limiterWriteIndex + 1) % juce::jmax(1, delayLength);

        // Hard clamp as the absolute guarantee; with look-ahead engaged it
        // almost never touches the signal.
        const auto outLeft = juce::jlimit(-ceiling, ceiling,
                                          sanitize(delayedLeft * limiterEnvelope));
        const auto outRight = juce::jlimit(-ceiling, ceiling,
                                           sanitize(delayedRight * limiterEnvelope));
        left[sample] = outLeft;
        if (right != nullptr)
            right[sample] = outRight;

        peak = juce::jmax(peak, juce::jmax(std::abs(outLeft), std::abs(outRight)));
        squareSum += static_cast<double>(outLeft) * outLeft;
        if (right != nullptr)
            squareSum += static_cast<double>(outRight) * outRight;
    }

    return { peak, static_cast<float>(std::sqrt(squareSum / (numSamples * numChannels))) };
}
} // namespace gp2

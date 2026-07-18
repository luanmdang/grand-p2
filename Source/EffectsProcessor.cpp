#include "EffectsProcessor.h"

#include <algorithm>
#include <cmath>

namespace gp2
{
void EffectsProcessor::StereoDelayMemory::prepare(int size)
{
    const auto safeSize = juce::jmax(2, size);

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

void EffectsProcessor::prepare(double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    const auto delaySize = static_cast<int>(std::ceil(sampleRate * 2.1));
    delayMemory.prepare(delaySize);
    chorusMemory.prepare(static_cast<int>(std::ceil(sampleRate * 0.08)));
    reverb.prepare({ sampleRate, static_cast<juce::uint32>(juce::jmax(1, maximumBlockSize)), 2u });
    reset();
}

void EffectsProcessor::reset()
{
    delayMemory.reset();
    chorusMemory.reset();
    delayToneState[0] = 0.0f;
    delayToneState[1] = 0.0f;
    chorusPhase = 0.0;
    reverb.reset();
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

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto effectLfo = static_cast<float>(std::sin(effectLfoPhase));
        effectLfoPhase += effectLfoIncrement;
        if (effectLfoPhase >= juce::MathConstants<double>::twoPi)
            effectLfoPhase -= juce::MathConstants<double>::twoPi;
        const auto chorusMix = settings.chorusEnabled
            ? modulated(settings.chorusMix, 0.0f, 1.0f, 0, effectLfo) : 0.0f;
        const auto chorusRate = modulated(settings.chorusRateHz, 0.05f, 8.0f, 1, effectLfo);
        const auto chorusDepth = modulated(settings.chorusDepth, 0.0f, 1.0f, 2, effectLfo);
        const auto delayMix = settings.delayEnabled
            ? modulated(settings.delayMix, 0.0f, 1.0f, 3, effectLfo) : 0.0f;
        const auto delaySamples = modulated(settings.delayTimeSeconds, 0.03f, 1.8f, 4, effectLfo)
                                  * static_cast<float>(sampleRate);
        const auto feedback = settings.delayEnabled
            ? modulated(settings.delayFeedback, 0.0f, 0.92f, 5, effectLfo) : 0.0f;
        const auto delayTone = modulated(settings.delayTone, 0.0f, 1.0f, 6, effectLfo);
        const auto toneCoefficient = 0.03f + delayTone * 0.72f;
        const auto chorusIncrement = juce::MathConstants<double>::twoPi * chorusRate / sampleRate;
        const auto chorusModulation = (std::sin(chorusPhase) * 0.5f + 0.5f) * chorusDepth;
        const auto chorusDelaySamples = (0.008f + chorusModulation * 0.018f)
                                        * static_cast<float>(sampleRate);
        chorusPhase += chorusIncrement;

        if (chorusPhase >= juce::MathConstants<double>::twoPi)
            chorusPhase -= juce::MathConstants<double>::twoPi;

        float channelSamples[2] {};

        for (int channel = 0; channel < numChannels; ++channel)
        {
            const auto input = buffer.getSample(channel, sample);
            const auto chorused = chorusMemory.read(channel, chorusDelaySamples);
            chorusMemory.write(channel, input);
            channelSamples[channel] = input + (chorused - input) * chorusMix;
        }
        chorusMemory.advance();

        const auto delayedLeft = delayMemory.read(0, delaySamples);
        const auto delayedRight = delayMemory.read(1, delaySamples * 1.07f);
        delayToneState[0] += toneCoefficient * (delayedLeft - delayToneState[0]);
        delayToneState[1] += toneCoefficient * (delayedRight - delayToneState[1]);
        delayMemory.write(0, channelSamples[0] + feedback * (settings.delayPingPong ? delayToneState[1]
                                                                                       : delayToneState[0]));
        delayMemory.write(1, (numChannels > 1 ? channelSamples[1] : channelSamples[0])
                                + feedback * (settings.delayPingPong ? delayToneState[0]
                                                                      : delayToneState[1]));
        delayMemory.advance();

        buffer.setSample(0, sample, channelSamples[0] + (delayedLeft - channelSamples[0]) * delayMix);

        if (numChannels > 1)
            buffer.setSample(1,
                             sample,
                             channelSamples[1] + (delayedRight - channelSamples[1]) * delayMix);
    }

    if (settings.reverbEnabled)
    {
        const auto reverbLfo = static_cast<float>(std::sin(effectLfoPhase));
        juce::dsp::Reverb::Parameters parameters;
        parameters.roomSize = modulated(settings.reverbTime, 0.05f, 0.92f, 8, reverbLfo);
        parameters.damping = 1.0f - modulated(settings.reverbTone, 0.0f, 1.0f, 9, reverbLfo);
        parameters.wetLevel = modulated(settings.reverbMix, 0.0f, 0.85f, 7, reverbLfo);
        parameters.dryLevel = 1.0f - parameters.wetLevel * 0.35f;
        parameters.width = 1.0f;
        parameters.freezeMode = 0.0f;
        reverb.setParameters(parameters);

        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        reverb.process(context);
    }

    const auto drive = modulated(settings.outputDrive, 1.0f, 8.0f, 10,
                                 static_cast<float>(std::sin(effectLfoPhase)));
    const auto driveNormaliser = std::tanh(drive);
    const auto ceiling = juce::Decibels::decibelsToGain(juce::jlimit(-18.0f, 0.0f, settings.outputCeilingDb));
    auto peak = 0.0f;
    auto squareSum = 0.0;

    for (int channel = 0; channel < numChannels; ++channel)
        for (int sample = 0; sample < numSamples; ++sample)
        {
            const auto input = buffer.getSample(channel, sample);
            const auto driven = drive > 1.0001f ? std::tanh(input * drive) / driveNormaliser : input;
            const auto protectedSample = juce::jlimit(-ceiling, ceiling, driven);
            buffer.setSample(channel, sample, protectedSample);
            peak = juce::jmax(peak, std::abs(protectedSample));
            squareSum += static_cast<double>(protectedSample) * protectedSample;
        }

    return { peak, static_cast<float>(std::sqrt(squareSum / (numSamples * numChannels))) };
}
} // namespace gp2

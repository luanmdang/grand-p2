#include "ParameterIds.h"
#include "PluginProcessor.h"

#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace
{
void setParameter(gp2::PluginProcessor& processor, const char* id, float value)
{
    auto* parameter = processor.getParameters().getParameter(id);

    if (parameter == nullptr)
        throw std::runtime_error("Stress preset parameter is missing");

    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}

void configureStressPreset(gp2::PluginProcessor& processor)
{
    setParameter(processor, gp2::parameter::outputGainDb, -18.0f);
    setParameter(processor, gp2::parameter::osc1Waveform, 0.0f);
    setParameter(processor, gp2::parameter::osc1LevelDb, -3.0f);
    setParameter(processor, gp2::parameter::osc2Waveform, 1.0f);
    setParameter(processor, gp2::parameter::osc2Semitone, 7.0f);
    setParameter(processor, gp2::parameter::osc2LevelDb, -3.0f);
    setParameter(processor, gp2::parameter::osc2HardSync, 1.0f);
    setParameter(processor, gp2::parameter::subLevelDb, -9.0f);
    setParameter(processor, gp2::parameter::noiseLevelDb, -18.0f);
    setParameter(processor, gp2::parameter::drive, 4.0f);
    setParameter(processor, gp2::parameter::filterCutoffHz, 12000.0f);
    setParameter(processor, gp2::parameter::filterResonance, 0.85f);
    setParameter(processor, gp2::parameter::filterEnvelopeAmount, 0.6f);
    setParameter(processor, gp2::parameter::filterKeyTracking, 0.75f);
    setParameter(processor, gp2::parameter::filterAttackSeconds, 0.001f);
    setParameter(processor, gp2::parameter::filterDecaySeconds, 0.2f);
    setParameter(processor, gp2::parameter::filterSustain, 0.7f);
    setParameter(processor, gp2::parameter::ampAttackSeconds, 0.001f);
    setParameter(processor, gp2::parameter::ampDecaySeconds, 0.05f);
    setParameter(processor, gp2::parameter::ampSustain, 1.0f);
    setParameter(processor, gp2::parameter::voicePanSpread, 0.8f);
    setParameter(processor, gp2::parameter::voiceDriftCents, 12.0f);
    setParameter(processor, gp2::parameter::voicePlayMode, 0.0f);
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI initialiseJuce;
    constexpr auto sampleRate = 96000.0;
    constexpr auto blockSize = 64;
    constexpr auto durationSeconds = 10.0;
    constexpr auto totalSamples = static_cast<int>(sampleRate * durationSeconds);

    gp2::PluginProcessor processor;
    processor.prepareToPlay(sampleRate, blockSize);
    configureStressPreset(processor);

    juce::MidiBuffer chord;
    for (int note = 48; note < 54; ++note)
        chord.addEvent(juce::MidiMessage::noteOn(1, note, 0.9f), 0);

    auto renderedSamples = 0;
    auto firstBlock = true;
    auto peak = 0.0f;
    const auto startTime = std::chrono::steady_clock::now();

    while (renderedSamples < totalSamples)
    {
        const auto samplesThisBlock = juce::jmin(blockSize, totalSamples - renderedSamples);
        juce::AudioBuffer<float> buffer(2, samplesThisBlock);
        processor.processBlock(buffer, chord);

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        {
            for (int sampleIndex = 0; sampleIndex < samplesThisBlock; ++sampleIndex)
            {
                const auto sample = buffer.getSample(channel, sampleIndex);

                if (! std::isfinite(sample))
                {
                    std::cerr << "Stress benchmark produced non-finite audio\n";
                    return 1;
                }

                peak = juce::jmax(peak, std::abs(sample));
            }
        }

        renderedSamples += samplesThisBlock;

        if (firstBlock)
        {
            chord.clear();
            firstBlock = false;
        }
    }

    const auto elapsedSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - startTime).count();
    const auto realTimeFactor = durationSeconds / elapsedSeconds;
    std::cout << "Grand Prophet 2 six-voice stress benchmark\n"
              << "sample rate: " << sampleRate << " Hz\n"
              << "block size: " << blockSize << " samples\n"
              << "rendered: " << durationSeconds << " s\n"
              << "elapsed: " << elapsedSeconds << " s\n"
              << "real-time factor: " << realTimeFactor << "x\n"
              << "peak: " << peak << '\n';
    return 0;
}

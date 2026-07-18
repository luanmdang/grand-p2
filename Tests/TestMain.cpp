#include "ParameterIds.h"
#include "PluginProcessor.h"

#include <array>
#include <cstddef>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace
{
void require(bool condition, const char* message)
{
    if (! condition)
        throw std::runtime_error(message);
}

float getPeak(const juce::AudioBuffer<float>& buffer)
{
    auto peak = 0.0f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        peak = juce::jmax(peak, buffer.getMagnitude(channel, 0, buffer.getNumSamples()));

    return peak;
}

void render(gp2::PluginProcessor& processor,
            int blockSize,
            int totalSamples,
            juce::MidiBuffer& midi,
            std::vector<float>* collectedSamples = nullptr)
{
    int rendered = 0;
    auto firstBlock = true;

    while (rendered < totalSamples)
    {
        const auto samplesThisBlock = juce::jmin(blockSize, totalSamples - rendered);
        juce::AudioBuffer<float> buffer(2, samplesThisBlock);
        processor.processBlock(buffer, midi);

        if (collectedSamples != nullptr)
        {
            const auto* channel = buffer.getReadPointer(0);
            collectedSamples->insert(collectedSamples->end(), channel, channel + samplesThisBlock);
        }

        rendered += samplesThisBlock;

        if (firstBlock)
        {
            midi.clear();
            firstBlock = false;
        }
    }
}

void testParameterLayout()
{
    gp2::PluginProcessor processor;
    const auto* parameter = dynamic_cast<const juce::AudioParameterFloat*>(
        processor.getParameters().getParameter(gp2::parameter::outputGainDb));

    require(parameter != nullptr, "Output gain parameter is missing or has the wrong type");
    require(parameter->getParameterID() == gp2::parameter::outputGainDb,
            "Output gain parameter ID changed");
    require(parameter->getVersionHint() == gp2::parameter::outputGainVersionHint,
            "Output gain parameter version hint changed");
    require(juce::approximatelyEqual(parameter->range.start, -60.0f)
                && juce::approximatelyEqual(parameter->range.end, 0.0f),
            "Output gain range changed");
    require(juce::approximatelyEqual(processor.getParameters().getParameter(
                                         gp2::parameter::outputGainDb)->getDefaultValue(),
                                     parameter->convertTo0to1(-18.0f)),
            "Output gain default changed");
}

void testStateRoundTripAndRejection()
{
    gp2::PluginProcessor source;
    auto* sourceParameter = source.getParameters().getParameter(gp2::parameter::outputGainDb);
    sourceParameter->setValueNotifyingHost(sourceParameter->convertTo0to1(-6.0f));

    juce::MemoryBlock state;
    source.getStateInformation(state);

    gp2::PluginProcessor restored;
    restored.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    const auto restoredGain = restored.getParameters().getRawParameterValue(
        gp2::parameter::outputGainDb)->load();
    require(std::abs(restoredGain + 6.0f) < 0.001f, "State did not restore output gain");

    auto* restoredParameter = restored.getParameters().getParameter(gp2::parameter::outputGainDb);
    restoredParameter->setValueNotifyingHost(restoredParameter->convertTo0to1(-24.0f));
    const auto beforeInvalidState = restored.getParameters().getRawParameterValue(
        gp2::parameter::outputGainDb)->load();

    const std::array<std::byte, 4> corruptState {};
    restored.setStateInformation(corruptState.data(), static_cast<int>(corruptState.size()));
    require(juce::approximatelyEqual(restored.getParameters().getRawParameterValue(
                                         gp2::parameter::outputGainDb)->load(),
                                     beforeInvalidState),
            "Corrupt state altered parameters");

    juce::ValueTree futureState(gp2::parameter::stateRoot);
    futureState.setProperty(gp2::parameter::schemaVersion,
                            gp2::parameter::currentStateSchemaVersion + 1,
                            nullptr);
    futureState.setProperty(gp2::parameter::outputGainDb, -1.0f, nullptr);
    juce::MemoryBlock futureData;
    juce::MemoryOutputStream futureStream(futureData, false);
    futureState.writeToStream(futureStream);
    restored.setStateInformation(futureData.getData(), static_cast<int>(futureData.getSize()));
    require(juce::approximatelyEqual(restored.getParameters().getRawParameterValue(
                                         gp2::parameter::outputGainDb)->load(),
                                     beforeInvalidState),
            "Future state altered parameters");
}

void testAudioRendering()
{
    constexpr std::array sampleRates { 44100.0, 48000.0, 96000.0 };
    constexpr std::array blockSizes { 1, 64, 257, 1024 };

    for (const auto sampleRate : sampleRates)
    {
        for (const auto blockSize : blockSizes)
        {
            gp2::PluginProcessor processor;
            processor.prepareToPlay(sampleRate, blockSize);

            juce::MidiBuffer noteOn;
            noteOn.addEvent(juce::MidiMessage::noteOn(1, 69, 1.0f), 0);
            std::vector<float> rendered;
            render(processor, blockSize, static_cast<int>(sampleRate * 0.12), noteOn, &rendered);

            auto peak = 0.0f;
            for (const auto sample : rendered)
            {
                require(std::isfinite(sample), "Rendered non-finite audio");
                peak = juce::jmax(peak, std::abs(sample));
            }
            require(peak > 0.001f, "Rendered audio is silent");

            int positiveCrossings = 0;
            for (size_t index = 1; index < rendered.size(); ++index)
            {
                if (rendered[index - 1] <= 0.0f && rendered[index] > 0.0f)
                    ++positiveCrossings;
            }
            const auto measuredFrequency = static_cast<double>(positiveCrossings) / 0.12;
            require(std::abs(measuredFrequency - 440.0) < 15.0,
                    "Rendered frequency is not approximately A4");

            juce::MidiBuffer noteOff;
            noteOff.addEvent(juce::MidiMessage::noteOff(1, 69), 0);
            juce::AudioBuffer<float> finalBuffer(2, blockSize);
            processor.processBlock(finalBuffer, noteOff);
            juce::MidiBuffer emptyMidi;
            render(processor, blockSize, static_cast<int>(sampleRate * 0.12), emptyMidi);
            processor.processBlock(finalBuffer, emptyMidi);
            require(getPeak(finalBuffer) < 0.0001f, "Note release did not decay to silence");
        }
    }
}

void testGainAutomation()
{
    gp2::PluginProcessor processor;
    constexpr auto sampleRate = 48000.0;
    constexpr auto blockSize = 512;
    processor.prepareToPlay(sampleRate, blockSize);

    auto* gainParameter = processor.getParameters().getParameter(gp2::parameter::outputGainDb);
    gainParameter->setValueNotifyingHost(gainParameter->convertTo0to1(-18.0f));
    juce::MidiBuffer noteOn;
    noteOn.addEvent(juce::MidiMessage::noteOn(1, 69, 1.0f), 0);
    render(processor, blockSize, static_cast<int>(sampleRate * 0.08), noteOn);

    juce::MidiBuffer emptyMidi;
    juce::AudioBuffer<float> lowGain(2, blockSize);
    processor.processBlock(lowGain, emptyMidi);

    gainParameter->setValueNotifyingHost(gainParameter->convertTo0to1(-24.0f));
    render(processor, blockSize, static_cast<int>(sampleRate * 0.05), emptyMidi);
    juce::AudioBuffer<float> lowerGain(2, blockSize);
    processor.processBlock(lowerGain, emptyMidi);

    const auto lowPeak = getPeak(lowGain);
    const auto lowerPeak = getPeak(lowerGain);
    require(lowPeak > 0.0f && lowerPeak > 0.0f, "Gain test rendered silence");
    const auto differenceDb = juce::Decibels::gainToDecibels(lowerPeak / lowPeak);
    require(std::abs(differenceDb + 6.0f) < 0.75f, "Gain automation is not approximately 6 dB");
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI initialiseJuce;
    using Test = std::pair<const char*, void (*)()>;
    const std::array<Test, 4> tests {
        Test { "Parameter layout", &testParameterLayout },
        Test { "State round trip", &testStateRoundTripAndRejection },
        Test { "Audio rendering", &testAudioRendering },
        Test { "Gain automation", &testGainAutomation },
    };

    try
    {
        for (const auto& [name, test] : tests)
        {
            test();
            std::cout << "PASS: " << name << '\n';
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }

    return 0;
}

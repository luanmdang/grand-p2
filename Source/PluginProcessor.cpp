#include "PluginProcessor.h"

#include "PluginEditor.h"

namespace gp2
{
PluginProcessor::PluginProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, parameter::stateRoot, createParameterLayout())
{
    outputGainDb = parameters.getRawParameterValue(parameter::outputGainDb);
}

void PluginProcessor::prepareToPlay(double sampleRate, int)
{
    synth.prepare(sampleRate);
    outputGain.reset(sampleRate, 0.020);
    outputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(outputGainDb->load()));
}

void PluginProcessor::releaseResources()
{
}

bool PluginProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet().isDisabled()
           && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void PluginProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    for (const auto metadata : midiMessages)
    {
        if (metadata.getMessage().isNoteOnOrOff())
            midiActivityGeneration.fetch_add(1, std::memory_order_relaxed);
    }

    synth.render(buffer, midiMessages);
    outputGain.setTargetValue(juce::Decibels::decibelsToGain(outputGainDb->load()));

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        const auto gain = outputGain.getNextValue();

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample(channel, sample, buffer.getSample(channel, sample) * gain);
    }
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor(*this);
}

bool PluginProcessor::hasEditor() const
{
    return true;
}

const juce::String PluginProcessor::getName() const
{
    return "Grand Prophet 2";
}

bool PluginProcessor::acceptsMidi() const
{
    return true;
}

bool PluginProcessor::producesMidi() const
{
    return false;
}

bool PluginProcessor::isMidiEffect() const
{
    return false;
}

double PluginProcessor::getTailLengthSeconds() const
{
    return 0.030;
}

int PluginProcessor::getNumPrograms()
{
    return 1;
}

int PluginProcessor::getCurrentProgram()
{
    return 0;
}

void PluginProcessor::setCurrentProgram(int)
{
}

const juce::String PluginProcessor::getProgramName(int)
{
    return "Init";
}

void PluginProcessor::changeProgramName(int, const juce::String&)
{
}

void PluginProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    state.setProperty(parameter::schemaVersion, parameter::currentStateSchemaVersion, nullptr);
    state.setProperty(parameter::pluginVersion, "0.1.0", nullptr);

    juce::MemoryOutputStream stream(destData, false);
    state.writeToStream(stream);
}

void PluginProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    const auto state = juce::ValueTree::readFromData(data, static_cast<size_t>(sizeInBytes));

    const auto hasOutputGain = [&state]
    {
        for (const auto child : state)
        {
            if (child.hasType("PARAM") && child.getProperty("id").toString() == parameter::outputGainDb
                && child.hasProperty("value"))
                return true;
        }

        return false;
    };

    if (! state.isValid() || ! state.hasType(parameter::stateRoot)
        || ! state.hasProperty(parameter::schemaVersion) || ! hasOutputGain())
        return;

    const auto schemaVersion = static_cast<int>(state.getProperty(parameter::schemaVersion));

    if (schemaVersion < 1 || schemaVersion > parameter::currentStateSchemaVersion)
        return;

    parameters.replaceState(state);
}

std::uint32_t PluginProcessor::getMidiActivityGeneration() const noexcept
{
    return midiActivityGeneration.load(std::memory_order_relaxed);
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createParameterLayout()
{
    return parameter::createLayout();
}
} // namespace gp2

#if ! GP2_UNIT_TESTS
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new gp2::PluginProcessor();
}
#endif

#include "PluginProcessor.h"

#include "PluginEditor.h"

namespace gp2
{
PluginProcessor::PluginProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, parameter::stateRoot, createParameterLayout())
{
    const auto raw = [this](const char* id) { return parameters.getRawParameterValue(id); };
    outputGainDb = raw(parameter::outputGainDb);
    osc1Waveform = raw(parameter::osc1Waveform);
    osc1Octave = raw(parameter::osc1Octave);
    osc1Semitone = raw(parameter::osc1Semitone);
    osc1FineCents = raw(parameter::osc1FineCents);
    osc1PulseWidth = raw(parameter::osc1PulseWidth);
    osc1LevelDb = raw(parameter::osc1LevelDb);
    osc2Waveform = raw(parameter::osc2Waveform);
    osc2Octave = raw(parameter::osc2Octave);
    osc2Semitone = raw(parameter::osc2Semitone);
    osc2FineCents = raw(parameter::osc2FineCents);
    osc2PulseWidth = raw(parameter::osc2PulseWidth);
    osc2LevelDb = raw(parameter::osc2LevelDb);
    osc2LowFrequency = raw(parameter::osc2LowFrequency);
    osc2LowFrequencyRateHz = raw(parameter::osc2LowFrequencyRateHz);
    osc2HardSync = raw(parameter::osc2HardSync);
    subLevelDb = raw(parameter::subLevelDb);
    noiseLevelDb = raw(parameter::noiseLevelDb);
    drive = raw(parameter::drive);
    filterCutoffHz = raw(parameter::filterCutoffHz);
    filterResonance = raw(parameter::filterResonance);
    filterEnvelopeAmount = raw(parameter::filterEnvelopeAmount);
    filterKeyTracking = raw(parameter::filterKeyTracking);
    filterAttackSeconds = raw(parameter::filterAttackSeconds);
    filterDecaySeconds = raw(parameter::filterDecaySeconds);
    filterSustain = raw(parameter::filterSustain);
    filterReleaseSeconds = raw(parameter::filterReleaseSeconds);
    ampAttackSeconds = raw(parameter::ampAttackSeconds);
    ampDecaySeconds = raw(parameter::ampDecaySeconds);
    ampSustain = raw(parameter::ampSustain);
    ampReleaseSeconds = raw(parameter::ampReleaseSeconds);
    voicePanSpread = raw(parameter::voicePanSpread);
    voiceDriftCents = raw(parameter::voiceDriftCents);
    voicePlayMode = raw(parameter::voicePlayMode);
    voiceGlideSeconds = raw(parameter::voiceGlideSeconds);
    publishPatchRouteSnapshot();
}

void PluginProcessor::prepareToPlay(double sampleRate, int)
{
    synth.prepare(sampleRate);
    synth.setSettings(getDryVoiceSettings());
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
        const auto& message = metadata.getMessage();

        if (message.isNoteOnOrOff())
            midiActivityGeneration.fetch_add(1, std::memory_order_relaxed);

        if (message.isController() && message.getControllerNumber() == 1)
            modWheel.store(static_cast<float>(message.getControllerValue()) / 127.0f,
                           std::memory_order_relaxed);
    }

    synth.setSettings(getDryVoiceSettings());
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
    return 5.0;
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
    state.setProperty(parameter::pluginVersion, "0.8.0", nullptr);
    const auto existingPatchSlots = state.getChildWithName(parameter::patchSlots);

    if (existingPatchSlots.isValid())
        state.removeChild(existingPatchSlots, nullptr);

    state.addChild(patchSlots.createState(), -1, nullptr);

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

    PatchSlotBank restoredPatchSlots;

    if (schemaVersion >= 2 && ! restoredPatchSlots.restore(state.getChildWithName(parameter::patchSlots)))
        return;

    parameters.replaceState(state);
    patchSlots = restoredPatchSlots;
    publishPatchRouteSnapshot();
}

std::uint32_t PluginProcessor::getMidiActivityGeneration() const noexcept
{
    return midiActivityGeneration.load(std::memory_order_relaxed);
}

std::span<const PatchSlot, PatchSlotBank::maximumSlots> PluginProcessor::getPatchSlots() const noexcept
{
    return patchSlots.getSlots();
}

bool PluginProcessor::setPatchSlot(int index, const PatchSlot& slot) noexcept
{
    if (! patchSlots.setSlot(index, slot))
        return false;

    publishPatchRouteSnapshot();
    return true;
}

void PluginProcessor::publishPatchRouteSnapshot() noexcept
{
    patchRouteSnapshot.publish(compilePatchRouteSnapshot(patchSlots.getSlots()));
    modWheelCutoffAmount.store(compileModWheelCutoffAmount(patchSlots.getSlots()),
                               std::memory_order_release);
    velocityAmpAmount.store(compileVelocityAmpAmount(patchSlots.getSlots()),
                            std::memory_order_release);
    oscillator2AudioCutoffAmount.store(
        compileOscillator2AudioCutoffAmount(patchSlots.getSlots()), std::memory_order_release);
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createParameterLayout()
{
    return parameter::createLayout();
}

DryVoiceSettings PluginProcessor::getDryVoiceSettings() const
{
    const auto waveform = [](float value)
    {
        return static_cast<OscillatorWaveform>(juce::jlimit(0, 2, static_cast<int>(value)));
    };

    DryVoiceSettings settings;
    settings.osc1Waveform = waveform(osc1Waveform->load());
    settings.osc1Octave = osc1Octave->load();
    settings.osc1Semitone = osc1Semitone->load();
    settings.osc1FineCents = osc1FineCents->load();
    settings.osc1PulseWidth = osc1PulseWidth->load();
    settings.osc1LevelDb = osc1LevelDb->load();
    settings.osc2Waveform = waveform(osc2Waveform->load());
    settings.osc2Octave = osc2Octave->load();
    settings.osc2Semitone = osc2Semitone->load();
    settings.osc2FineCents = osc2FineCents->load();
    settings.osc2PulseWidth = osc2PulseWidth->load();
    settings.osc2LevelDb = osc2LevelDb->load();
    settings.osc2LowFrequency = osc2LowFrequency->load() >= 0.5f;
    settings.osc2LowFrequencyRateHz = osc2LowFrequencyRateHz->load();
    settings.osc2HardSync = osc2HardSync->load() >= 0.5f;
    settings.subLevelDb = subLevelDb->load();
    settings.noiseLevelDb = noiseLevelDb->load();
    settings.drive = drive->load();
    settings.filterCutoffHz = filterCutoffHz->load();
    settings.filterResonance = filterResonance->load();
    settings.filterEnvelopeAmount = filterEnvelopeAmount->load();
    const auto patchSnapshot = patchRouteSnapshot.load();
    settings.filterEnvelopeCutoffAdditiveAmount = patchSnapshot.filterEnvelopeCutoffAdditiveAmount;
    settings.filterEnvelopeCutoffReplaceAmount = patchSnapshot.filterEnvelopeCutoffReplaceAmount;
    settings.modWheel = modWheel.load(std::memory_order_relaxed);
    settings.modWheelCutoffAmount = modWheelCutoffAmount.load(std::memory_order_acquire);
    settings.velocityAmpAmount = velocityAmpAmount.load(std::memory_order_acquire);
    settings.oscillator2AudioCutoffAmount = oscillator2AudioCutoffAmount.load(
        std::memory_order_acquire);
    settings.filterKeyTracking = filterKeyTracking->load();
    settings.filterEnvelope = { filterAttackSeconds->load(),
                                filterDecaySeconds->load(),
                                filterSustain->load(),
                                filterReleaseSeconds->load() };
    settings.ampEnvelope = { ampAttackSeconds->load(),
                             ampDecaySeconds->load(),
                             ampSustain->load(),
                             ampReleaseSeconds->load() };
    settings.voicePanSpread = voicePanSpread->load();
    settings.voiceDriftCents = voiceDriftCents->load();
    settings.voicePlayMode = static_cast<VoicePlayMode>(
        juce::jlimit(0, 3, static_cast<int>(voicePlayMode->load())));
    settings.voiceGlideSeconds = voiceGlideSeconds->load();
    return settings;
}
} // namespace gp2

#if ! GP2_UNIT_TESTS
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new gp2::PluginProcessor();
}
#endif

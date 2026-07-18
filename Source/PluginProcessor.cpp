#include "PluginProcessor.h"

#include "PluginEditor.h"

namespace gp2
{
namespace
{
class PatchSlotUndoAction final : public juce::UndoableAction
{
public:
    PatchSlotUndoAction(PluginProcessor& processorToUse,
                        int indexToUse,
                        PatchSlot beforeToUse,
                        PatchSlot afterToUse)
        : processor(processorToUse), index(indexToUse), before(beforeToUse), after(afterToUse)
    {
    }

    bool perform() override { return processor.setPatchSlot(index, after); }
    bool undo() override { return processor.setPatchSlot(index, before); }
    int getSizeInUnits() override { return 1; }

private:
    PluginProcessor& processor;
    int index;
    PatchSlot before;
    PatchSlot after;
};

bool stateContainsParameter(const juce::ValueTree& state, const char* id)
{
    for (const auto child : state)
        if (child.hasType("PARAM") && child.getProperty("id").toString() == id
            && child.hasProperty("value"))
            return true;

    return false;
}
} // namespace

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
    highPassCutoffHz = raw(parameter::highPassCutoffHz);
    filterResonance = raw(parameter::filterResonance);
    filterRouting = raw(parameter::filterRouting);
    filterFeedback = raw(parameter::filterFeedback);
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
    voiceLfoRateHz = raw(parameter::voiceLfoRateHz);
    voiceLfoPitchSemitones = raw(parameter::voiceLfoPitchSemitones);
    voiceLfoFilterAmount = raw(parameter::voiceLfoFilterAmount);
    globalLfoRateHz = raw(parameter::globalLfoRateHz);
    globalLfoSync = raw(parameter::globalLfoSync);
    globalLfoPitchSemitones = raw(parameter::globalLfoPitchSemitones);
    globalLfoFilterAmount = raw(parameter::globalLfoFilterAmount);

    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
        patchSlotAmounts[static_cast<size_t>(index)] = raw(parameter::patchSlotAmountId(index));

    publishPatchSlotConfiguration();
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

    auto settings = getDryVoiceSettings();
    updateGlobalLfo(settings, buffer.getNumSamples());
    synth.setSettings(settings);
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
    synchronisePatchSlotAmountsFromParameters();
    auto state = parameters.copyState();
    state.setProperty(parameter::schemaVersion, parameter::currentStateSchemaVersion, nullptr);
    state.setProperty(parameter::pluginVersion, "0.9.0", nullptr);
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

    if (! state.isValid() || ! state.hasType(parameter::stateRoot)
        || ! state.hasProperty(parameter::schemaVersion)
        || ! stateContainsParameter(state, parameter::outputGainDb))
        return;

    const auto schemaVersion = static_cast<int>(state.getProperty(parameter::schemaVersion));

    if (schemaVersion < 1 || schemaVersion > parameter::currentStateSchemaVersion)
        return;

    PatchSlotBank restoredPatchSlots;

    if (schemaVersion >= 2 && ! restoredPatchSlots.restore(state.getChildWithName(parameter::patchSlots)))
        return;

    parameters.replaceState(state);
    patchSlots = restoredPatchSlots;

    if (schemaVersion < 3)
        for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
        {
            const auto legacyAmount = patchSlots.getSlots()[static_cast<size_t>(index)].amount;
            const auto amountParameter = parameters.getParameter(parameter::patchSlotAmountId(index));
            jassert(amountParameter != nullptr);
            patchSlotAmounts[static_cast<size_t>(index)]->store(legacyAmount,
                                                                 std::memory_order_relaxed);
            amountParameter->setValueNotifyingHost(amountParameter->convertTo0to1(legacyAmount));
        }

    synchronisePatchSlotAmountsFromParameters();
    publishPatchSlotConfiguration();
}

std::uint32_t PluginProcessor::getMidiActivityGeneration() const noexcept
{
    return midiActivityGeneration.load(std::memory_order_relaxed);
}

std::span<const PatchSlot, PatchSlotBank::maximumSlots> PluginProcessor::getPatchSlots() const noexcept
{
    return patchSlots.getSlots();
}

PatchSlot PluginProcessor::getPatchSlot(int index) const noexcept
{
    if (index < 0 || index >= PatchSlotBank::maximumSlots)
        return {};

    auto slot = patchSlots.getSlots()[static_cast<size_t>(index)];
    slot.amount = patchSlotAmounts[static_cast<size_t>(index)]->load(std::memory_order_relaxed);
    return slot;
}

bool PluginProcessor::setPatchSlot(int index, const PatchSlot& slot) noexcept
{
    if (! patchSlots.setSlot(index, slot))
        return false;

    const auto amountParameter = parameters.getParameter(parameter::patchSlotAmountId(index));
    jassert(amountParameter != nullptr);
    amountParameter->setValueNotifyingHost(amountParameter->convertTo0to1(slot.amount));
    publishPatchSlotConfiguration();
    return true;
}

bool PluginProcessor::setPatchSlotWithUndo(int index, const PatchSlot& slot)
{
    if (index < 0 || index >= PatchSlotBank::maximumSlots || ! PatchSlotBank::isValid(slot))
        return false;

    const auto before = getPatchSlot(index);
    return patchUndoManager.perform(new PatchSlotUndoAction(*this, index, before, slot));
}

bool PluginProcessor::undoLastPatchEdit()
{
    return patchUndoManager.undo();
}

bool PluginProcessor::redoLastPatchEdit()
{
    return patchUndoManager.redo();
}

bool PluginProcessor::canUndoPatchEdit() const
{
    return patchUndoManager.canUndo();
}

bool PluginProcessor::canRedoPatchEdit() const
{
    return patchUndoManager.canRedo();
}

void PluginProcessor::publishPatchSlotConfiguration() noexcept
{
    patchSlotConfiguration.publish(patchSlots.getSlots());
}

std::array<PatchSlot, PatchSlotBank::maximumSlots> PluginProcessor::getRuntimePatchSlots() const noexcept
{
    auto slots = patchSlotConfiguration.load();

    for (size_t index = 0; index < slots.size(); ++index)
        slots[index].amount = patchSlotAmounts[index]->load(std::memory_order_relaxed);

    return slots;
}

void PluginProcessor::synchronisePatchSlotAmountsFromParameters() noexcept
{
    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
        patchSlots.setSlotAmount(index,
                                 patchSlotAmounts[static_cast<size_t>(index)]->load(
                                     std::memory_order_relaxed));
}

void PluginProcessor::updateGlobalLfo(DryVoiceSettings& settings, int numSamples) noexcept
{
    auto rateHz = static_cast<double>(settings.globalLfoRateHz);

    if (globalLfoSync->load() >= 0.5f)
        if (const auto* playHead = getPlayHead())
            if (const auto position = playHead->getPosition())
                if (const auto bpm = position->getBpm())
                {
                    rateHz = *bpm / 60.0;

                    if (const auto ppq = position->getPpqPosition())
                        globalLfoPhase = std::fmod(*ppq, 1.0);
                    else if (const auto timeInSamples = position->getTimeInSamples())
                        globalLfoPhase = std::fmod(static_cast<double>(*timeInSamples)
                                                        / getSampleRate() * rateHz,
                                                    1.0);

                    settings.globalLfoRateHz = static_cast<float>(rateHz);
                    settings.globalLfoPhase = static_cast<float>(globalLfoPhase);
                    return;
                }

    settings.globalLfoPhase = static_cast<float>(globalLfoPhase);
    globalLfoPhase = std::fmod(globalLfoPhase + rateHz * static_cast<double>(numSamples)
                               / getSampleRate(),
                               1.0);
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
    settings.highPassCutoffHz = highPassCutoffHz->load();
    settings.filterResonance = filterResonance->load();
    settings.filterRouting = static_cast<FilterRoutingMode>(
        juce::jlimit(0, 2, static_cast<int>(filterRouting->load())));
    settings.filterFeedback = filterFeedback->load();
    settings.filterEnvelopeAmount = filterEnvelopeAmount->load();
    const auto runtimePatchSlots = getRuntimePatchSlots();
    const auto patchSnapshot = compilePatchRouteSnapshot(runtimePatchSlots);
    settings.filterEnvelopeCutoffAdditiveAmount = patchSnapshot.filterEnvelopeCutoffAdditiveAmount;
    settings.filterEnvelopeCutoffReplaceAmount = patchSnapshot.filterEnvelopeCutoffReplaceAmount;
    settings.modWheel = modWheel.load(std::memory_order_relaxed);
    settings.modWheelCutoffAmount = compileModWheelCutoffAmount(runtimePatchSlots);
    settings.velocityAmpAmount = compileVelocityAmpAmount(runtimePatchSlots);
    settings.oscillator2AudioCutoffAmount = compileOscillator2AudioCutoffAmount(runtimePatchSlots);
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
    settings.voiceLfoRateHz = voiceLfoRateHz->load();
    settings.voiceLfoPitchSemitones = voiceLfoPitchSemitones->load();
    settings.voiceLfoFilterAmount = voiceLfoFilterAmount->load();
    settings.globalLfoRateHz = globalLfoRateHz->load();
    settings.globalLfoPitchSemitones = globalLfoPitchSemitones->load();
    settings.globalLfoFilterAmount = globalLfoFilterAmount->load();
    return settings;
}
} // namespace gp2

#if ! GP2_UNIT_TESTS
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new gp2::PluginProcessor();
}
#endif

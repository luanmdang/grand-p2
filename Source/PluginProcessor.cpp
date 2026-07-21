#include "PluginProcessor.h"

#include "PluginEditor.h"

#include <cmath>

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

constexpr auto factoryProgramProperty = "factoryProgram";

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
    osc1Shape = raw(parameter::osc1Shape);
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
    filterModel = raw(parameter::filterModel);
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
    unisonVoices = raw(parameter::unisonVoices);
    unisonDetuneCents = raw(parameter::unisonDetuneCents);
    voicePlayMode = raw(parameter::voicePlayMode);
    voiceGlideSeconds = raw(parameter::voiceGlideSeconds);
    voiceLfoRateHz = raw(parameter::voiceLfoRateHz);
    voiceLfoPitchSemitones = raw(parameter::voiceLfoPitchSemitones);
    voiceLfoFilterAmount = raw(parameter::voiceLfoFilterAmount);
    globalLfoRateHz = raw(parameter::globalLfoRateHz);
    globalLfoSync = raw(parameter::globalLfoSync);
    globalLfoPitchSemitones = raw(parameter::globalLfoPitchSemitones);
    globalLfoFilterAmount = raw(parameter::globalLfoFilterAmount);
    auxEnvelopeAttackSeconds = raw(parameter::auxEnvelopeAttackSeconds);
    auxEnvelopeDecaySeconds = raw(parameter::auxEnvelopeDecaySeconds);
    auxEnvelopeLoop = raw(parameter::auxEnvelopeLoop);
    auxEnvelopePitchSemitones = raw(parameter::auxEnvelopePitchSemitones);
    auxEnvelopeFilterAmount = raw(parameter::auxEnvelopeFilterAmount);
    polyModOscillator2PitchSemitones = raw(parameter::polyModOscillator2PitchSemitones);
    polyModOscillator2PulseWidth = raw(parameter::polyModOscillator2PulseWidth);
    polyModOscillator2Shape = raw(parameter::polyModOscillator2Shape);
    polyModOscillator2LowPassAmount = raw(parameter::polyModOscillator2LowPassAmount);
    polyModOscillator2HighPassAmount = raw(parameter::polyModOscillator2HighPassAmount);
    polyModFilterEnvelopePitchSemitones = raw(parameter::polyModFilterEnvelopePitchSemitones);
    polyModFilterEnvelopePulseWidth = raw(parameter::polyModFilterEnvelopePulseWidth);
    polyModFilterEnvelopeShape = raw(parameter::polyModFilterEnvelopeShape);
    polyModFilterEnvelopeLowPassAmount = raw(parameter::polyModFilterEnvelopeLowPassAmount);
    polyModFilterEnvelopeHighPassAmount = raw(parameter::polyModFilterEnvelopeHighPassAmount);
    arpeggiatorEnabled = raw(parameter::arpeggiatorEnabled);
    arpeggiatorLatch = raw(parameter::arpeggiatorLatch);
    arpeggiatorDirection = raw(parameter::arpeggiatorDirection);
    arpeggiatorOctaves = raw(parameter::arpeggiatorOctaves);
    arpeggiatorGate = raw(parameter::arpeggiatorGate);
    arpeggiatorSwing = raw(parameter::arpeggiatorSwing);
    sequencerEnabled = raw(parameter::sequencerEnabled);
    sequencerLength = raw(parameter::sequencerLength);
    sequencerGate = raw(parameter::sequencerGate);
    sequencerSwing = raw(parameter::sequencerSwing);
    chorusEnabled = raw(parameter::chorusEnabled);
    chorusMix = raw(parameter::chorusMix);
    chorusRateHz = raw(parameter::chorusRateHz);
    chorusDepth = raw(parameter::chorusDepth);
    delayEnabled = raw(parameter::delayEnabled);
    delayMix = raw(parameter::delayMix);
    delayTimeSeconds = raw(parameter::delayTimeSeconds);
    delayFeedback = raw(parameter::delayFeedback);
    delayTone = raw(parameter::delayTone);
    delayPingPong = raw(parameter::delayPingPong);
    reverbEnabled = raw(parameter::reverbEnabled);
    reverbMix = raw(parameter::reverbMix);
    reverbTime = raw(parameter::reverbTime);
    reverbTone = raw(parameter::reverbTone);
    outputDrive = raw(parameter::outputDrive);
    outputCeilingDb = raw(parameter::outputCeilingDb);

    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
        patchSlotAmounts[static_cast<size_t>(index)] = raw(parameter::patchSlotAmountId(index));

    publishPatchSlotConfiguration();
}

void PluginProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    processingSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    synth.prepare(processingSampleRate);
    performanceTools.prepare(processingSampleRate);
    effects.prepare(processingSampleRate, samplesPerBlock);
    setLatencySamples(effects.getLatencySamples());
    performanceMidi.ensureSize(8192);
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

    const auto position = getPlayHead() != nullptr ? getPlayHead()->getPosition()
                                                    : std::optional<juce::AudioPlayHead::PositionInfo> {};
    const auto performanceFrame = performanceTools.process(
        midiMessages,
        performanceMidi,
        buffer.getNumSamples(),
        position.hasValue() ? &*position : nullptr,
        getPerformanceToolSettings());
    midiMessages.swapWith(performanceMidi);

    auto settings = getDryVoiceSettings();
    settings.sequencerPitchSemitones = performanceFrame.sequencerPitchSemitones;
    settings.sequencerFilterOctaves = performanceFrame.sequencerFilterOctaves;
    updateGlobalLfo(settings, buffer.getNumSamples());
    synth.setSettings(settings);
    synth.render(buffer, midiMessages);
    effects.process(buffer, getEffectsSettings());
    // Master gain runs BEFORE the limiter so the ceiling is the genuine last
    // stage: loud sums are limited transparently instead of being clipped
    // first and attenuated afterwards.
    outputGain.setTargetValue(juce::Decibels::decibelsToGain(outputGainDb->load()));

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        const auto gain = outputGain.getNextValue();

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample(channel, sample, buffer.getSample(channel, sample) * gain);
    }

    const auto meter = effects.processMasterBus(buffer, outputCeilingDb->load());
    outputPeak.store(meter.peak, std::memory_order_relaxed);
    outputRms.store(meter.rms, std::memory_order_relaxed);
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
    return "GRAND P2";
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
    return effects.getMaximumTailSeconds();
}

int PluginProcessor::getNumPrograms()
{
    return factoryPresetCount;
}

int PluginProcessor::getCurrentProgram()
{
    return currentFactoryPreset;
}

void PluginProcessor::setCurrentProgram(int index)
{
    applyFactoryPreset(index);
}

const juce::String PluginProcessor::getProgramName(int index)
{
    return getFactoryPresetName(index);
}

void PluginProcessor::changeProgramName(int, const juce::String&)
{
}

void PluginProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    synchronisePatchSlotAmountsFromParameters();
    auto state = parameters.copyState();
    state.setProperty(parameter::schemaVersion, parameter::currentStateSchemaVersion, nullptr);
    state.setProperty(parameter::pluginVersion, "0.15.0", nullptr);
    state.setProperty(factoryProgramProperty, currentFactoryPreset, nullptr);
    const auto existingPatchSlots = state.getChildWithName(parameter::patchSlots);

    if (existingPatchSlots.isValid())
        state.removeChild(existingPatchSlots, nullptr);

    state.addChild(patchSlots.createState(), -1, nullptr);
    const auto existingPerformanceTools = state.getChildWithName("performanceTools");

    if (existingPerformanceTools.isValid())
        state.removeChild(existingPerformanceTools, nullptr);

    state.addChild(performanceTools.createState(), -1, nullptr);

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

    PerformanceTools restoredPerformanceTools;

    if (schemaVersion >= 4 && ! restoredPerformanceTools.restore(state.getChildWithName("performanceTools")))
        return;

    const auto storedFactoryProgram = static_cast<int>(state.getProperty(factoryProgramProperty, 0));
    const auto restoredFactoryPreset =
        (storedFactoryProgram >= 0 && storedFactoryProgram < factoryPresetCount)
            ? storedFactoryProgram
            : 0;

    parameters.replaceState(state);
    patchSlots = restoredPatchSlots;
    currentFactoryPreset = restoredFactoryPreset;
    if (schemaVersion >= 4)
        performanceTools.restore(state.getChildWithName("performanceTools"));
    performanceTools.prepare(getSampleRate());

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

    if (schemaVersion < 5)
    {
        // Patches saved before the ladder filter existed were voiced on the
        // clean SVF: restore them with the legacy model so they sound
        // identical. New patches default to the ladder.
        const auto filterModelParameter = parameters.getParameter(parameter::filterModel);
        jassert(filterModelParameter != nullptr);
        filterModelParameter->setValueNotifyingHost(filterModelParameter->convertTo0to1(
            static_cast<float>(static_cast<int>(FilterModel::svf))));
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

bool PluginProcessor::setSequencerStep(
    int index,
    const std::array<int, PerformanceTools::notesPerStep>& notes,
    float pitchLane,
    float filterLane) noexcept
{
    return performanceTools.setStep(index, notes, pitchLane, filterLane);
}

std::array<int, PerformanceTools::notesPerStep> PluginProcessor::getSequencerStepNotes(int index) const noexcept
{
    return performanceTools.getStepNotes(index);
}

juce::String PluginProcessor::getFactoryPresetName(int index) const
{
    if (index < 0 || index >= factoryPresetCount)
        return {};

    return juce::String { getFactoryPresets()[static_cast<size_t>(index)].name };
}

juce::String PluginProcessor::getFactoryPresetCategory(int index) const
{
    if (index < 0 || index >= factoryPresetCount)
        return {};

    return juce::String { getFactoryPresets()[static_cast<size_t>(index)].category };
}

bool PluginProcessor::applyFactoryPreset(int index)
{
    if (index < 0 || index >= factoryPresetCount)
        return false;

    for (auto* parameter : static_cast<juce::AudioProcessor&>(*this).getParameters())
        parameter->setValueNotifyingHost(parameter->getDefaultValue());

    const auto set = [this](const char* id, float value)
    {
        auto* parameter = parameters.getParameter(id);
        jassert(parameter != nullptr);
        parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
    };

    patchSlots = {};

    const auto& preset = getFactoryPresets()[static_cast<size_t>(index)];

    for (const auto& value : preset.parameters)
        set(value.id, value.value);

    auto slotIndex = 0;
    for (const auto& cable : preset.patches)
    {
        const PatchSlot patch { true, cable.source, cable.destination, cable.amount, cable.mode };
        jassert(PatchSlotBank::isValid(patch));
        if (! patchSlots.setSlot(slotIndex, patch))
        {
            jassertfalse;
            continue;
        }
        auto* amountParameter = parameters.getParameter(parameter::patchSlotAmountId(slotIndex));
        jassert(amountParameter != nullptr);
        amountParameter->setValueNotifyingHost(amountParameter->convertTo0to1(cable.amount));
        ++slotIndex;
    }

    patchUndoManager.clearUndoHistory();
    publishPatchSlotConfiguration();
    PerformanceTools initSequence;
    performanceTools.restore(initSequence.createState());
    currentFactoryPreset = index;
    return true;
}

OutputMeterFrame PluginProcessor::getOutputMeter() const noexcept
{
    return { outputPeak.load(std::memory_order_relaxed), outputRms.load(std::memory_order_relaxed) };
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
        if (const auto* currentPlayHead = getPlayHead())
            if (const auto position = currentPlayHead->getPosition())
                if (const auto bpm = position->getBpm())
                {
                    rateHz = *bpm / 60.0;

                    if (const auto ppq = position->getPpqPosition())
                        globalLfoPhase = std::fmod(*ppq, 1.0);
                    else if (const auto timeInSamples = position->getTimeInSamples())
                        globalLfoPhase = std::fmod(static_cast<double>(*timeInSamples)
                                                        / processingSampleRate * rateHz,
                                                    1.0);

                    settings.globalLfoRateHz = static_cast<float>(rateHz);
                    settings.globalLfoPhase = static_cast<float>(globalLfoPhase);
                    return;
                }

    settings.globalLfoPhase = static_cast<float>(globalLfoPhase);
    globalLfoPhase = std::fmod(globalLfoPhase + rateHz * static_cast<double>(numSamples)
                               / processingSampleRate,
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
    settings.osc1Shape = osc1Shape->load();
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
    settings.filterModel = static_cast<FilterModel>(
        juce::jlimit(0, 1, static_cast<int>(filterModel->load())));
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
    settings.patchOscillator2PitchSemitones = compilePatchAmount(
        runtimePatchSlots, PatchPortId::oscillator2Audio, PatchPortId::oscillator1Pitch) * 12.0f;
    settings.patchOscillator2PulseWidth = compilePatchAmount(
        runtimePatchSlots, PatchPortId::oscillator2Audio, PatchPortId::oscillator1PulseWidth) * 0.45f;
    settings.patchOscillator2Shape = compilePatchAmount(
        runtimePatchSlots, PatchPortId::oscillator2Audio, PatchPortId::oscillator1Shape);
    settings.patchOscillator2HighPassAmount = compilePatchAmount(
        runtimePatchSlots, PatchPortId::oscillator2Audio, PatchPortId::highPassCutoff);
    settings.patchFilterEnvelopePitchSemitones = compilePatchAmount(
        runtimePatchSlots, PatchPortId::filterEnvelope, PatchPortId::oscillator1Pitch) * 12.0f;
    settings.patchFilterEnvelopePulseWidth = compilePatchAmount(
        runtimePatchSlots, PatchPortId::filterEnvelope, PatchPortId::oscillator1PulseWidth) * 0.45f;
    settings.patchFilterEnvelopeShape = compilePatchAmount(
        runtimePatchSlots, PatchPortId::filterEnvelope, PatchPortId::oscillator1Shape);
    settings.patchFilterEnvelopeHighPassAmount = compilePatchAmount(
        runtimePatchSlots, PatchPortId::filterEnvelope, PatchPortId::highPassCutoff);
    settings.patchAuxiliaryEnvelopePitchSemitones = compilePatchAmount(
        runtimePatchSlots, PatchPortId::auxiliaryEnvelope, PatchPortId::oscillator1Pitch) * 12.0f;
    settings.patchAuxiliaryEnvelopePulseWidth = compilePatchAmount(
        runtimePatchSlots, PatchPortId::auxiliaryEnvelope, PatchPortId::oscillator1PulseWidth) * 0.45f;
    settings.patchAuxiliaryEnvelopeShape = compilePatchAmount(
        runtimePatchSlots, PatchPortId::auxiliaryEnvelope, PatchPortId::oscillator1Shape);
    settings.patchAuxiliaryEnvelopeLowPassAmount = compilePatchAmount(
        runtimePatchSlots, PatchPortId::auxiliaryEnvelope, PatchPortId::filterCutoff);
    settings.patchAuxiliaryEnvelopeHighPassAmount = compilePatchAmount(
        runtimePatchSlots, PatchPortId::auxiliaryEnvelope, PatchPortId::highPassCutoff);
    settings.patchVoiceLfoPitchSemitones = compilePatchAmount(
        runtimePatchSlots, PatchPortId::voiceLfo, PatchPortId::oscillator1Pitch) * 12.0f;
    settings.patchVoiceLfoPulseWidth = compilePatchAmount(
        runtimePatchSlots, PatchPortId::voiceLfo, PatchPortId::oscillator1PulseWidth) * 0.45f;
    settings.patchVoiceLfoShape = compilePatchAmount(
        runtimePatchSlots, PatchPortId::voiceLfo, PatchPortId::oscillator1Shape);
    settings.patchVoiceLfoLowPassAmount = compilePatchAmount(
        runtimePatchSlots, PatchPortId::voiceLfo, PatchPortId::filterCutoff);
    settings.patchVoiceLfoHighPassAmount = compilePatchAmount(
        runtimePatchSlots, PatchPortId::voiceLfo, PatchPortId::highPassCutoff);
    settings.patchGlobalLfoPitchSemitones = compilePatchAmount(
        runtimePatchSlots, PatchPortId::globalLfo, PatchPortId::oscillator1Pitch) * 12.0f;
    settings.patchGlobalLfoPulseWidth = compilePatchAmount(
        runtimePatchSlots, PatchPortId::globalLfo, PatchPortId::oscillator1PulseWidth) * 0.45f;
    settings.patchGlobalLfoShape = compilePatchAmount(
        runtimePatchSlots, PatchPortId::globalLfo, PatchPortId::oscillator1Shape);
    settings.patchGlobalLfoLowPassAmount = compilePatchAmount(
        runtimePatchSlots, PatchPortId::globalLfo, PatchPortId::filterCutoff);
    settings.patchGlobalLfoHighPassAmount = compilePatchAmount(
        runtimePatchSlots, PatchPortId::globalLfo, PatchPortId::highPassCutoff);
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
    settings.unisonVoiceCount = juce::jlimit(2, 6, static_cast<int>(unisonVoices->load()));
    settings.unisonDetuneCents = unisonDetuneCents->load();
    settings.voicePlayMode = static_cast<VoicePlayMode>(
        juce::jlimit(0, 3, static_cast<int>(voicePlayMode->load())));
    settings.voiceGlideSeconds = voiceGlideSeconds->load();
    settings.voiceLfoRateHz = voiceLfoRateHz->load();
    settings.voiceLfoPitchSemitones = voiceLfoPitchSemitones->load();
    settings.voiceLfoFilterAmount = voiceLfoFilterAmount->load();
    settings.globalLfoRateHz = globalLfoRateHz->load();
    settings.globalLfoPitchSemitones = globalLfoPitchSemitones->load();
    settings.globalLfoFilterAmount = globalLfoFilterAmount->load();
    settings.auxEnvelopeAttackSeconds = auxEnvelopeAttackSeconds->load();
    settings.auxEnvelopeDecaySeconds = auxEnvelopeDecaySeconds->load();
    settings.auxEnvelopeLoop = auxEnvelopeLoop->load() >= 0.5f;
    settings.auxEnvelopePitchSemitones = auxEnvelopePitchSemitones->load();
    settings.auxEnvelopeFilterAmount = auxEnvelopeFilterAmount->load();
    settings.polyModOscillator2PitchSemitones = polyModOscillator2PitchSemitones->load();
    settings.polyModOscillator2PulseWidth = polyModOscillator2PulseWidth->load();
    settings.polyModOscillator2Shape = polyModOscillator2Shape->load();
    settings.polyModOscillator2LowPassAmount = polyModOscillator2LowPassAmount->load();
    settings.polyModOscillator2HighPassAmount = polyModOscillator2HighPassAmount->load();
    settings.polyModFilterEnvelopePitchSemitones = polyModFilterEnvelopePitchSemitones->load();
    settings.polyModFilterEnvelopePulseWidth = polyModFilterEnvelopePulseWidth->load();
    settings.polyModFilterEnvelopeShape = polyModFilterEnvelopeShape->load();
    settings.polyModFilterEnvelopeLowPassAmount = polyModFilterEnvelopeLowPassAmount->load();
    settings.polyModFilterEnvelopeHighPassAmount = polyModFilterEnvelopeHighPassAmount->load();
    return settings;
}

PerformanceToolSettings PluginProcessor::getPerformanceToolSettings() const
{
    PerformanceToolSettings settings;
    settings.arpeggiatorEnabled = arpeggiatorEnabled->load() >= 0.5f;
    settings.arpeggiatorLatch = arpeggiatorLatch->load() >= 0.5f;
    settings.arpeggiatorDirection = static_cast<ArpeggiatorDirection>(
        juce::jlimit(0, 3, static_cast<int>(arpeggiatorDirection->load())));
    settings.arpeggiatorOctaves = static_cast<int>(arpeggiatorOctaves->load());
    settings.arpeggiatorGate = arpeggiatorGate->load();
    settings.arpeggiatorSwing = arpeggiatorSwing->load();
    settings.sequencerEnabled = sequencerEnabled->load() >= 0.5f;
    settings.sequencerLength = static_cast<int>(sequencerLength->load());
    settings.sequencerGate = sequencerGate->load();
    settings.sequencerSwing = sequencerSwing->load();
    return settings;
}

EffectsSettings PluginProcessor::getEffectsSettings() const noexcept
{
    EffectsSettings settings;
    settings.chorusEnabled = chorusEnabled->load() >= 0.5f;
    settings.chorusMix = chorusMix->load();
    settings.chorusRateHz = chorusRateHz->load();
    settings.chorusDepth = chorusDepth->load();
    settings.delayEnabled = delayEnabled->load() >= 0.5f;
    settings.delayMix = delayMix->load();
    settings.delayTimeSeconds = delayTimeSeconds->load();
    settings.delayFeedback = delayFeedback->load();
    settings.delayTone = delayTone->load();
    settings.delayPingPong = delayPingPong->load() >= 0.5f;
    settings.reverbEnabled = reverbEnabled->load() >= 0.5f;
    settings.reverbMix = reverbMix->load();
    settings.reverbTime = reverbTime->load();
    settings.reverbTone = reverbTone->load();
    settings.outputDrive = outputDrive->load();
    settings.outputCeilingDb = outputCeilingDb->load();
    settings.globalLfoPhase = static_cast<float>(globalLfoPhase);
    settings.globalLfoRateHz = globalLfoRateHz->load();
    settings.modWheel = modWheel.load(std::memory_order_relaxed);
    const auto slots = getRuntimePatchSlots();
    auto chorusPatched = false;
    auto delayPatched = false;
    auto reverbPatched = false;

    for (const auto& slot : slots)
    {
        if (! slot.active || ! std::isfinite(slot.amount) || std::abs(slot.amount) <= 0.000001f)
            continue;

        switch (slot.destination)
        {
            case PatchPortId::chorusMix:
            case PatchPortId::chorusRate:
            case PatchPortId::chorusDepth:
                chorusPatched = true;
                break;
            case PatchPortId::delayMix:
            case PatchPortId::delayTime:
            case PatchPortId::delayFeedback:
            case PatchPortId::delayTone:
                delayPatched = true;
                break;
            case PatchPortId::reverbMix:
            case PatchPortId::reverbTime:
            case PatchPortId::reverbTone:
                reverbPatched = true;
                break;
            default:
                break;
        }
    }

    settings.chorusEnabled = settings.chorusEnabled || chorusPatched;
    settings.delayEnabled = settings.delayEnabled || delayPatched;
    settings.reverbEnabled = settings.reverbEnabled || reverbPatched;
    const std::array< PatchPortId, 11 > effectsDestinations {
        PatchPortId::chorusMix, PatchPortId::chorusRate, PatchPortId::chorusDepth,
        PatchPortId::delayMix, PatchPortId::delayTime, PatchPortId::delayFeedback,
        PatchPortId::delayTone, PatchPortId::reverbMix, PatchPortId::reverbTime,
        PatchPortId::reverbTone, PatchPortId::outputDrive
    };
    for (size_t index = 0; index < effectsDestinations.size(); ++index)
    {
        settings.globalLfoPatchAmounts[index] = compilePatchAmount(
            slots, PatchPortId::globalLfo, effectsDestinations[index]);
        settings.modWheelPatchAmounts[index] = compilePatchAmount(
            slots, PatchPortId::modWheel, effectsDestinations[index]);
    }
    return settings;
}
} // namespace gp2

#if ! GP2_UNIT_TESTS
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new gp2::PluginProcessor();
}
#endif

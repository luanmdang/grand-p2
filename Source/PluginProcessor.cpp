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
    outputGain.setTargetValue(juce::Decibels::decibelsToGain(outputGainDb->load()));
    auto peak = 0.0f;
    auto squareSum = 0.0;

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        const auto gain = outputGain.getNextValue();

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        {
            const auto output = buffer.getSample(channel, sample) * gain;
            buffer.setSample(channel, sample, output);
            peak = juce::jmax(peak, std::abs(output));
            squareSum += static_cast<double>(output) * output;
        }
    }

    const auto meterSampleCount = buffer.getNumSamples() * buffer.getNumChannels();
    outputPeak.store(peak, std::memory_order_relaxed);
    outputRms.store(meterSampleCount > 0
                        ? static_cast<float>(std::sqrt(squareSum / meterSampleCount))
                        : 0.0f,
                    std::memory_order_relaxed);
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
    state.setProperty(parameter::pluginVersion, "0.14.0", nullptr);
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

    parameters.replaceState(state);
    patchSlots = restoredPatchSlots;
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
    static constexpr std::array names {
        "Init", "Brass Atlas", "Neon Spring", "Pulse Study",
        "Velvet Crown", "Copper Flame", "Ivory Voltage", "Night Circuit", "Glass Ember",
        "Fifth Avenue", "Burning Ribbon", "Halo Driver", "Silver Portamento", "Voltage Bloom",
        "Silk Horizon", "Amber Choir", "Starlit Linen", "Slow Mercury", "Cedar Air",
        "Blue Cathedral", "Analog Snow", "Velvet Machine", "Sunset Polymod", "Infinite Paper",
        "Golden Keys", "Rubber Current", "Deep Estate", "Softwire Pluck", "Hollow Reed",
        "Prism Chords", "Clockwork Bloom", "Midnight Motion", "Motorik Glass", "Electric Suede"
    };

    if (index < 0 || index >= static_cast<int>(names.size()))
        return {};

    return juce::String { names[static_cast<size_t>(index)] };
}

juce::String PluginProcessor::getFactoryPresetCategory(int index) const
{
    if (index == 0)
        return "Utility";
    if (index == 1)
        return "Keys";
    if (index == 2 || (index >= 4 && index < 14))
        return "Lead";
    if (index == 3 || index == 30 || index == 31)
        return "Performance";
    if (index >= 14 && index < 24)
        return "Pad";
    if (index == 25 || index == 26)
        return "Bass";
    if (index == 27 || index == 28)
        return "Pluck";
    return "Synth / Keys";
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

    if (index == 1)
    {
        set(parameter::osc1Waveform, 1.0f);
        set(parameter::osc2Waveform, 2.0f);
        set(parameter::osc2LevelDb, -10.0f);
        set(parameter::osc2Semitone, 7.0f);
        set(parameter::filterCutoffHz, 1450.0f);
        set(parameter::filterResonance, 0.42f);
        set(parameter::filterEnvelopeAmount, 0.72f);
        set(parameter::ampAttackSeconds, 0.025f);
        set(parameter::ampReleaseSeconds, 0.55f);
        set(parameter::chorusEnabled, 1.0f);
        set(parameter::chorusMix, 0.22f);
        set(parameter::outputDrive, 1.7f);
    }
    else if (index == 2)
    {
        set(parameter::osc1Waveform, 2.0f);
        set(parameter::osc1PulseWidth, 0.38f);
        set(parameter::filterCutoffHz, 2400.0f);
        set(parameter::filterResonance, 0.28f);
        set(parameter::delayEnabled, 1.0f);
        set(parameter::delayMix, 0.38f);
        set(parameter::delayTimeSeconds, 0.32f);
        set(parameter::delayFeedback, 0.52f);
        set(parameter::reverbEnabled, 1.0f);
        set(parameter::reverbMix, 0.34f);
        set(parameter::reverbTime, 0.68f);
    }
    else if (index == 3)
    {
        set(parameter::arpeggiatorEnabled, 1.0f);
        set(parameter::arpeggiatorDirection, 2.0f);
        set(parameter::arpeggiatorOctaves, 2.0f);
        set(parameter::arpeggiatorGate, 0.48f);
        set(parameter::arpeggiatorSwing, 0.13f);
        set(parameter::filterCutoffHz, 920.0f);
        set(parameter::filterEnvelopeAmount, 0.48f);
        set(parameter::delayEnabled, 1.0f);
        set(parameter::delayMix, 0.24f);
        set(parameter::delayTimeSeconds, 0.24f);
        set(parameter::delayFeedback, 0.38f);
    }
    else if (index >= 4)
    {
        const auto variant = index - 4;
        const auto isLead = variant < 10;
        const auto isPad = variant >= 10 && variant < 20;
        const auto isBass = index == 25 || index == 26;

        set(parameter::osc1Waveform, isPad ? 2.0f : 1.0f);
        set(parameter::osc1LevelDb, -4.0f);
        set(parameter::osc2Waveform, (variant % 3 == 0) ? 2.0f : 1.0f);
        set(parameter::osc2LevelDb, -8.0f);
        set(parameter::osc2FineCents, static_cast<float>((variant % 5) * 2 - 4));
        set(parameter::voiceDriftCents, isPad ? 5.5f : 2.5f);
        set(parameter::voicePanSpread, isPad ? 0.8f : 0.35f);
        set(parameter::drive, isBass ? 2.4f : 1.35f);
        set(parameter::filterCutoffHz, isPad ? 1050.0f + (variant % 5) * 220.0f
                                               : (isBass ? 480.0f : 1550.0f + (variant % 5) * 310.0f));
        set(parameter::filterResonance, isLead ? 0.28f : 0.16f);
        set(parameter::filterEnvelopeAmount, isPad ? 0.26f : (isBass ? 0.58f : 0.48f));
        set(parameter::filterAttackSeconds, isPad ? 0.42f + (variant % 3) * 0.18f : 0.012f + (variant % 3) * 0.014f);
        set(parameter::filterDecaySeconds, isPad ? 1.4f : 0.24f + (variant % 4) * 0.09f);
        set(parameter::filterSustain, isPad ? 0.72f : (isBass ? 0.34f : 0.52f));
        set(parameter::filterReleaseSeconds, isPad ? 2.1f : 0.38f + (variant % 3) * 0.12f);
        set(parameter::ampAttackSeconds, isPad ? 0.48f + (variant % 3) * 0.16f : (isBass ? 0.004f : 0.018f));
        set(parameter::ampDecaySeconds, isPad ? 1.8f : 0.22f);
        set(parameter::ampSustain, isPad ? 0.82f : (isBass ? 0.62f : 0.72f));
        set(parameter::ampReleaseSeconds, isPad ? 2.8f : (isBass ? 0.22f : 0.72f));

        if (isLead)
        {
            set(parameter::voicePlayMode, (variant == 3 || variant == 8) ? 1.0f : 0.0f);
            set(parameter::voiceGlideSeconds, (variant == 3 || variant == 8) ? 0.11f : 0.0f);
            set(parameter::chorusEnabled, 1.0f);
            set(parameter::chorusMix, 0.16f + (variant % 3) * 0.05f);
            set(parameter::outputDrive, 1.35f + (variant % 4) * 0.16f);
        }
        else if (isPad)
        {
            set(parameter::chorusEnabled, 1.0f);
            set(parameter::chorusMix, 0.31f);
            set(parameter::chorusDepth, 0.58f);
            set(parameter::reverbEnabled, 1.0f);
            set(parameter::reverbMix, 0.23f + (variant % 3) * 0.045f);
            set(parameter::reverbTime, 0.62f + (variant % 3) * 0.07f);
            set(parameter::outputDrive, 1.2f);
        }
        else
        {
            set(parameter::outputDrive, isBass ? 1.75f : 1.32f);
            if (index == 30 || index == 31)
            {
                set(parameter::arpeggiatorEnabled, 1.0f);
                set(parameter::arpeggiatorDirection, index == 30 ? 0.0f : 3.0f);
                set(parameter::arpeggiatorOctaves, index == 30 ? 2.0f : 1.0f);
                set(parameter::delayEnabled, 1.0f);
                set(parameter::delayMix, 0.28f);
                set(parameter::delayFeedback, 0.42f);
            }
        }

        const auto addPatch = [this](int slot,
                                     PatchPortId source,
                                     PatchPortId destination,
                                     float amount,
                                     PatchConnectionMode mode = PatchConnectionMode::additive)
        {
            const PatchSlot patch { true, source, destination, amount, mode };
            jassert(patchSlots.setSlot(slot, patch));
            auto* amountParameter = parameters.getParameter(parameter::patchSlotAmountId(slot));
            jassert(amountParameter != nullptr);
            amountParameter->setValueNotifyingHost(amountParameter->convertTo0to1(amount));
        };

        const auto unpatched = index == 9 || index == 12 || index == 18 || index == 24
                               || index == 26 || index == 29 || index == 32 || index == 33;
        if (! unpatched)
        {
            if (isLead)
            {
                addPatch(0, PatchPortId::modWheel, PatchPortId::filterCutoff, 0.46f);
                addPatch(1, PatchPortId::globalLfo, PatchPortId::chorusDepth, 0.24f);
            }
            else if (isPad)
            {
                addPatch(0, PatchPortId::globalLfo, PatchPortId::filterCutoff, 0.32f);
                addPatch(1, PatchPortId::globalLfo, PatchPortId::chorusMix, 0.22f);
                addPatch(2, PatchPortId::modWheel, PatchPortId::reverbMix, 0.30f);
            }
            else if (index == 25)
            {
                addPatch(0, PatchPortId::velocity, PatchPortId::amplifierLevel, 0.35f,
                         PatchConnectionMode::replaceNormal);
                addPatch(1, PatchPortId::modWheel, PatchPortId::filterCutoff, 0.38f);
            }
            else if (index == 27 || index == 28)
                addPatch(0, PatchPortId::filterEnvelope, PatchPortId::highPassCutoff, 0.28f);
            else
            {
                addPatch(0, PatchPortId::globalLfo, PatchPortId::delayTime, 0.18f);
                addPatch(1, PatchPortId::modWheel, PatchPortId::delayFeedback, 0.24f);
            }
        }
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
        if (const auto* playHead = getPlayHead())
            if (const auto position = playHead->getPosition())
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

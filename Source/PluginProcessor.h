#pragma once

#include "DiagnosticSynth.h"
#include "ParameterIds.h"
#include "PatchSlots.h"

#include <atomic>
#include <limits>

namespace gp2
{
class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getParameters() { return parameters; }
    std::uint32_t getMidiActivityGeneration() const noexcept;
    std::span<const PatchSlot, PatchSlotBank::maximumSlots> getPatchSlots() const noexcept;
    bool setPatchSlot(int index, const PatchSlot& slot) noexcept;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    DryVoiceSettings getDryVoiceSettings() const;

    juce::AudioProcessorValueTreeState parameters;
    PatchSlotBank patchSlots;
    AtomicPatchRouteSnapshot patchRouteSnapshot;
    PolyphonicSynth synth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outputGain;
    std::atomic<std::uint32_t> midiActivityGeneration { 0 };
    std::atomic<float> modWheel { 0.0f };
    std::atomic<float> modWheelCutoffAmount { 0.0f };
    std::atomic<float> velocityAmpAmount { std::numeric_limits<float>::quiet_NaN() };
    std::atomic<float> oscillator2AudioCutoffAmount { 0.0f };

    std::atomic<float>* outputGainDb = nullptr;
    std::atomic<float>* osc1Waveform = nullptr;
    std::atomic<float>* osc1Octave = nullptr;
    std::atomic<float>* osc1Semitone = nullptr;
    std::atomic<float>* osc1FineCents = nullptr;
    std::atomic<float>* osc1PulseWidth = nullptr;
    std::atomic<float>* osc1LevelDb = nullptr;
    std::atomic<float>* osc2Waveform = nullptr;
    std::atomic<float>* osc2Octave = nullptr;
    std::atomic<float>* osc2Semitone = nullptr;
    std::atomic<float>* osc2FineCents = nullptr;
    std::atomic<float>* osc2PulseWidth = nullptr;
    std::atomic<float>* osc2LevelDb = nullptr;
    std::atomic<float>* osc2LowFrequency = nullptr;
    std::atomic<float>* osc2LowFrequencyRateHz = nullptr;
    std::atomic<float>* osc2HardSync = nullptr;
    std::atomic<float>* subLevelDb = nullptr;
    std::atomic<float>* noiseLevelDb = nullptr;
    std::atomic<float>* drive = nullptr;
    std::atomic<float>* filterCutoffHz = nullptr;
    std::atomic<float>* filterResonance = nullptr;
    std::atomic<float>* filterEnvelopeAmount = nullptr;
    std::atomic<float>* filterKeyTracking = nullptr;
    std::atomic<float>* filterAttackSeconds = nullptr;
    std::atomic<float>* filterDecaySeconds = nullptr;
    std::atomic<float>* filterSustain = nullptr;
    std::atomic<float>* filterReleaseSeconds = nullptr;
    std::atomic<float>* ampAttackSeconds = nullptr;
    std::atomic<float>* ampDecaySeconds = nullptr;
    std::atomic<float>* ampSustain = nullptr;
    std::atomic<float>* ampReleaseSeconds = nullptr;
    std::atomic<float>* voicePanSpread = nullptr;
    std::atomic<float>* voiceDriftCents = nullptr;
    std::atomic<float>* voicePlayMode = nullptr;
    std::atomic<float>* voiceGlideSeconds = nullptr;

    void publishPatchRouteSnapshot() noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginProcessor)
};
} // namespace gp2

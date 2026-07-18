#pragma once

#include "PluginProcessor.h"

#include <array>
#include <memory>
#include <vector>

namespace gp2
{
class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor(PluginProcessor& processor);

    void paint(juce::Graphics& graphics) override;
    void resized() override;

private:
    struct RotaryControl
    {
        juce::Label label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void addRotaryControl(const char* parameterId, const char* label, const char* suffix = "");
    void layoutModule(juce::Rectangle<int> bounds, int firstControl, int controlCount);
    void selectPatchSlot(int index);
    void refreshPatchEditor();
    void updateSelectedPatchSlot();
    void timerCallback() override;

    PluginProcessor& processor;
    juce::Label titleLabel;
    juce::Label subtitleLabel;
    juce::Label midiStatusLabel;
    juce::Label versionLabel;
    juce::Label patchBayLabel;
    juce::Label patchSourceLabel;
    juce::Label patchDestinationLabel;
    juce::Label patchAmountLabel;
    juce::Label patchModeLabel;
    juce::ComboBox osc1Waveform;
    juce::ComboBox osc2Waveform;
    juce::ComboBox playMode;
    juce::ComboBox filterRouting;
    juce::ComboBox patchSource;
    juce::ComboBox patchDestination;
    juce::ComboBox patchMode;
    juce::ToggleButton osc2LowFrequency;
    juce::ToggleButton osc2HardSync;
    juce::ToggleButton globalLfoSync;
    juce::ToggleButton patchActive;
    juce::Slider patchAmount;
    juce::TextButton patchUndoButton { "UNDO" };
    juce::TextButton patchRedoButton { "REDO" };
    std::array<juce::TextButton, PatchSlotBank::maximumSlots> patchSlotButtons;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osc1WaveformAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osc2WaveformAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> playModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterRoutingAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> osc2LowFrequencyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> osc2HardSyncAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> globalLfoSyncAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> patchAmountAttachment;
    std::vector<std::unique_ptr<RotaryControl>> controls;
    std::uint32_t lastMidiActivityGeneration = 0;
    float midiActivity = 0.0f;
    int selectedPatchSlot = 0;
    bool synchronisingPatchEditor = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditor)
};
} // namespace gp2

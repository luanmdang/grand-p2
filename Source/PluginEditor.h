#pragma once

#include "PluginProcessor.h"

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
    void timerCallback() override;

    PluginProcessor& processor;
    juce::Label titleLabel;
    juce::Label subtitleLabel;
    juce::Label midiStatusLabel;
    juce::Label versionLabel;
    juce::ComboBox osc1Waveform;
    juce::ComboBox osc2Waveform;
    juce::ComboBox playMode;
    juce::ToggleButton osc2LowFrequency;
    juce::ToggleButton osc2HardSync;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osc1WaveformAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osc2WaveformAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> playModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> osc2LowFrequencyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> osc2HardSyncAttachment;
    std::vector<std::unique_ptr<RotaryControl>> controls;
    std::uint32_t lastMidiActivityGeneration = 0;
    float midiActivity = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditor)
};
} // namespace gp2

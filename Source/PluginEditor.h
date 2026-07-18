#pragma once

#include "PluginProcessor.h"

namespace gp2
{
class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor(PluginProcessor& processor);

    void paint(juce::Graphics& graphics) override;
    void resized() override;

private:
    void timerCallback() override;

    PluginProcessor& processor;
    juce::Label titleLabel;
    juce::Label subtitleLabel;
    juce::Label gainLabel;
    juce::Slider outputGain;
    juce::Label versionLabel;
    juce::Label midiStatusLabel;
    juce::AudioProcessorValueTreeState::SliderAttachment outputGainAttachment;
    std::uint32_t lastMidiActivityGeneration = 0;
    float midiActivity = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditor)
};
} // namespace gp2

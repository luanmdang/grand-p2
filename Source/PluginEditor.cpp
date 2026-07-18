#include "PluginEditor.h"

#include "ParameterIds.h"

namespace gp2
{
namespace
{
const auto panelBackground = juce::Colour { 0xff17191d };
const auto panelEdge = juce::Colour { 0xff343a42 };
const auto accent = juce::Colour { 0xffd9a441 };
const auto textPrimary = juce::Colour { 0xfff1f3f5 };
const auto textSecondary = juce::Colour { 0xffa5adb8 };
} // namespace

PluginEditor::PluginEditor(PluginProcessor& processorToUse)
    : AudioProcessorEditor(&processorToUse),
      processor(processorToUse),
      outputGainAttachment(processor.getParameters(), parameter::outputGainDb, outputGain)
{
    setResizable(true, true);
    setResizeLimits(420, 200, 900, 500);
    setSize(560, 260);

    titleLabel.setText("GRAND PROPHET 2", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions { 24.0f, juce::Font::bold });
    titleLabel.setColour(juce::Label::textColourId, textPrimary);
    addAndMakeVisible(titleLabel);

    subtitleLabel.setText("LUSKII  /  FOUNDATION BUILD", juce::dontSendNotification);
    subtitleLabel.setFont(juce::FontOptions { 11.0f });
    subtitleLabel.setColour(juce::Label::textColourId, textSecondary);
    addAndMakeVisible(subtitleLabel);

    gainLabel.setText("OUTPUT GAIN", juce::dontSendNotification);
    gainLabel.setFont(juce::FontOptions { 12.0f, juce::Font::bold });
    gainLabel.setColour(juce::Label::textColourId, textSecondary);
    gainLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(gainLabel);

    outputGain.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    outputGain.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 86, 24);
    outputGain.setTextValueSuffix(" dB");
    outputGain.setColour(juce::Slider::rotarySliderFillColourId, accent);
    outputGain.setColour(juce::Slider::rotarySliderOutlineColourId, panelEdge);
    outputGain.setColour(juce::Slider::textBoxTextColourId, textPrimary);
    outputGain.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    outputGain.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(outputGain);

    versionLabel.setText("v0.1.0  •  STATE SCHEMA 1", juce::dontSendNotification);
    versionLabel.setFont(juce::FontOptions { 11.0f });
    versionLabel.setColour(juce::Label::textColourId, textSecondary);
    addAndMakeVisible(versionLabel);

    midiStatusLabel.setText("MIDI", juce::dontSendNotification);
    midiStatusLabel.setFont(juce::FontOptions { 11.0f, juce::Font::bold });
    midiStatusLabel.setColour(juce::Label::textColourId, textSecondary);
    addAndMakeVisible(midiStatusLabel);

    startTimerHz(30);
}

void PluginEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(panelBackground);

    const auto bounds = getLocalBounds().toFloat().reduced(1.0f);
    graphics.setColour(panelEdge);
    graphics.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    const auto indicatorBounds = juce::Rectangle<float> { 28.0f, 202.0f, 10.0f, 10.0f };
    graphics.setColour(juce::Colours::limegreen.withAlpha(0.18f + 0.82f * midiActivity));
    graphics.fillEllipse(indicatorBounds);
}

void PluginEditor::resized()
{
    auto bounds = getLocalBounds().reduced(28);
    auto footer = bounds.removeFromBottom(30);
    auto header = bounds.removeFromTop(58);

    titleLabel.setBounds(header.removeFromTop(32));
    subtitleLabel.setBounds(header.removeFromTop(18));

    const auto controlSize = juce::jmin(bounds.getWidth(), bounds.getHeight() + 24, 156);
    auto controlArea = bounds.withSizeKeepingCentre(controlSize, controlSize);
    outputGain.setBounds(controlArea);
    gainLabel.setBounds(controlArea.withHeight(20).translated(0, -20));

    midiStatusLabel.setBounds(18, footer.getY(), 48, footer.getHeight());
    versionLabel.setBounds(footer.withTrimmedLeft(64));
}

void PluginEditor::timerCallback()
{
    const auto activityGeneration = processor.getMidiActivityGeneration();

    if (activityGeneration != lastMidiActivityGeneration)
    {
        lastMidiActivityGeneration = activityGeneration;
        midiActivity = 1.0f;
    }
    else
    {
        midiActivity = juce::jmax(0.0f, midiActivity - 0.055f);
    }

    repaint(18, getHeight() - 58, 56, 30);
}
} // namespace gp2

#include "PluginEditor.h"

#include "ParameterIds.h"

namespace gp2
{
namespace
{
const auto panelBackground = juce::Colour { 0xff111418 };
const auto moduleBackground = juce::Colour { 0xff1b2027 };
const auto moduleEdge = juce::Colour { 0xff3b4552 };
const auto accent = juce::Colour { 0xffe1aa3e };
const auto secondaryAccent = juce::Colour { 0xff6ac3aa };
const auto textPrimary = juce::Colour { 0xfff3f5f7 };
const auto textSecondary = juce::Colour { 0xffa5adb8 };
const auto moduleNames = std::array { "OSCILLATOR 1", "OSCILLATOR 2", "MIXER / OUTPUT",
                                      "FILTER", "FILTER ENVELOPE", "AMPLIFIER ENVELOPE" };
} // namespace

PluginEditor::PluginEditor(PluginProcessor& processorToUse)
    : AudioProcessorEditor(&processorToUse), processor(processorToUse)
{
    setResizable(true, true);
    setResizeLimits(1020, 560, 1500, 900);

    titleLabel.setText("GRAND PROPHET 2", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions { 22.0f, juce::Font::bold });
    titleLabel.setColour(juce::Label::textColourId, textPrimary);
    addAndMakeVisible(titleLabel);

    subtitleLabel.setText("LUSKII  /  POLYPHONIC DRY VOICE", juce::dontSendNotification);
    subtitleLabel.setFont(juce::FontOptions { 10.5f });
    subtitleLabel.setColour(juce::Label::textColourId, textSecondary);
    addAndMakeVisible(subtitleLabel);

    midiStatusLabel.setText("MIDI", juce::dontSendNotification);
    midiStatusLabel.setFont(juce::FontOptions { 10.0f, juce::Font::bold });
    midiStatusLabel.setColour(juce::Label::textColourId, textSecondary);
    addAndMakeVisible(midiStatusLabel);

    versionLabel.setText("v0.4.0  /  PERFORMANCE ENGINEERING BUILD", juce::dontSendNotification);
    versionLabel.setFont(juce::FontOptions { 10.0f });
    versionLabel.setColour(juce::Label::textColourId, textSecondary);
    versionLabel.setJustificationType(juce::Justification::right);
    addAndMakeVisible(versionLabel);

    for (auto* waveform : { &osc1Waveform, &osc2Waveform })
    {
        waveform->addItem("TRIANGLE", 1);
        waveform->addItem("SAW", 2);
        waveform->addItem("PULSE", 3);
        waveform->setColour(juce::ComboBox::backgroundColourId, moduleBackground);
        waveform->setColour(juce::ComboBox::outlineColourId, moduleEdge);
        waveform->setColour(juce::ComboBox::textColourId, textPrimary);
        addAndMakeVisible(*waveform);
    }

    for (const auto [name, id] : std::array { std::pair { "POLY", 1 },
                                               std::pair { "MONO", 2 },
                                               std::pair { "LEGATO", 3 },
                                               std::pair { "UNISON", 4 } })
        playMode.addItem(name, id);

    playMode.setColour(juce::ComboBox::backgroundColourId, moduleBackground);
    playMode.setColour(juce::ComboBox::outlineColourId, moduleEdge);
    playMode.setColour(juce::ComboBox::textColourId, textPrimary);
    addAndMakeVisible(playMode);

    osc2LowFrequency.setButtonText("LOW FREQ");
    osc2HardSync.setButtonText("SYNC");
    for (auto* button : { &osc2LowFrequency, &osc2HardSync })
    {
        button->setColour(juce::ToggleButton::textColourId, textSecondary);
        button->setColour(juce::ToggleButton::tickColourId, secondaryAccent);
        addAndMakeVisible(*button);
    }

    osc1WaveformAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getParameters(), parameter::osc1Waveform, osc1Waveform);
    osc2WaveformAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getParameters(), parameter::osc2Waveform, osc2Waveform);
    playModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getParameters(), parameter::voicePlayMode, playMode);
    osc2LowFrequencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::osc2LowFrequency, osc2LowFrequency);
    osc2HardSyncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::osc2HardSync, osc2HardSync);

    addRotaryControl(parameter::osc1Octave, "OCT", " oct");
    addRotaryControl(parameter::osc1Semitone, "SEMI", " st");
    addRotaryControl(parameter::osc1FineCents, "FINE", " ct");
    addRotaryControl(parameter::osc1PulseWidth, "PULSE WIDTH");
    addRotaryControl(parameter::osc1LevelDb, "LEVEL", " dB");

    addRotaryControl(parameter::osc2Octave, "OCT", " oct");
    addRotaryControl(parameter::osc2Semitone, "SEMI", " st");
    addRotaryControl(parameter::osc2FineCents, "FINE", " ct");
    addRotaryControl(parameter::osc2PulseWidth, "PULSE WIDTH");
    addRotaryControl(parameter::osc2LevelDb, "LEVEL", " dB");
    addRotaryControl(parameter::osc2LowFrequencyRateHz, "LFO RATE", " Hz");

    addRotaryControl(parameter::subLevelDb, "SUB", " dB");
    addRotaryControl(parameter::noiseLevelDb, "NOISE", " dB");
    addRotaryControl(parameter::drive, "DRIVE");
    addRotaryControl(parameter::outputGainDb, "OUTPUT", " dB");
    addRotaryControl(parameter::voicePanSpread, "PAN SPREAD");
    addRotaryControl(parameter::voiceDriftCents, "DRIFT", " ct");
    addRotaryControl(parameter::voiceGlideSeconds, "GLIDE", " s");

    addRotaryControl(parameter::filterCutoffHz, "CUTOFF", " Hz");
    addRotaryControl(parameter::filterResonance, "RESONANCE");
    addRotaryControl(parameter::filterEnvelopeAmount, "ENV AMOUNT");
    addRotaryControl(parameter::filterKeyTracking, "KEY TRACK");

    addRotaryControl(parameter::filterAttackSeconds, "ATTACK", " s");
    addRotaryControl(parameter::filterDecaySeconds, "DECAY", " s");
    addRotaryControl(parameter::filterSustain, "SUSTAIN");
    addRotaryControl(parameter::filterReleaseSeconds, "RELEASE", " s");

    addRotaryControl(parameter::ampAttackSeconds, "ATTACK", " s");
    addRotaryControl(parameter::ampDecaySeconds, "DECAY", " s");
    addRotaryControl(parameter::ampSustain, "SUSTAIN");
    addRotaryControl(parameter::ampReleaseSeconds, "RELEASE", " s");

    setSize(1120, 660);
    startTimerHz(30);
}

void PluginEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(panelBackground);

    auto content = getLocalBounds().reduced(18);
    content.removeFromTop(54);
    content.removeFromBottom(26);
    const auto columnWidth = (content.getWidth() - 16) / 3;
    const auto rowHeight = (content.getHeight() - 8) / 2;

    for (int index = 0; index < 6; ++index)
    {
        const auto column = index % 3;
        const auto row = index / 3;
        const auto bounds = juce::Rectangle<int> { content.getX() + column * (columnWidth + 8),
                                                   content.getY() + row * (rowHeight + 8),
                                                   columnWidth,
                                                   rowHeight }
                                .toFloat();
        graphics.setColour(moduleBackground);
        graphics.fillRoundedRectangle(bounds, 5.0f);
        graphics.setColour(moduleEdge);
        graphics.drawRoundedRectangle(bounds.reduced(0.5f), 5.0f, 1.0f);
        graphics.setColour(index < 2 ? accent : secondaryAccent);
        graphics.setFont(juce::FontOptions { 10.0f, juce::Font::bold });
        const auto titleBounds = bounds.withTrimmedLeft(12.0f)
                                     .withTrimmedRight(12.0f)
                                     .withTrimmedTop(9.0f)
                                     .withHeight(16.0f);
        graphics.drawText(juce::String { moduleNames[static_cast<size_t>(index)] },
                          titleBounds,
                          juce::Justification::left,
                          true);
    }

    graphics.setColour(juce::Colours::limegreen.withAlpha(0.18f + 0.82f * midiActivity));
    graphics.fillEllipse(juce::Rectangle<float> { 18.0f, static_cast<float>(getHeight() - 35), 9.0f, 9.0f });
}

void PluginEditor::resized()
{
    if (controls.size() != 30)
        return;

    auto content = getLocalBounds().reduced(18);
    auto header = content.removeFromTop(54);
    auto footer = content.removeFromBottom(26);
    const auto columnWidth = (content.getWidth() - 16) / 3;
    const auto rowHeight = (content.getHeight() - 8) / 2;

    auto titleRow = header.removeFromTop(28);
    playMode.setBounds(titleRow.removeFromRight(116));
    titleLabel.setBounds(titleRow);
    subtitleLabel.setBounds(header.removeFromTop(18));
    midiStatusLabel.setBounds(32, footer.getY(), 44, footer.getHeight());
    versionLabel.setBounds(footer.withTrimmedLeft(90));

    const auto moduleBounds = [&content, columnWidth, rowHeight](int column, int row)
    {
        return juce::Rectangle<int> { content.getX() + column * (columnWidth + 8),
                                      content.getY() + row * (rowHeight + 8),
                                      columnWidth,
                                      rowHeight };
    };

    auto osc1Bounds = moduleBounds(0, 0).reduced(10);
    osc1Bounds.removeFromTop(24);
    osc1Waveform.setBounds(osc1Bounds.removeFromTop(24));
    layoutModule(osc1Bounds, 0, 5);

    auto osc2Bounds = moduleBounds(1, 0).reduced(10);
    osc2Bounds.removeFromTop(24);
    auto osc2TopRow = osc2Bounds.removeFromTop(24);
    osc2Waveform.setBounds(osc2TopRow.removeFromLeft(96));
    osc2LowFrequency.setBounds(osc2TopRow.removeFromLeft(88));
    osc2HardSync.setBounds(osc2TopRow);
    layoutModule(osc2Bounds, 5, 6);

    layoutModule(moduleBounds(2, 0).reduced(10).withTrimmedTop(24), 11, 7);
    layoutModule(moduleBounds(0, 1).reduced(10).withTrimmedTop(24), 18, 4);
    layoutModule(moduleBounds(1, 1).reduced(10).withTrimmedTop(24), 22, 4);
    layoutModule(moduleBounds(2, 1).reduced(10).withTrimmedTop(24), 26, 4);
}

void PluginEditor::addRotaryControl(const char* parameterId, const char* label, const char* suffix)
{
    auto control = std::make_unique<RotaryControl>();
    control->label.setText(label, juce::dontSendNotification);
    control->label.setFont(juce::FontOptions { 9.0f, juce::Font::bold });
    control->label.setColour(juce::Label::textColourId, textSecondary);
    control->label.setJustificationType(juce::Justification::centred);
    control->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    control->slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 18);
    control->slider.setTextValueSuffix(suffix);
    control->slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    control->slider.setColour(juce::Slider::rotarySliderOutlineColourId, moduleEdge);
    control->slider.setColour(juce::Slider::textBoxTextColourId, textPrimary);
    control->slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    control->slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    control->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getParameters(), parameterId, control->slider);
    addAndMakeVisible(control->label);
    addAndMakeVisible(control->slider);
    controls.push_back(std::move(control));
}

void PluginEditor::layoutModule(juce::Rectangle<int> bounds, int firstControl, int controlCount)
{
    const auto columns = controlCount > 5 ? 3 : controlCount;
    const auto rows = (controlCount + columns - 1) / columns;
    const auto cellWidth = bounds.getWidth() / columns;
    const auto cellHeight = bounds.getHeight() / rows;

    for (int controlIndex = 0; controlIndex < controlCount; ++controlIndex)
    {
        const auto column = controlIndex % columns;
        const auto row = controlIndex / columns;
        auto cell = juce::Rectangle<int> { bounds.getX() + column * cellWidth,
                                           bounds.getY() + row * cellHeight,
                                           cellWidth,
                                           cellHeight };
        auto& control = *controls[static_cast<size_t>(firstControl + controlIndex)];
        control.label.setBounds(cell.removeFromTop(16));
        control.slider.setBounds(cell.reduced(2));
    }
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

    repaint(12, getHeight() - 44, 70, 24);
}
} // namespace gp2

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
    setResizeLimits(1020, 760, 1500, 1050);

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

    versionLabel.setText("v0.9.0  /  PATCH ENGINEERING BUILD", juce::dontSendNotification);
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

    for (const auto [name, id] : std::array { std::pair { "SERIAL", 1 },
                                               std::pair { "REV SERIAL", 2 },
                                               std::pair { "PARALLEL", 3 } })
        filterRouting.addItem(name, id);

    filterRouting.setColour(juce::ComboBox::backgroundColourId, moduleBackground);
    filterRouting.setColour(juce::ComboBox::outlineColourId, moduleEdge);
    filterRouting.setColour(juce::ComboBox::textColourId, textPrimary);
    addAndMakeVisible(filterRouting);

    osc2LowFrequency.setButtonText("LOW FREQ");
    osc2HardSync.setButtonText("SYNC");
    globalLfoSync.setButtonText("GLOBAL LFO SYNC");
    for (auto* button : { &osc2LowFrequency, &osc2HardSync, &globalLfoSync })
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
    filterRoutingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getParameters(), parameter::filterRouting, filterRouting);
    osc2LowFrequencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::osc2LowFrequency, osc2LowFrequency);
    osc2HardSyncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::osc2HardSync, osc2HardSync);
    globalLfoSyncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::globalLfoSync, globalLfoSync);

    const auto configurePatchLabel = [this](juce::Label& label, const char* text)
    {
        label.setText(text, juce::dontSendNotification);
        label.setFont(juce::FontOptions { 9.0f, juce::Font::bold });
        label.setColour(juce::Label::textColourId, textSecondary);
        addAndMakeVisible(label);
    };
    configurePatchLabel(patchBayLabel, "PATCH BAY");
    configurePatchLabel(patchSourceLabel, "SOURCE");
    configurePatchLabel(patchDestinationLabel, "DESTINATION");
    configurePatchLabel(patchAmountLabel, "DEPTH");
    configurePatchLabel(patchModeLabel, "MODE");

    for (const auto& port : getPatchPortDescriptors())
    {
        const auto itemId = static_cast<int>(port.id) + 1;
        const auto name = juce::String(port.displayName.data(), port.displayName.size());

        if (port.direction == PatchPortDirection::source)
            patchSource.addItem(name, itemId);
        else
            patchDestination.addItem(name, itemId);
    }

    patchMode.addItem("ADD", 1);
    patchMode.addItem("REPLACE", 2);

    for (auto* combo : { &patchSource, &patchDestination, &patchMode })
    {
        combo->setColour(juce::ComboBox::backgroundColourId, moduleBackground);
        combo->setColour(juce::ComboBox::outlineColourId, moduleEdge);
        combo->setColour(juce::ComboBox::textColourId, textPrimary);
        addAndMakeVisible(*combo);
    }

    patchActive.setButtonText("ACTIVE");
    patchActive.setColour(juce::ToggleButton::textColourId, textSecondary);
    patchActive.setColour(juce::ToggleButton::tickColourId, secondaryAccent);
    addAndMakeVisible(patchActive);

    patchAmount.setSliderStyle(juce::Slider::LinearHorizontal);
    patchAmount.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 20);
    patchAmount.setColour(juce::Slider::trackColourId, moduleEdge);
    patchAmount.setColour(juce::Slider::thumbColourId, accent);
    patchAmount.setColour(juce::Slider::textBoxTextColourId, textPrimary);
    patchAmount.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    patchAmount.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(patchAmount);

    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
    {
        auto& button = patchSlotButtons[static_cast<size_t>(index)];
        button.setButtonText(juce::String(index + 1).paddedLeft('0', 2));
        button.setClickingTogglesState(false);
        button.setColour(juce::TextButton::buttonColourId, moduleBackground);
        button.setColour(juce::TextButton::buttonOnColourId, accent.darker(0.25f));
        button.setColour(juce::TextButton::textColourOffId, textSecondary);
        button.setColour(juce::TextButton::textColourOnId, textPrimary);
        button.onClick = [this, index] { selectPatchSlot(index); };
        addAndMakeVisible(button);
    }

    for (auto* button : { &patchUndoButton, &patchRedoButton })
    {
        button->setColour(juce::TextButton::buttonColourId, moduleBackground);
        button->setColour(juce::TextButton::buttonOnColourId, moduleEdge);
        button->setColour(juce::TextButton::textColourOffId, textSecondary);
        addAndMakeVisible(*button);
    }

    patchUndoButton.onClick = [this]
    {
        processor.undoLastPatchEdit();
        refreshPatchEditor();
    };
    patchRedoButton.onClick = [this]
    {
        processor.redoLastPatchEdit();
        refreshPatchEditor();
    };
    patchSource.onChange = [this] { updateSelectedPatchSlot(); };
    patchDestination.onChange = [this] { updateSelectedPatchSlot(); };
    patchMode.onChange = [this] { updateSelectedPatchSlot(); };
    patchActive.onClick = [this] { updateSelectedPatchSlot(); };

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
    addRotaryControl(parameter::voiceLfoRateHz, "LFO RATE", " Hz");
    addRotaryControl(parameter::voiceLfoPitchSemitones, "LFO PITCH", " st");
    addRotaryControl(parameter::voiceLfoFilterAmount, "LFO FILTER");
    addRotaryControl(parameter::globalLfoRateHz, "GLOBAL RATE", " Hz");
    addRotaryControl(parameter::globalLfoPitchSemitones, "GLOBAL PITCH", " st");
    addRotaryControl(parameter::globalLfoFilterAmount, "GLOBAL FILTER");

    addRotaryControl(parameter::filterCutoffHz, "CUTOFF", " Hz");
    addRotaryControl(parameter::highPassCutoffHz, "HIGH PASS", " Hz");
    addRotaryControl(parameter::filterResonance, "RESONANCE");
    addRotaryControl(parameter::filterFeedback, "FEEDBACK");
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

    refreshPatchEditor();
    setSize(1120, 820);
    startTimerHz(30);
}

void PluginEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(panelBackground);

    auto content = getLocalBounds().reduced(18);
    content.removeFromTop(54);
    content.removeFromBottom(26);
    const auto patchBounds = content.removeFromBottom(190);
    content.removeFromBottom(8);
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

    const auto patchBoundsFloat = patchBounds.toFloat();
    graphics.setColour(moduleBackground);
    graphics.fillRoundedRectangle(patchBoundsFloat, 5.0f);
    graphics.setColour(moduleEdge);
    graphics.drawRoundedRectangle(patchBoundsFloat.reduced(0.5f), 5.0f, 1.0f);
    graphics.setColour(secondaryAccent);
    graphics.setFont(juce::FontOptions { 10.0f, juce::Font::bold });
    graphics.drawText("PATCH BAY", patchBoundsFloat.withTrimmedLeft(12.0f)
                                      .withTrimmedTop(9.0f)
                                      .withHeight(16.0f),
                      juce::Justification::left,
                      true);

    graphics.setColour(juce::Colours::limegreen.withAlpha(0.18f + 0.82f * midiActivity));
    graphics.fillEllipse(juce::Rectangle<float> { 18.0f, static_cast<float>(getHeight() - 35), 9.0f, 9.0f });
}

void PluginEditor::resized()
{
    if (controls.size() != 38)
        return;

    auto content = getLocalBounds().reduced(18);
    auto header = content.removeFromTop(54);
    auto footer = content.removeFromBottom(26);
    auto patchBounds = content.removeFromBottom(190);
    content.removeFromBottom(8);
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

    auto mixerBounds = moduleBounds(2, 0).reduced(10);
    mixerBounds.removeFromTop(24);
    globalLfoSync.setBounds(mixerBounds.removeFromTop(20));
    layoutModule(mixerBounds, 11, 13);
    auto filterBounds = moduleBounds(0, 1).reduced(10);
    filterBounds.removeFromTop(24);
    filterRouting.setBounds(filterBounds.removeFromTop(24));
    layoutModule(filterBounds, 24, 6);
    layoutModule(moduleBounds(1, 1).reduced(10).withTrimmedTop(24), 30, 4);
    layoutModule(moduleBounds(2, 1).reduced(10).withTrimmedTop(24), 34, 4);

    patchBounds.reduce(10, 10);
    auto patchHeader = patchBounds.removeFromTop(22);
    patchBayLabel.setBounds(patchHeader.removeFromLeft(92));
    patchRedoButton.setBounds(patchHeader.removeFromRight(56));
    patchUndoButton.setBounds(patchHeader.removeFromRight(56));

    auto patchBody = patchBounds;
    auto slotGrid = patchBody.removeFromLeft(196);
    constexpr auto slotColumns = 4;
    const auto slotWidth = slotGrid.getWidth() / slotColumns;
    const auto slotHeight = slotGrid.getHeight() / 4;

    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
    {
        const auto column = index % slotColumns;
        const auto row = index / slotColumns;
        patchSlotButtons[static_cast<size_t>(index)].setBounds(
            slotGrid.getX() + column * slotWidth + 2,
            slotGrid.getY() + row * slotHeight + 2,
            slotWidth - 4,
            slotHeight - 4);
    }

    patchBody.removeFromLeft(12);
    auto patchTopRow = patchBody.removeFromTop(42);
    patchSourceLabel.setBounds(patchTopRow.removeFromLeft(62));
    patchSource.setBounds(patchTopRow.removeFromLeft(150));
    patchDestinationLabel.setBounds(patchTopRow.removeFromLeft(92));
    patchDestination.setBounds(patchTopRow.removeFromLeft(150));
    patchModeLabel.setBounds(patchTopRow.removeFromLeft(46));
    patchMode.setBounds(patchTopRow.removeFromLeft(100));
    patchActive.setBounds(patchTopRow);

    auto patchBottomRow = patchBody.removeFromTop(42);
    patchAmountLabel.setBounds(patchBottomRow.removeFromLeft(62));
    patchAmount.setBounds(patchBottomRow.removeFromLeft(360));
}

void PluginEditor::selectPatchSlot(int index)
{
    if (index < 0 || index >= PatchSlotBank::maximumSlots)
        return;

    selectedPatchSlot = index;
    refreshPatchEditor();
}

void PluginEditor::refreshPatchEditor()
{
    synchronisingPatchEditor = true;
    const auto slot = processor.getPatchSlot(selectedPatchSlot);
    patchSource.setSelectedId(static_cast<int>(slot.source) + 1, juce::dontSendNotification);
    patchDestination.setSelectedId(static_cast<int>(slot.destination) + 1, juce::dontSendNotification);
    patchMode.setSelectedId(slot.mode == PatchConnectionMode::replaceNormal ? 2 : 1,
                            juce::dontSendNotification);
    patchActive.setToggleState(slot.active, juce::dontSendNotification);
    patchAmountAttachment.reset();
    patchAmountAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getParameters(), parameter::patchSlotAmountId(selectedPatchSlot), patchAmount);

    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
    {
        const auto slotButtonState = index == selectedPatchSlot;
        const auto slotIsActive = processor.getPatchSlot(index).active;
        auto& button = patchSlotButtons[static_cast<size_t>(index)];
        button.setToggleState(slotButtonState, juce::dontSendNotification);
        button.setColour(juce::TextButton::buttonColourId,
                         slotIsActive ? secondaryAccent.darker(0.7f) : moduleBackground);
    }

    patchUndoButton.setEnabled(processor.canUndoPatchEdit());
    patchRedoButton.setEnabled(processor.canRedoPatchEdit());
    synchronisingPatchEditor = false;
}

void PluginEditor::updateSelectedPatchSlot()
{
    if (synchronisingPatchEditor)
        return;

    auto slot = processor.getPatchSlot(selectedPatchSlot);
    slot.active = patchActive.getToggleState();
    slot.source = static_cast<PatchPortId>(patchSource.getSelectedId() - 1);
    slot.destination = static_cast<PatchPortId>(patchDestination.getSelectedId() - 1);
    slot.mode = patchMode.getSelectedId() == 2 ? PatchConnectionMode::replaceNormal
                                               : PatchConnectionMode::additive;

    if (! processor.setPatchSlotWithUndo(selectedPatchSlot, slot))
        refreshPatchEditor();
    else
        refreshPatchEditor();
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

    patchUndoButton.setEnabled(processor.canUndoPatchEdit());
    patchRedoButton.setEnabled(processor.canRedoPatchEdit());

    repaint(12, getHeight() - 44, 70, 24);
}
} // namespace gp2

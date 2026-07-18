#include "PluginEditor.h"

#include "BinaryData.h"
#include "ParameterIds.h"

#include <cmath>
#include <limits>

namespace gp2
{
namespace
{
// The front panel follows the crisp, screen-printed language of a vintage
// instrument manual: warm paper, flat pastel module cards and precise black
// linework.  The restrained palette keeps the colourful patch cables legible.
const auto warmPaper = juce::Colour { 0xffeeede5 };
const auto ivory = juce::Colour { 0xfff8f6ee };
const auto mutedIvory = juce::Colour { 0xff555a57 };
const auto nearBlack = juce::Colour { 0xff171918 };
const auto mattePanel = juce::Colour { 0xfff8f6ee };
const auto silver = juce::Colour { 0xffb9bbb6 };
const auto aluminium = juce::Colour { 0xffd7d8d2 };
const auto cyanPanel = juce::Colour { 0xff95d2e2 };
const auto greenPanel = juce::Colour { 0xff9bcf8c };
const auto yellowPanel = juce::Colour { 0xffe9df74 };
const auto coralPanel = juce::Colour { 0xffe59a91 };
const auto warningRed = juce::Colour { 0xffc93632 };

const std::array<juce::String, 10> moduleNames {
    "OSCILLATOR I", "OSCILLATOR II", "VOICE & MOTION", "DUAL FILTER", "ANALOG EFFECTS",
    "FILTER CONTOUR", "AMPLIFIER CONTOUR", "AUXILIARY CONTOUR", "POLY MOD", "ARPEGGIATOR"
};

const std::array<juce::Colour, 10> moduleFaces {
    cyanPanel, cyanPanel, mattePanel, greenPanel, mattePanel,
    mattePanel, mattePanel, mattePanel, mattePanel, yellowPanel
};

void setPlainParameterValue(juce::AudioProcessorValueTreeState& state,
                            const char* parameterId,
                            float plainValue)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*>(state.getParameter(parameterId)))
    {
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost(parameter->convertTo0to1(plainValue));
        parameter->endChangeGesture();
    }
}

juce::String patchValidityMessage(PatchConnectionValidity validity)
{
    switch (validity)
    {
        case PatchConnectionValidity::valid: return "CONNECTED";
        case PatchConnectionValidity::unknownPort: return "Unknown socket.";
        case PatchConnectionValidity::wrongDirection: return "Connect one source to one destination.";
        case PatchConnectionValidity::domainMismatch: return "Those signal types are not compatible.";
        case PatchConnectionValidity::unsupportedRoute: return "That route is not available in the audio engine.";
    }

    return "Cable could not be connected.";
}
} // namespace

class PluginEditor::PatchJackComponent final : public juce::Component,
                                               public juce::SettableTooltipClient
{
public:
    PatchJackComponent(PluginEditor& editorToUse, const PatchPortDescriptor& descriptorToUse)
        : editor(editorToUse), descriptor(descriptorToUse)
    {
        const auto name = juce::String(descriptor.displayName.data(), descriptor.displayName.size());
        setName(name + (descriptor.direction == PatchPortDirection::source ? " source socket"
                                                                           : " destination socket"));
        setTitle(getName());
        setDescription("Drag a patch cable, or click this socket and then a compatible socket.");
        setTooltip(name + "\nDrag to cable this " +
                   (descriptor.direction == PatchPortDirection::source ? "source" : "destination")
                   + ", or click to arm it.");
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
        setRepaintsOnMouseActivity(true);
    }

    juce::Point<float> socketCentre() const noexcept
    {
        return { static_cast<float>(getWidth()) * 0.5f,
                 descriptor.direction == PatchPortDirection::source ? static_cast<float>(getHeight() - 11)
                                                                    : 11.0f };
    }

    void paint(juce::Graphics& graphics) override
    {
        const auto centre = socketCentre();
        const auto domainColour = patchDomainColour(descriptor.domain);
        const auto connected = editor.isPatchJackConnected(descriptor.id);
        const auto armed = editor.isPatchJackArmed(descriptor.id);
        const auto validTarget = editor.isValidPatchTarget(descriptor.id);
        const auto hovered = editor.hoveredPatchPort == descriptor.id;
        const auto pointerOver = isMouseOverOrDragging();
        const auto compatibleHovered = validTarget && (hovered || pointerOver);
        const auto pastelDomain = domainColour.interpolatedWith(ivory, 0.54f);
        auto pulse = 0.5f;
        if (validTarget)
        {
            if (editor.motionLevel == ui_motion::Level::full)
            {
                const auto cycle = std::fmod(editor.animationSeconds, 1.4) / 1.4;
                pulse = 0.5f + 0.5f * std::sin(
                    static_cast<float>(cycle) * juce::MathConstants<float>::twoPi);
            }
        }

        const auto bloom = editor.motionLevel == ui_motion::Level::off
                               ? 0.0f
                               : editor.socketBloomLife[static_cast<size_t>(descriptor.id)];
        if (bloom > 0.001f)
        {
            const auto bloomRadius = 13.5f + (1.0f - bloom) * 8.5f;
            graphics.setColour(domainColour.withAlpha(0.22f * bloom));
            graphics.fillEllipse(centre.x - bloomRadius,
                                 centre.y - bloomRadius,
                                 bloomRadius * 2.0f,
                                 bloomRadius * 2.0f);
            graphics.setColour(domainColour.withAlpha(0.72f * bloom));
            graphics.drawEllipse(centre.x - bloomRadius,
                                 centre.y - bloomRadius,
                                 bloomRadius * 2.0f,
                                 bloomRadius * 2.0f,
                                 1.2f);
        }

        // Partner cells receive a pale technical-diagram callout. The armed
        // origin uses an ink frame instead, so the two roles remain obvious
        // even when colour perception is limited.
        const auto cell = getLocalBounds().toFloat().reduced(1.5f);
        if (validTarget)
        {
            graphics.setColour(pastelDomain.withAlpha(compatibleHovered ? 0.44f
                                                                        : 0.24f + 0.10f * pulse));
            graphics.fillRoundedRectangle(cell, 2.0f);
            graphics.setColour(domainColour.withAlpha(compatibleHovered ? 1.0f : 0.82f));
            graphics.drawRoundedRectangle(cell, 2.0f, compatibleHovered ? 1.8f : 1.35f);
        }
        else if (armed)
        {
            graphics.setColour(ivory.withAlpha(0.76f));
            graphics.fillRoundedRectangle(cell, 2.0f);
            graphics.setColour(nearBlack);
            graphics.drawRoundedRectangle(cell, 2.0f, 1.5f);
            graphics.setColour(domainColour);
            graphics.drawRoundedRectangle(cell.reduced(2.0f), 1.2f, 1.2f);
        }

        auto labelBounds = getLocalBounds();
        if (descriptor.direction == PatchPortDirection::source)
            labelBounds.removeFromBottom(24);
        else
            labelBounds.removeFromTop(24);

        graphics.setFont(editor.designLookAndFeel.instrumentFont(
            8.0f, DesignLookAndFeel::TextWeight::medium, 0.01f));
        graphics.setColour((pointerOver || connected || armed || validTarget) ? nearBlack
                                                                               : mutedIvory);
        graphics.drawFittedText(shortPatchPortName(descriptor.id),
                                labelBounds.reduced(1),
                                juce::Justification::centred,
                                2,
                                0.72f);

        if (validTarget)
        {
            const auto outerRadius = (compatibleHovered ? 17.8f : 16.0f) + pulse * 1.25f;
            graphics.setColour(pastelDomain.withAlpha(compatibleHovered ? 0.52f
                                                                        : 0.28f + 0.12f * pulse));
            graphics.fillEllipse(centre.x - outerRadius,
                                 centre.y - outerRadius,
                                 outerRadius * 2.0f,
                                 outerRadius * 2.0f);
            graphics.setColour(domainColour.withAlpha(compatibleHovered ? 1.0f : 0.90f));
            graphics.drawEllipse(centre.x - outerRadius,
                                 centre.y - outerRadius,
                                 outerRadius * 2.0f,
                                 outerRadius * 2.0f,
                                 compatibleHovered ? 2.2f : 1.65f);
            const auto innerHaloRadius = compatibleHovered ? 13.8f : 13.2f;
            graphics.setColour(nearBlack.withAlpha(compatibleHovered ? 0.80f : 0.58f));
            graphics.drawEllipse(centre.x - innerHaloRadius,
                                 centre.y - innerHaloRadius,
                                 innerHaloRadius * 2.0f,
                                 innerHaloRadius * 2.0f,
                                 1.0f);
        }

        if (armed)
        {
            graphics.setColour(domainColour.withAlpha(0.18f));
            graphics.fillEllipse(centre.x - 15.2f, centre.y - 15.2f, 30.4f, 30.4f);
            graphics.setColour(nearBlack);
            graphics.drawEllipse(centre.x - 15.0f, centre.y - 15.0f, 30.0f, 30.0f, 1.25f);
            graphics.setColour(domainColour);
            graphics.drawEllipse(centre.x - 13.2f, centre.y - 13.2f, 26.4f, 26.4f, 2.2f);

            for (int tick = 0; tick < 4; ++tick)
            {
                const auto angle = static_cast<float>(tick) * juce::MathConstants<float>::halfPi;
                const auto direction = juce::Point<float> { std::sin(angle), -std::cos(angle) };
                graphics.setColour(nearBlack);
                graphics.drawLine({ centre + direction * 15.8f,
                                    centre + direction * 18.4f },
                                  1.4f);
            }
        }

        // Flat nickel-and-ink socket construction, matching the manual-style
        // panel rather than a photorealistic metal render.
        graphics.setColour(nearBlack);
        graphics.fillEllipse(centre.x - 11.0f, centre.y - 11.0f, 22.0f, 22.0f);
        graphics.setColour(aluminium);
        graphics.fillEllipse(centre.x - 9.2f, centre.y - 9.2f, 18.4f, 18.4f);
        graphics.setColour(nearBlack);
        graphics.drawEllipse(centre.x - 9.2f, centre.y - 9.2f, 18.4f, 18.4f, 1.1f);
        graphics.fillEllipse(centre.x - 5.3f, centre.y - 5.3f, 10.6f, 10.6f);
        graphics.setColour(ivory.withAlpha(0.72f));
        juce::Path socketHighlight;
        socketHighlight.addCentredArc(centre.x,
                                      centre.y,
                                      7.2f,
                                      7.2f,
                                      0.0f,
                                      juce::MathConstants<float>::pi * 1.05f,
                                      juce::MathConstants<float>::pi * 1.55f,
                                      true);
        graphics.strokePath(socketHighlight, juce::PathStrokeType { 1.0f });

        if (armed)
        {
            graphics.setColour(domainColour);
            graphics.fillEllipse(centre.x - 5.3f, centre.y - 5.3f, 10.6f, 10.6f);
            graphics.setColour(nearBlack);
            graphics.fillEllipse(centre.x - 2.0f, centre.y - 2.0f, 4.0f, 4.0f);
            graphics.setColour(ivory);
            graphics.fillRect(centre.x - 0.65f, centre.y - 3.4f, 1.3f, 6.8f);
        }
        else if (validTarget)
        {
            graphics.setColour(ivory);
            graphics.fillEllipse(centre.x - 5.3f, centre.y - 5.3f, 10.6f, 10.6f);
            graphics.setColour(domainColour.darker(compatibleHovered ? 0.18f : 0.08f));
            const auto coreRadius = compatibleHovered ? 3.7f : 3.1f;
            graphics.fillEllipse(centre.x - coreRadius,
                                 centre.y - coreRadius,
                                 coreRadius * 2.0f,
                                 coreRadius * 2.0f);
            graphics.setColour(nearBlack);
            graphics.fillEllipse(centre.x - 1.15f, centre.y - 1.15f, 2.3f, 2.3f);
        }
        else if (connected)
        {
            graphics.setColour(domainColour);
            graphics.drawEllipse(centre.x - 8.1f, centre.y - 8.1f, 16.2f, 16.2f, 2.0f);
            graphics.fillEllipse(centre.x - 1.8f, centre.y - 1.8f, 3.6f, 3.6f);
        }
        else if (pointerOver)
        {
            graphics.setColour(nearBlack.withAlpha(0.76f));
            graphics.drawEllipse(centre.x - 11.8f, centre.y - 11.8f, 23.6f, 23.6f, 1.15f);
        }
    }

    bool hitTest(int x, int y) override
    {
        return socketCentre().getDistanceFrom({ static_cast<float>(x), static_cast<float>(y) }) <= 16.0f;
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        juce::ignoreUnused(event);
        cableDragStarted = false;
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        const auto screenPosition = editorPositionFromScreen(event);
        const auto relativePosition = event.getEventRelativeTo(&editor).position;
        if (! cableDragStarted && event.getDistanceFromDragStart() >= 4)
        {
            cableDragStarted = true;
            editor.beginPatchDrag(descriptor.id, screenPosition);
        }

        if (cableDragStarted)
            editor.updatePatchDrag(screenPosition, relativePosition);
    }

    void mouseUp(const juce::MouseEvent& event) override
    {
        if (cableDragStarted)
            editor.endPatchDrag(editorPositionFromScreen(event),
                                event.getEventRelativeTo(&editor).position);
        else
            editor.handlePatchJackClick(descriptor.id);

        cableDragStarted = false;
    }

private:
    juce::Point<float> editorPositionFromScreen(const juce::MouseEvent& event) const
    {
        if (editor.getPeer() != nullptr)
            return editor.getLocalPoint(nullptr, event.getScreenPosition()).toFloat();
        return event.getEventRelativeTo(&editor).position;
    }

    PluginEditor& editor;
    const PatchPortDescriptor& descriptor;
    bool cableDragStarted = false;
};

class PluginEditor::CableLayer final : public juce::Component
{
public:
    explicit CableLayer(PluginEditor& editorToUse) : editor(editorToUse)
    {
        setName("Patch cable canvas");
        setInterceptsMouseClicks(true, false);
    }

    void paint(juce::Graphics& graphics) override
    {
        editor.paintPatchCables(graphics);
    }

    bool hitTest(int x, int y) override
    {
        return editor.findCableAt({ static_cast<float>(x), static_cast<float>(y) }).has_value();
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        if (const auto cable = editor.findCableAt(event.position))
        {
            editor.selectPatchSlot(*cable);
            editor.setPatchStatus("Cable " + juce::String(*cable + 1).paddedLeft('0', 2)
                                      + " selected. Double-click or press UNPLUG to remove it.");
            repaint();
        }
    }

    void mouseDoubleClick(const juce::MouseEvent& event) override
    {
        if (const auto cable = editor.findCableAt(event.position))
        {
            editor.selectPatchSlot(*cable);
            editor.removeSelectedPatchCable();
        }
    }

private:
    PluginEditor& editor;
};

PluginEditor::PluginEditor(PluginProcessor& processorToUse)
    : AudioProcessorEditor(&processorToUse), processor(processorToUse)
{
    setLookAndFeel(&designLookAndFeel);
    setOpaque(true);
    setWantsKeyboardFocus(true);
    setResizable(true, true);
    setResizeLimits(1260, 820, 1960, 1260);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio(14.0 / 9.0);

    chassisImage = juce::ImageCache::getFromMemory(BinaryData::manual_chassis_png,
                                                   BinaryData::manual_chassis_pngSize);
    luskiiStickerImage = juce::ImageCache::getFromMemory(BinaryData::luskii_sticker_png,
                                                         BinaryData::luskii_sticker_pngSize);

    subtitleLabel.setText("PATCHABLE POLYSYNTH  /  SIX VOICES", juce::dontSendNotification);
    subtitleLabel.setFont(designLookAndFeel.instrumentFont(
        9.5f, DesignLookAndFeel::TextWeight::medium, 0.035f));
    subtitleLabel.setMinimumHorizontalScale(0.88f);
    subtitleLabel.setColour(juce::Label::textColourId, ivory);
    addAndMakeVisible(subtitleLabel);

    midiStatusLabel.setText("MIDI", juce::dontSendNotification);
    midiStatusLabel.setFont(designLookAndFeel.instrumentFont(
        9.0f, DesignLookAndFeel::TextWeight::medium));
    midiStatusLabel.setColour(juce::Label::textColourId, mutedIvory);
    addAndMakeVisible(midiStatusLabel);

    versionLabel.setText("v0.14.0  /  HANDWIRED EDITION", juce::dontSendNotification);
    versionLabel.setFont(designLookAndFeel.instrumentFont(
        8.5f, DesignLookAndFeel::TextWeight::regular));
    versionLabel.setColour(juce::Label::textColourId, mutedIvory);
    versionLabel.setJustificationType(juce::Justification::right);
    addAndMakeVisible(versionLabel);

    presetBrowser.setName("factoryPresetBrowser");
    presetBrowser.setScrollWheelEnabled(false);
    juce::StringArray presetCategories;
    for (int index = 0; index < PluginProcessor::factoryPresetCount; ++index)
        presetCategories.addIfNotAlreadyThere(processor.getFactoryPresetCategory(index));
    for (const auto& category : presetCategories)
    {
        presetBrowser.addSectionHeading(category.toUpperCase());
        for (int index = 0; index < PluginProcessor::factoryPresetCount; ++index)
            if (processor.getFactoryPresetCategory(index) == category)
                presetBrowser.addItem(juce::String(index + 1).paddedLeft('0', 2)
                                          + "  " + processor.getFactoryPresetName(index),
                                      index + 1);
    }
    const auto initialProgram = juce::jlimit(
        0, PluginProcessor::factoryPresetCount - 1, processor.getCurrentProgram());
    presetBrowser.setSelectedId(initialProgram + 1, juce::dontSendNotification);
    presetBrowser.setTooltip("Factory sound library — "
                             + juce::String(PluginProcessor::factoryPresetCount)
                             + " performance-ready analog patches.");
    presetBrowser.onChange = [this]
    {
        const auto index = presetBrowser.getSelectedId() - 1;
        if (processor.applyFactoryPreset(index))
        {
            updatePresetTag(index);
            presetIsFavourite = false;
            favouritePresetButton.setButtonText("☆ FAVOURITE");
            refreshPatchEditor();
            setPatchStatus("Preset loaded. Drag a socket, or click two glowing-compatible sockets.");
        }
    };
    addAndMakeVisible(presetBrowser);

    updatePresetTag(initialProgram);
    presetTagLabel.setFont(designLookAndFeel.instrumentFont(
        8.5f, DesignLookAndFeel::TextWeight::medium, 0.02f));
    presetTagLabel.setColour(juce::Label::textColourId, cyanPanel);
    addAndMakeVisible(presetTagLabel);

    favouritePresetButton.setButtonText("☆ FAVOURITE");
    favouritePresetButton.setTooltip("Mark this preset as a favourite for this session.");
    favouritePresetButton.onClick = [this]
    {
        presetIsFavourite = ! presetIsFavourite;
        favouritePresetButton.setButtonText(presetIsFavourite ? "★ FAVOURITE" : "☆ FAVOURITE");
    };
    addAndMakeVisible(favouritePresetButton);

    cableDisplayButton.setTooltip("Switch between all cables and the selected cable.");
    cableDisplayButton.onClick = [this]
    {
        cableDisplayMode = (cableDisplayMode + 1) % 2;
        cableDisplayButton.setButtonText(cableDisplayMode == 0 ? "VIEW: ALL" : "VIEW: FOCUS");
        if (cableLayer != nullptr)
            cableLayer->repaint();
    };
    addAndMakeVisible(cableDisplayButton);

    const auto storedMotionLevel = static_cast<int>(processor.getParameters().state.getProperty(
        ui_motion::stateProperty, static_cast<int>(ui_motion::Level::full)));
    motionLevel = ui_motion::sanitizeLevel(storedMotionLevel);
    refreshMotionButton();
    motionButton.setTooltip(
        "Cycle interface motion between Full, Reduced, and Off. This setting is saved with the plug-in state.");
    motionButton.onClick = [this]
    {
        switch (motionLevel)
        {
            case ui_motion::Level::full: setMotionLevel(ui_motion::Level::reduced, true); break;
            case ui_motion::Level::reduced: setMotionLevel(ui_motion::Level::off, true); break;
            case ui_motion::Level::off: setMotionLevel(ui_motion::Level::full, true); break;
        }
    };
    addAndMakeVisible(motionButton);

    for (auto* waveform : { &osc1Waveform, &osc2Waveform })
    {
        waveform->addItem("TRIANGLE", 1);
        waveform->addItem("SAWTOOTH", 2);
        waveform->addItem("PULSE", 3);
        waveform->setTooltip("Oscillator waveform.");
        addAndMakeVisible(*waveform);
    }

    for (const auto [name, id] : std::array { std::pair { "POLY", 1 },
                                               std::pair { "MONO", 2 },
                                               std::pair { "LEGATO", 3 },
                                               std::pair { "UNISON", 4 } })
        playMode.addItem(name, id);
    playMode.setTooltip("Voice allocation mode.");
    addAndMakeVisible(playMode);

    for (const auto [name, id] : std::array { std::pair { "LOW → HIGH", 1 },
                                               std::pair { "HIGH → LOW", 2 },
                                               std::pair { "PARALLEL", 3 } })
        filterRouting.addItem(name, id);
    filterRouting.setTooltip("Dual-filter signal routing.");
    addAndMakeVisible(filterRouting);

    for (const auto [name, id] : std::array { std::pair { "UP", 1 },
                                               std::pair { "DOWN", 2 },
                                               std::pair { "UP / DOWN", 3 },
                                               std::pair { "RANDOM", 4 } })
        arpeggiatorDirection.addItem(name, id);
    arpeggiatorDirection.setTooltip("Arpeggiator direction.");
    addAndMakeVisible(arpeggiatorDirection);

    osc2LowFrequency.setButtonText("LOW FREQ");
    osc2HardSync.setButtonText("HARD SYNC");
    globalLfoSync.setButtonText("TEMPO SYNC");
    auxEnvelopeLoop.setButtonText("LOOP");
    arpeggiatorEnabled.setButtonText("ARPEGGIATOR");
    arpeggiatorLatch.setButtonText("LATCH");
    chorusEnabled.setButtonText("ENS");
    delayEnabled.setButtonText("ECHO");
    delayPingPong.setButtonText("P-P");
    reverbEnabled.setButtonText("VERB");
    patchActive.setButtonText("CONNECTED");

    for (auto* button : { &osc2LowFrequency, &osc2HardSync, &globalLfoSync, &auxEnvelopeLoop,
                          &arpeggiatorEnabled, &arpeggiatorLatch, &chorusEnabled, &delayEnabled,
                          &delayPingPong, &reverbEnabled, &patchActive })
        addAndMakeVisible(*button);

    chorusEnabled.setTooltip("Enable the stereo analog ensemble chorus.");
    delayEnabled.setTooltip("Enable the vintage stereo echo.");
    delayPingPong.setTooltip("Bounce echo repeats between the left and right channels.");
    reverbEnabled.setTooltip("Enable the warm studio reverb.");

    osc1WaveformAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getParameters(), parameter::osc1Waveform, osc1Waveform);
    osc2WaveformAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getParameters(), parameter::osc2Waveform, osc2Waveform);
    playModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getParameters(), parameter::voicePlayMode, playMode);
    filterRoutingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getParameters(), parameter::filterRouting, filterRouting);
    arpeggiatorDirectionAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getParameters(), parameter::arpeggiatorDirection, arpeggiatorDirection);
    osc2LowFrequencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::osc2LowFrequency, osc2LowFrequency);
    osc2HardSyncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::osc2HardSync, osc2HardSync);
    globalLfoSyncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::globalLfoSync, globalLfoSync);
    auxEnvelopeLoopAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::auxEnvelopeLoop, auxEnvelopeLoop);
    arpeggiatorEnabledAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::arpeggiatorEnabled, arpeggiatorEnabled);
    arpeggiatorLatchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::arpeggiatorLatch, arpeggiatorLatch);
    chorusEnabledAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::chorusEnabled, chorusEnabled);
    delayEnabledAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::delayEnabled, delayEnabled);
    delayPingPongAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::delayPingPong, delayPingPong);
    reverbEnabledAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getParameters(), parameter::reverbEnabled, reverbEnabled);

    const auto ensureAudibleMix = [this](const juce::ToggleButton& button,
                                         const char* mixParameter,
                                         float defaultMix)
    {
        if (! button.getToggleState())
            return;

        if (auto* value = processor.getParameters().getRawParameterValue(mixParameter);
            value != nullptr && value->load() <= 0.0001f)
            setPlainParameterValue(processor.getParameters(), mixParameter, defaultMix);
    };
    chorusEnabled.onClick = [this, ensureAudibleMix]
    {
        ensureAudibleMix(chorusEnabled, parameter::chorusMix, 0.25f);
    };
    delayEnabled.onClick = [this, ensureAudibleMix]
    {
        ensureAudibleMix(delayEnabled, parameter::delayMix, 0.24f);
    };
    reverbEnabled.onClick = [this, ensureAudibleMix]
    {
        ensureAudibleMix(reverbEnabled, parameter::reverbMix, 0.22f);
    };

    const auto configurePatchLabel = [this](juce::Label& label, const char* text)
    {
        label.setText(text, juce::dontSendNotification);
        label.setFont(designLookAndFeel.instrumentFont(
            8.0f, DesignLookAndFeel::TextWeight::medium, 0.015f));
        label.setMinimumHorizontalScale(0.86f);
        label.setColour(juce::Label::textColourId, nearBlack);
        addAndMakeVisible(label);
    };
    configurePatchLabel(patchBayLabel, "MODULATION PATCH PANEL");
    configurePatchLabel(patchSourceLabel, "SOURCE");
    configurePatchLabel(patchDestinationLabel, "DESTINATION");
    configurePatchLabel(patchAmountLabel, "DEPTH");
    configurePatchLabel(patchModeLabel, "BEHAVIOUR");

    patchStatusLabel.setText("Drag a socket, or click one then click a glowing partner.",
                             juce::dontSendNotification);
    patchStatusLabel.setFont(designLookAndFeel.instrumentFont(
        9.0f, DesignLookAndFeel::TextWeight::regular));
    patchStatusLabel.setColour(juce::Label::textColourId, nearBlack);
    patchStatusLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(patchStatusLabel);

    for (const auto& port : getPatchPortDescriptors())
    {
        const auto itemId = static_cast<int>(port.id) + 1;
        const auto name = juce::String(port.displayName.data(), port.displayName.size());
        if (port.direction == PatchPortDirection::source)
            patchSource.addItem(name, itemId);
        else
            patchDestination.addItem(name, itemId);
    }
    patchSource.setTooltip("Selected cable source.");
    patchDestination.setTooltip("Selected cable destination.");
    patchMode.setTooltip("Normalled-input behaviour for this route.");
    addAndMakeVisible(patchSource);
    addAndMakeVisible(patchDestination);
    addAndMakeVisible(patchMode);

    patchAmount.setSliderStyle(juce::Slider::LinearHorizontal);
    patchAmount.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 20);
    patchAmount.setTextValueSuffix(" depth");
    patchAmount.setTooltip("Cable depth and polarity. Drag left for negative modulation.");
    patchAmount.onValueChange = [this]
    {
        if (cableLayer != nullptr)
            cableLayer->repaint();
    };
    addAndMakeVisible(patchAmount);

    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
    {
        auto& button = patchSlotButtons[static_cast<size_t>(index)];
        button.setButtonText(juce::String(index + 1).paddedLeft('0', 2));
        button.setClickingTogglesState(false);
        button.setTooltip("Select cable slot " + juce::String(index + 1) + ".");
        button.onClick = [this, index] { selectPatchSlot(index); };
        addAndMakeVisible(button);
    }

    patchUndoButton.setTooltip("Undo the last patch-cable edit.");
    patchRedoButton.setTooltip("Redo the last patch-cable edit.");
    patchUnplugButton.setTooltip("Remove the selected cable.");
    for (auto* button : { &patchUndoButton, &patchRedoButton, &patchUnplugButton })
        addAndMakeVisible(*button);

    patchUndoButton.onClick = [this]
    {
        if (processor.undoLastPatchEdit())
        {
            refreshPatchEditor();
            setPatchStatus("Patch edit undone.");
        }
    };
    patchRedoButton.onClick = [this]
    {
        if (processor.redoLastPatchEdit())
        {
            refreshPatchEditor();
            setPatchStatus("Patch edit restored.");
        }
    };
    patchUnplugButton.onClick = [this] { removeSelectedPatchCable(); };
    patchSource.onChange = [this]
    {
        if (! synchronisingPatchEditor)
        {
            refreshPatchModeChoices(PatchConnectionMode::additive);
            updateSelectedPatchSlot();
        }
    };
    patchDestination.onChange = patchSource.onChange;
    patchMode.onChange = [this] { updateSelectedPatchSlot(); };
    patchActive.onClick = [this] { updateSelectedPatchSlot(); };

    addRotaryControl(parameter::osc1Octave, "OCTAVE", " oct");
    addRotaryControl(parameter::osc1Semitone, "SEMITONE", " st");
    addRotaryControl(parameter::osc1FineCents, "FINE", " ct");
    addRotaryControl(parameter::osc1PulseWidth, "PULSE WIDTH");
    addRotaryControl(parameter::osc1Shape, "SHAPE");
    addRotaryControl(parameter::osc1LevelDb, "LEVEL", " dB");

    addRotaryControl(parameter::osc2Octave, "OCTAVE", " oct");
    addRotaryControl(parameter::osc2Semitone, "SEMITONE", " st");
    addRotaryControl(parameter::osc2FineCents, "FINE", " ct");
    addRotaryControl(parameter::osc2PulseWidth, "PULSE WIDTH");
    addRotaryControl(parameter::osc2LevelDb, "LEVEL", " dB");
    addRotaryControl(parameter::osc2LowFrequencyRateHz, "LFO RATE", " Hz");

    addRotaryControl(parameter::subLevelDb, "SUB", " dB");
    addRotaryControl(parameter::noiseLevelDb, "NOISE", " dB");
    addRotaryControl(parameter::drive, "VOICE DRIVE");
    addRotaryControl(parameter::outputGainDb, "MASTER", " dB");
    addRotaryControl(parameter::voicePanSpread, "PAN SPREAD");
    addRotaryControl(parameter::voiceDriftCents, "DRIFT", " ct");
    addRotaryControl(parameter::voiceGlideSeconds, "GLIDE", " s");
    addRotaryControl(parameter::voiceLfoRateHz, "VOICE RATE", " Hz");
    addRotaryControl(parameter::voiceLfoPitchSemitones, "VOICE PITCH", " st");
    addRotaryControl(parameter::voiceLfoFilterAmount, "VOICE FILTER");
    addRotaryControl(parameter::globalLfoRateHz, "GLOBAL RATE", " Hz");
    addRotaryControl(parameter::globalLfoPitchSemitones, "GLOBAL PITCH", " st");
    addRotaryControl(parameter::globalLfoFilterAmount, "GLOBAL FILTER");

    addRotaryControl(parameter::chorusMix, "ENS MIX");
    addRotaryControl(parameter::chorusRateHz, "ENS RATE", " Hz");
    addRotaryControl(parameter::chorusDepth, "ENS DEPTH");
    addRotaryControl(parameter::delayMix, "ECHO MIX");
    addRotaryControl(parameter::delayTimeSeconds, "ECHO TIME", " s");
    addRotaryControl(parameter::delayFeedback, "FEEDBACK");
    addRotaryControl(parameter::delayTone, "ECHO TONE");
    addRotaryControl(parameter::reverbMix, "VERB MIX");
    addRotaryControl(parameter::reverbTime, "VERB TIME");
    addRotaryControl(parameter::reverbTone, "VERB TONE");
    addRotaryControl(parameter::outputDrive, "BUS DRIVE");
    addRotaryControl(parameter::outputCeilingDb, "CEILING", " dB");

    addRotaryControl(parameter::filterCutoffHz, "LOW PASS", " Hz");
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
    addRotaryControl(parameter::auxEnvelopeAttackSeconds, "ATTACK", " s");
    addRotaryControl(parameter::auxEnvelopeDecaySeconds, "DECAY", " s");
    addRotaryControl(parameter::auxEnvelopePitchSemitones, "PITCH", " st");
    addRotaryControl(parameter::auxEnvelopeFilterAmount, "FILTER");

    addRotaryControl(parameter::polyModOscillator2PitchSemitones, "OSC 2 PITCH", " st");
    addRotaryControl(parameter::polyModOscillator2PulseWidth, "OSC 2 PULSE");
    addRotaryControl(parameter::polyModOscillator2Shape, "OSC 2 SHAPE");
    addRotaryControl(parameter::polyModOscillator2LowPassAmount, "OSC 2 LP");
    addRotaryControl(parameter::polyModOscillator2HighPassAmount, "OSC 2 HP");
    addRotaryControl(parameter::polyModFilterEnvelopePitchSemitones, "ENV PITCH", " st");
    addRotaryControl(parameter::polyModFilterEnvelopePulseWidth, "ENV PULSE");
    addRotaryControl(parameter::polyModFilterEnvelopeShape, "ENV SHAPE");
    addRotaryControl(parameter::polyModFilterEnvelopeLowPassAmount, "ENV LP");
    addRotaryControl(parameter::polyModFilterEnvelopeHighPassAmount, "ENV HP");

    addRotaryControl(parameter::arpeggiatorOctaves, "OCTAVES");
    addRotaryControl(parameter::arpeggiatorGate, "GATE");
    addRotaryControl(parameter::arpeggiatorSwing, "SWING");

    for (const auto& control : controls)
        control->label.setColour(juce::Label::textColourId, nearBlack);

    for (auto* button : { &osc2LowFrequency, &osc2HardSync, &globalLfoSync, &auxEnvelopeLoop,
                          &chorusEnabled, &delayEnabled, &delayPingPong, &reverbEnabled,
                          &arpeggiatorEnabled, &arpeggiatorLatch, &patchActive })
        button->setColour(juce::ToggleButton::textColourId, nearBlack);

    cableLayer = std::make_unique<CableLayer>(*this);
    addAndMakeVisible(*cableLayer);

    for (const auto& descriptor : getPatchPortDescriptors())
    {
        const auto index = static_cast<size_t>(descriptor.id);
        patchJacks[index] = std::make_unique<PatchJackComponent>(*this, descriptor);
        addAndMakeVisible(*patchJacks[index]);
    }

    for (const auto& control : controls)
        registerMotionComponent(control->slider);
    for (auto* button : { &osc2LowFrequency, &osc2HardSync, &globalLfoSync, &auxEnvelopeLoop,
                          &arpeggiatorEnabled, &arpeggiatorLatch, &chorusEnabled, &delayEnabled,
                          &delayPingPong, &reverbEnabled, &patchActive })
        registerMotionComponent(*button);
    for (auto* button : { &patchUndoButton, &patchRedoButton, &patchUnplugButton,
                          &favouritePresetButton, &cableDisplayButton, &motionButton })
        registerMotionComponent(*button);
    for (auto& button : patchSlotButtons)
        registerMotionComponent(button);

    refreshPatchEditor();
    lastPatchSignature = calculatePatchSignature();
    setSize(1400, 900);
    lastAnimationTimeMs = juce::Time::getMillisecondCounterHiRes();
    startTimerHz(30);
}

PluginEditor::~PluginEditor()
{
    setLookAndFeel(nullptr);
}

void PluginEditor::paint(juce::Graphics& graphics)
{
    if (chassisImage.isValid())
        graphics.drawImage(chassisImage,
                           getLocalBounds().toFloat(),
                           juce::RectanglePlacement::stretchToFit);
    else
        graphics.fillAll(warmPaper);

    graphics.setColour(warmPaper.withAlpha(0.08f));
    graphics.fillAll();

    const auto frameX = juce::jmax(42, juce::roundToInt(getWidth() * 0.041f));
    const auto frameY = juce::jmax(32, juce::roundToInt(getHeight() * 0.040f));
    auto content = getLocalBounds().reduced(frameX, frameY);

    // A single fine enclosure line replaces the previous wood/metal rendering.
    graphics.setColour(nearBlack);
    graphics.drawRoundedRectangle(content.toFloat().expanded(8.0f), 3.0f, 1.4f);

    auto header = content.removeFromTop(70);
    graphics.setColour(nearBlack);
    graphics.fillRoundedRectangle(header.toFloat(), 2.0f);
    graphics.setColour(cyanPanel);
    graphics.fillRect(header.withTop(header.getBottom() - 5));

    const auto compact = getWidth() <= 1320;
    auto identity = header.removeFromLeft(compact ? 270 : 300).reduced(17, 6);
    graphics.setColour(ivory);
    graphics.setFont(designLookAndFeel.instrumentFont(
        28.0f, DesignLookAndFeel::TextWeight::semiBold, -0.01f));
    graphics.drawText("GRAND P2",
                      identity.removeFromTop(35),
                      juce::Justification::centredLeft,
                      false);
    graphics.setColour(cyanPanel);
    graphics.setFont(designLookAndFeel.instrumentFont(
        8.8f, DesignLookAndFeel::TextWeight::medium, 0.035f));
    graphics.drawText("SEMI-MODULAR ANALOG POLYSYNTH",
                      identity,
                      juce::Justification::centredLeft,
                      false);

    for (size_t index = 0; index < moduleBounds.size(); ++index)
        drawModule(graphics, moduleBounds[index], moduleNames[index], moduleFaces[index]);

    if (! patchBayBounds.isEmpty())
    {
        graphics.setColour(ivory);
        graphics.fillRoundedRectangle(patchBayBounds.toFloat(), 2.0f);
        graphics.setColour(nearBlack);
        graphics.drawRoundedRectangle(patchBayBounds.toFloat().reduced(0.5f), 2.0f, 1.3f);

        auto headerLine = patchBayBounds.reduced(10);
        headerLine.setHeight(27);
        graphics.setColour(nearBlack.withAlpha(0.48f));
        graphics.drawLine(static_cast<float>(headerLine.getX()),
                          static_cast<float>(headerLine.getBottom()),
                          static_cast<float>(headerLine.getRight()),
                          static_cast<float>(headerLine.getBottom()),
                          1.0f);

        if (! patchCanvasBounds.isEmpty())
        {
            graphics.setColour(warmPaper.brighter(0.025f));
            graphics.fillRoundedRectangle(patchCanvasBounds.toFloat(), 1.5f);
            graphics.setColour(nearBlack.withAlpha(0.72f));
            graphics.drawRoundedRectangle(patchCanvasBounds.toFloat(), 1.5f, 1.0f);

            const auto dividerY = static_cast<float>(patchCanvasBounds.getY() + 55);
            graphics.setColour(nearBlack.withAlpha(0.18f));
            graphics.drawLine(static_cast<float>(patchCanvasBounds.getX() + 6),
                              dividerY,
                              static_cast<float>(patchCanvasBounds.getRight() - 6),
                              dividerY,
                              1.0f);

            graphics.setFont(designLookAndFeel.instrumentFont(
                8.0f, DesignLookAndFeel::TextWeight::medium, 0.015f));
            graphics.setColour(nearBlack.withAlpha(0.82f));
            graphics.drawText("SIGNAL SOURCES",
                              patchCanvasBounds.withHeight(14),
                              juce::Justification::centredLeft);
            graphics.drawText("MODULATION DESTINATIONS",
                              patchCanvasBounds.withTop(patchCanvasBounds.getY() + 55).withHeight(14),
                              juce::Justification::centredLeft);
        }
    }

    graphics.setColour(nearBlack);
    graphics.fillEllipse(juce::Rectangle<float> { static_cast<float>(frameX),
                                                  static_cast<float>(getHeight() - frameY + 8),
                                                  10.0f,
                                                  10.0f });
    if (motionLevel != ui_motion::Level::off && midiActivity > 0.001f)
    {
        const auto glowBounds = juce::Rectangle<float> { static_cast<float>(frameX - 3),
                                                         static_cast<float>(getHeight() - frameY + 5),
                                                         16.0f,
                                                         16.0f };
        graphics.setColour(juce::Colour { 0xff42ad66 }.withAlpha(0.16f * midiActivity));
        graphics.fillEllipse(glowBounds);
    }
    graphics.setColour(juce::Colour { 0xff42ad66 }.withAlpha(0.18f + 0.82f * midiActivity));
    graphics.fillEllipse(juce::Rectangle<float> { static_cast<float>(frameX + 2),
                                                  static_cast<float>(getHeight() - frameY + 10),
                                                  6.0f,
                                                  6.0f });

    const auto meterBounds = juce::Rectangle<float> { static_cast<float>(getWidth() - frameX - 118),
                                                       static_cast<float>(getHeight() - frameY + 8),
                                                       106.0f,
                                                       8.0f };
    graphics.setColour(ivory);
    graphics.fillRoundedRectangle(meterBounds, 4.0f);
    graphics.setColour(nearBlack);
    graphics.drawRoundedRectangle(meterBounds, 4.0f, 1.0f);
    const auto meterWidth = meterBounds.getWidth()
                            * juce::jlimit(0.0f, 1.0f, displayedOutputPeak);
    if (meterWidth > 0.0f)
    {
        graphics.setColour(displayedOutputPeak > 0.92f ? warningRed
                                                        : greenPanel.darker(0.12f));
        graphics.fillRoundedRectangle(meterBounds.reduced(1.0f).withWidth(
                                          juce::jmax(1.0f, meterWidth - 2.0f)),
                                      3.0f);
    }
    if (motionLevel != ui_motion::Level::off && heldOutputPeak > 0.01f)
    {
        const auto markerX = meterBounds.getX()
                             + juce::jlimit(0.0f, 1.0f, heldOutputPeak)
                                   * meterBounds.getWidth();
        graphics.setColour(heldOutputPeak > 0.92f ? warningRed : nearBlack.withAlpha(0.72f));
        graphics.drawVerticalLine(juce::roundToInt(markerX),
                                  meterBounds.getY() + 1.0f,
                                  meterBounds.getBottom() - 1.0f);
    }

    if (luskiiStickerImage.isValid())
    {
        juce::Graphics::ScopedSaveState stickerState(graphics);
        const auto centre = juce::Point<float> {
            static_cast<float>(getWidth()) - static_cast<float>(frameX) * 0.49f,
            static_cast<float>(content.getBottom() - 86)
        };
        const auto stickerBounds = juce::Rectangle<float> { 98.0f, 34.0f }.withCentre(centre);
        graphics.setOpacity(0.96f);
        graphics.addTransform(juce::AffineTransform::rotation(
            -juce::MathConstants<float>::halfPi - juce::degreesToRadians(2.5f),
            centre.x,
            centre.y));
        graphics.drawImage(luskiiStickerImage,
                           stickerBounds,
                           juce::RectanglePlacement::stretchToFit);
    }
}

void PluginEditor::drawModule(juce::Graphics& graphics,
                              juce::Rectangle<int> bounds,
                              juce::StringRef title,
                              juce::Colour faceColour) const
{
    if (bounds.isEmpty())
        return;

    graphics.setColour(faceColour);
    graphics.fillRoundedRectangle(bounds.toFloat(), 1.8f);
    const auto titleText = juce::String(title);
    if (titleText == "ANALOG EFFECTS")
    {
        auto effectsHeader = bounds.reduced(1);
        effectsHeader.setHeight(23);
        graphics.setColour(coralPanel);
        graphics.fillRect(effectsHeader);
    }
    graphics.setColour(nearBlack);
    graphics.drawRoundedRectangle(bounds.toFloat().reduced(0.5f), 1.8f, 1.25f);
    graphics.setColour(nearBlack.withAlpha(0.50f));
    graphics.drawLine(static_cast<float>(bounds.getX() + 6),
                      static_cast<float>(bounds.getY() + 24),
                      static_cast<float>(bounds.getRight() - 6),
                      static_cast<float>(bounds.getY() + 24),
                      1.0f);

    graphics.setColour(nearBlack);
    graphics.setFont(designLookAndFeel.instrumentFont(
        9.8f, DesignLookAndFeel::TextWeight::semiBold, 0.035f));
    graphics.drawText(titleText,
                      bounds.withTrimmedLeft(7).withTrimmedRight(7).withHeight(24),
                      juce::Justification::centred,
                      true);
}

void PluginEditor::resized()
{
    if (controls.size() != 68)
        return;

    const auto frameX = juce::jmax(42, juce::roundToInt(getWidth() * 0.041f));
    const auto frameY = juce::jmax(32, juce::roundToInt(getHeight() * 0.040f));
    auto content = getLocalBounds().reduced(frameX, frameY);
    auto header = content.removeFromTop(70);
    auto footer = content.removeFromBottom(20);
    patchBayBounds = content.removeFromBottom(juce::jlimit(214, 250, getHeight() / 3 - 58));
    content.removeFromBottom(10);

    const auto gap = juce::jlimit(4, 7, getWidth() / 220);
    const auto rowHeight = (content.getHeight() - gap) / 2;
    const std::array<std::array<float, 5>, 2> rowWeights {
        std::array<float, 5> { 0.95f, 0.95f, 1.50f, 1.00f, 1.40f },
        std::array<float, 5> { 1.05f, 1.05f, 1.00f, 1.85f, 0.95f }
    };
    for (int row = 0; row < 2; ++row)
    {
        const auto& weights = rowWeights[static_cast<size_t>(row)];
        auto totalWeight = 0.0f;
        for (const auto weight : weights)
            totalWeight += weight;

        const auto availableWidth = content.getWidth() - gap * 4;
        auto x = content.getX();
        for (int column = 0; column < 5; ++column)
        {
            const auto width = column == 4
                                   ? content.getRight() - x
                                   : juce::roundToInt(static_cast<float>(availableWidth)
                                                      * weights[static_cast<size_t>(column)]
                                                      / totalWeight);
            const auto index = row * 5 + column;
            moduleBounds[static_cast<size_t>(index)] = {
                x,
                content.getY() + row * (rowHeight + gap),
                width,
                rowHeight
            };
            x += width + gap;
        }
    }

    const auto compact = getWidth() <= 1320;
    header.removeFromLeft(compact ? 280 : 310);
    auto headerLeft = header.removeFromLeft(compact ? 190 : 220);
    subtitleLabel.setBounds(headerLeft.removeFromTop(28).withTrimmedLeft(4));
    presetTagLabel.setBounds(headerLeft.removeFromTop(20).withTrimmedLeft(4));
    auto headerRight = header.removeFromRight(juce::jmin(compact ? 500 : 520, header.getWidth()));
    auto presetRow = headerRight.removeFromTop(31);
    playMode.setBounds(presetRow.removeFromRight(104));
    presetRow.removeFromRight(7);
    favouritePresetButton.setBounds(presetRow.removeFromRight(104));
    presetRow.removeFromRight(7);
    presetBrowser.setBounds(presetRow);
    auto browserCaption = headerRight.removeFromTop(20);
    juce::ignoreUnused(browserCaption);

    midiStatusLabel.setBounds(frameX + 15, footer.getY(), 48, footer.getHeight());
    versionLabel.setBounds(footer.withTrimmedLeft(90).withTrimmedRight(132));

    auto osc1Bounds = moduleBounds[0].reduced(8);
    osc1Bounds.removeFromTop(25);
    osc1Waveform.setBounds(osc1Bounds.removeFromTop(25));
    osc1Bounds.removeFromTop(3);
    layoutModule(osc1Bounds, 0, 6, 3);

    auto osc2Bounds = moduleBounds[1].reduced(8);
    osc2Bounds.removeFromTop(25);
    osc2Waveform.setBounds(osc2Bounds.removeFromTop(23));
    osc2Bounds.removeFromTop(2);
    auto osc2Toggles = osc2Bounds.removeFromTop(20);
    const auto osc2ToggleWidth = (osc2Toggles.getWidth() - 4) / 2;
    osc2LowFrequency.setBounds(osc2Toggles.removeFromLeft(osc2ToggleWidth));
    osc2Toggles.removeFromLeft(4);
    osc2HardSync.setBounds(osc2Toggles);
    osc2Bounds.removeFromTop(2);
    layoutModule(osc2Bounds, 6, 6, 3);

    auto voiceBounds = moduleBounds[2].reduced(8);
    voiceBounds.removeFromTop(25);
    globalLfoSync.setBounds(voiceBounds.removeFromTop(20).removeFromLeft(112));
    voiceBounds.removeFromTop(2);
    layoutModule(voiceBounds, 12, 13, 5);

    auto filterBounds = moduleBounds[3].reduced(8);
    filterBounds.removeFromTop(25);
    filterRouting.setBounds(filterBounds.removeFromTop(25));
    filterBounds.removeFromTop(3);
    layoutModule(filterBounds, 37, 6, 3);

    auto effectsBounds = moduleBounds[4].reduced(8);
    effectsBounds.removeFromTop(25);
    auto effectsToggles = effectsBounds.removeFromTop(20);
    const auto effectToggleWidth = effectsToggles.getWidth() / 4;
    chorusEnabled.setBounds(effectsToggles.removeFromLeft(effectToggleWidth));
    delayEnabled.setBounds(effectsToggles.removeFromLeft(effectToggleWidth));
    delayPingPong.setBounds(effectsToggles.removeFromLeft(effectToggleWidth));
    reverbEnabled.setBounds(effectsToggles);
    effectsBounds.removeFromTop(2);
    layoutModule(effectsBounds, 25, 12, 4);

    layoutModule(moduleBounds[5].reduced(8).withTrimmedTop(25), 43, 4, 4);
    layoutModule(moduleBounds[6].reduced(8).withTrimmedTop(25), 47, 4, 4);

    auto auxBounds = moduleBounds[7].reduced(8);
    auxBounds.removeFromTop(25);
    auxEnvelopeLoop.setBounds(auxBounds.removeFromTop(20).removeFromLeft(78));
    auxBounds.removeFromTop(2);
    layoutModule(auxBounds, 51, 4, 4);

    layoutModule(moduleBounds[8].reduced(8).withTrimmedTop(25), 55, 10, 5);

    auto arpBounds = moduleBounds[9].reduced(8);
    arpBounds.removeFromTop(25);
    auto arpToggles = arpBounds.removeFromTop(20);
    arpeggiatorEnabled.setBounds(arpToggles.removeFromLeft(arpToggles.getWidth() * 2 / 3));
    arpeggiatorLatch.setBounds(arpToggles);
    arpBounds.removeFromTop(3);
    arpeggiatorDirection.setBounds(arpBounds.removeFromTop(25));
    arpBounds.removeFromTop(4);
    layoutModule(arpBounds, 65, 3, 3);

    layoutPatchBay(patchBayBounds);
    if (cableLayer != nullptr)
    {
        cableLayer->setBounds(getLocalBounds());
        cableLayer->toFront(false);
    }
    for (auto& jack : patchJacks)
        if (jack != nullptr)
            jack->toFront(false);
}

void PluginEditor::layoutPatchBay(juce::Rectangle<int> bounds)
{
    auto inner = bounds.reduced(10);
    auto header = inner.removeFromTop(26);
    patchBayLabel.setBounds(header.removeFromLeft(170));
    cableDisplayButton.setBounds(header.removeFromRight(92).reduced(0, 2));
    header.removeFromRight(5);
    motionButton.setBounds(header.removeFromRight(106).reduced(0, 2));
    header.removeFromRight(7);
    patchStatusLabel.setBounds(header);
    inner.removeFromTop(5);

    auto slots = inner.removeFromLeft(142);
    slots.removeFromTop(4);
    const auto slotWidth = slots.getWidth() / 4;
    const auto slotHeight = slots.getHeight() / 4;
    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
    {
        const auto column = index % 4;
        const auto row = index / 4;
        patchSlotButtons[static_cast<size_t>(index)].setBounds(
            slots.getX() + column * slotWidth + 2,
            slots.getY() + row * slotHeight + 2,
            slotWidth - 4,
            slotHeight - 4);
    }

    inner.removeFromLeft(9);
    auto inspector = inner.removeFromRight(352);
    inner.removeFromRight(9);
    patchCanvasBounds = inner;
    layoutPatchJacks(patchCanvasBounds);

    const auto labelWidth = 74;
    auto sourceRow = inspector.removeFromTop(27);
    patchSourceLabel.setBounds(sourceRow.removeFromLeft(labelWidth));
    patchSource.setBounds(sourceRow);
    inspector.removeFromTop(3);
    auto destinationRow = inspector.removeFromTop(27);
    patchDestinationLabel.setBounds(destinationRow.removeFromLeft(labelWidth));
    patchDestination.setBounds(destinationRow);
    inspector.removeFromTop(3);
    auto modeRow = inspector.removeFromTop(25);
    patchModeLabel.setBounds(modeRow.removeFromLeft(labelWidth));
    patchMode.setBounds(modeRow.removeFromLeft(145));
    modeRow.removeFromLeft(6);
    patchActive.setBounds(modeRow);
    inspector.removeFromTop(3);
    auto amountRow = inspector.removeFromTop(27);
    patchAmountLabel.setBounds(amountRow.removeFromLeft(labelWidth));
    patchAmount.setBounds(amountRow);
    inspector.removeFromTop(5);
    auto actionRow = inspector.removeFromTop(26);
    const auto actionWidth = (actionRow.getWidth() - 8) / 3;
    patchUndoButton.setBounds(actionRow.removeFromLeft(actionWidth));
    actionRow.removeFromLeft(4);
    patchRedoButton.setBounds(actionRow.removeFromLeft(actionWidth));
    actionRow.removeFromLeft(4);
    patchUnplugButton.setBounds(actionRow);
}

void PluginEditor::layoutPatchJacks(juce::Rectangle<int> canvasBounds)
{
    patchJackBounds.fill({});
    std::vector<const PatchPortDescriptor*> sources;
    std::vector<const PatchPortDescriptor*> destinations;
    for (const auto& descriptor : getPatchPortDescriptors())
        (descriptor.direction == PatchPortDirection::source ? sources : destinations).push_back(&descriptor);

    const auto sourceY = canvasBounds.getY() + 13;
    const auto sourceHeight = 39;
    const auto sourceCellWidth = canvasBounds.getWidth() / static_cast<int>(sources.size());
    for (size_t index = 0; index < sources.size(); ++index)
    {
        const auto id = sources[index]->id;
        const auto bounds = juce::Rectangle<int> {
            canvasBounds.getX() + static_cast<int>(index) * sourceCellWidth,
            sourceY,
            sourceCellWidth,
            sourceHeight
        };
        patchJacks[static_cast<size_t>(id)]->setBounds(bounds);
        const auto centre = patchJacks[static_cast<size_t>(id)]->socketCentre()
                                + bounds.getPosition().toFloat();
        patchJackBounds[static_cast<size_t>(id)] = { centre.x - 12.0f, centre.y - 12.0f, 24.0f, 24.0f };
    }

    constexpr auto destinationColumns = 11;
    const auto destinationCellWidth = canvasBounds.getWidth() / destinationColumns;
    for (size_t index = 0; index < destinations.size(); ++index)
    {
        const auto row = static_cast<int>(index) / destinationColumns;
        const auto column = static_cast<int>(index) % destinationColumns;
        const auto id = destinations[index]->id;
        const auto bounds = juce::Rectangle<int> {
            canvasBounds.getX() + column * destinationCellWidth,
            canvasBounds.getY() + 62 + row * 47,
            destinationCellWidth,
            39
        };
        patchJacks[static_cast<size_t>(id)]->setBounds(bounds);
        const auto centre = patchJacks[static_cast<size_t>(id)]->socketCentre()
                                + bounds.getPosition().toFloat();
        patchJackBounds[static_cast<size_t>(id)] = { centre.x - 12.0f, centre.y - 12.0f, 24.0f, 24.0f };
    }
}

void PluginEditor::layoutModule(juce::Rectangle<int> bounds,
                                int firstControl,
                                int controlCount,
                                int columns)
{
    if (controlCount <= 0 || bounds.isEmpty())
        return;

    if (columns <= 0)
        columns = controlCount > 8 ? 4 : (controlCount > 4 ? 3 : controlCount);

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
                                           cellHeight }
                        .reduced(2, 1);
        auto& control = *controls[static_cast<size_t>(firstControl + controlIndex)];
        control.label.setBounds(cell.removeFromTop(12));
        control.slider.setBounds(cell);
    }
}

void PluginEditor::updatePresetTag(int programIndex)
{
    if (programIndex < 0 || programIndex >= PluginProcessor::factoryPresetCount)
        return;
    presetTagLabel.setText(processor.getFactoryPresetCategory(programIndex).toUpperCase()
                               + "  /  PROGRAM " + juce::String(programIndex + 1)
                               + " OF " + juce::String(PluginProcessor::factoryPresetCount),
                           juce::dontSendNotification);
}

void PluginEditor::addRotaryControl(const char* parameterId,
                                    const char* label,
                                    const char* suffix)
{
    auto control = std::make_unique<RotaryControl>();
    control->label.setText(label, juce::dontSendNotification);
    control->label.setFont(designLookAndFeel.instrumentFont(
        8.4f, DesignLookAndFeel::TextWeight::medium, 0.01f));
    control->label.setMinimumHorizontalScale(0.82f);
    control->label.setColour(juce::Label::textColourId, nearBlack);
    control->label.setJustificationType(juce::Justification::centred);
    control->label.setInterceptsMouseClicks(false, false);

    const juce::String parameterName(parameterId);
    const juce::String displayName(label);
    const juce::String valueSuffix(suffix);
    control->slider.setName(displayName);
    if (parameterName.containsIgnoreCase("attack")
        || parameterName.containsIgnoreCase("decay")
        || parameterName.containsIgnoreCase("sustain")
        || parameterName.containsIgnoreCase("release"))
    {
        control->slider.setSliderStyle(juce::Slider::LinearVertical);
    }
    else
    {
        control->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    }

    auto decimalPlaces = 3;
    if (displayName.containsIgnoreCase("octave")
        || displayName.containsIgnoreCase("semitone"))
        decimalPlaces = 0;
    else if (valueSuffix.containsIgnoreCase("db")
             || valueSuffix.containsIgnoreCase("ct"))
        decimalPlaces = 1;
    else if (valueSuffix.containsIgnoreCase("hz"))
        decimalPlaces = displayName.containsIgnoreCase("pass") ? 0 : 2;
    else if (valueSuffix.containsIgnoreCase(" s"))
        decimalPlaces = 3;

    control->slider.setNumDecimalPlacesToDisplay(decimalPlaces);
    control->slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 12);
    control->slider.setTextValueSuffix(suffix);
    control->slider.setTooltip(juce::String(label) + " — drag vertically; double-click to reset.");
    control->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getParameters(), parameterId, control->slider);
    control->slider.textFromValueFunction = [decimalPlaces](double value)
    {
        return juce::String(value, decimalPlaces);
    };
    control->slider.valueFromTextFunction = [](const juce::String& text)
    {
        return text.getDoubleValue();
    };
    control->slider.updateText();
    addAndMakeVisible(control->label);
    addAndMakeVisible(control->slider);
    controls.push_back(std::move(control));
}

void PluginEditor::handlePatchJackClick(PatchPortId port)
{
    if (! armedPatchPort.has_value())
    {
        armedPatchPort = port;
        const auto* descriptor = findPatchPort(port);
        const auto partner = descriptor != nullptr
                                 && descriptor->direction == PatchPortDirection::destination
                               ? "source" : "destination";
        setPatchStatus(shortPatchPortName(port) + " armed — click a glowing " + partner
                           + " socket, or click this socket again to cancel.");
        refreshPatchVisuals();
        return;
    }

    const auto first = *armedPatchPort;
    if (first == port)
    {
        armedPatchPort.reset();
        setPatchStatus("Cable selection cancelled. Click or drag any socket to begin.");
        refreshPatchVisuals();
        return;
    }

    const auto* firstDescriptor = findPatchPort(first);
    const auto* secondDescriptor = findPatchPort(port);
    if (firstDescriptor != nullptr && secondDescriptor != nullptr
        && firstDescriptor->direction == secondDescriptor->direction)
    {
        armedPatchPort = port;
        const auto partner = secondDescriptor->direction == PatchPortDirection::source
                               ? "destination" : "source";
        setPatchStatus(shortPatchPortName(port) + " armed instead — click a glowing " + partner
                           + " socket, or click again to cancel.");
        refreshPatchVisuals();
        return;
    }

    auto validity = validatePatchConnection(first, port);
    if (validity != PatchConnectionValidity::valid)
    {
        const auto reversedValidity = validatePatchConnection(port, first);
        if (reversedValidity == PatchConnectionValidity::valid
            || validity == PatchConnectionValidity::wrongDirection)
            validity = reversedValidity;
    }

    if (validity != PatchConnectionValidity::valid)
    {
        setPatchStatus(patchValidityMessage(validity) + " " + shortPatchPortName(first)
                           + " remains armed; choose a glowing socket.",
                       true);
        refreshPatchVisuals();
        return;
    }

    armedPatchPort.reset();
    if (! createPatchCable(first, port))
        armedPatchPort = first;
    refreshPatchVisuals();
}

void PluginEditor::beginPatchDrag(PatchPortId port, juce::Point<float> editorPosition)
{
    armedPatchPort.reset();
    draggedPatchPort = port;
    hoveredPatchPort.reset();
    dragPosition = editorPosition;
    setPatchStatus("Dragging " + shortPatchPortName(port)
                       + " — release on a glowing compatible socket.");
    refreshPatchVisuals();
}

void PluginEditor::updatePatchDrag(juce::Point<float> editorPosition,
                                   juce::Point<float> fallbackEditorPosition)
{
    if (! draggedPatchPort.has_value())
        return;

    dragPosition = editorPosition;
    const auto primaryTarget = findPatchJack(editorPosition, 12.0f);
    const auto fallbackTarget = findPatchJack(fallbackEditorPosition, 12.0f);
    hoveredPatchPort = primaryTarget;
    if ((! hoveredPatchPort.has_value() || ! isValidPatchTarget(*hoveredPatchPort))
        && fallbackTarget.has_value()
        && isValidPatchTarget(*fallbackTarget))
    {
        hoveredPatchPort = fallbackTarget;
        dragPosition = fallbackEditorPosition;
    }
    if (hoveredPatchPort == draggedPatchPort)
        hoveredPatchPort.reset();
    for (auto& jack : patchJacks)
        jack->repaint();
    cableLayer->repaint();
}

void PluginEditor::endPatchDrag(juce::Point<float> editorPosition,
                                juce::Point<float> fallbackEditorPosition)
{
    if (! draggedPatchPort.has_value())
        return;

    const auto first = *draggedPatchPort;
    auto target = findPatchJack(editorPosition, 16.0f);
    const auto fallbackTarget = findPatchJack(fallbackEditorPosition, 16.0f);
    if ((! target.has_value() || ! isValidPatchTarget(*target))
        && fallbackTarget.has_value()
        && isValidPatchTarget(*fallbackTarget))
        target = fallbackTarget;

    if (target.has_value() && *target != first)
        createPatchCable(first, *target);
    else
        setPatchStatus("No compatible socket detected. Cable cancelled; try a glowing socket.");

    draggedPatchPort.reset();
    hoveredPatchPort.reset();
    refreshPatchVisuals();
}

std::optional<PatchPortId> PluginEditor::findPatchJack(juce::Point<float> editorPosition,
                                                       float expansion) const
{
    std::optional<PatchPortId> nearest;
    auto nearestDistance = std::numeric_limits<float>::max();
    for (size_t index = 0; index < patchJackBounds.size(); ++index)
    {
        const auto bounds = patchJackBounds[index].expanded(expansion);
        if (! bounds.contains(editorPosition))
            continue;
        const auto distance = bounds.getCentre().getDistanceFrom(editorPosition);
        if (distance < nearestDistance)
        {
            nearest = static_cast<PatchPortId>(index);
            nearestDistance = distance;
        }
    }
    return nearest;
}

juce::Path PluginEditor::getCablePath(int slotIndex) const
{
    if (slotIndex < 0 || slotIndex >= PatchSlotBank::maximumSlots)
        return {};
    const auto slot = processor.getPatchSlot(slotIndex);
    if (! slot.active)
        return {};
    return getCablePath(slot, slotIndex, 0.0f, 0.0f);
}

juce::Path PluginEditor::getCableRenderPath(int slotIndex) const
{
    if (slotIndex < 0 || slotIndex >= PatchSlotBank::maximumSlots)
        return {};
    const auto slot = processor.getPatchSlot(slotIndex);
    if (! slot.active)
        return {};

    const auto sample = ui_motion::sampleCable(slotIndex, animationSeconds, motionLevel);
    const auto life = cableSettleLife[static_cast<size_t>(slotIndex)];
    const auto progress = 1.0f - life;
    const auto transientEnabled = motionLevel != ui_motion::Level::off && life > 0.0f;
    const auto settleWave = transientEnabled
                                ? std::sin(progress * juce::MathConstants<float>::twoPi * 1.35f)
                                      * life
                                : 0.0f;
    return getCablePath(slot,
                        slotIndex,
                        sample.weaveOffset + settleWave * 2.2f,
                        sample.sagOffset + settleWave * 4.2f);
}

juce::Path PluginEditor::getCablePath(const PatchSlot& slot,
                                      int slotIndex,
                                      float weaveOffset,
                                      float sagOffset) const
{
    juce::Path path;
    const auto sourceIndex = static_cast<size_t>(slot.source);
    const auto destinationIndex = static_cast<size_t>(slot.destination);
    if (sourceIndex >= patchJackBounds.size() || destinationIndex >= patchJackBounds.size())
        return path;

    const auto start = patchJackBounds[sourceIndex].getCentre();
    const auto end = patchJackBounds[destinationIndex].getCentre();
    const auto verticalDistance = juce::jmax(34.0f, std::abs(end.y - start.y) * 0.58f)
                                  + sagOffset;
    const auto weave = static_cast<float>((slotIndex % 5) - 2) * 5.0f + weaveOffset;
    path.startNewSubPath(start);
    path.cubicTo(start.translated(weave, verticalDistance),
                 end.translated(-weave, -verticalDistance),
                 end);
    return path;
}

juce::Path PluginEditor::getDragCablePath() const
{
    juce::Path path;
    if (! draggedPatchPort.has_value())
        return path;
    const auto index = static_cast<size_t>(*draggedPatchPort);
    if (index >= patchJackBounds.size())
        return path;
    const auto start = patchJackBounds[index].getCentre();
    const auto vertical = juce::jmax(30.0f, std::abs(dragPosition.y - start.y) * 0.55f);
    path.startNewSubPath(start);
    const auto flex = motionLevel == ui_motion::Level::full
                          ? std::sin(static_cast<float>(animationSeconds) * 3.1f) * 1.1f
                          : 0.0f;
    path.cubicTo(start.translated(flex, vertical),
                 dragPosition.translated(-flex, -vertical),
                 dragPosition);
    return path;
}

void PluginEditor::paintPatchCables(juce::Graphics& graphics) const
{
    if (patchCanvasBounds.isEmpty())
        return;
    graphics.saveState();
    graphics.reduceClipRegion(patchCanvasBounds.expanded(9));

    if (motionLevel != ui_motion::Level::off)
    {
        for (const auto& trace : cableReleaseTraces)
        {
            if (trace.life <= 0.001f || trace.path.isEmpty())
                continue;
            const auto alpha = trace.life * trace.life;
            graphics.setColour(juce::Colours::black.withAlpha(alpha * 0.16f));
            graphics.strokePath(trace.path,
                                juce::PathStrokeType(trace.thickness + 1.3f,
                                                     juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
            graphics.setColour(trace.colour.withAlpha(alpha * 0.52f));
            graphics.strokePath(trace.path,
                                juce::PathStrokeType(trace.thickness,
                                                     juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
        }
    }

    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
    {
        const auto slot = processor.getPatchSlot(index);
        if (! slot.active)
            continue;
        const auto path = getCableRenderPath(index);
        const auto* source = findPatchPort(slot.source);
        const auto colour = patchDomainColour(source != nullptr ? source->domain
                                                                : PatchSignalDomain::controlGlobal);
        const auto selected = index == selectedPatchSlot;
        const auto entranceAlpha = motionLevel == ui_motion::Level::off
                                       ? 1.0f
                                       : 1.0f - cableSettleLife[static_cast<size_t>(index)] * 0.42f;
        const auto alpha = (cableDisplayMode == 1 && ! selected ? 0.10f
                                                                : (selected ? 1.0f : 0.86f))
                           * entranceAlpha;
        const auto thickness = 3.2f + std::abs(slot.amount) * 0.9f + (selected ? 0.45f : 0.0f);

        graphics.setColour(juce::Colours::black.withAlpha(alpha * 0.36f));
        graphics.strokePath(path,
                            juce::PathStrokeType(thickness + 1.6f,
                                                 juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
        if (selected)
        {
            graphics.setColour(juce::Colour { 0xfff3b74a }.withAlpha(0.90f));
            graphics.strokePath(path,
                                juce::PathStrokeType(thickness + 1.0f,
                                                     juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
        }
        graphics.setColour(colour.withAlpha(alpha));
        graphics.strokePath(path,
                            juce::PathStrokeType(thickness,
                                                 juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

        if (selected && motionLevel == ui_motion::Level::full)
        {
            const auto length = path.getLength();
            if (length > 18.0f)
            {
                const auto sample = ui_motion::sampleCable(index, animationSeconds, motionLevel);
                const auto centreDistance = 8.0f + sample.highlightPhase * (length - 16.0f);
                const auto startPoint = path.getPointAlongPath(
                    juce::jlimit(0.0f, length, centreDistance - 5.5f));
                const auto endPoint = path.getPointAlongPath(
                    juce::jlimit(0.0f, length, centreDistance + 5.5f));
                juce::Path registrationDash;
                registrationDash.startNewSubPath(startPoint);
                registrationDash.lineTo(endPoint);
                graphics.setColour(juce::Colours::black.withAlpha(0.34f));
                graphics.strokePath(registrationDash,
                                    juce::PathStrokeType(3.0f,
                                                         juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));
                graphics.setColour(ivory.withAlpha(0.92f));
                graphics.strokePath(registrationDash,
                                    juce::PathStrokeType(1.35f,
                                                         juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));
            }
        }
    }

    if (draggedPatchPort.has_value())
    {
        const auto path = getDragCablePath();
        const auto* descriptor = findPatchPort(*draggedPatchPort);
        const auto colour = patchDomainColour(descriptor != nullptr ? descriptor->domain
                                                                    : PatchSignalDomain::controlGlobal);
        graphics.setColour(juce::Colours::black.withAlpha(0.42f));
        graphics.strokePath(path,
                            juce::PathStrokeType(5.4f,
                                                 juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
        graphics.setColour(colour);
        graphics.strokePath(path,
                            juce::PathStrokeType(3.6f,
                                                 juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    }
    graphics.restoreState();
}

std::optional<int> PluginEditor::findCableAt(juce::Point<float> editorPosition) const
{
    for (int index = PatchSlotBank::maximumSlots - 1; index >= 0; --index)
    {
        if (! processor.getPatchSlot(index).active)
            continue;
        juce::Path hitPath;
        juce::PathStrokeType(12.0f,
                             juce::PathStrokeType::curved,
                             juce::PathStrokeType::rounded)
            .createStrokedPath(hitPath, getCablePath(index));
        if (hitPath.contains(editorPosition))
            return index;
    }
    return std::nullopt;
}

bool PluginEditor::isPatchJackConnected(PatchPortId port) const
{
    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
    {
        const auto slot = processor.getPatchSlot(index);
        if (slot.active && (slot.source == port || slot.destination == port))
            return true;
    }
    return false;
}

bool PluginEditor::isPatchJackArmed(PatchPortId port) const
{
    return armedPatchPort == port || draggedPatchPort == port;
}

bool PluginEditor::isValidPatchTarget(PatchPortId port) const
{
    const auto anchor = draggedPatchPort.has_value() ? draggedPatchPort : armedPatchPort;
    if (! anchor.has_value() || *anchor == port)
        return false;
    return validatePatchConnection(*anchor, port) == PatchConnectionValidity::valid
           || validatePatchConnection(port, *anchor) == PatchConnectionValidity::valid;
}

bool PluginEditor::createPatchCable(PatchPortId first, PatchPortId second)
{
    auto source = first;
    auto destination = second;
    auto validity = validatePatchConnection(source, destination);
    if (validity != PatchConnectionValidity::valid)
    {
        std::swap(source, destination);
        validity = validatePatchConnection(source, destination);
    }
    if (validity != PatchConnectionValidity::valid)
    {
        setPatchStatus(patchValidityMessage(validity), true);
        return false;
    }

    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
    {
        const auto existing = processor.getPatchSlot(index);
        if (existing.active && existing.source == source && existing.destination == destination)
        {
            selectPatchSlot(index);
            setPatchStatus("That route is already connected — cable selected.");
            return true;
        }
    }

    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
    {
        if (processor.getPatchSlot(index).active)
            continue;
        const auto* destinationPort = findPatchPort(destination);
        if (destinationPort == nullptr)
            break;
        const auto mode = destinationPort->inputMode == PatchInputMode::replaceNormal
                            ? PatchConnectionMode::replaceNormal
                            : PatchConnectionMode::additive;
        const auto amount = destinationPort->domain == PatchSignalDomain::gatePerVoice ? 1.0f : 0.5f;
        if (processor.setPatchSlotWithUndo(index, { true, source, destination, amount, mode }))
        {
            makeEffectDestinationAudible(destination);
            selectPatchSlot(index);
            setPatchStatus(shortPatchPortName(source) + " → " + shortPatchPortName(destination)
                               + " connected. Adjust DEPTH to shape the route.");
            return true;
        }

        setPatchStatus("That cable would create an invalid feedback path.", true);
        return false;
    }

    setPatchStatus("All 16 cable slots are in use. Unplug one before adding another.", true);
    return false;
}

void PluginEditor::makeEffectDestinationAudible(PatchPortId destination)
{
    const auto enable = [this](const char* enabledId, const char* mixId, float defaultMix)
    {
        setPlainParameterValue(processor.getParameters(), enabledId, 1.0f);
        if (auto* value = processor.getParameters().getRawParameterValue(mixId);
            value != nullptr && value->load() <= 0.0001f)
            setPlainParameterValue(processor.getParameters(), mixId, defaultMix);
    };

    if (destination >= PatchPortId::chorusMix && destination <= PatchPortId::chorusDepth)
        enable(parameter::chorusEnabled, parameter::chorusMix, 0.25f);
    else if (destination >= PatchPortId::delayMix && destination <= PatchPortId::delayTone)
        enable(parameter::delayEnabled, parameter::delayMix, 0.24f);
    else if (destination >= PatchPortId::reverbMix && destination <= PatchPortId::reverbTone)
        enable(parameter::reverbEnabled, parameter::reverbMix, 0.22f);
}

void PluginEditor::removeSelectedPatchCable()
{
    auto patch = processor.getPatchSlot(selectedPatchSlot);
    if (! patch.active)
    {
        setPatchStatus("The selected cable slot is already empty.");
        return;
    }
    patch.active = false;
    if (processor.setPatchSlotWithUndo(selectedPatchSlot, patch))
    {
        refreshPatchEditor();
        setPatchStatus("Cable unplugged. Undo is available.");
    }
}

bool PluginEditor::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
    {
        removeSelectedPatchCable();
        return true;
    }
    return false;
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
    armedPatchPort.reset();
    synchronisingPatchEditor = true;
    const auto slot = processor.getPatchSlot(selectedPatchSlot);
    patchSource.setSelectedId(static_cast<int>(slot.source) + 1, juce::dontSendNotification);
    patchDestination.setSelectedId(static_cast<int>(slot.destination) + 1, juce::dontSendNotification);
    refreshPatchModeChoices(slot.mode);
    patchActive.setToggleState(slot.active, juce::dontSendNotification);
    patchAmountAttachment.reset();
    patchAmountAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getParameters(), parameter::patchSlotAmountId(selectedPatchSlot), patchAmount);
    synchronisingPatchEditor = false;
    refreshPatchVisuals();
    lastPatchSignature = calculatePatchSignature();
}

void PluginEditor::refreshPatchVisuals()
{
    capturePatchTransitions();
    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
    {
        const auto slot = processor.getPatchSlot(index);
        auto& button = patchSlotButtons[static_cast<size_t>(index)];
        button.setToggleState(index == selectedPatchSlot, juce::dontSendNotification);
        button.getProperties().set("gp2Active", slot.active);
        button.getProperties().set("gp2Selected", index == selectedPatchSlot);
        button.repaint();
    }
    patchUndoButton.setEnabled(processor.canUndoPatchEdit());
    patchRedoButton.setEnabled(processor.canRedoPatchEdit());
    patchUnplugButton.setEnabled(processor.getPatchSlot(selectedPatchSlot).active);
    if (cableLayer != nullptr)
        cableLayer->repaint();
    for (auto& jack : patchJacks)
        if (jack != nullptr)
            jack->repaint();
}

void PluginEditor::refreshPatchModeChoices(PatchConnectionMode preferredMode)
{
    const auto previousSynchronising = synchronisingPatchEditor;
    synchronisingPatchEditor = true;
    patchMode.clear(juce::dontSendNotification);

    const auto source = static_cast<PatchPortId>(juce::jmax(0, patchSource.getSelectedId() - 1));
    const auto destination = static_cast<PatchPortId>(juce::jmax(0, patchDestination.getSelectedId() - 1));
    const auto* descriptor = findPatchPort(destination);
    const auto supportsReplace = source == PatchPortId::filterEnvelope
                                 && destination == PatchPortId::filterCutoff;
    const auto replaceOnly = descriptor != nullptr
                             && descriptor->inputMode == PatchInputMode::replaceNormal;

    if (! replaceOnly)
        patchMode.addItem("ADDITIVE", 1);
    if (supportsReplace || replaceOnly)
        patchMode.addItem(replaceOnly ? "REPLACE NORMAL" : "REPLACE", 2);

    const auto desired = (preferredMode == PatchConnectionMode::replaceNormal
                          && (supportsReplace || replaceOnly)) ? 2 : (replaceOnly ? 2 : 1);
    patchMode.setSelectedId(desired, juce::dontSendNotification);
    patchMode.setEnabled(supportsReplace);
    synchronisingPatchEditor = previousSynchronising;
}

void PluginEditor::updateSelectedPatchSlot()
{
    if (synchronisingPatchEditor)
        return;
    if (patchSource.getSelectedId() <= 0 || patchDestination.getSelectedId() <= 0)
        return;

    auto slot = processor.getPatchSlot(selectedPatchSlot);
    slot.active = patchActive.getToggleState();
    slot.source = static_cast<PatchPortId>(patchSource.getSelectedId() - 1);
    slot.destination = static_cast<PatchPortId>(patchDestination.getSelectedId() - 1);
    slot.mode = patchMode.getSelectedId() == 2 ? PatchConnectionMode::replaceNormal
                                               : PatchConnectionMode::additive;
    if (processor.setPatchSlotWithUndo(selectedPatchSlot, slot))
    {
        if (slot.active)
            makeEffectDestinationAudible(slot.destination);
        refreshPatchEditor();
        setPatchStatus(slot.active ? "Selected cable updated." : "Cable slot is inactive.");
    }
    else
    {
        const auto validity = validatePatchConnection(slot.source, slot.destination);
        refreshPatchEditor();
        setPatchStatus(validity == PatchConnectionValidity::valid
                           ? "That edit would create an invalid feedback path."
                           : patchValidityMessage(validity),
                       true);
    }
}

void PluginEditor::setPatchStatus(const juce::String& message, bool isError)
{
    patchStatusLabel.setText(message, juce::dontSendNotification);
    patchStatusLabel.setColour(juce::Label::textColourId, isError ? warningRed : nearBlack);
}

juce::String PluginEditor::shortPatchPortName(PatchPortId port)
{
    switch (port)
    {
        case PatchPortId::oscillator2Audio: return "OSC 2 AUDIO";
        case PatchPortId::filterEnvelope: return "FILTER ENV";
        case PatchPortId::amplifierEnvelope: return "AMP ENV";
        case PatchPortId::notePitch: return "NOTE PITCH";
        case PatchPortId::velocity: return "VELOCITY";
        case PatchPortId::modWheel: return "MOD WHEEL";
        case PatchPortId::noteGate: return "NOTE GATE";
        case PatchPortId::oscillator1Pitch: return "OSC 1 PITCH";
        case PatchPortId::oscillator1PulseWidth: return "OSC 1 PULSE";
        case PatchPortId::oscillator2Pitch: return "OSC 2 PITCH";
        case PatchPortId::filterCutoff: return "LOW PASS";
        case PatchPortId::filterResonance: return "RESONANCE";
        case PatchPortId::amplifierLevel: return "AMP LEVEL";
        case PatchPortId::voicePan: return "VOICE PAN";
        case PatchPortId::oscillator2SyncGate: return "OSC 2 SYNC";
        case PatchPortId::auxiliaryEnvelope: return "AUX ENV";
        case PatchPortId::voiceLfo: return "VOICE LFO";
        case PatchPortId::globalLfo: return "GLOBAL LFO";
        case PatchPortId::highPassCutoff: return "HIGH PASS";
        case PatchPortId::oscillator1Shape: return "OSC 1 SHAPE";
        case PatchPortId::chorusMix: return "ENS MIX";
        case PatchPortId::chorusRate: return "ENS RATE";
        case PatchPortId::chorusDepth: return "ENS DEPTH";
        case PatchPortId::delayMix: return "ECHO MIX";
        case PatchPortId::delayTime: return "ECHO TIME";
        case PatchPortId::delayFeedback: return "FEEDBACK";
        case PatchPortId::delayTone: return "ECHO TONE";
        case PatchPortId::reverbMix: return "VERB MIX";
        case PatchPortId::reverbTime: return "VERB TIME";
        case PatchPortId::reverbTone: return "VERB TONE";
        case PatchPortId::outputDrive: return "BUS DRIVE";
        case PatchPortId::count: break;
    }
    return "PATCH";
}

juce::Colour PluginEditor::patchDomainColour(PatchSignalDomain domain)
{
    switch (domain)
    {
        case PatchSignalDomain::audioPerVoice: return juce::Colour { 0xff3152a3 };
        case PatchSignalDomain::controlPerVoice: return juce::Colour { 0xff2f914f };
        case PatchSignalDomain::controlGlobal: return juce::Colour { 0xffd7b834 };
        case PatchSignalDomain::gatePerVoice:
        case PatchSignalDomain::gateGlobal: return juce::Colour { 0xffd94a48 };
    }
    return silver;
}

void PluginEditor::setMotionLevel(ui_motion::Level level, bool persist)
{
    motionLevel = level;
    if (persist)
        processor.getParameters().state.setProperty(
            ui_motion::stateProperty, static_cast<int>(motionLevel), nullptr);

    if (motionLevel == ui_motion::Level::off)
    {
        cableSettleLife.fill(0.0f);
        socketBloomLife.fill(0.0f);
        for (auto& trace : cableReleaseTraces)
            trace.life = 0.0f;
    }

    refreshMotionButton();
    if (cableLayer != nullptr)
        cableLayer->repaint(patchCanvasBounds.expanded(9));
    for (auto& jack : patchJacks)
        if (jack != nullptr)
            jack->repaint();
}

void PluginEditor::refreshMotionButton()
{
    switch (motionLevel)
    {
        case ui_motion::Level::full: motionButton.setButtonText("MOTION: FULL"); break;
        case ui_motion::Level::reduced: motionButton.setButtonText("MOTION: REDUCED"); break;
        case ui_motion::Level::off: motionButton.setButtonText("MOTION: OFF"); break;
    }
}

void PluginEditor::registerMotionComponent(juce::Component& component)
{
    ComponentMotionState state;
    state.component = &component;
    if (const auto* button = dynamic_cast<const juce::Button*>(&component))
        state.lastToggleState = button->getToggleState();
    component.getProperties().set("gp2HoverMix", 0.0);
    component.getProperties().set("gp2PressMix", 0.0);
    component.getProperties().set("gp2ActivationPulse", 0.0);
    componentMotionStates.push_back(state);
}

void PluginEditor::updateComponentMotion(float deltaSeconds)
{
    const auto animate = motionLevel != ui_motion::Level::off;
    const auto approach = [deltaSeconds, animate](float current, float target, float duration)
    {
        if (! animate)
            return target;
        const auto amount = juce::jlimit(0.0f, 1.0f, deltaSeconds / duration);
        return current + (target - current) * amount;
    };

    for (auto& state : componentMotionStates)
    {
        if (state.component == nullptr)
            continue;

        const auto hoverTarget = state.component->isMouseOverOrDragging() ? 1.0f : 0.0f;
        const auto pressTarget = state.component->isMouseButtonDown() ? 1.0f : 0.0f;
        const auto previousPress = state.press;
        state.hover = approach(state.hover, hoverTarget, hoverTarget > state.hover ? 0.10f : 0.16f);
        state.press = approach(state.press, pressTarget, pressTarget > state.press ? 0.055f : 0.09f);

        if (auto* button = dynamic_cast<juce::Button*>(state.component))
        {
            const auto toggleState = button->getToggleState();
            if (animate && toggleState && toggleState != state.lastToggleState)
                state.activation = 1.0f;
            state.lastToggleState = toggleState;
        }
        if (animate && pressTarget > 0.5f && previousPress < 0.08f)
            state.activation = juce::jmax(state.activation, 0.62f);
        state.activation = animate
                               ? juce::jmax(0.0f, state.activation - deltaSeconds / 0.32f)
                               : 0.0f;

        auto& properties = state.component->getProperties();
        const auto oldHover = static_cast<float>(properties.getWithDefault("gp2HoverMix", 0.0));
        const auto oldPress = static_cast<float>(properties.getWithDefault("gp2PressMix", 0.0));
        const auto oldActivation = static_cast<float>(
            properties.getWithDefault("gp2ActivationPulse", 0.0));
        if (std::abs(oldHover - state.hover) > 0.002f
            || std::abs(oldPress - state.press) > 0.002f
            || std::abs(oldActivation - state.activation) > 0.002f)
        {
            properties.set("gp2HoverMix", state.hover);
            properties.set("gp2PressMix", state.press);
            properties.set("gp2ActivationPulse", state.activation);
            state.component->repaint();
        }
    }
}

void PluginEditor::capturePatchTransitions()
{
    std::array<PatchSlot, PatchSlotBank::maximumSlots> currentSlots {};
    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
        currentSlots[static_cast<size_t>(index)] = processor.getPatchSlot(index);

    if (! hasPatchVisualSnapshot)
    {
        lastVisualPatchSlots = currentSlots;
        hasPatchVisualSnapshot = true;
        return;
    }

    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
    {
        const auto arrayIndex = static_cast<size_t>(index);
        const auto& previous = lastVisualPatchSlots[arrayIndex];
        const auto& current = currentSlots[arrayIndex];
        const auto routeChanged = previous.source != current.source
                                  || previous.destination != current.destination;

        if (motionLevel != ui_motion::Level::off && previous.active
            && (! current.active || routeChanged))
        {
            auto& trace = cableReleaseTraces[arrayIndex];
            trace.path = getCablePath(previous, index, 0.0f, 0.0f);
            const auto* descriptor = findPatchPort(previous.source);
            trace.colour = patchDomainColour(descriptor != nullptr ? descriptor->domain
                                                                    : PatchSignalDomain::controlGlobal);
            trace.thickness = 3.2f + std::abs(previous.amount) * 0.9f;
            trace.life = 1.0f;
        }

        if (motionLevel != ui_motion::Level::off && current.active
            && (! previous.active || routeChanged))
        {
            cableSettleLife[arrayIndex] = 1.0f;
            socketBloomLife[static_cast<size_t>(current.source)] = 1.0f;
            socketBloomLife[static_cast<size_t>(current.destination)] = 1.0f;
        }
    }
    lastVisualPatchSlots = currentSlots;
}

bool PluginEditor::hasActiveCable() const noexcept
{
    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
        if (processor.getPatchSlot(index).active)
            return true;
    return false;
}

std::uint64_t PluginEditor::calculatePatchSignature() const noexcept
{
    auto signature = std::uint64_t { 1469598103934665603ull };
    for (int index = 0; index < PatchSlotBank::maximumSlots; ++index)
    {
        const auto slot = processor.getPatchSlot(index);
        const auto quantisedAmount = static_cast<std::uint64_t>(
            juce::roundToInt((slot.amount + 1.0f) * 32767.0f));
        const auto value = static_cast<std::uint64_t>(slot.active)
                           | (static_cast<std::uint64_t>(slot.source) << 1u)
                           | (static_cast<std::uint64_t>(slot.destination) << 9u)
                           | (static_cast<std::uint64_t>(slot.mode) << 17u)
                           | (quantisedAmount << 20u);
        signature ^= value;
        signature *= 1099511628211ull;
    }
    return signature;
}

void PluginEditor::timerCallback()
{
    const auto nowMs = juce::Time::getMillisecondCounterHiRes();
    const auto deltaSeconds = static_cast<float>(juce::jlimit(
        0.0, 0.1, (nowMs - lastAnimationTimeMs) / 1000.0));
    lastAnimationTimeMs = nowMs;
    if (! isShowing())
        return;

    animationSeconds += static_cast<double>(deltaSeconds);
    const auto storedMotionLevel = ui_motion::sanitizeLevel(static_cast<int>(
        processor.getParameters().state.getProperty(
            ui_motion::stateProperty, static_cast<int>(ui_motion::Level::full))));
    if (storedMotionLevel != motionLevel)
        setMotionLevel(storedMotionLevel, false);

    const auto currentProgram = juce::jlimit(
        0, PluginProcessor::factoryPresetCount - 1, processor.getCurrentProgram());
    if (presetBrowser.getSelectedId() != currentProgram + 1)
    {
        presetBrowser.setSelectedId(currentProgram + 1, juce::dontSendNotification);
        updatePresetTag(currentProgram);
        presetIsFavourite = false;
        favouritePresetButton.setButtonText("☆ FAVOURITE");
    }

    const auto activityGeneration = processor.getMidiActivityGeneration();
    if (activityGeneration != lastMidiActivityGeneration)
    {
        lastMidiActivityGeneration = activityGeneration;
        midiActivity = 1.0f;
    }
    else
    {
        midiActivity = juce::jmax(0.0f, midiActivity - deltaSeconds / 0.55f);
    }

    const auto outputTarget = juce::jlimit(0.0f, 1.0f, processor.getOutputMeter().peak);
    if (motionLevel == ui_motion::Level::off)
    {
        displayedOutputPeak = outputTarget;
        heldOutputPeak = outputTarget;
        peakHoldSeconds = 0.0f;
    }
    else
    {
        const auto timeConstant = outputTarget > displayedOutputPeak ? 0.045f : 0.28f;
        const auto smoothing = 1.0f - std::exp(-deltaSeconds / timeConstant);
        displayedOutputPeak += (outputTarget - displayedOutputPeak) * smoothing;
        if (displayedOutputPeak >= heldOutputPeak)
        {
            heldOutputPeak = displayedOutputPeak;
            peakHoldSeconds = 0.55f;
        }
        else if (peakHoldSeconds > 0.0f)
        {
            peakHoldSeconds = juce::jmax(0.0f, peakHoldSeconds - deltaSeconds);
        }
        else
        {
            heldOutputPeak = juce::jmax(displayedOutputPeak,
                                        heldOutputPeak - deltaSeconds * 0.72f);
        }
    }

    auto cableTransientActive = false;
    auto socketTransientActive = false;
    for (auto& life : cableSettleLife)
    {
        life = juce::jmax(0.0f, life - deltaSeconds / 0.38f);
        cableTransientActive = cableTransientActive || life > 0.001f;
    }
    for (auto& trace : cableReleaseTraces)
    {
        trace.life = juce::jmax(0.0f, trace.life - deltaSeconds / 0.20f);
        cableTransientActive = cableTransientActive || trace.life > 0.001f;
    }
    for (auto& life : socketBloomLife)
    {
        life = juce::jmax(0.0f, life - deltaSeconds / 0.36f);
        socketTransientActive = socketTransientActive || life > 0.001f;
    }

    updateComponentMotion(deltaSeconds);

    const auto signature = calculatePatchSignature();
    if (signature != lastPatchSignature)
    {
        lastPatchSignature = signature;
        refreshPatchVisuals();
    }

    patchUndoButton.setEnabled(processor.canUndoPatchEdit());
    patchRedoButton.setEnabled(processor.canRedoPatchEdit());
    if (armedPatchPort.has_value() || draggedPatchPort.has_value() || socketTransientActive)
    {
        for (auto& jack : patchJacks)
            if (jack != nullptr)
                jack->repaint();
    }

    const auto needsContinuousCableMotion = motionLevel == ui_motion::Level::full
                                            && hasActiveCable();
    if (cableLayer != nullptr
        && (needsContinuousCableMotion || cableTransientActive || draggedPatchPort.has_value()))
        cableLayer->repaint(patchCanvasBounds.expanded(9));
    repaint(0, getHeight() - 55, getWidth(), 35);
}
} // namespace gp2

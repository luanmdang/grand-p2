#pragma once

#include "DesignLookAndFeel.h"
#include "PluginProcessor.h"
#include "UiMotion.h"

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <tuple>
#include <vector>

namespace gp2
{
class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor(PluginProcessor& processor);
    ~PluginEditor() override;

    void paint(juce::Graphics& graphics) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    class PatchJackComponent;
    class CableLayer;

    struct RotaryControl
    {
        juce::Label label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct CableReleaseTrace
    {
        juce::Path path;
        juce::Colour colour;
        float thickness = 0.0f;
        float life = 0.0f;
    };

    struct ComponentMotionState
    {
        juce::Component* component = nullptr;
        float hover = 0.0f;
        float press = 0.0f;
        float activation = 0.0f;
        bool lastToggleState = false;
    };

    static constexpr auto patchPortCount = static_cast<size_t>(PatchPortId::count);

    void addRotaryControl(const char* parameterId, const char* label, const char* suffix = "");
    void updatePresetTag(int programIndex);
    void layoutModule(juce::Rectangle<int> bounds,
                      int firstControl,
                      int controlCount,
                      int columns = 0);
    void drawModule(juce::Graphics& graphics,
                    juce::Rectangle<int> bounds,
                    juce::StringRef title,
                    juce::Colour accentColour) const;
    void layoutPatchBay(juce::Rectangle<int> bounds);
    void layoutPatchJacks(juce::Rectangle<int> canvasBounds);

    void selectPatchSlot(int index);
    void refreshPatchEditor();
    void refreshPatchVisuals();
    void refreshPatchModeChoices(PatchConnectionMode preferredMode);
    void updateSelectedPatchSlot();
    bool createPatchCable(PatchPortId first, PatchPortId second);
    void removeSelectedPatchCable();
    void setPatchStatus(const juce::String& message, bool isError = false);
    void makeEffectDestinationAudible(PatchPortId destination);

    void handlePatchJackClick(PatchPortId port);
    void beginPatchDrag(PatchPortId port, juce::Point<float> editorPosition);
    void updatePatchDrag(juce::Point<float> editorPosition,
                         juce::Point<float> fallbackEditorPosition);
    void endPatchDrag(juce::Point<float> editorPosition,
                      juce::Point<float> fallbackEditorPosition);
    std::optional<PatchPortId> findPatchJack(juce::Point<float> editorPosition,
                                             float expansion = 7.0f) const;
    std::optional<int> findCableAt(juce::Point<float> editorPosition) const;
    juce::Path getCablePath(int slotIndex) const;
    juce::Path getCableRenderPath(int slotIndex) const;
    juce::Path getCablePath(const PatchSlot& slot,
                            int slotIndex,
                            float weaveOffset,
                            float sagOffset) const;
    juce::Path getDragCablePath() const;
    void paintPatchCables(juce::Graphics& graphics) const;
    bool isPatchJackConnected(PatchPortId port) const;
    bool isPatchJackArmed(PatchPortId port) const;
    bool isValidPatchTarget(PatchPortId port) const;
    static juce::String shortPatchPortName(PatchPortId port);
    static juce::Colour patchDomainColour(PatchSignalDomain domain);
    void setMotionLevel(ui_motion::Level level, bool persist);
    void refreshMotionButton();
    void registerMotionComponent(juce::Component& component);
    void updateComponentMotion(float deltaSeconds);
    void capturePatchTransitions();
    bool hasActiveCable() const noexcept;
    std::uint64_t calculatePatchSignature() const noexcept;
    void timerCallback() override;

    PluginProcessor& processor;
    DesignLookAndFeel designLookAndFeel;
    juce::TooltipWindow tooltipWindow { this, 650 };
    juce::Image chassisImage;
    juce::Image luskiiStickerImage;

    juce::Label subtitleLabel;
    juce::Label midiStatusLabel;
    juce::Label versionLabel;
    juce::Label presetTagLabel;
    juce::Label patchBayLabel;
    juce::Label patchStatusLabel;
    juce::Label patchSourceLabel;
    juce::Label patchDestinationLabel;
    juce::Label patchAmountLabel;
    juce::Label patchModeLabel;

    juce::ComboBox osc1Waveform;
    juce::ComboBox osc2Waveform;
    juce::ComboBox playMode;
    juce::ComboBox filterRouting;
    juce::ComboBox arpeggiatorDirection;
    juce::ComboBox presetBrowser;
    juce::ComboBox patchSource;
    juce::ComboBox patchDestination;
    juce::ComboBox patchMode;

    juce::ToggleButton osc2LowFrequency;
    juce::ToggleButton osc2HardSync;
    juce::ToggleButton globalLfoSync;
    juce::ToggleButton auxEnvelopeLoop;
    juce::ToggleButton arpeggiatorEnabled;
    juce::ToggleButton arpeggiatorLatch;
    juce::ToggleButton chorusEnabled;
    juce::ToggleButton delayEnabled;
    juce::ToggleButton delayPingPong;
    juce::ToggleButton reverbEnabled;
    juce::ToggleButton patchActive;

    juce::Slider patchAmount;
    juce::TextButton patchUndoButton { "UNDO" };
    juce::TextButton patchRedoButton { "REDO" };
    juce::TextButton patchUnplugButton { "UNPLUG" };
    juce::TextButton favouritePresetButton { "FAVOURITE" };
    juce::TextButton cableDisplayButton { "VIEW: ALL" };
    juce::TextButton motionButton { "MOTION: FULL" };
    std::array<juce::TextButton, PatchSlotBank::maximumSlots> patchSlotButtons;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osc1WaveformAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osc2WaveformAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> playModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterRoutingAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> arpeggiatorDirectionAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> osc2LowFrequencyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> osc2HardSyncAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> globalLfoSyncAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> auxEnvelopeLoopAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> arpeggiatorEnabledAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> arpeggiatorLatchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chorusEnabledAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> delayEnabledAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> delayPingPongAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> reverbEnabledAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> patchAmountAttachment;

    std::vector<std::unique_ptr<RotaryControl>> controls;
    std::unique_ptr<CableLayer> cableLayer;
    std::array<std::unique_ptr<PatchJackComponent>, patchPortCount> patchJacks;
    std::array<juce::Rectangle<float>, patchPortCount> patchJackBounds {};
    std::array<juce::Rectangle<int>, 10> moduleBounds {};
    juce::Rectangle<int> patchBayBounds;
    juce::Rectangle<int> patchCanvasBounds;

    std::uint32_t lastMidiActivityGeneration = 0;
    std::uint64_t lastPatchSignature = 0;
    float midiActivity = 0.0f;
    float displayedOutputPeak = 0.0f;
    float heldOutputPeak = 0.0f;
    float peakHoldSeconds = 0.0f;
    double animationSeconds = 0.0;
    double lastAnimationTimeMs = 0.0;
    ui_motion::Level motionLevel = ui_motion::Level::full;
    int selectedPatchSlot = 0;
    bool synchronisingPatchEditor = false;
    bool presetIsFavourite = false;
    int cableDisplayMode = 0;
    bool hasPatchVisualSnapshot = false;
    std::array<PatchSlot, PatchSlotBank::maximumSlots> lastVisualPatchSlots {};
    std::array<float, PatchSlotBank::maximumSlots> cableSettleLife {};
    std::array<CableReleaseTrace, PatchSlotBank::maximumSlots> cableReleaseTraces {};
    std::vector<ComponentMotionState> componentMotionStates;
    std::optional<PatchPortId> armedPatchPort;
    std::optional<PatchPortId> draggedPatchPort;
    std::optional<PatchPortId> hoveredPatchPort;
    std::tuple<std::optional<PatchPortId>, std::optional<PatchPortId>, std::optional<PatchPortId>>
        lastJackHighlightState;
    juce::Point<float> dragPosition;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditor)
};
} // namespace gp2

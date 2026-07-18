#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace gp2
{
class DesignLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    enum class TextWeight
    {
        regular,
        medium,
        semiBold,
        bold
    };

    DesignLookAndFeel();
    ~DesignLookAndFeel() override = default;

    juce::Font instrumentFont(float height,
                              TextWeight weight = TextWeight::regular,
                              float tracking = 0.0f) const;

    void drawRotarySlider(juce::Graphics& graphics,
                          int x,
                          int y,
                          int width,
                          int height,
                          float sliderPosition,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawLinearSlider(juce::Graphics& graphics,
                          int x,
                          int y,
                          int width,
                          int height,
                          float sliderPosition,
                          float minimumSliderPosition,
                          float maximumSliderPosition,
                          juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;

    int getSliderThumbRadius(juce::Slider& slider) override;
    juce::Label* createSliderTextBox(juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& graphics,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool highlighted,
                              bool down) override;
    void drawButtonText(juce::Graphics& graphics,
                        juce::TextButton& button,
                        bool highlighted,
                        bool down) override;
    juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override;

    void drawToggleButton(juce::Graphics& graphics,
                          juce::ToggleButton& button,
                          bool highlighted,
                          bool down) override;
    void drawTickBox(juce::Graphics& graphics,
                     juce::Component& component,
                     float x,
                     float y,
                     float width,
                     float height,
                     bool ticked,
                     bool enabled,
                     bool highlighted,
                     bool down) override;

    void drawComboBox(juce::Graphics& graphics,
                      int width,
                      int height,
                      bool down,
                      int buttonX,
                      int buttonY,
                      int buttonWidth,
                      int buttonHeight,
                      juce::ComboBox& box) override;
    juce::Font getComboBoxFont(juce::ComboBox& box) override;
    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;
    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu(
        juce::ComboBox& box,
        juce::Label& label) override;

    void drawPopupMenuBackground(juce::Graphics& graphics, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics& graphics,
                           const juce::Rectangle<int>& area,
                           bool separator,
                           bool active,
                           bool highlighted,
                           bool ticked,
                           bool hasSubMenu,
                           const juce::String& text,
                           const juce::String& shortcutText,
                           const juce::Drawable* icon,
                           const juce::Colour* textColour) override;
    void drawPopupMenuSectionHeader(juce::Graphics& graphics,
                                    const juce::Rectangle<int>& area,
                                    const juce::String& sectionName) override;
    juce::Font getPopupMenuFont() override;

    void drawLabel(juce::Graphics& graphics, juce::Label& label) override;
    juce::Font getLabelFont(juce::Label& label) override;

private:
    juce::Typeface::Ptr instrumentSansRegular;
    juce::Typeface::Ptr instrumentSansMedium;
    juce::Typeface::Ptr instrumentSansSemiBold;
    juce::Typeface::Ptr instrumentSansBold;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DesignLookAndFeel)
};
} // namespace gp2

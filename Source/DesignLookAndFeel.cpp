#include "DesignLookAndFeel.h"

#include "BinaryData.h"

#include <cmath>

namespace gp2
{
namespace
{
// Flat, ink-on-paper colours derived from vintage service-manual illustrations.
// Keeping this palette opaque and gradient-free is intentional: the controls
// should read as precise drawn hardware rather than a dark photoreal dashboard.
const auto paper = juce::Colour { 0xfff4f1e7 };
const auto paperBright = juce::Colour { 0xfffffdf5 };
const auto paperShade = juce::Colour { 0xffe4dfd1 };
const auto ink = juce::Colour { 0xff151515 };
const auto inkSoft = juce::Colour { 0xff55534d };
const auto cyan = juce::Colour { 0xff8bcfe0 };
const auto cyanBright = juce::Colour { 0xffbdebf1 };
const auto green = juce::Colour { 0xff91ca7b };
const auto yellow = juce::Colour { 0xffece56b };
const auto red = juce::Colour { 0xffdf322f };
const auto pink = juce::Colour { 0xffe69292 };
const juce::Identifier hoverMixProperty { "gp2HoverMix" };
const juce::Identifier pressMixProperty { "gp2PressMix" };
const juce::Identifier activationPulseProperty { "gp2ActivationPulse" };

float interactionMix(const juce::Component& component,
                     const juce::Identifier& property,
                     float fallback)
{
    const auto safeFallback = juce::jlimit(0.0f, 1.0f, fallback);
    const auto& properties = component.getProperties();
    if (! properties.contains(property))
        return safeFallback;

    const auto& value = properties[property];
    if (! (value.isDouble() || value.isInt() || value.isInt64() || value.isBool()))
        return safeFallback;

    const auto numericValue = static_cast<float>(static_cast<double>(value));
    return std::isfinite(numericValue) ? juce::jlimit(0.0f, 1.0f, numericValue)
                                       : safeFallback;
}

float angleFor(float position, float startAngle, float endAngle)
{
    return startAngle + juce::jlimit(0.0f, 1.0f, position) * (endAngle - startAngle);
}

juce::Point<float> polarPoint(juce::Point<float> centre, float radius, float angle)
{
    return centre + juce::Point<float> { std::sin(angle) * radius,
                                         -std::cos(angle) * radius };
}

void strokeRounded(juce::Graphics& graphics, const juce::Path& path, float thickness)
{
    graphics.strokePath(path,
                        juce::PathStrokeType { thickness,
                                               juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded });
}

juce::Path roundedPath(juce::Rectangle<float> bounds, float radius)
{
    juce::Path path;
    path.addRoundedRectangle(bounds, radius);
    return path;
}

juce::Path makeScallopedKnob(juce::Point<float> centre, float radius, int fluteCount)
{
    // Each lobe is drawn explicitly so the outer silhouette has the toothed,
    // grippable profile of an injection-moulded analogue-synth knob.
    const auto valleyRadius = radius * 0.885f;
    const auto step = juce::MathConstants<float>::twoPi / static_cast<float>(fluteCount);
    const auto phase = -juce::MathConstants<float>::halfPi;
    juce::Path result;
    result.startNewSubPath(polarPoint(centre, valleyRadius, phase));

    for (int flute = 0; flute < fluteCount; ++flute)
    {
        const auto start = phase + step * static_cast<float>(flute);
        const auto end = start + step;
        result.cubicTo(polarPoint(centre, radius, start + step * 0.24f),
                       polarPoint(centre, radius, start + step * 0.76f),
                       polarPoint(centre, valleyRadius, end));
    }

    result.closeSubPath();
    return result;
}

juce::Colour accentForName(const juce::String& componentName)
{
    const auto name = componentName.toLowerCase();
    if (name.contains("filter") || name.contains("cutoff") || name.contains("resonance")
        || name.contains("high pass") || name.contains("key track"))
        return green;

    if (name.contains("delay") || name.contains("echo") || name.contains("reverb")
        || name.contains("chorus") || name.contains("feedback") || name.contains("effect"))
        return pink;

    if (name.contains("arp") || name.contains("swing") || name.contains("gate"))
        return yellow;

    return cyan;
}

juce::Colour accentForButton(const juce::Button& button)
{
    const auto text = button.getButtonText().toLowerCase();
    if (text.contains("unplug") || text.contains("delete") || text.contains("clear")
        || text.contains("bypass") || text.contains("sync"))
        return pink;
    if (text.contains("arp") || text.contains("hold") || text.contains("gate"))
        return yellow;
    if (text.contains("filter"))
        return green;
    return cyan;
}

void drawFocusOutline(juce::Graphics& graphics, juce::Rectangle<float> bounds)
{
    graphics.setColour(cyan);
    graphics.drawRoundedRectangle(bounds.expanded(1.5f), 3.0f, 1.5f);
}
} // namespace

DesignLookAndFeel::DesignLookAndFeel()
{
    instrumentSansRegular = juce::Typeface::createSystemTypefaceFor(
        BinaryData::instrument_sans_regular_ttf,
        BinaryData::instrument_sans_regular_ttfSize);
    instrumentSansMedium = juce::Typeface::createSystemTypefaceFor(
        BinaryData::instrument_sans_medium_ttf,
        BinaryData::instrument_sans_medium_ttfSize);
    instrumentSansSemiBold = juce::Typeface::createSystemTypefaceFor(
        BinaryData::instrument_sans_semibold_ttf,
        BinaryData::instrument_sans_semibold_ttfSize);
    instrumentSansBold = juce::Typeface::createSystemTypefaceFor(
        BinaryData::instrument_sans_bold_ttf,
        BinaryData::instrument_sans_bold_ttfSize);

    setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::textColourId, ink);
    setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);

    setColour(juce::Slider::backgroundColourId, paperShade);
    setColour(juce::Slider::trackColourId, ink);
    setColour(juce::Slider::thumbColourId, paperBright);
    setColour(juce::Slider::rotarySliderFillColourId, red);
    setColour(juce::Slider::rotarySliderOutlineColourId, ink);
    setColour(juce::Slider::textBoxTextColourId, ink);
    setColour(juce::Slider::textBoxBackgroundColourId, paperBright);
    setColour(juce::Slider::textBoxOutlineColourId, ink.withAlpha(0.62f));

    setColour(juce::TextButton::buttonColourId, paperBright);
    setColour(juce::TextButton::buttonOnColourId, cyan);
    setColour(juce::TextButton::textColourOffId, ink);
    setColour(juce::TextButton::textColourOnId, ink);
    setColour(juce::ToggleButton::textColourId, ink);
    setColour(juce::ToggleButton::tickColourId, red);
    setColour(juce::ToggleButton::tickDisabledColourId, inkSoft.withAlpha(0.44f));

    setColour(juce::ComboBox::backgroundColourId, paperBright);
    setColour(juce::ComboBox::outlineColourId, ink.withAlpha(0.82f));
    setColour(juce::ComboBox::focusedOutlineColourId, cyan);
    setColour(juce::ComboBox::textColourId, ink);
    setColour(juce::ComboBox::arrowColourId, ink);

    setColour(juce::PopupMenu::backgroundColourId, paperBright);
    setColour(juce::PopupMenu::textColourId, ink);
    setColour(juce::PopupMenu::headerTextColourId, ink);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, cyanBright);
    setColour(juce::PopupMenu::highlightedTextColourId, ink);

    setColour(juce::TextEditor::backgroundColourId, paperBright);
    setColour(juce::TextEditor::textColourId, ink);
    setColour(juce::TextEditor::highlightColourId, cyan.withAlpha(0.52f));
    setColour(juce::TextEditor::highlightedTextColourId, ink);
    setColour(juce::TextEditor::outlineColourId, ink.withAlpha(0.58f));
    setColour(juce::TextEditor::focusedOutlineColourId, cyan);
    setColour(juce::TooltipWindow::backgroundColourId, paperBright);
    setColour(juce::TooltipWindow::textColourId, ink);
    setColour(juce::TooltipWindow::outlineColourId, ink);
}

juce::Font DesignLookAndFeel::instrumentFont(float height,
                                              TextWeight weight,
                                              float tracking) const
{
    const auto* selected = &instrumentSansRegular;
    switch (weight)
    {
        case TextWeight::regular: selected = &instrumentSansRegular; break;
        case TextWeight::medium: selected = &instrumentSansMedium; break;
        case TextWeight::semiBold: selected = &instrumentSansSemiBold; break;
        case TextWeight::bold: selected = &instrumentSansBold; break;
    }

    if (*selected != nullptr)
        return juce::Font { juce::FontOptions { *selected }
                                .withHeight(height)
                                .withKerningFactor(tracking) };

    const auto fallbackStyle = weight == TextWeight::semiBold || weight == TextWeight::bold
                                   ? juce::Font::bold
                                   : juce::Font::plain;
    return juce::Font { juce::FontOptions { height, fallbackStyle }
                            .withKerningFactor(tracking) };
}

void DesignLookAndFeel::drawRotarySlider(juce::Graphics& graphics,
                                         int x,
                                         int y,
                                         int width,
                                         int height,
                                         float sliderPosition,
                                         float rotaryStartAngle,
                                         float rotaryEndAngle,
                                         juce::Slider& slider)
{
    juce::Graphics::ScopedSaveState saveState(graphics);
    if (! slider.isEnabled())
        graphics.setOpacity(0.38f);

    const auto bounds = juce::Rectangle<float> { static_cast<float>(x),
                                                  static_cast<float>(y),
                                                  static_cast<float>(width),
                                                  static_cast<float>(height) }
                            .reduced(2.0f);
    const auto diameter = juce::jmax(18.0f, juce::jmin(bounds.getWidth(), bounds.getHeight()) - 10.0f);
    const auto radius = diameter * 0.5f;
    const auto centre = bounds.getCentre();
    const auto currentAngle = angleFor(sliderPosition, rotaryStartAngle, rotaryEndAngle);
    const auto hoverMix = interactionMix(slider,
                                         hoverMixProperty,
                                         slider.isMouseOverOrDragging() ? 1.0f : 0.0f);
    const auto focused = slider.hasKeyboardFocus(true);

    // Sparse printed calibration marks. They remain black like the reference
    // panel artwork instead of becoming a glowing value ring.
    constexpr auto tickCount = 11;
    for (int tick = 0; tick < tickCount; ++tick)
    {
        const auto amount = static_cast<float>(tick) / static_cast<float>(tickCount - 1);
        const auto angle = angleFor(amount, rotaryStartAngle, rotaryEndAngle);
        const auto major = tick == 0 || tick == tickCount - 1 || tick == tickCount / 2;
        const auto inner = radius + 2.0f;
        const auto outer = inner + (major ? 4.3f : 2.8f);
        graphics.setColour(ink.withAlpha(major ? 0.92f : 0.62f));
        graphics.drawLine({ polarPoint(centre, inner, angle), polarPoint(centre, outer, angle) },
                          major ? 1.35f : 0.9f);
    }

    const auto focusMix = focused ? 1.0f : 0.0f;
    const auto ringMix = juce::jmax(hoverMix, focusMix);
    if (ringMix > 0.001f)
    {
        const auto focusBounds = juce::Rectangle<float> { diameter + 7.0f, diameter + 7.0f }
                                     .withCentre(centre);
        const auto ringAlpha = juce::jlimit(0.0f, 0.90f,
                                            hoverMix * 0.55f + focusMix * 0.90f);
        graphics.setColour(cyan.withAlpha(ringAlpha));
        graphics.drawEllipse(focusBounds, 0.9f + focusMix * 0.7f + hoverMix * 0.1f);
    }

    const auto flutes = diameter < 33.0f ? 14 : 18;
    const auto body = makeScallopedKnob(centre, radius, flutes);
    graphics.setColour(ink);
    graphics.fillPath(body);

    // A thin ivory line on each valley makes the scallops legible at small
    // plugin sizes while retaining a completely flat, screen-printed look.
    for (int flute = 0; flute < flutes; ++flute)
    {
        const auto angle = juce::MathConstants<float>::twoPi
                           * static_cast<float>(flute) / static_cast<float>(flutes);
        graphics.setColour(paper.withAlpha(0.34f));
        graphics.drawLine({ polarPoint(centre, radius * 0.89f, angle),
                            polarPoint(centre, radius * 0.96f, angle) },
                          0.65f);
    }

    const auto capDiameter = diameter * 0.67f;
    const auto cap = juce::Rectangle<float> { capDiameter, capDiameter }.withCentre(centre);
    graphics.setColour(paperBright);
    graphics.fillEllipse(cap);
    graphics.setColour(ink);
    graphics.drawEllipse(cap, 1.2f);

    const auto pointerStart = polarPoint(centre, radius * 0.08f, currentAngle);
    const auto pointerEnd = polarPoint(centre, radius * 0.72f, currentAngle);
    juce::Path pointer;
    pointer.startNewSubPath(pointerStart);
    pointer.lineTo(pointerEnd);
    graphics.setColour(red);
    strokeRounded(graphics, pointer, juce::jmax(2.4f, diameter * 0.075f));
    graphics.setColour(red);
    graphics.fillEllipse(juce::Rectangle<float> { 3.0f, 3.0f }.withCentre(centre));
}

void DesignLookAndFeel::drawLinearSlider(juce::Graphics& graphics,
                                         int x,
                                         int y,
                                         int width,
                                         int height,
                                         float sliderPosition,
                                         float minimumSliderPosition,
                                         float maximumSliderPosition,
                                         juce::Slider::SliderStyle style,
                                         juce::Slider& slider)
{
    juce::Graphics::ScopedSaveState saveState(graphics);
    if (! slider.isEnabled())
        graphics.setOpacity(0.38f);

    const auto bounds = juce::Rectangle<float> { static_cast<float>(x),
                                                  static_cast<float>(y),
                                                  static_cast<float>(width),
                                                  static_cast<float>(height) }
                            .reduced(3.0f);
    const auto horizontal = slider.isHorizontal();
    const auto hovered = slider.isMouseOverOrDragging();
    const auto focused = slider.hasKeyboardFocus(true);
    const auto accent = accentForName(slider.getName());

    if (slider.isBar())
    {
        graphics.setColour(paperBright);
        graphics.fillRect(bounds);
        auto valueBounds = bounds;
        if (horizontal)
            valueBounds.setWidth(juce::jlimit(0.0f, bounds.getWidth(), sliderPosition - bounds.getX()));
        else
        {
            valueBounds.setY(juce::jlimit(bounds.getY(), bounds.getBottom(), sliderPosition));
            valueBounds.setBottom(bounds.getBottom());
        }
        graphics.setColour(accent);
        graphics.fillRect(valueBounds);
        graphics.setColour(focused ? cyan : ink);
        graphics.drawRect(bounds, focused ? 1.5f : 1.0f);
        return;
    }

    const auto padding = horizontal ? juce::jmin(11.0f, bounds.getWidth() * 0.08f)
                                    : juce::jmin(11.0f, bounds.getHeight() * 0.08f);
    const auto centre = bounds.getCentre();
    const auto start = horizontal
                           ? juce::Point<float> { bounds.getX() + padding, centre.y }
                           : juce::Point<float> { centre.x, bounds.getBottom() - padding };
    const auto end = horizontal
                         ? juce::Point<float> { bounds.getRight() - padding, centre.y }
                         : juce::Point<float> { centre.x, bounds.getY() + padding };

    // Printed scale marks sit outside the narrow recessed slot.
    constexpr auto tickCount = 9;
    for (int tick = 0; tick < tickCount; ++tick)
    {
        const auto amount = static_cast<float>(tick) / static_cast<float>(tickCount - 1);
        const auto point = start + (end - start) * amount;
        const auto major = tick == 0 || tick == tickCount - 1 || tick == tickCount / 2;
        graphics.setColour(ink.withAlpha(major ? 0.84f : 0.48f));
        if (horizontal)
            graphics.drawLine(point.x, point.y - (major ? 6.0f : 4.0f),
                              point.x, point.y + (major ? 6.0f : 4.0f), major ? 1.1f : 0.75f);
        else
            graphics.drawLine(point.x - (major ? 7.0f : 5.0f), point.y,
                              point.x + (major ? 7.0f : 5.0f), point.y, major ? 1.1f : 0.75f);
    }

    juce::Path track;
    track.startNewSubPath(start);
    track.lineTo(end);
    graphics.setColour(ink);
    strokeRounded(graphics, track, 4.0f);
    graphics.setColour(paperShade);
    strokeRounded(graphics, track, 1.3f);

    const auto pointFor = [horizontal, start, end](float position)
    {
        return horizontal
                   ? juce::Point<float> { juce::jlimit(start.x, end.x, position), start.y }
                   : juce::Point<float> { start.x, juce::jlimit(end.y, start.y, position) };
    };

    const auto twoValue = style == juce::Slider::TwoValueHorizontal
                          || style == juce::Slider::TwoValueVertical;
    const auto threeValue = style == juce::Slider::ThreeValueHorizontal
                            || style == juce::Slider::ThreeValueVertical;
    const auto mainPoint = pointFor(sliderPosition);
    const auto minimumPoint = pointFor(minimumSliderPosition);
    const auto maximumPoint = pointFor(maximumSliderPosition);

    juce::Path valueLine;
    valueLine.startNewSubPath(twoValue || threeValue ? minimumPoint : start);
    valueLine.lineTo(twoValue || threeValue ? maximumPoint : mainPoint);
    graphics.setColour(accent);
    strokeRounded(graphics, valueLine, 2.1f);

    const auto drawCap = [&graphics, &bounds, horizontal, hovered, focused](juce::Point<float> point,
                                                                           bool main)
    {
        const auto capWidth = horizontal ? juce::jmin(13.0f, bounds.getWidth() * 0.18f)
                                         : juce::jmin(27.0f, bounds.getWidth() - 2.0f);
        const auto capHeight = horizontal ? juce::jmin(25.0f, bounds.getHeight() - 2.0f)
                                          : juce::jmin(14.0f, bounds.getHeight() * 0.20f);
        auto cap = juce::Rectangle<float> { juce::jmax(7.0f, capWidth), juce::jmax(7.0f, capHeight) }
                       .withCentre(point)
                       .constrainedWithin(bounds.expanded(1.0f));
        graphics.setColour(paperBright);
        graphics.fillRoundedRectangle(cap, 1.5f);
        graphics.setColour(focused && main ? cyan : ink);
        graphics.drawRoundedRectangle(cap, 1.5f, focused && main ? 1.7f : 1.2f);

        graphics.setColour(red.withAlpha(hovered && main ? 1.0f : 0.88f));
        if (horizontal)
            graphics.drawLine(cap.getCentreX(), cap.getY() + 2.5f,
                              cap.getCentreX(), cap.getBottom() - 2.5f, 2.0f);
        else
            graphics.drawLine(cap.getX() + 2.5f, cap.getCentreY(),
                              cap.getRight() - 2.5f, cap.getCentreY(), 2.0f);
    };

    if (twoValue || threeValue)
    {
        drawCap(minimumPoint, false);
        drawCap(maximumPoint, false);
        if (threeValue)
            drawCap(mainPoint, true);
    }
    else
    {
        drawCap(mainPoint, true);
    }
}

int DesignLookAndFeel::getSliderThumbRadius(juce::Slider& slider)
{
    return juce::jlimit(5, 13, slider.isHorizontal() ? slider.getHeight() / 3
                                                     : slider.getWidth() / 3);
}

juce::Label* DesignLookAndFeel::createSliderTextBox(juce::Slider& slider)
{
    auto* label = juce::LookAndFeel_V4::createSliderTextBox(slider);
    label->setFont(instrumentFont(9.0f, TextWeight::regular));
    label->setMinimumHorizontalScale(0.82f);
    label->setColour(juce::Label::textColourId, ink);
    label->setColour(juce::Label::backgroundColourId, paperBright);
    label->setColour(juce::Label::outlineColourId, ink.withAlpha(0.62f));
    label->setJustificationType(juce::Justification::centred);
    return label;
}

void DesignLookAndFeel::drawButtonBackground(juce::Graphics& graphics,
                                             juce::Button& button,
                                             const juce::Colour& backgroundColour,
                                             bool highlighted,
                                             bool down)
{
    juce::ignoreUnused(backgroundColour);
    juce::Graphics::ScopedSaveState saveState(graphics);
    if (! button.isEnabled())
        graphics.setOpacity(0.40f);

    const auto toggled = button.getToggleState();
    const auto accent = accentForButton(button);
    const auto hoverMix = interactionMix(button, hoverMixProperty, highlighted ? 1.0f : 0.0f);
    const auto pressMix = interactionMix(button, pressMixProperty, down ? 1.0f : 0.0f);
    const auto activationPulse = interactionMix(button,
                                                 activationPulseProperty,
                                                 toggled ? 1.0f : 0.0f);
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    bounds = bounds.reduced(pressMix * 0.8f).translated(0.0f, pressMix * 0.8f);

    const auto path = roundedPath(bounds, 2.0f);
    const auto idleFace = paperBright.interpolatedWith(paper, hoverMix * 0.75f);
    graphics.setColour(toggled ? accent.interpolatedWith(paperBright, hoverMix * 0.10f)
                               : idleFace);
    graphics.fillPath(path);
    graphics.setColour(ink);
    graphics.strokePath(path, juce::PathStrokeType { 1.2f });

    // Small red status lens echoes the square illuminated switches in the
    // reference without adding a glossy or skeuomorphic effect.
    if (toggled || activationPulse > 0.001f)
    {
        const auto lens = juce::Rectangle<float> { 4.0f, 4.0f }
                              .withCentre({ bounds.getRight() - 6.0f, bounds.getY() + 6.0f });

        if (activationPulse > 0.001f)
        {
            const auto bloom = lens.expanded(2.0f + activationPulse * 1.5f);
            graphics.setColour(accent.withAlpha(activationPulse * 0.16f));
            graphics.fillEllipse(bloom);
            graphics.setColour(accent.withAlpha(activationPulse * 0.32f));
            graphics.drawEllipse(bloom.reduced(0.5f), 0.8f);
        }

        graphics.setColour(toggled ? red : accent);
        graphics.fillEllipse(lens);
        graphics.setColour(ink);
        graphics.drawEllipse(lens, 0.65f);
    }

    if (button.hasKeyboardFocus(true))
        drawFocusOutline(graphics, bounds);
}

void DesignLookAndFeel::drawButtonText(juce::Graphics& graphics,
                                       juce::TextButton& button,
                                       bool highlighted,
                                       bool down)
{
    juce::ignoreUnused(highlighted);
    juce::Graphics::ScopedSaveState saveState(graphics);
    const auto pressMix = interactionMix(button, pressMixProperty, down ? 1.0f : 0.0f);
    graphics.addTransform(juce::AffineTransform::translation(0.0f, pressMix * 0.8f));
    auto font = getTextButtonFont(button, button.getHeight());
    graphics.setFont(font);
    graphics.setColour(ink.withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.42f));
    auto bounds = button.getLocalBounds().reduced(7, 1);
    graphics.drawFittedText(button.getButtonText(), bounds, juce::Justification::centred, 1, 0.82f);
}

juce::Font DesignLookAndFeel::getTextButtonFont(juce::TextButton& button, int buttonHeight)
{
    juce::ignoreUnused(button);
    return instrumentFont(juce::jlimit(9.0f, 11.5f, static_cast<float>(buttonHeight) * 0.42f),
                          TextWeight::medium,
                          0.01f);
}

void DesignLookAndFeel::drawToggleButton(juce::Graphics& graphics,
                                         juce::ToggleButton& button,
                                         bool highlighted,
                                         bool down)
{
    juce::Graphics::ScopedSaveState saveState(graphics);
    if (! button.isEnabled())
        graphics.setOpacity(0.40f);

    const auto height = static_cast<float>(button.getHeight());
    const auto hoverMix = interactionMix(button, hoverMixProperty, highlighted ? 1.0f : 0.0f);
    const auto pressMix = interactionMix(button, pressMixProperty, down ? 1.0f : 0.0f);
    const auto switchHeight = juce::jlimit(10.5f, 14.0f, height - 7.0f);
    const auto switchWidth = switchHeight * 1.55f;
    const auto switchBounds = juce::Rectangle<float> { switchWidth, switchHeight }
                                  .withCentre({ 2.0f + switchWidth * 0.5f, height * 0.5f });
    drawTickBox(graphics,
                button,
                switchBounds.getX(),
                switchBounds.getY(),
                switchBounds.getWidth(),
                switchBounds.getHeight(),
                button.getToggleState(),
                button.isEnabled(),
                highlighted,
                down);

    auto font = instrumentFont(juce::jlimit(8.0f, 10.5f, height * 0.44f),
                               TextWeight::medium,
                               0.005f);
    graphics.setFont(font);
    graphics.setColour(ink.withAlpha(0.88f + hoverMix * 0.12f));
    {
        juce::Graphics::ScopedSaveState textState(graphics);
        graphics.addTransform(juce::AffineTransform::translation(0.0f, pressMix * 0.75f));
        graphics.drawFittedText(button.getButtonText(),
                                button.getLocalBounds().withTrimmedLeft(juce::roundToInt(switchWidth) + 6)
                                                       .withTrimmedRight(2),
                                juce::Justification::centredLeft,
                                1,
                                0.80f);
    }

    if (button.hasKeyboardFocus(true))
        drawFocusOutline(graphics, button.getLocalBounds().toFloat().reduced(0.5f));
}

void DesignLookAndFeel::drawTickBox(juce::Graphics& graphics,
                                    juce::Component& component,
                                    float x,
                                    float y,
                                    float width,
                                    float height,
                                    bool ticked,
                                    bool enabled,
                                    bool highlighted,
                                    bool down)
{
    juce::Graphics::ScopedSaveState saveState(graphics);
    if (! enabled)
        graphics.setOpacity(0.40f);

    const auto hoverMix = interactionMix(component, hoverMixProperty, highlighted ? 1.0f : 0.0f);
    const auto pressMix = interactionMix(component, pressMixProperty, down ? 1.0f : 0.0f);
    const auto activationPulse = interactionMix(component,
                                                 activationPulseProperty,
                                                 ticked ? 1.0f : 0.0f);
    auto accent = cyan;
    if (const auto* button = dynamic_cast<const juce::Button*>(&component))
        accent = accentForButton(*button);

    auto base = juce::Rectangle<float> { x, y, width, height }.reduced(0.5f);
    base = base.reduced(pressMix * 0.35f).translated(0.0f, pressMix * 0.75f);
    graphics.setColour(ticked ? cyanBright : paperBright);
    graphics.fillRoundedRectangle(base, 2.0f);
    graphics.setColour(ink.interpolatedWith(cyan, hoverMix));
    graphics.drawRoundedRectangle(base, 2.0f, 1.1f + hoverMix * 0.4f);

    const auto thumbSize = base.getHeight() - 5.0f;
    const auto thumbX = ticked ? base.getRight() - 2.5f - thumbSize : base.getX() + 2.5f;
    const auto thumb = juce::Rectangle<float> { thumbSize, thumbSize }
                           .withCentre({ thumbX + thumbSize * 0.5f, base.getCentreY() });

    if (activationPulse > 0.001f)
    {
        const auto bloom = thumb.expanded(1.8f + activationPulse * 1.4f);
        graphics.setColour(accent.withAlpha(activationPulse * 0.14f));
        graphics.fillEllipse(bloom);
        graphics.setColour(accent.withAlpha(activationPulse * 0.28f));
        graphics.drawEllipse(bloom.reduced(0.4f), 0.75f);
    }

    graphics.setColour(ticked ? red : paperShade);
    graphics.fillEllipse(thumb);
    graphics.setColour(ink);
    graphics.drawEllipse(thumb, 1.0f);
}

void DesignLookAndFeel::drawComboBox(juce::Graphics& graphics,
                                     int width,
                                     int height,
                                     bool down,
                                     int buttonX,
                                     int buttonY,
                                     int buttonWidth,
                                     int buttonHeight,
                                     juce::ComboBox& box)
{
    juce::ignoreUnused(buttonX, buttonY, buttonWidth, buttonHeight);
    juce::Graphics::ScopedSaveState saveState(graphics);
    if (! box.isEnabled())
        graphics.setOpacity(0.40f);

    auto bounds = juce::Rectangle<float> { 0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height) }
                      .reduced(1.0f);
    if (down)
        bounds = bounds.reduced(0.6f).translated(0.0f, 0.5f);

    graphics.setColour(down ? paperShade : paperBright);
    graphics.fillRoundedRectangle(bounds, 2.0f);
    const auto focused = box.hasKeyboardFocus(true);
    const auto hovered = box.isMouseOverOrDragging();
    graphics.setColour(focused || hovered ? cyan : ink);
    graphics.drawRoundedRectangle(bounds, 2.0f, focused ? 1.6f : 1.1f);

    const auto arrowWidth = juce::jmin(27.0f, bounds.getHeight() * 1.18f);
    const auto dividerX = bounds.getRight() - arrowWidth;
    graphics.setColour(ink.withAlpha(0.34f));
    graphics.drawVerticalLine(juce::roundToInt(dividerX), bounds.getY() + 4.0f, bounds.getBottom() - 4.0f);

    const auto centre = juce::Point<float> { bounds.getRight() - arrowWidth * 0.5f,
                                              bounds.getCentreY() + (down ? 0.7f : 0.0f) };
    juce::Path arrow;
    arrow.startNewSubPath(centre.x - 4.0f, centre.y - 2.0f);
    arrow.lineTo(centre.x, centre.y + 2.2f);
    arrow.lineTo(centre.x + 4.0f, centre.y - 2.0f);
    graphics.setColour(ink);
    strokeRounded(graphics, arrow, 1.5f);
}

juce::Font DesignLookAndFeel::getComboBoxFont(juce::ComboBox& box)
{
    return instrumentFont(juce::jlimit(9.5f, 12.0f, static_cast<float>(box.getHeight()) * 0.42f),
                          TextWeight::medium,
                          0.005f);
}

void DesignLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    const auto rightInset = juce::jmin(29, juce::roundToInt(static_cast<float>(box.getHeight()) * 1.2f));
    label.setBounds(9, 1, juce::jmax(0, box.getWidth() - rightInset - 10), box.getHeight() - 2);
    label.setFont(getComboBoxFont(box));
    label.setJustificationType(juce::Justification::centredLeft);
    label.setColour(juce::Label::textColourId, ink);
    label.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
}

juce::PopupMenu::Options DesignLookAndFeel::getOptionsForComboBoxPopupMenu(
    juce::ComboBox& box,
    juce::Label& label)
{
    auto options = juce::LookAndFeel_V4::getOptionsForComboBoxPopupMenu(box, label);
    if (box.getName() == "factoryPresetBrowser")
        options = options.withMinimumWidth(juce::jmax(320, box.getWidth()))
                      .withMaximumNumColumns(3)
                      .withStandardItemHeight(23);
    return options;
}

void DesignLookAndFeel::drawPopupMenuBackground(juce::Graphics& graphics, int width, int height)
{
    const auto bounds = juce::Rectangle<float> { 0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height) };
    graphics.setColour(paperBright);
    graphics.fillRect(bounds);
    graphics.setColour(ink);
    graphics.drawRect(bounds.reduced(0.5f), 1.0f);
}

void DesignLookAndFeel::drawPopupMenuItem(juce::Graphics& graphics,
                                          const juce::Rectangle<int>& area,
                                          bool separator,
                                          bool active,
                                          bool highlighted,
                                          bool ticked,
                                          bool hasSubMenu,
                                          const juce::String& text,
                                          const juce::String& shortcutText,
                                          const juce::Drawable* icon,
                                          const juce::Colour* textColour)
{
    if (separator)
    {
        graphics.setColour(ink.withAlpha(0.26f));
        graphics.drawHorizontalLine(area.getCentreY(),
                                    static_cast<float>(area.getX() + 9),
                                    static_cast<float>(area.getRight() - 9));
        return;
    }

    auto row = area.reduced(3, 1);
    if (highlighted && active)
    {
        graphics.setColour(cyanBright);
        graphics.fillRect(row);
        graphics.setColour(ink);
        graphics.drawRect(row, 1);
    }

    auto content = row.reduced(7, 0);
    const auto iconWidth = juce::jlimit(12, 19, area.getHeight() - 7);
    auto iconArea = content.removeFromLeft(iconWidth);
    content.removeFromLeft(5);

    auto colour = textColour != nullptr ? *textColour : ink;
    if (! active)
        colour = inkSoft.withAlpha(0.48f);
    graphics.setColour(colour);

    if (icon != nullptr)
    {
        icon->drawWithin(graphics,
                         iconArea.toFloat().reduced(1.0f),
                         juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize,
                         active ? 1.0f : 0.42f);
    }
    else if (ticked)
    {
        const auto indicator = iconArea.toFloat().withSizeKeepingCentre(8.0f, 8.0f);
        graphics.setColour(red);
        graphics.fillEllipse(indicator);
        graphics.setColour(ink);
        graphics.drawEllipse(indicator, 0.8f);
        graphics.setColour(colour);
    }

    if (hasSubMenu)
    {
        const auto submenu = content.removeFromRight(14).toFloat();
        juce::Path arrow;
        arrow.startNewSubPath(submenu.getX() + 3.0f, submenu.getCentreY() - 4.0f);
        arrow.lineTo(submenu.getX() + 7.0f, submenu.getCentreY());
        arrow.lineTo(submenu.getX() + 3.0f, submenu.getCentreY() + 4.0f);
        strokeRounded(graphics, arrow, 1.5f);
    }

    auto font = getPopupMenuFont();
    font.setExtraKerningFactor(0.035f);
    graphics.setFont(font);
    if (shortcutText.isNotEmpty())
    {
        auto shortcut = content.removeFromRight(juce::jmin(90, content.getWidth() / 2));
        graphics.setFont(font.withHeight(font.getHeight() * 0.84f));
        graphics.setColour(colour.withAlpha(0.68f));
        graphics.drawFittedText(shortcutText, shortcut, juce::Justification::centredRight, 1);
        graphics.setFont(font);
        graphics.setColour(colour);
    }
    graphics.drawFittedText(text, content, juce::Justification::centredLeft, 1, 0.72f);
}

void DesignLookAndFeel::drawPopupMenuSectionHeader(juce::Graphics& graphics,
                                                   const juce::Rectangle<int>& area,
                                                   const juce::String& sectionName)
{
    const auto bounds = area.reduced(10, 1);
    auto font = instrumentFont(juce::jlimit(9.0f, 11.0f,
                                            static_cast<float>(area.getHeight()) * 0.42f),
                               TextWeight::semiBold,
                               0.035f);
    graphics.setFont(font);
    graphics.setColour(ink);
    graphics.drawFittedText(sectionName.toUpperCase(), bounds, juce::Justification::centredLeft, 1, 0.75f);
    graphics.setColour(red);
    graphics.drawHorizontalLine(area.getBottom() - 1,
                                static_cast<float>(bounds.getX()),
                                static_cast<float>(bounds.getRight()));
}

juce::Font DesignLookAndFeel::getPopupMenuFont()
{
    return instrumentFont(11.5f, TextWeight::regular);
}

void DesignLookAndFeel::drawLabel(juce::Graphics& graphics, juce::Label& label)
{
    const auto* parent = label.getParentComponent();
    const auto sliderTextBox = dynamic_cast<const juce::Slider*>(parent) != nullptr;
    const auto comboText = dynamic_cast<const juce::ComboBox*>(parent) != nullptr;

    if (sliderTextBox)
    {
        const auto bounds = label.getLocalBounds().toFloat().reduced(0.5f);
        graphics.setColour(paperBright);
        graphics.fillRoundedRectangle(bounds, 1.5f);
        graphics.setColour(label.hasKeyboardFocus(true) ? cyan : ink.withAlpha(0.62f));
        graphics.drawRoundedRectangle(bounds,
                                      1.5f,
                                      label.hasKeyboardFocus(true) ? 1.5f : 0.9f);
    }

    if (! label.isBeingEdited())
    {
        auto font = getLabelFont(label);
        if (sliderTextBox)
            font.setHeight(juce::jlimit(8.0f, 9.8f, static_cast<float>(label.getHeight()) * 0.62f));
        graphics.setFont(font);
        const auto colour = comboText || sliderTextBox ? ink : label.findColour(juce::Label::textColourId);
        graphics.setColour(colour.withMultipliedAlpha(label.isEnabled() ? 1.0f : 0.42f));
        const auto textArea = getLabelBorderSize(label).subtractedFrom(label.getLocalBounds());
        const auto lines = textArea.getHeight() < juce::roundToInt(font.getHeight() * 2.0f)
                               ? 1
                               : juce::jmax(1, static_cast<int>(std::floor(
                                     static_cast<float>(textArea.getHeight()) / font.getHeight())));
        graphics.drawFittedText(label.getText(),
                                textArea,
                                label.getJustificationType(),
                                lines,
                                juce::jmax(0.82f, label.getMinimumHorizontalScale()));
    }
}

juce::Font DesignLookAndFeel::getLabelFont(juce::Label& label)
{
    auto font = label.getFont();
    const auto height = juce::jlimit(8.0f, 13.0f, font.getHeight());
    if (font.getTypefaceName().containsIgnoreCase("Instrument Sans"))
    {
        font.setHeight(height);
        return font;
    }

    return instrumentFont(height,
                          font.isBold() ? TextWeight::semiBold : TextWeight::regular,
                          font.isBold() ? 0.02f : 0.0f);
}
} // namespace gp2

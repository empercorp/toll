#include "LookAndFeel.h"

TollLookAndFeel::TollLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, obsidian());
    setColour (juce::ComboBox::backgroundColourId, panel());
    setColour (juce::ComboBox::outlineColourId, pewter().withAlpha (0.45f));
    setColour (juce::ComboBox::textColourId, ink());
    setColour (juce::ComboBox::arrowColourId, silver());
    setColour (juce::PopupMenu::backgroundColourId, faceplate());
    setColour (juce::PopupMenu::textColourId, ink());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, pewter().withAlpha (0.28f));
    setColour (juce::PopupMenu::highlightedTextColourId, warmSilver());
    setColour (juce::Label::textColourId, mute());
    setColour (juce::Slider::rotarySliderFillColourId, silver());
    setColour (juce::Slider::thumbColourId, warmSilver());
}

void TollLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                        juce::Slider& slider)
{
    juce::ignoreUnused (slider);
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height)).reduced (4.0f);
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour (juce::Colour (0xff101114));
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    g.setColour (pewter().withAlpha (0.35f));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.2f);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff2a2b30));
    g.strokePath (track, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f,
                         rotaryStartAngle, angle, true);
    g.setColour (silver());
    g.strokePath (value, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float inner = radius * 0.62f;
    juce::ColourGradient grad (juce::Colour (0xff2c2d32), centre.x, centre.y - inner,
                               juce::Colour (0xff17181c), centre.x, centre.y + inner, false);
    g.setGradientFill (grad);
    g.fillEllipse (centre.x - inner, centre.y - inner, inner * 2.0f, inner * 2.0f);

    juce::Path pointer;
    const float pointerLen = inner * 0.78f;
    pointer.startNewSubPath (centre.x, centre.y - 3.0f);
    pointer.lineTo (centre.x, centre.y - pointerLen);
    g.setColour (warmSilver());
    g.strokePath (pointer, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                  juce::AffineTransform::rotation (angle, centre.x, centre.y));
}

void TollLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                    int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height));
    g.setColour (panel());
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (box.hasKeyboardFocus (true) ? silver() : pewter().withAlpha (0.5f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

    juce::Path arrow;
    const float cx = static_cast<float> (width) - 14.0f;
    const float cy = static_cast<float> (height) * 0.5f;
    arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.5f);
    g.setColour (silver());
    g.fillPath (arrow);
}

void TollLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (faceplate());
    g.setColour (pewter().withAlpha (0.4f));
    g.drawRect (0, 0, width, height);
}

void TollLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                                         bool isSeparator, bool isActive, bool isHighlighted,
                                         bool isTicked, bool, const juce::String& text,
                                         const juce::String&, const juce::Drawable*,
                                         const juce::Colour*)
{
    if (isSeparator)
    {
        g.setColour (pewter().withAlpha (0.3f));
        g.fillRect (area.reduced (8, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }

    if (isHighlighted && isActive)
    {
        g.setColour (pewter().withAlpha (0.22f));
        g.fillRect (area);
    }

    g.setColour (isActive ? (isTicked ? warmSilver() : ink()) : mute());
    g.setFont (juce::FontOptions (14.0f));
    g.drawText (text, area.reduced (12, 0), juce::Justification::centredLeft);
}

juce::Font TollLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (14.0f));
}

juce::Font TollLookAndFeel::getPopupMenuFont()
{
    return juce::Font (juce::FontOptions (14.0f));
}

juce::Label* TollLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* label = LookAndFeel_V4::createSliderTextBox (slider);
    label->setColour (juce::Label::textColourId, mute());
    return label;
}

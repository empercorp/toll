#include "DrumPad.h"
#include "LookAndFeel.h"

DrumPad::DrumPad (const juce::String& title, const juce::String& noteLabel)
    : Button (title),
      titleText (title),
      noteText (noteLabel)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void DrumPad::mouseDown (const juce::MouseEvent& e)
{
    Button::mouseDown (e);
    const float y = juce::jlimit (0.0f, 1.0f, 1.0f - static_cast<float> (e.y) / static_cast<float> (juce::jmax (1, getHeight())));
    const float velocity = 0.28f + 0.72f * y;
    if (onAudition)
        onAudition (velocity);
}

void DrumPad::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto bounds = getLocalBounds().toFloat().reduced (1.0f);
    const auto fill = down ? juce::Colour (0xff2a2b31)
                           : (highlighted ? juce::Colour (0xff222328) : juce::Colour (0xff1a1b1f));
    g.setColour (fill);
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (down ? TollLookAndFeel::warmSilver() : TollLookAndFeel::pewter().withAlpha (0.55f));
    g.drawRoundedRectangle (bounds, 6.0f, 1.2f);

    g.setColour (TollLookAndFeel::ink());
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (titleText, bounds.removeFromTop (bounds.getHeight() * 0.58f), juce::Justification::centredBottom);

    g.setColour (TollLookAndFeel::silver());
    g.setFont (juce::FontOptions (12.0f));
    g.drawText (noteText, bounds, juce::Justification::centredTop);
}

#include "Knob.h"
#include "LookAndFeel.h"

TollKnob::TollKnob (juce::AudioProcessorValueTreeState& apvts,
                    const juce::String& paramId,
                    const juce::String& labelText)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    slider.setPopupDisplayEnabled (true, true, this);
    slider.setMouseDragSensitivity (140);

    if (auto* param = apvts.getParameter (paramId))
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));

    name.setText (labelText, juce::dontSendNotification);
    name.setJustificationType (juce::Justification::centred);
    name.setColour (juce::Label::textColourId, TollLookAndFeel::mute());
    name.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    name.setInterceptsMouseClicks (false, false);

    value.setJustificationType (juce::Justification::centred);
    value.setColour (juce::Label::textColourId, TollLookAndFeel::silver());
    value.setFont (juce::FontOptions (11.0f));
    value.setInterceptsMouseClicks (false, false);

    note.setJustificationType (juce::Justification::centred);
    note.setColour (juce::Label::textColourId, TollLookAndFeel::warmSilver());
    note.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    note.setInterceptsMouseClicks (false, false);
    note.setVisible (false);

    slider.onValueChange = [this]
    {
        value.setText (slider.getTextFromValue (slider.getValue()), juce::dontSendNotification);
    };

    addAndMakeVisible (slider);
    addAndMakeVisible (name);
    addAndMakeVisible (value);
    addAndMakeVisible (note);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, slider);
    value.setText (slider.getTextFromValue (slider.getValue()), juce::dontSendNotification);
}

void TollKnob::setNoteReadoutVisible (bool shouldShow)
{
    showNote = shouldShow;
    note.setVisible (shouldShow);
}

void TollKnob::setNoteText (const juce::String& text)
{
    note.setText (text, juce::dontSendNotification);
}

void TollKnob::syncValueLabel()
{
    value.setText (slider.getTextFromValue (slider.getValue()), juce::dontSendNotification);
}

void TollKnob::resized()
{
    auto r = getLocalBounds();
    name.setBounds (r.removeFromTop (16));
    if (showNote)
        note.setBounds (r.removeFromBottom (14));
    value.setBounds (r.removeFromBottom (14));
    slider.setBounds (r);
}

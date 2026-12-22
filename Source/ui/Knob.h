#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

class TollKnob : public juce::Component
{
public:
    TollKnob (juce::AudioProcessorValueTreeState& apvts,
              const juce::String& paramId,
              const juce::String& labelText);

    void resized() override;
    juce::Slider& getSlider() noexcept { return slider; }
    void setNoteReadoutVisible (bool shouldShow);
    void setNoteText (const juce::String& text);
    void syncValueLabel();

private:
    juce::Slider slider;
    juce::Label name;
    juce::Label value;
    juce::Label note;
    bool showNote = false;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

class DrumPad : public juce::Button
{
public:
    DrumPad (const juce::String& title, const juce::String& noteLabel);

    void paintButton (juce::Graphics& g, bool highlighted, bool down) override;
    void mouseDown (const juce::MouseEvent& e) override;

    std::function<void (float velocity)> onAudition;

private:
    juce::String titleText;
    juce::String noteText;
};

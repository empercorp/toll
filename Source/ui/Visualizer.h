#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

class StrikeVisualizer : public juce::Component,
                         private juce::Timer
{
public:
    StrikeVisualizer();
    ~StrikeVisualizer() override;

    void paint (juce::Graphics& g) override;
    void pushStrike (int drumIndex, float velocity);

private:
    void timerCallback() override;

    struct Ripple
    {
        float x = 0.5f;
        float radius = 0.0f;
        float alpha = 0.0f;
        float speed = 1.0f;
        bool active = false;
    };

    std::array<Ripple, 24> ripples {};
    float idlePhase = 0.0f;
};

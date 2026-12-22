#include "Visualizer.h"
#include "LookAndFeel.h"
#include <cmath>

StrikeVisualizer::StrikeVisualizer()
{
    startTimerHz (45);
}

StrikeVisualizer::~StrikeVisualizer()
{
    stopTimer();
}

void StrikeVisualizer::pushStrike (int drumIndex, float velocity)
{
    static constexpr float positions[5] = { 0.12f, 0.31f, 0.50f, 0.69f, 0.88f };
    const int drum = juce::jlimit (0, 4, drumIndex);
    const float vel = juce::jlimit (0.05f, 1.0f, velocity);

    for (int n = 0; n < 3; ++n)
    {
        for (auto& r : ripples)
        {
            if (! r.active)
            {
                r.active = true;
                r.x = positions[drum];
                r.radius = 4.0f + 6.0f * static_cast<float> (n);
                r.alpha = vel * (0.55f - 0.12f * static_cast<float> (n));
                r.speed = 1.6f + 1.1f * vel + 0.25f * static_cast<float> (n);
                break;
            }
        }
    }
}

void StrikeVisualizer::timerCallback()
{
    idlePhase += 0.018f;
    if (idlePhase > juce::MathConstants<float>::twoPi)
        idlePhase -= juce::MathConstants<float>::twoPi;

    for (auto& r : ripples)
    {
        if (! r.active)
            continue;
        r.radius += r.speed;
        r.alpha *= 0.965f;
        if (r.alpha < 0.015f || r.radius > 220.0f)
            r.active = false;
    }

    repaint();
}

void StrikeVisualizer::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff101114));
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (TollLookAndFeel::pewter().withAlpha (0.28f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

    const float cy = bounds.getCentreY();
    g.setColour (TollLookAndFeel::pewter().withAlpha (0.08f + 0.03f * std::sin (idlePhase)));
    g.drawLine (bounds.getX() + 12.0f, cy, bounds.getRight() - 12.0f, cy, 1.0f);

    for (const auto& r : ripples)
    {
        if (! r.active)
            continue;

        const float cx = bounds.getX() + r.x * bounds.getWidth();
        g.setColour (TollLookAndFeel::silver().withAlpha (r.alpha));
        g.drawEllipse (cx - r.radius, cy - r.radius * 0.42f, r.radius * 2.0f, r.radius * 0.84f, 1.15f);
        g.setColour (TollLookAndFeel::warmSilver().withAlpha (r.alpha * 0.35f));
        g.drawEllipse (cx - r.radius * 0.62f, cy - r.radius * 0.26f, r.radius * 1.24f, r.radius * 0.52f, 1.0f);
    }
}

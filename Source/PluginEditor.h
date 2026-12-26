#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/LookAndFeel.h"
#include "ui/Knob.h"
#include "ui/DrumPad.h"
#include "ui/Visualizer.h"
#include <array>
#include <memory>

class TollAudioProcessorEditor : public juce::AudioProcessorEditor,
                                 private juce::Timer
{
public:
    explicit TollAudioProcessorEditor (TollAudioProcessor&);
    ~TollAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshAnvilNote();
    void layoutVoice (juce::Rectangle<int> area, int index);

    TollAudioProcessor& processor;
    TollLookAndFeel lookAndFeel;

    juce::Label wordmark;
    juce::Label badge;
    juce::ComboBox presetBox;
    StrikeVisualizer visualizer;

    std::array<std::unique_ptr<DrumPad>, 5> pads;
    std::array<std::unique_ptr<TollKnob>, 5> levelKnobs;
    std::array<std::unique_ptr<TollKnob>, 5> tuneKnobs;
    std::array<std::unique_ptr<TollKnob>, 5> decayKnobs;
    std::array<std::unique_ptr<TollKnob>, 5> toneKnobs;

    std::unique_ptr<TollKnob> distanceKnob;
    std::unique_ptr<TollKnob> gritKnob;
    std::unique_ptr<TollKnob> tuneKnob;
    std::unique_ptr<TollKnob> decayKnob;
    std::unique_ptr<TollKnob> outputKnob;

    juce::Label masterCaption;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TollAudioProcessorEditor)
};

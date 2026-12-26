#include "PluginEditor.h"
#include "Presets.h"
#include "Parameters.h"
#include "dsp/Voices.h"

namespace
{
constexpr const char* kDrumNames[5] = { "KICK", "SNARE", "TOM", "DUST", "ANVIL" };
constexpr const char* kDrumNotes[5] = { "C1", "D1", "F1", "F#1", "C2" };
constexpr const char* kLevelIds[5] = { ParamIDs::kickLevel, ParamIDs::snareLevel, ParamIDs::tomLevel, ParamIDs::dustLevel, ParamIDs::anvilLevel };
constexpr const char* kTuneIds[5]  = { ParamIDs::kickTune,  ParamIDs::snareTune,  ParamIDs::tomTune,  ParamIDs::dustTune,  ParamIDs::anvilTune };
constexpr const char* kDecayIds[5] = { ParamIDs::kickDecay, ParamIDs::snareDecay, ParamIDs::tomDecay, ParamIDs::dustDecay, ParamIDs::anvilDecay };
constexpr const char* kToneIds[5]  = { ParamIDs::kickTone,  ParamIDs::snareTone,  ParamIDs::tomTone,  ParamIDs::dustTone,  ParamIDs::anvilTone };
}

TollAudioProcessorEditor::TollAudioProcessorEditor (TollAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p)
{
    setLookAndFeel (&lookAndFeel);

    wordmark.setText ("Toll.", juce::dontSendNotification);
    wordmark.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    wordmark.setColour (juce::Label::textColourId, TollLookAndFeel::warmSilver());
    wordmark.setJustificationType (juce::Justification::centredLeft);
    wordmark.setInterceptsMouseClicks (false, false);

    badge.setText ("SELENE DSP", juce::dontSendNotification);
    badge.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    badge.setColour (juce::Label::textColourId, TollLookAndFeel::pewter());
    badge.setJustificationType (juce::Justification::centredLeft);
    badge.setInterceptsMouseClicks (false, false);

    presetBox.setTextWhenNothingSelected ("Presets");
    for (int i = 0; i < getNumFactoryPresets(); ++i)
        presetBox.addItem (getFactoryPresets()[static_cast<size_t> (i)].name, i + 1);
    presetBox.setSelectedId (processor.getCurrentPreset() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
        {
            processor.setCurrentPreset (idx);
            refreshAnvilNote();
        }
    };

    masterCaption.setText ("MASTER CHARACTER", juce::dontSendNotification);
    masterCaption.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    masterCaption.setColour (juce::Label::textColourId, TollLookAndFeel::mute());
    masterCaption.setJustificationType (juce::Justification::centredLeft);
    masterCaption.setInterceptsMouseClicks (false, false);

    for (int i = 0; i < 5; ++i)
    {
        const auto idx = static_cast<size_t> (i);
        pads[idx] = std::make_unique<DrumPad> (kDrumNames[i], kDrumNotes[i]);
        pads[idx]->onAudition = [this, i] (float velocity)
        {
            processor.audition (i, velocity);
            visualizer.pushStrike (i, velocity);
        };

        levelKnobs[idx] = std::make_unique<TollKnob> (processor.apvts, kLevelIds[i], "LEVEL");
        tuneKnobs[idx]  = std::make_unique<TollKnob> (processor.apvts, kTuneIds[i],  "TUNE");
        decayKnobs[idx] = std::make_unique<TollKnob> (processor.apvts, kDecayIds[i], "DECAY");
        toneKnobs[idx]  = std::make_unique<TollKnob> (processor.apvts, kToneIds[i],  "TONE");
    }

    tuneKnobs[4]->setNoteReadoutVisible (true);
    tuneKnobs[4]->getSlider().onValueChange = [this]
    {
        tuneKnobs[4]->syncValueLabel();
        refreshAnvilNote();
    };

    distanceKnob = std::make_unique<TollKnob> (processor.apvts, ParamIDs::distance, "DISTANCE");
    gritKnob     = std::make_unique<TollKnob> (processor.apvts, ParamIDs::grit,     "GRIT");
    tuneKnob     = std::make_unique<TollKnob> (processor.apvts, ParamIDs::tune,     "TUNE");
    decayKnob    = std::make_unique<TollKnob> (processor.apvts, ParamIDs::decay,    "DECAY");
    outputKnob   = std::make_unique<TollKnob> (processor.apvts, ParamIDs::output,   "OUTPUT");

    addAndMakeVisible (wordmark);
    addAndMakeVisible (badge);
    addAndMakeVisible (presetBox);
    addAndMakeVisible (visualizer);
    addAndMakeVisible (masterCaption);

    for (int i = 0; i < 5; ++i)
    {
        const auto idx = static_cast<size_t> (i);
        addAndMakeVisible (*pads[idx]);
        addAndMakeVisible (*levelKnobs[idx]);
        addAndMakeVisible (*tuneKnobs[idx]);
        addAndMakeVisible (*decayKnobs[idx]);
        addAndMakeVisible (*toneKnobs[idx]);
    }

    addAndMakeVisible (*distanceKnob);
    addAndMakeVisible (*gritKnob);
    addAndMakeVisible (*tuneKnob);
    addAndMakeVisible (*decayKnob);
    addAndMakeVisible (*outputKnob);

    refreshAnvilNote();
    startTimerHz (30);

    // All children are created and made visible before the first resized() pass.
    setSize (1120, 720);
}

TollAudioProcessorEditor::~TollAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void TollAudioProcessorEditor::refreshAnvilNote()
{
    const float anvilTune = processor.apvts.getRawParameterValue (ParamIDs::anvilTune)->load();
    const float globalTune = processor.apvts.getRawParameterValue (ParamIDs::tune)->load();
    const int midi = juce::jlimit (0, 127, juce::roundToInt (48.0f + anvilTune + globalTune));
    tuneKnobs[4]->setNoteText (midiNoteName (midi));
}

void TollAudioProcessorEditor::timerCallback()
{
    for (int i = 0; i < 5; ++i)
    {
        const float vel = processor.consumeStrike (i);
        if (vel > 0.0f)
            visualizer.pushStrike (i, vel);
    }
    refreshAnvilNote();
}

void TollAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (TollLookAndFeel::obsidian());

    auto bounds = getLocalBounds().toFloat();
    g.setColour (TollLookAndFeel::faceplate());
    g.fillRoundedRectangle (bounds.reduced (8.0f), 10.0f);

    g.setColour (TollLookAndFeel::pewter().withAlpha (0.18f));
    g.drawRoundedRectangle (bounds.reduced (8.5f), 10.0f, 1.0f);

    auto header = getLocalBounds().reduced (20, 16).removeFromTop (52);
    g.setColour (TollLookAndFeel::pewter().withAlpha (0.16f));
    g.drawLine (static_cast<float> (header.getX()), static_cast<float> (header.getBottom() + 6),
                static_cast<float> (header.getRight()), static_cast<float> (header.getBottom() + 6), 1.0f);
}

void TollAudioProcessorEditor::layoutVoice (juce::Rectangle<int> area, int index)
{
    const auto idx = static_cast<size_t> (index);
    area.reduce (8, 0);
    pads[idx]->setBounds (area.removeFromTop (64));
    area.removeFromTop (8);

    auto top = area.removeFromTop (area.getHeight() / 2);
    auto bottom = area;
    const int halfW = top.getWidth() / 2;
    levelKnobs[idx]->setBounds (top.removeFromLeft (halfW).reduced (2));
    tuneKnobs[idx]->setBounds (top.reduced (2));
    decayKnobs[idx]->setBounds (bottom.removeFromLeft (halfW).reduced (2));
    toneKnobs[idx]->setBounds (bottom.reduced (2));
}

void TollAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (20, 16);

    auto header = r.removeFromTop (52);
    wordmark.setBounds (header.removeFromLeft (140));
    badge.setBounds (header.removeFromLeft (120).withTrimmedTop (18));
    presetBox.setBounds (header.removeFromRight (240).reduced (0, 10));

    r.removeFromTop (10);
    visualizer.setBounds (r.removeFromTop (86));
    r.removeFromTop (12);

    auto master = r.removeFromBottom (168);
    masterCaption.setBounds (master.removeFromTop (18));
    const int masterW = master.getWidth() / 5;
    distanceKnob->setBounds (master.removeFromLeft (masterW).reduced (10, 4));
    gritKnob->setBounds (master.removeFromLeft (masterW).reduced (10, 4));
    tuneKnob->setBounds (master.removeFromLeft (masterW).reduced (10, 4));
    decayKnob->setBounds (master.removeFromLeft (masterW).reduced (10, 4));
    outputKnob->setBounds (master.reduced (10, 4));

    r.removeFromBottom (8);
    const int voiceW = r.getWidth() / 5;
    for (int i = 0; i < 5; ++i)
        layoutVoice (r.removeFromLeft (voiceW), i);
}

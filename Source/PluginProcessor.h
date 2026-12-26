#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "dsp/Engine.h"

class TollAudioProcessor : public juce::AudioProcessor
{
public:
    TollAudioProcessor();
    ~TollAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void audition (int drumIndex, float velocity);
    float consumeStrike (int drumIndex) noexcept { return engine.consumeStrike (drumIndex); }
    int getCurrentPreset() const noexcept { return currentPreset; }
    void setCurrentPreset (int index);

    juce::AudioProcessorValueTreeState apvts;

private:
    toll::EngineParameters readParameters() const;
    void handleMidi (const juce::MidiBuffer& midi);

    toll::Engine engine;
    juce::SpinLock auditionLock;
    struct AuditionEvent { int drum = 0; float velocity = 0.0f; };
    juce::Array<AuditionEvent> auditionQueue;
    int currentPreset = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TollAudioProcessor)
};

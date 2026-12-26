#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

struct FactoryPreset
{
    const char* name;
    std::array<float, 25> values;
};

const std::array<FactoryPreset, 8>& getFactoryPresets();
void applyFactoryPreset (juce::AudioProcessorValueTreeState& apvts, int index);
int getNumFactoryPresets();

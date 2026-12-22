#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace ParamIDs
{
inline constexpr auto kickLevel  = "kickLevel";
inline constexpr auto kickTune   = "kickTune";
inline constexpr auto kickDecay  = "kickDecay";
inline constexpr auto kickTone   = "kickTone";

inline constexpr auto snareLevel = "snareLevel";
inline constexpr auto snareTune  = "snareTune";
inline constexpr auto snareDecay = "snareDecay";
inline constexpr auto snareTone  = "snareTone";

inline constexpr auto tomLevel   = "tomLevel";
inline constexpr auto tomTune    = "tomTune";
inline constexpr auto tomDecay   = "tomDecay";
inline constexpr auto tomTone    = "tomTone";

inline constexpr auto dustLevel  = "dustLevel";
inline constexpr auto dustTune   = "dustTune";
inline constexpr auto dustDecay  = "dustDecay";
inline constexpr auto dustTone   = "dustTone";

inline constexpr auto anvilLevel = "anvilLevel";
inline constexpr auto anvilTune  = "anvilTune";
inline constexpr auto anvilDecay = "anvilDecay";
inline constexpr auto anvilTone  = "anvilTone";

inline constexpr auto distance   = "distance";
inline constexpr auto grit       = "grit";
inline constexpr auto tune       = "tune";
inline constexpr auto decay      = "decay";
inline constexpr auto output     = "output";
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

juce::String midiNoteName (int midiNote);

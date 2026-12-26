#include "Parameters.h"

namespace
{
std::unique_ptr<juce::AudioParameterFloat> makePercent (const juce::String& id,
                                                        const juce::String& name,
                                                        float defaultValue)
{
    return std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { id, 1 },
        name,
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f },
        defaultValue,
        juce::AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (
            [] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)); }));
}

std::unique_ptr<juce::AudioParameterFloat> makeTune (const juce::String& id,
                                                     const juce::String& name,
                                                     float defaultValue)
{
    return std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { id, 1 },
        name,
        juce::NormalisableRange<float> { -12.0f, 12.0f, 0.01f },
        defaultValue,
        juce::AudioParameterFloatAttributes().withLabel ("st"));
}
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (makePercent (ParamIDs::kickLevel,  "Kick Level",  0.86f));
    params.push_back (makeTune    (ParamIDs::kickTune,   "Kick Tune",   -2.0f));
    params.push_back (makePercent (ParamIDs::kickDecay,  "Kick Decay",  0.62f));
    params.push_back (makePercent (ParamIDs::kickTone,   "Kick Tone",   0.38f));

    params.push_back (makePercent (ParamIDs::snareLevel, "Snare Level", 0.72f));
    params.push_back (makeTune    (ParamIDs::snareTune,  "Snare Tune",  0.0f));
    params.push_back (makePercent (ParamIDs::snareDecay, "Snare Decay", 0.48f));
    params.push_back (makePercent (ParamIDs::snareTone,  "Snare Tone",  0.42f));

    params.push_back (makePercent (ParamIDs::tomLevel,   "Tom Level",   0.70f));
    params.push_back (makeTune    (ParamIDs::tomTune,    "Tom Tune",    -3.0f));
    params.push_back (makePercent (ParamIDs::tomDecay,   "Tom Decay",   0.70f));
    params.push_back (makePercent (ParamIDs::tomTone,    "Tom Tone",    0.35f));

    params.push_back (makePercent (ParamIDs::dustLevel,  "Dust Level",  0.38f));
    params.push_back (makeTune    (ParamIDs::dustTune,   "Dust Tune",   0.0f));
    params.push_back (makePercent (ParamIDs::dustDecay,  "Dust Decay",  0.55f));
    params.push_back (makePercent (ParamIDs::dustTone,   "Dust Tone",   0.40f));

    params.push_back (makePercent (ParamIDs::anvilLevel, "Anvil Level", 0.64f));
    params.push_back (makeTune    (ParamIDs::anvilTune,  "Anvil Tune",  -5.0f));
    params.push_back (makePercent (ParamIDs::anvilDecay, "Anvil Decay", 0.78f));
    params.push_back (makePercent (ParamIDs::anvilTone,  "Anvil Tone",  0.45f));

    params.push_back (makePercent (ParamIDs::distance, "Distance", 0.42f));
    params.push_back (makePercent (ParamIDs::grit,     "Grit",     0.28f));
    params.push_back (makeTune    (ParamIDs::tune,     "Tune",     0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::decay, 1 },
        "Decay",
        juce::NormalisableRange<float> { 0.3f, 2.5f, 0.001f },
        1.05f,
        juce::AudioParameterFloatAttributes().withLabel ("x")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::output, 1 },
        "Output",
        juce::NormalisableRange<float> { -24.0f, 12.0f, 0.01f },
        -1.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    return { params.begin(), params.end() };
}

juce::String midiNoteName (int midiNote)
{
    static constexpr const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int clamped = juce::jlimit (0, 127, midiNote);
    const int pc = clamped % 12;
    const int octave = (clamped / 12) - 1;
    return juce::String (names[pc]) + juce::String (octave);
}

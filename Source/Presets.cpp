#include "Presets.h"
#include "Parameters.h"

namespace
{
// Order: kick L/T/D/Tone, snare, tom, dust, anvil, distance, grit, tune, decay, output
constexpr std::array<FactoryPreset, 8> kPresets {{
    { "Midnight Ritual", {{
        0.86f, -2.0f, 0.62f, 0.38f,
        0.72f,  0.0f, 0.48f, 0.42f,
        0.70f, -3.0f, 0.70f, 0.35f,
        0.38f,  0.0f, 0.55f, 0.40f,
        0.64f, -5.0f, 0.78f, 0.45f,
        0.42f, 0.28f, 0.0f, 1.05f, -1.0f
    }}},
    { "Bristol Dust", {{
        0.90f,  1.0f, 0.32f, 0.48f,
        0.78f,  0.0f, 0.30f, 0.34f,
        0.55f,  0.0f, 0.36f, 0.40f,
        0.58f,  1.0f, 0.42f, 0.52f,
        0.28f, -2.0f, 0.40f, 0.38f,
        0.08f, 0.62f, 0.0f, 0.82f, -0.5f
    }}},
    { "Cathedral Iron", {{
        0.80f, -3.0f, 0.74f, 0.32f,
        0.60f, -1.0f, 0.58f, 0.36f,
        0.82f, -4.0f, 0.86f, 0.30f,
        0.30f,  0.0f, 0.60f, 0.28f,
        0.84f, -7.0f, 0.92f, 0.50f,
        0.82f, 0.22f, -1.0f, 1.35f, -1.5f
    }}},
    { "Subterranean Doom", {{
        0.94f, -5.0f, 0.88f, 0.28f,
        0.58f, -2.0f, 0.55f, 0.30f,
        0.86f, -6.0f, 0.90f, 0.26f,
        0.24f, -2.0f, 0.50f, 0.22f,
        0.50f, -8.0f, 0.80f, 0.32f,
        0.50f, 0.34f, -7.0f, 1.55f, -2.0f
    }}},
    { "Tape Ghost", {{
        0.78f,  0.0f, 0.44f, 0.36f,
        0.84f,  0.0f, 0.52f, 0.28f,
        0.50f, -1.0f, 0.48f, 0.30f,
        0.72f,  0.0f, 0.70f, 0.46f,
        0.40f, -3.0f, 0.60f, 0.34f,
        0.30f, 0.88f, 0.0f, 1.00f, -1.0f
    }}},
    { "Funeral Bell", {{
        0.62f, -4.0f, 0.58f, 0.30f,
        0.40f, -2.0f, 0.40f, 0.32f,
        0.58f, -5.0f, 0.72f, 0.28f,
        0.22f,  0.0f, 0.48f, 0.24f,
        0.92f, -9.0f, 0.96f, 0.42f,
        0.70f, 0.26f, -2.0f, 1.70f, -1.5f
    }}},
    { "Close Skin & Wood", {{
        0.88f,  0.0f, 0.40f, 0.44f,
        0.80f,  1.0f, 0.34f, 0.50f,
        0.74f,  0.0f, 0.42f, 0.46f,
        0.34f,  2.0f, 0.30f, 0.55f,
        0.36f,  0.0f, 0.38f, 0.48f,
        0.05f, 0.12f, 0.0f, 0.78f, 0.0f
    }}},
    { "Abyssal Slow-Mo", {{
        0.92f, -4.0f, 0.90f, 0.26f,
        0.64f, -3.0f, 0.70f, 0.28f,
        0.84f, -6.0f, 0.94f, 0.24f,
        0.36f, -4.0f, 0.80f, 0.20f,
        0.70f,-10.0f, 0.95f, 0.30f,
        0.90f, 0.40f,-10.0f, 2.10f, -2.5f
    }}}
}};

constexpr const char* kParamOrder[] = {
    ParamIDs::kickLevel, ParamIDs::kickTune, ParamIDs::kickDecay, ParamIDs::kickTone,
    ParamIDs::snareLevel, ParamIDs::snareTune, ParamIDs::snareDecay, ParamIDs::snareTone,
    ParamIDs::tomLevel, ParamIDs::tomTune, ParamIDs::tomDecay, ParamIDs::tomTone,
    ParamIDs::dustLevel, ParamIDs::dustTune, ParamIDs::dustDecay, ParamIDs::dustTone,
    ParamIDs::anvilLevel, ParamIDs::anvilTune, ParamIDs::anvilDecay, ParamIDs::anvilTone,
    ParamIDs::distance, ParamIDs::grit, ParamIDs::tune, ParamIDs::decay, ParamIDs::output
};
}

const std::array<FactoryPreset, 8>& getFactoryPresets()
{
    return kPresets;
}

int getNumFactoryPresets()
{
    return static_cast<int> (kPresets.size());
}

void applyFactoryPreset (juce::AudioProcessorValueTreeState& apvts, int index)
{
    const int i = juce::jlimit (0, getNumFactoryPresets() - 1, index);
    const auto& preset = kPresets[static_cast<size_t> (i)];

    for (size_t p = 0; p < preset.values.size(); ++p)
    {
        if (auto* param = apvts.getParameter (kParamOrder[p]))
        {
            const float norm = param->convertTo0to1 (preset.values[p]);
            param->beginChangeGesture();
            param->setValueNotifyingHost (norm);
            param->endChangeGesture();
        }
    }
}

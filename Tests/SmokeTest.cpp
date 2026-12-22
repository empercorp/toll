#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"

#include <cmath>
#include <iostream>
#include <vector>

namespace
{
int gFailures = 0;

void expect (bool cond, const juce::String& message)
{
    if (! cond)
    {
        std::cerr << "FAIL: " << message << std::endl;
        ++gFailures;
    }
    else
    {
        std::cout << "PASS: " << message << std::endl;
    }
}

void setParam (TollAudioProcessor& proc, const char* id, float value)
{
    if (auto* p = proc.apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

struct RenderStats
{
    float peak = 0.0f;
    float rms = 0.0f;
    float tailRms = 0.0f;
    float stereoDiff = 0.0f;
    bool finite = true;
    int silentBlocks = 0;
};

RenderStats renderHit (TollAudioProcessor& proc, int midiNote, double seconds, double tailStart)
{
    const double sr = 48000.0;
    const int block = 256;
    proc.prepareToPlay (sr, block);

    juce::AudioBuffer<float> buffer (2, block);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, midiNote, (juce::uint8) 110), 0);

    const int total = static_cast<int> (seconds * sr);
    const int tailAt = static_cast<int> (tailStart * sr);
    double sumSq = 0.0;
    double tailSq = 0.0;
    double stereoSq = 0.0;
    int count = 0;
    int tailCount = 0;
    RenderStats stats;

    int rendered = 0;
    bool first = true;
    while (rendered < total)
    {
        buffer.clear();
        juce::MidiBuffer blockMidi;
        if (first)
        {
            blockMidi = midi;
            first = false;
        }

        proc.processBlock (buffer, blockMidi);

        for (int i = 0; i < block && rendered + i < total; ++i)
        {
            const float l = buffer.getSample (0, i);
            const float r = buffer.getSample (1, i);
            if (! std::isfinite (l) || ! std::isfinite (r))
                stats.finite = false;

            stats.peak = std::max (stats.peak, std::max (std::abs (l), std::abs (r)));
            sumSq += static_cast<double> (l * l + r * r);
            ++count;

            if (rendered + i >= tailAt)
            {
                tailSq += static_cast<double> (l * l + r * r);
                stereoSq += static_cast<double> ((l - r) * (l - r));
                ++tailCount;
            }
        }

        rendered += block;
    }

    stats.rms = count > 0 ? static_cast<float> (std::sqrt (sumSq / (2.0 * count))) : 0.0f;
    stats.tailRms = tailCount > 0 ? static_cast<float> (std::sqrt (tailSq / (2.0 * tailCount))) : 0.0f;
    stats.stereoDiff = tailCount > 0 ? static_cast<float> (std::sqrt (stereoSq / tailCount)) : 0.0f;
    proc.releaseResources();
    return stats;
}

std::vector<float> renderKickMono (TollAudioProcessor& proc)
{
    const double sr = 48000.0;
    const int block = 256;
    proc.prepareToPlay (sr, block);

    juce::AudioBuffer<float> buffer (2, block);
    juce::MidiBuffer on;
    on.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 120), 0);

    const int total = static_cast<int> (0.45 * sr);
    std::vector<float> out;
    out.reserve (static_cast<size_t> (total));
    int rendered = 0;
    bool first = true;

    while (rendered < total)
    {
        buffer.clear();
        juce::MidiBuffer midi;
        if (first)
        {
            midi = on;
            first = false;
        }
        proc.processBlock (buffer, midi);
        for (int i = 0; i < block && rendered + i < total; ++i)
            out.push_back (0.5f * (buffer.getSample (0, i) + buffer.getSample (1, i)));
        rendered += block;
    }

    proc.releaseResources();
    return out;
}

float harmonicSaturation (const std::vector<float>& signal)
{
    // Harmonic ratio: residual after removing the low body, normalised by total energy.
    float lp = 0.0f;
    float lp2 = 0.0f;
    const float a = 0.90f;
    double harm = 0.0;
    double total = 0.0;
    for (float x : signal)
    {
        lp = (1.0f - a) * x + a * lp;
        lp2 = (1.0f - a) * lp + a * lp2;
        const float hp = x - lp2;
        harm += static_cast<double> (hp * hp);
        total += static_cast<double> (x * x);
    }
    return total > 1.0e-12 ? static_cast<float> (harm / total) : 0.0f;
}

float differenceRms (const std::vector<float>& a, const std::vector<float>& b)
{
    const size_t n = std::min (a.size(), b.size());
    double sum = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        const double d = static_cast<double> (a[i] - b[i]);
        sum += d * d;
    }
    return n > 0 ? static_cast<float> (std::sqrt (sum / static_cast<double> (n))) : 0.0f;
}

void collectInteractive (juce::Component& root, juce::Array<juce::Component*>& out)
{
    for (auto* child : root.getChildren())
    {
        if (child == nullptr || ! child->isVisible())
            continue;

        if (dynamic_cast<juce::Slider*> (child) != nullptr
            || dynamic_cast<juce::Button*> (child) != nullptr
            || dynamic_cast<juce::ComboBox*> (child) != nullptr)
        {
            out.add (child);
        }

        collectInteractive (*child, out);
    }
}

void configureCleanKit (TollAudioProcessor& proc)
{
    setParam (proc, ParamIDs::distance, 0.0f);
    setParam (proc, ParamIDs::grit, 0.0f);
    setParam (proc, ParamIDs::tune, 0.0f);
    setParam (proc, ParamIDs::decay, 1.0f);
    setParam (proc, ParamIDs::output, 0.0f);

    const char* levels[] = { ParamIDs::kickLevel, ParamIDs::snareLevel, ParamIDs::tomLevel, ParamIDs::dustLevel, ParamIDs::anvilLevel };
    const char* decays[] = { ParamIDs::kickDecay, ParamIDs::snareDecay, ParamIDs::tomDecay, ParamIDs::dustDecay, ParamIDs::anvilDecay };
    for (int i = 0; i < 5; ++i)
    {
        setParam (proc, levels[i], 0.9f);
        setParam (proc, decays[i], 0.35f);
    }
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    {
        TollAudioProcessor proc;
        configureCleanKit (proc);

        const int notes[5] = { 36, 38, 41, 42, 48 };
        const char* names[5] = { "Kick C1", "Snare D1", "Tom F1", "Dust F#1", "Anvil C2" };
        for (int i = 0; i < 5; ++i)
        {
            const auto stats = renderHit (proc, notes[i], 0.6, 0.5);
            expect (stats.finite, juce::String (names[i]) + " produced only finite samples");
            expect (stats.peak > 1.0e-4f, juce::String (names[i]) + " produced non-silent audio (peak=" + juce::String (stats.peak, 5) + ")");
        }
    }

    {
        TollAudioProcessor proc;
        configureCleanKit (proc);
        setParam (proc, ParamIDs::kickDecay, 0.12f);
        setParam (proc, ParamIDs::decay, 0.45f);
        setParam (proc, ParamIDs::distance, 0.0f);
        const auto dry = renderHit (proc, 36, 2.6, 1.55);

        setParam (proc, ParamIDs::distance, 0.75f);
        const auto wet = renderHit (proc, 36, 2.6, 1.55);

        expect (dry.finite && wet.finite, "DISTANCE renders remained finite");
        expect (dry.tailRms < 2.5e-3f, "DISTANCE 0% is dry after the hit decays (tail RMS=" + juce::String (dry.tailRms, 6) + ")");
        expect (wet.tailRms > dry.tailRms * 6.0f + 1.0e-4f,
                "DISTANCE 75% produces a room/hall tail (dry tail=" + juce::String (dry.tailRms, 6)
                    + ", wet tail=" + juce::String (wet.tailRms, 6) + ")");
        expect (wet.stereoDiff > 1.0e-5f, "DISTANCE 75% tail is stereo (diff=" + juce::String (wet.stereoDiff, 6) + ")");
    }

    {
        TollAudioProcessor proc;
        configureCleanKit (proc);
        setParam (proc, ParamIDs::distance, 0.0f);
        setParam (proc, ParamIDs::kickTone, 0.25f);

        setParam (proc, ParamIDs::grit, 0.0f);
        const auto clean = renderKickMono (proc);
        setParam (proc, ParamIDs::grit, 0.5f);
        const auto mid = renderKickMono (proc);
        setParam (proc, ParamIDs::grit, 1.0f);
        const auto hot = renderKickMono (proc);

        const float e0 = harmonicSaturation (clean);
        const float e50 = harmonicSaturation (mid);
        const float e100 = harmonicSaturation (hot);
        const float d50 = differenceRms (clean, mid);
        const float d100 = differenceRms (clean, hot);

        expect (e50 > e0 * 1.05f, "GRIT 50% increases harmonic saturation over 0% (" + juce::String (e0, 6) + " -> " + juce::String (e50, 6) + ")");
        expect (e100 > e50 * 1.05f, "GRIT 100% increases harmonic saturation over 50% (" + juce::String (e50, 6) + " -> " + juce::String (e100, 6) + ")");
        expect (d50 > 1.0e-3f && d100 > d50 * 1.08f, "GRIT stays monotonic versus the clean signal (" + juce::String (d50, 6) + " -> " + juce::String (d100, 6) + ")");
    }

    {
        TollAudioProcessor proc;
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        expect (editor != nullptr, "Editor created");
        if (editor != nullptr)
        {
            editor->setSize (1120, 720);
            editor->resized();

            juce::Array<juce::Component*> widgets;
            collectInteractive (*editor, widgets);
            expect (widgets.size() >= 31, "Editor exposes pads, knobs, and preset selector (count=" + juce::String (widgets.size()) + ")");

            const auto editorBounds = editor->getLocalBounds();
            for (auto* c : widgets)
            {
                expect (c->getWidth() > 0 && c->getHeight() > 0,
                        "Visible interactive component has non-zero size (" + c->getName() + " " + juce::String (c->getWidth()) + "x" + juce::String (c->getHeight()) + ")");
                const auto inEditor = editor->getLocalArea (c, c->getLocalBounds());
                expect (editorBounds.contains (inEditor),
                        "Visible interactive component lies within editor bounds");
            }
        }
    }

    if (gFailures > 0)
    {
        std::cerr << gFailures << " smoke test check(s) failed" << std::endl;
        return 1;
    }

    std::cout << "All Toll smoke tests passed" << std::endl;
    return 0;
}

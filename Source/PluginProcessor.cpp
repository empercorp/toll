#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

TollAudioProcessor::TollAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TollState", createParameterLayout())
{
}

void TollAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    engine.setParameters (readParameters());
}

void TollAudioProcessor::releaseResources()
{
    engine.reset();
}

bool TollAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet().isDisabled();
}

toll::EngineParameters TollAudioProcessor::readParameters() const
{
    auto load = [this] (const char* id) -> float
    {
        if (auto* v = apvts.getRawParameterValue (id))
            return v->load();
        return 0.0f;
    };

    toll::EngineParameters p;
    p.drums[0] = { load (ParamIDs::kickLevel),  load (ParamIDs::kickTune),  load (ParamIDs::kickDecay),  load (ParamIDs::kickTone) };
    p.drums[1] = { load (ParamIDs::snareLevel), load (ParamIDs::snareTune), load (ParamIDs::snareDecay), load (ParamIDs::snareTone) };
    p.drums[2] = { load (ParamIDs::tomLevel),   load (ParamIDs::tomTune),   load (ParamIDs::tomDecay),   load (ParamIDs::tomTone) };
    p.drums[3] = { load (ParamIDs::dustLevel),  load (ParamIDs::dustTune),  load (ParamIDs::dustDecay),  load (ParamIDs::dustTone) };
    p.drums[4] = { load (ParamIDs::anvilLevel), load (ParamIDs::anvilTune), load (ParamIDs::anvilDecay), load (ParamIDs::anvilTone) };
    p.distance = load (ParamIDs::distance);
    p.grit = load (ParamIDs::grit);
    p.globalTune = load (ParamIDs::tune);
    p.globalDecay = load (ParamIDs::decay);
    p.outputDb = load (ParamIDs::output);
    return p;
}

void TollAudioProcessor::audition (int drumIndex, float velocity)
{
    const juce::SpinLock::ScopedLockType lock (auditionLock);
    auditionQueue.add ({ drumIndex, juce::jlimit (0.05f, 1.0f, velocity) });
}

void TollAudioProcessor::handleMidi (const juce::MidiBuffer& midi)
{
    {
        const juce::SpinLock::ScopedLockType lock (auditionLock);
        for (const auto& ev : auditionQueue)
        {
            if (ev.drum >= 0 && ev.drum < toll::kNumDrums)
                engine.trigger (toll::kMidiNotes[ev.drum], ev.velocity);
        }
        auditionQueue.clearQuick();
    }

    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            engine.trigger (msg.getNoteNumber(), msg.getFloatVelocity());
    }
}

void TollAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    engine.setParameters (readParameters());
    handleMidi (midi);

    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : left;
    engine.process (left, right, buffer.getNumSamples());
}

void TollAudioProcessor::setCurrentPreset (int index)
{
    currentPreset = juce::jlimit (0, getNumFactoryPresets() - 1, index);
    applyFactoryPreset (apvts, currentPreset);
}

void TollAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void TollAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid())
        {
            currentPreset = static_cast<int> (tree.getProperty ("preset", 0));
            apvts.replaceState (tree);
        }
    }
}

juce::AudioProcessorEditor* TollAudioProcessor::createEditor()
{
    return new TollAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TollAudioProcessor();
}

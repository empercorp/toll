#include "Engine.h"

namespace toll
{

void Engine::prepare (double sr, int maxBlockSize)
{
    sampleRate = sr;
    kicks.prepare (sr);
    snares.prepare (sr);
    toms.prepare (sr);
    dusts.prepare (sr);
    anvils.prepare (sr);
    grit.prepare (sr);
    distance.prepare (sr, maxBlockSize);
    outLP_L.setLowpass (18000.0f, sr);
    outLP_R.setLowpass (18000.0f, sr);
    reset();
}

void Engine::reset()
{
    kicks.prepare (sampleRate);
    snares.prepare (sampleRate);
    toms.prepare (sampleRate);
    dusts.prepare (sampleRate);
    anvils.prepare (sampleRate);
    grit.reset();
    distance.reset();
    outLP_L.reset();
    outLP_R.reset();
    for (auto& s : pendingStrike)
        s.store (0.0f, std::memory_order_relaxed);
}

void Engine::setParameters (const EngineParameters& p) noexcept
{
    params = p;
    kicks.updateLive (params.drums[0], params.globalTune, params.globalDecay);
    snares.updateLive (params.drums[1], params.globalTune, params.globalDecay);
    toms.updateLive (params.drums[2], params.globalTune, params.globalDecay);
    dusts.updateLive (params.drums[3], params.globalTune, params.globalDecay);
    anvils.updateLive (params.drums[4], params.globalTune, params.globalDecay);
    grit.setAmount (params.grit);
    distance.setAmount (params.distance);
}

int Engine::drumForNote (int midiNote) const noexcept
{
    for (int i = 0; i < kNumDrums; ++i)
        if (kMidiNotes[i] == midiNote)
            return i;
    return -1;
}

void Engine::trigger (int midiNote, float velocity) noexcept
{
    const int drum = drumForNote (midiNote);
    if (drum < 0)
        return;

    const float vel = clamp (velocity, 0.0f, 1.0f);
    const auto& ctl = params.drums[drum];

    switch (drum)
    {
        case 0: kicks.trigger (vel, ctl, params.globalTune, params.globalDecay); break;
        case 1: snares.trigger (vel, ctl, params.globalTune, params.globalDecay); break;
        case 2: toms.trigger (vel, ctl, params.globalTune, params.globalDecay); break;
        case 3: dusts.trigger (vel, ctl, params.globalTune, params.globalDecay); break;
        case 4: anvils.trigger (vel, ctl, params.globalTune, params.globalDecay); break;
        default: break;
    }

    pendingStrike[static_cast<size_t> (drum)].store (vel, std::memory_order_relaxed);
}

void Engine::process (float* left, float* right, int numSamples) noexcept
{
    const float outGain = dbToGain (params.outputDb);

    for (int n = 0; n < numSamples; ++n)
    {
        const float kick  = kicks.process()  * params.drums[0].level;
        const float snare = snares.process() * params.drums[1].level;
        const float tom   = toms.process()   * params.drums[2].level;
        const float dust  = dusts.process()  * params.drums[3].level;
        const float anvil = anvils.process() * params.drums[4].level;

        const float centre = kick * 0.98f + snare * 0.92f + tom * 0.94f;
        left[n]  = centre + dust * 0.78f + anvil * 0.70f + snare * 0.06f;
        right[n] = centre + dust * 0.62f + anvil * 0.88f + tom * 0.05f;
    }

    grit.process (left, right, numSamples);
    distance.process (left, right, numSamples);

    for (int n = 0; n < numSamples; ++n)
    {
        float l = left[n] * outGain;
        float r = right[n] * outGain;
        l = outLP_L.processLP (softClip (l));
        r = outLP_R.processLP (softClip (r));
        left[n] = l;
        right[n] = r;
    }
}

float Engine::consumeStrike (int drumIndex) noexcept
{
    if (drumIndex < 0 || drumIndex >= kNumDrums)
        return 0.0f;
    return pendingStrike[static_cast<size_t> (drumIndex)].exchange (0.0f, std::memory_order_relaxed);
}

bool Engine::isDrumActive (int drumIndex) const noexcept
{
    switch (drumIndex)
    {
        case 0: return kicks.isActive();
        case 1: return snares.isActive();
        case 2: return toms.isActive();
        case 3: return dusts.isActive();
        case 4: return anvils.isActive();
        default: return false;
    }
}

} // namespace toll

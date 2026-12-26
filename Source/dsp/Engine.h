#pragma once

#include "Distance.h"
#include "Grit.h"
#include "Voices.h"
#include <array>
#include <atomic>

namespace toll
{

struct EngineParameters
{
    VoiceControl drums[kNumDrums] {};
    float distance = 0.0f;
    float grit = 0.0f;
    float globalTune = 0.0f;
    float globalDecay = 1.0f;
    float outputDb = 0.0f;
};

class Engine
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void setParameters (const EngineParameters& params) noexcept;
    void trigger (int midiNote, float velocity) noexcept;
    void process (float* left, float* right, int numSamples) noexcept;

    float consumeStrike (int drumIndex) noexcept;
    bool isDrumActive (int drumIndex) const noexcept;

private:
    int drumForNote (int midiNote) const noexcept;

    double sampleRate = 44100.0;
    EngineParameters params {};
    VoicePool<KickVoice> kicks;
    VoicePool<SnareVoice> snares;
    VoicePool<TomVoice> toms;
    VoicePool<DustVoice> dusts;
    VoicePool<AnvilVoice> anvils;
    GritProcessor grit;
    DistanceProcessor distance;
    OnePole outLP_L, outLP_R;
    std::array<std::atomic<float>, kNumDrums> pendingStrike {};
};

} // namespace toll

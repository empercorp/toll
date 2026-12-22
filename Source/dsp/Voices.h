#pragma once

#include "DspUtils.h"
#include <array>

namespace toll
{

enum class DrumId : int
{
    Kick = 0,
    Snare,
    Tom,
    Dust,
    Anvil,
    Count
};

inline constexpr int kNumDrums = static_cast<int> (DrumId::Count);
inline constexpr int kVoicesPerDrum = 5;
inline constexpr int kMidiNotes[kNumDrums] = { 36, 38, 41, 42, 48 };

struct VoiceControl
{
    float level = 0.8f;
    float tuneSemis = 0.0f;
    float decay = 0.5f;
    float tone = 0.5f;
};

class KickVoice
{
public:
    void prepare (double sr) noexcept;
    void trigger (float velocity, const VoiceControl& ctl, float globalTune, float globalDecay) noexcept;
    void updateLive (const VoiceControl& ctl, float globalTune, float globalDecay) noexcept;
    float process() noexcept;
    bool isActive() const noexcept { return amp.active || clickEnv.active; }

private:
    double sampleRate = 44100.0;
    Noise noise;
    DecayEnv amp, clickEnv, bodyEnv;
    OnePole clickLP, bodyLP;
    SVF body;
    float phase = 0.0f;
    float freq = 50.0f;
    float pitch = 1.0f;
    float pitchDrop = 0.0f;
    float beater = 0.0f;
    float tone = 0.4f;
    float velocity = 0.0f;
    float warmth = 0.0f;
};

class SnareVoice
{
public:
    void prepare (double sr) noexcept;
    void trigger (float velocity, const VoiceControl& ctl, float globalTune, float globalDecay) noexcept;
    void updateLive (const VoiceControl& ctl, float globalTune, float globalDecay) noexcept;
    float process() noexcept;
    bool isActive() const noexcept { return shellEnv.active || noiseEnv.active || wireEnv.active; }

private:
    double sampleRate = 44100.0;
    Noise noise;
    DecayEnv shellEnv, noiseEnv, wireEnv, tapEnv;
    SVF shellA, shellB, noiseBP, wireHP;
    float phaseA = 0.0f, phaseB = 0.0f;
    float freqA = 190.0f, freqB = 330.0f;
    float tone = 0.4f;
    float velocity = 0.0f;
};

class TomVoice
{
public:
    void prepare (double sr) noexcept;
    void trigger (float velocity, const VoiceControl& ctl, float globalTune, float globalDecay) noexcept;
    void updateLive (const VoiceControl& ctl, float globalTune, float globalDecay) noexcept;
    float process() noexcept;
    bool isActive() const noexcept { return env0.active || env1.active || env2.active || skinEnv.active; }

private:
    double sampleRate = 44100.0;
    Noise noise;
    DecayEnv env0, env1, env2, skinEnv;
    OnePole skinLP;
    float phase0 = 0.0f, phase1 = 0.0f, phase2 = 0.0f;
    float f0 = 98.0f;
    float droop = 1.0f;
    float tone = 0.35f;
    float velocity = 0.0f;
};

class DustVoice
{
public:
    void prepare (double sr) noexcept;
    void trigger (float velocity, const VoiceControl& ctl, float globalTune, float globalDecay) noexcept;
    void updateLive (const VoiceControl& ctl, float globalTune, float globalDecay) noexcept;
    float process() noexcept;
    bool isActive() const noexcept { return env.active; }

private:
    double sampleRate = 44100.0;
    Noise noise;
    DecayEnv env;
    OnePole colourLP, colourHP, grainLP;
    SVF metalBP;
    float tone = 0.4f;
    float velocity = 0.0f;
    float grainPhase = 0.0f;
    float grainRate = 18.0f;
    float crackle = 0.0f;
    int crackleHold = 0;
};

class AnvilVoice
{
public:
    static constexpr int kPartials = 8;

    void prepare (double sr) noexcept;
    void trigger (float velocity, const VoiceControl& ctl, float globalTune, float globalDecay) noexcept;
    void updateLive (const VoiceControl& ctl, float globalTune, float globalDecay) noexcept;
    float process() noexcept;
    bool isActive() const noexcept;

private:
    double sampleRate = 44100.0;
    Noise noise;
    DecayEnv strikeEnv;
    OnePole strikeLP;
    std::array<float, kPartials> phase {};
    std::array<float, kPartials> amp {};
    std::array<float, kPartials> coeff {};
    std::array<float, kPartials> freq {};
    float tone = 0.45f;
    float velocity = 0.0f;
    float shimmer = 0.0f;
};

template <typename Voice>
class VoicePool
{
public:
    void prepare (double sr) noexcept
    {
        for (auto& v : voices)
            v.prepare (sr);
        next = 0;
    }

    void trigger (float velocity, const VoiceControl& ctl, float globalTune, float globalDecay) noexcept
    {
        int idx = -1;
        for (int i = 0; i < kVoicesPerDrum; ++i)
        {
            if (! voices[static_cast<size_t> (i)].isActive())
            {
                idx = i;
                break;
            }
        }

        if (idx < 0)
        {
            idx = next;
            next = (next + 1) % kVoicesPerDrum;
        }

        voices[static_cast<size_t> (idx)].trigger (velocity, ctl, globalTune, globalDecay);
    }

    void updateLive (const VoiceControl& ctl, float globalTune, float globalDecay) noexcept
    {
        for (auto& v : voices)
            if (v.isActive())
                v.updateLive (ctl, globalTune, globalDecay);
    }

    float process() noexcept
    {
        float sum = 0.0f;
        for (auto& v : voices)
            if (v.isActive())
                sum += v.process();
        return sum;
    }

    bool isActive() const noexcept
    {
        for (const auto& v : voices)
            if (v.isActive())
                return true;
        return false;
    }

private:
    std::array<Voice, kVoicesPerDrum> voices {};
    int next = 0;
};

} // namespace toll

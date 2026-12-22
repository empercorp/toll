#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace toll
{

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTwoPi = 6.28318530717958647692f;

inline float clamp (float x, float lo, float hi) noexcept
{
    return std::min (hi, std::max (lo, x));
}

inline float lerp (float a, float b, float t) noexcept
{
    return a + (b - a) * t;
}

inline float dbToGain (float db) noexcept
{
    return std::pow (10.0f, db * 0.05f);
}

inline float midiToHz (float midi) noexcept
{
    return 440.0f * std::pow (2.0f, (midi - 69.0f) / 12.0f);
}

inline float semitoneRatio (float semitones) noexcept
{
    return std::pow (2.0f, semitones / 12.0f);
}

inline float flushDenormal (float x) noexcept
{
    return (std::abs (x) < 1.0e-20f) ? 0.0f : x;
}

inline float softClip (float x) noexcept
{
    const float a = std::abs (x);
    if (a <= 0.89f)
        return x;

    const float sign = (x < 0.0f) ? -1.0f : 1.0f;
    const float t = (a - 0.89f) / 0.11f;
    return sign * (0.89f + 0.11f * std::tanh (t));
}

inline float fastTanh (float x) noexcept
{
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

inline int msToSamples (float ms, double sampleRate) noexcept
{
    return std::max (1, static_cast<int> (std::round (ms * 0.001 * sampleRate)));
}

struct OnePole
{
    float z = 0.0f;
    float a = 0.0f;

    void setLowpass (float cutoffHz, double sampleRate) noexcept
    {
        const float fc = clamp (cutoffHz, 10.0f, static_cast<float> (sampleRate * 0.45));
        a = std::exp (-kTwoPi * fc / static_cast<float> (sampleRate));
    }

    void reset() noexcept { z = 0.0f; }

    float processLP (float x) noexcept
    {
        z = (1.0f - a) * x + a * z;
        return z;
    }

    float processHP (float x) noexcept
    {
        return x - processLP (x);
    }
};

struct SVF
{
    float ic1eq = 0.0f;
    float ic2eq = 0.0f;

    void reset() noexcept
    {
        ic1eq = 0.0f;
        ic2eq = 0.0f;
    }

    void process (float x, float cutoffHz, float q, double sampleRate,
                  float& lp, float& bp, float& hp) noexcept
    {
        const float fc = clamp (cutoffHz, 20.0f, static_cast<float> (sampleRate * 0.45));
        const float g = std::tan (kPi * fc / static_cast<float> (sampleRate));
        const float k = 1.0f / std::max (0.05f, q);
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        const float v3 = x - ic2eq;
        const float v1 = a1 * ic1eq + a2 * v3;
        const float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = flushDenormal (2.0f * v1 - ic1eq);
        ic2eq = flushDenormal (2.0f * v2 - ic2eq);
        lp = v2;
        bp = v1;
        hp = x - k * v1 - v2;
    }
};

struct Noise
{
    uint32_t state = 0xA341316Cu;
    float pinkB0 = 0.0f, pinkB1 = 0.0f, pinkB2 = 0.0f;

    void seed (uint32_t s) noexcept { state = s ? s : 0xA341316Cu; }

    float white() noexcept
    {
        state = state * 1664525u + 1013904223u;
        return (static_cast<int32_t> (state) >> 8) * (1.0f / 8388608.0f);
    }

    float pink() noexcept
    {
        const float w = white();
        pinkB0 = 0.99765f * pinkB0 + w * 0.0990460f;
        pinkB1 = 0.96300f * pinkB1 + w * 0.2965164f;
        pinkB2 = 0.57000f * pinkB2 + w * 1.0526913f;
        return (pinkB0 + pinkB1 + pinkB2 + w * 0.1848f) * 0.22f;
    }
};

struct DecayEnv
{
    float value = 0.0f;
    float coeff = 0.0f;
    bool active = false;

    void trigger (float amplitude, float timeSeconds, double sampleRate) noexcept
    {
        value = amplitude;
        const float t = std::max (0.004f, timeSeconds);
        coeff = std::exp (-1.0f / (t * static_cast<float> (sampleRate)));
        active = true;
    }

    void setTime (float timeSeconds, double sampleRate) noexcept
    {
        const float t = std::max (0.004f, timeSeconds);
        coeff = std::exp (-1.0f / (t * static_cast<float> (sampleRate)));
    }

    float process() noexcept
    {
        if (! active)
            return 0.0f;

        const float out = value;
        value *= coeff;
        if (value < 1.0e-5f)
        {
            value = 0.0f;
            active = false;
        }
        return out;
    }
};

} // namespace toll

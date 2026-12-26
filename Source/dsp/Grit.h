#pragma once

#include "DspUtils.h"

namespace toll
{

class GritProcessor
{
public:
    void prepare (double sampleRate) noexcept;
    void reset() noexcept;
    void setAmount (float amount01) noexcept;
    void process (float* left, float* right, int numSamples) noexcept;

private:
    double sampleRate = 44100.0;
    float amount = 0.0f;
    float targetAmount = 0.0f;
    float env = 0.0f;
    float gain = 1.0f;
    OnePole tapeL, tapeR, dustL, dustR;
    Noise noise;
    float attack = 0.0f;
    float release = 0.0f;
};

} // namespace toll

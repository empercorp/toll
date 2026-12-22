#pragma once

#include "DspUtils.h"
#include <array>
#include <vector>

namespace toll
{

class DistanceProcessor
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void setAmount (float amount01) noexcept;
    void process (float* left, float* right, int numSamples) noexcept;
    bool isIdle() const noexcept { return idle; }

private:
    struct EarlyTap
    {
        int delayL = 1;
        int delayR = 1;
        float gainL = 0.0f;
        float gainR = 0.0f;
        float cross = 0.0f;
        float damp = 0.4f;
    };

    void updateCoefficients() noexcept;
    float readDelay (const std::vector<float>& buf, int write, int delay) const noexcept;
    void hadamard8 (float* x) const noexcept;

    double sampleRate = 44100.0;
    float amount = 0.0f;
    float targetAmount = 0.0f;
    bool idle = true;

    std::vector<float> erL, erR;
    int erWrite = 0;
    int erSize = 1;
    std::array<EarlyTap, 10> taps {};
    std::array<OnePole, 10> tapDampL {};
    std::array<OnePole, 10> tapDampR {};

    static constexpr int kFdn = 8;
    std::array<std::vector<float>, kFdn> fdnBuf {};
    std::array<int, kFdn> fdnWrite {};
    std::array<int, kFdn> fdnDelay {};
    std::array<OnePole, kFdn> fdnDamp {};
    std::array<float, kFdn> fdnState {};
    std::array<float, kFdn> diffuser {};
    std::array<int, kFdn> diffDelay {};
    std::array<std::vector<float>, kFdn> diffBuf {};
    std::array<int, kFdn> diffWrite {};

    OnePole airL, airR, dryAirL, dryAirR;
    OnePole preLP;
    std::vector<float> preL, preR;
    int preWrite = 0;
    int preDelay = 1;
    float dryGain = 1.0f;
    float erGain = 0.0f;
    float lateGain = 0.0f;
    float fdnFeedback = 0.0f;
    float energy = 0.0f;
};

} // namespace toll

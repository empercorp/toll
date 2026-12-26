#include "Distance.h"

namespace toll
{

namespace
{
constexpr int kPrimeMsL[10] = { 7, 11, 17, 23, 29, 37, 43, 53, 61, 71 };
constexpr int kPrimeMsR[10] = { 9, 13, 19, 27, 31, 41, 47, 57, 67, 73 };
constexpr int kFdnBase[8] = { 1553, 1613, 1741, 1867, 1993, 2131, 2267, 2423 };
constexpr int kDiffBase[8] = { 113, 151, 179, 211, 241, 277, 307, 337 };
}

void DistanceProcessor::prepare (double sr, int /*maxBlockSize*/)
{
    sampleRate = sr;
    erSize = std::max (64, msToSamples (90.0f, sr) + 8);
    erL.assign (static_cast<size_t> (erSize), 0.0f);
    erR.assign (static_cast<size_t> (erSize), 0.0f);

    const int preSize = std::max (32, msToSamples (48.0f, sr) + 8);
    preL.assign (static_cast<size_t> (preSize), 0.0f);
    preR.assign (static_cast<size_t> (preSize), 0.0f);

    const float srScale = static_cast<float> (sr / 48000.0);
    for (int i = 0; i < kFdn; ++i)
    {
        const auto idx = static_cast<size_t> (i);
        fdnDelay[idx] = std::max (32, static_cast<int> (std::round (static_cast<float> (kFdnBase[i]) * srScale)));
        fdnBuf[idx].assign (static_cast<size_t> (fdnDelay[idx] + 4), 0.0f);
        diffDelay[idx] = std::max (8, static_cast<int> (std::round (static_cast<float> (kDiffBase[i]) * srScale)));
        diffBuf[idx].assign (static_cast<size_t> (diffDelay[idx] + 4), 0.0f);
    }

    for (int i = 0; i < 10; ++i)
    {
        taps[static_cast<size_t> (i)].delayL = std::min (erSize - 2, msToSamples (static_cast<float> (kPrimeMsL[i]), sr));
        taps[static_cast<size_t> (i)].delayR = std::min (erSize - 2, msToSamples (static_cast<float> (kPrimeMsR[i]), sr));
        taps[static_cast<size_t> (i)].gainL = 0.62f * std::pow (0.84f, static_cast<float> (i));
        taps[static_cast<size_t> (i)].gainR = 0.58f * std::pow (0.83f, static_cast<float> (i));
        taps[static_cast<size_t> (i)].cross = 0.22f + 0.04f * static_cast<float> (i % 3);
        taps[static_cast<size_t> (i)].damp = 0.28f + 0.05f * static_cast<float> (i);
    }

    reset();
    updateCoefficients();
}

void DistanceProcessor::reset()
{
    std::fill (erL.begin(), erL.end(), 0.0f);
    std::fill (erR.begin(), erR.end(), 0.0f);
    std::fill (preL.begin(), preL.end(), 0.0f);
    std::fill (preR.begin(), preR.end(), 0.0f);
    erWrite = 0;
    preWrite = 0;

    for (int i = 0; i < kFdn; ++i)
    {
        const auto idx = static_cast<size_t> (i);
        std::fill (fdnBuf[idx].begin(), fdnBuf[idx].end(), 0.0f);
        std::fill (diffBuf[idx].begin(), diffBuf[idx].end(), 0.0f);
        fdnWrite[idx] = 0;
        diffWrite[idx] = 0;
        fdnState[idx] = 0.0f;
        diffuser[idx] = 0.0f;
        fdnDamp[idx].reset();
    }

    for (auto& d : tapDampL) d.reset();
    for (auto& d : tapDampR) d.reset();
    airL.reset();
    airR.reset();
    dryAirL.reset();
    dryAirR.reset();
    preLP.reset();
    energy = 0.0f;
    idle = true;
}

void DistanceProcessor::setAmount (float amount01) noexcept
{
    targetAmount = clamp (amount01, 0.0f, 1.0f);
}

void DistanceProcessor::updateCoefficients() noexcept
{
    amount += (targetAmount - amount) * 0.08f;
    if (std::abs (targetAmount - amount) < 1.0e-4f)
        amount = targetAmount;

    const float d = amount;
    dryGain = std::pow (1.0f - 0.62f * d, 1.02f);
    erGain = d * 0.62f;
    lateGain = std::pow (d, 0.92f) * 0.95f;
    fdnFeedback = 0.78f + 0.155f * d;

    const float airHz = lerp (15000.0f, 3200.0f, d);
    airL.setLowpass (airHz, sampleRate);
    airR.setLowpass (airHz * 0.96f, sampleRate);
    dryAirL.setLowpass (lerp (18000.0f, 6400.0f, d), sampleRate);
    dryAirR.setLowpass (lerp (18000.0f, 6200.0f, d), sampleRate);
    preLP.setLowpass (lerp (13000.0f, 4800.0f, d), sampleRate);

    preDelay = std::min (static_cast<int> (preL.size()) - 2,
                         msToSamples (6.0f + 22.0f * d, sampleRate));

    for (int i = 0; i < 10; ++i)
    {
        const float cut = lerp (10000.0f, 2800.0f, d) * (1.0f - 0.03f * static_cast<float> (i));
        tapDampL[static_cast<size_t> (i)].setLowpass (cut, sampleRate);
        tapDampR[static_cast<size_t> (i)].setLowpass (cut * 0.97f, sampleRate);
    }

    for (int i = 0; i < kFdn; ++i)
    {
        const float cut = lerp (8600.0f, 2400.0f, d) * (1.0f - 0.025f * static_cast<float> (i));
        fdnDamp[static_cast<size_t> (i)].setLowpass (cut, sampleRate);
    }
}

float DistanceProcessor::readDelay (const std::vector<float>& buf, int write, int delay) const noexcept
{
    const int size = static_cast<int> (buf.size());
    int idx = write - delay;
    while (idx < 0)
        idx += size;
    return buf[static_cast<size_t> (idx)];
}

void DistanceProcessor::hadamard8 (float* x) const noexcept
{
    const float a0 = x[0] + x[1];
    const float a1 = x[0] - x[1];
    const float a2 = x[2] + x[3];
    const float a3 = x[2] - x[3];
    const float a4 = x[4] + x[5];
    const float a5 = x[4] - x[5];
    const float a6 = x[6] + x[7];
    const float a7 = x[6] - x[7];

    const float b0 = a0 + a2;
    const float b1 = a1 + a3;
    const float b2 = a0 - a2;
    const float b3 = a1 - a3;
    const float b4 = a4 + a6;
    const float b5 = a5 + a7;
    const float b6 = a4 - a6;
    const float b7 = a5 - a7;

    constexpr float n = 0.35355339059f; // 1/sqrt(8)
    x[0] = (b0 + b4) * n;
    x[1] = (b1 + b5) * n;
    x[2] = (b2 + b6) * n;
    x[3] = (b3 + b7) * n;
    x[4] = (b0 - b4) * n;
    x[5] = (b1 - b5) * n;
    x[6] = (b2 - b6) * n;
    x[7] = (b3 - b7) * n;
}

void DistanceProcessor::process (float* left, float* right, int numSamples) noexcept
{
    updateCoefficients();

    if (amount <= 0.0005f && targetAmount <= 0.0005f)
    {
        if (! idle)
            reset();
        idle = true;
        return;
    }

    idle = false;
    float blockEnergy = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        const float inL = left[n];
        const float inR = right[n];
        const float mono = 0.5f * (inL + inR);

        erL[static_cast<size_t> (erWrite)] = inL;
        erR[static_cast<size_t> (erWrite)] = inR;

        float earlyL = 0.0f;
        float earlyR = 0.0f;
        for (int i = 0; i < 10; ++i)
        {
            const auto idx = static_cast<size_t> (i);
            const float tapL = readDelay (erL, erWrite, taps[idx].delayL);
            const float tapR = readDelay (erR, erWrite, taps[idx].delayR);
            const float dampedL = tapDampL[idx].processLP (tapL + tapR * taps[idx].cross);
            const float dampedR = tapDampR[idx].processLP (tapR + tapL * taps[idx].cross);
            const float side = ((i & 1) == 0) ? 1.0f : 0.92f;
            earlyL += dampedL * taps[idx].gainL * side;
            earlyR += dampedR * taps[idx].gainR * (1.08f - 0.08f * side);
        }

        erWrite = (erWrite + 1) % erSize;

        preL[static_cast<size_t> (preWrite)] = preLP.processLP (mono);
        preR[static_cast<size_t> (preWrite)] = preL[static_cast<size_t> (preWrite)];
        const float delayed = readDelay (preL, preWrite, preDelay);
        preWrite = (preWrite + 1) % static_cast<int> (preL.size());

        float fdnIn[kFdn];
        for (int i = 0; i < kFdn; ++i)
        {
            const auto idx = static_cast<size_t> (i);
            const float delayedLine = readDelay (fdnBuf[idx], fdnWrite[idx], fdnDelay[idx]);
            const float damp = fdnDamp[idx].processLP (delayedLine);

            const float dly = readDelay (diffBuf[idx], diffWrite[idx], diffDelay[idx]);
            const float ap = -0.42f * damp + dly;
            diffBuf[idx][static_cast<size_t> (diffWrite[idx])] = damp + 0.42f * ap;
            diffWrite[idx] = (diffWrite[idx] + 1) % static_cast<int> (diffBuf[idx].size());

            fdnState[idx] = ap;
            fdnIn[i] = ap;
        }

        hadamard8 (fdnIn);

        const float inject[kFdn] = {
            delayed * 0.46f, delayed * -0.41f, delayed * 0.43f, delayed * -0.38f,
            delayed * 0.36f, delayed * -0.33f, delayed * 0.31f, delayed * -0.28f
        };

        for (int i = 0; i < kFdn; ++i)
        {
            const auto idx = static_cast<size_t> (i);
            const float written = flushDenormal (fdnIn[i] * fdnFeedback + inject[i]);
            fdnBuf[idx][static_cast<size_t> (fdnWrite[idx])] = written;
            fdnWrite[idx] = (fdnWrite[idx] + 1) % static_cast<int> (fdnBuf[idx].size());
        }

        const float lateL = (fdnState[0] + fdnState[2] + fdnState[4] + fdnState[6]) * 0.28f;
        const float lateR = (fdnState[1] + fdnState[3] + fdnState[5] + fdnState[7]) * 0.28f;

        const float wetL = airL.processLP (earlyL * erGain + lateL * lateGain);
        const float wetR = airR.processLP (earlyR * erGain + lateR * lateGain);

        const float dryL = dryAirL.processLP (inL) * dryGain;
        const float dryR = dryAirR.processLP (inR) * dryGain;

        left[n] = dryL + wetL;
        right[n] = dryR + wetR;
        blockEnergy += wetL * wetL + wetR * wetR + delayed * delayed;
    }

    energy = 0.95f * energy + 0.05f * blockEnergy;
    if (targetAmount <= 0.0005f && energy < 1.0e-8f)
    {
        reset();
        idle = true;
    }
}

} // namespace toll

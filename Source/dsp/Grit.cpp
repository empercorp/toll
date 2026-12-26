#include "Grit.h"

namespace toll
{

void GritProcessor::prepare (double sr) noexcept
{
    sampleRate = sr;
    noise.seed (0x6B17u);
    reset();
}

void GritProcessor::reset() noexcept
{
    amount = targetAmount;
    env = 0.0f;
    gain = 1.0f;
    tapeL.reset();
    tapeR.reset();
    dustL.reset();
    dustR.reset();
}

void GritProcessor::setAmount (float amount01) noexcept
{
    targetAmount = clamp (amount01, 0.0f, 1.0f);
}

void GritProcessor::process (float* left, float* right, int numSamples) noexcept
{
    amount += (targetAmount - amount) * 0.12f;
    if (std::abs (targetAmount - amount) < 1.0e-4f)
        amount = targetAmount;

    if (amount <= 0.0005f && targetAmount <= 0.0005f)
        return;

    const float g = amount;
    const float drive = 1.0f + g * 14.0f;
    const float even = 0.16f * g + 0.42f * g * g;
    const float odd = 0.10f * g + 0.22f * g * g;
    const float tapeHz = lerp (18000.0f, 12000.0f, g);
    tapeL.setLowpass (tapeHz, sampleRate);
    tapeR.setLowpass (tapeHz * 0.985f, sampleRate);
    dustL.setLowpass (lerp (14000.0f, 5200.0f, g), sampleRate);
    dustR.setLowpass (lerp (13800.0f, 5000.0f, g), sampleRate);

    const float thresh = lerp (0.98f, 0.38f, g);
    const float ratio = 1.0f + 2.2f * g;
    attack = std::exp (-1.0f / (0.010f * static_cast<float> (sampleRate)));
    release = std::exp (-1.0f / (0.110f * static_cast<float> (sampleRate)));
    const float hiss = 0.00035f * g + 0.0009f * g * g;
    const float makeup = 1.0f + 0.22f * g;

    for (int n = 0; n < numSamples; ++n)
    {
        float l = left[n];
        float r = right[n];

        const float det = std::max (std::abs (l), std::abs (r));
        if (det > env)
            env = attack * env + (1.0f - attack) * det;
        else
            env = release * env + (1.0f - release) * det;

        float comp = 1.0f;
        if (env > thresh)
        {
            const float over = env / thresh;
            comp = std::pow (over, (1.0f / ratio) - 1.0f);
        }
        gain += (comp - gain) * 0.12f;

        auto saturate = [&] (float x) noexcept
        {
            const float driven = x * drive;
            float y = fastTanh (driven) / std::max (0.25f, fastTanh (drive));
            y += even * x * std::abs (x);
            y += odd * x * x * x;
            // Blend from clean to saturated so 0% stays untouched and grit only rises.
            return lerp (x, y, g);
        };

        l = saturate (l);
        r = saturate (r);
        l *= gain;
        r *= gain;
        l = tapeL.processLP (l);
        r = tapeR.processLP (r);

        const float dust = dustL.processLP (noise.pink()) * hiss;
        const float dustRSamp = dustR.processLP (noise.pink()) * hiss;
        left[n] = (l + dust) * makeup;
        right[n] = (r + dustRSamp) * makeup;
    }
}

} // namespace toll

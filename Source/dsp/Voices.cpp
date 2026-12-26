#include "Voices.h"

namespace toll
{

namespace
{
float decaySeconds (float decay01, float minS, float maxS, float globalDecay) noexcept
{
    const float shaped = minS + (maxS - minS) * clamp (decay01, 0.0f, 1.0f);
    return shaped * clamp (globalDecay, 0.3f, 2.5f);
}

float velAmp (float velocity) noexcept
{
    const float v = clamp (velocity, 0.0f, 1.0f);
    return 0.18f + 0.82f * v * v;
}
}

void KickVoice::prepare (double sr) noexcept
{
    sampleRate = sr;
    noise.seed (0xC0FFEEu);
    clickLP.setLowpass (1800.0f, sr);
    bodyLP.setLowpass (140.0f, sr);
    body.reset();
}

void KickVoice::trigger (float vel, const VoiceControl& ctl, float globalTune, float globalDecay) noexcept
{
    velocity = velAmp (vel);
    tone = ctl.tone;
    const float semis = ctl.tuneSemis + globalTune;
    freq = 49.0f * semitoneRatio (semis);
    phase = 0.0f;
    pitch = 1.0f;
    beater = 2.6f + 1.1f * (1.0f - ctl.tone);
    pitchDrop = 0.0f;
    warmth = 0.12f + 0.18f * (1.0f - ctl.tone);

    const float decayT = decaySeconds (ctl.decay, 0.18f, 1.55f, globalDecay);
    amp.trigger (velocity, decayT, sampleRate);
    bodyEnv.trigger (velocity * 0.85f, decayT * 0.72f, sampleRate);
    clickEnv.trigger (velocity * (0.22f + 0.18f * (1.0f - ctl.tone)), 0.018f + 0.012f * (1.0f - ctl.tone), sampleRate);
    clickLP.setLowpass (900.0f + 2200.0f * ctl.tone, sampleRate);
    body.reset();
}

void KickVoice::updateLive (const VoiceControl& ctl, float globalTune, float globalDecay) noexcept
{
    tone = ctl.tone;
    freq = 49.0f * semitoneRatio (ctl.tuneSemis + globalTune);
    const float decayT = decaySeconds (ctl.decay, 0.18f, 1.55f, globalDecay);
    amp.setTime (decayT, sampleRate);
    bodyEnv.setTime (decayT * 0.72f, sampleRate);
}

float KickVoice::process() noexcept
{
    const float click = clickEnv.process();
    const float bodyA = bodyEnv.process();
    const float a = amp.process();

    const float sr = static_cast<float> (sampleRate);
    beater *= std::exp (-1.0f / (0.022f * sr));
    pitchDrop += (1.0f - pitchDrop) * (1.0f - std::exp (-1.0f / (0.11f * sr)));
    pitch = 1.0f + beater * (1.0f - pitchDrop) + 0.18f * (1.0f - pitchDrop);

    phase += (freq * pitch) / sr;
    if (phase >= 1.0f)
        phase -= 1.0f;

    const float sine = std::sin (kTwoPi * phase);
    const float tri = 1.0f - 4.0f * std::abs (phase - 0.5f);
    const float morph = 0.18f + 0.55f * tone;
    float osc = lerp (sine, tri, morph);

    float lp = 0.0f, bp = 0.0f, hp = 0.0f;
    body.process (osc, freq * 1.35f, 1.4f + 1.8f * (1.0f - tone), sampleRate, lp, bp, hp);
    osc = osc * 0.72f + lp * 0.38f * bodyA;

    const float mallet = clickLP.processLP (noise.pink()) * click;
    float out = osc * a + mallet * 0.55f;
    out = fastTanh (out * (1.0f + warmth));
    return out * 0.92f;
}

void SnareVoice::prepare (double sr) noexcept
{
    sampleRate = sr;
    noise.seed (0x51A7E11u);
    shellA.reset();
    shellB.reset();
    noiseBP.reset();
    wireHP.reset();
}

void SnareVoice::trigger (float vel, const VoiceControl& ctl, float globalTune, float globalDecay) noexcept
{
    velocity = velAmp (vel);
    tone = ctl.tone;
    const float semis = ctl.tuneSemis + globalTune;
    freqA = 188.0f * semitoneRatio (semis);
    freqB = 327.0f * semitoneRatio (semis);
    phaseA = 0.0f;
    phaseB = 0.0f;

    const float decayT = decaySeconds (ctl.decay, 0.10f, 0.85f, globalDecay);
    shellEnv.trigger (velocity * (0.55f + 0.2f * (1.0f - tone)), decayT * 0.85f, sampleRate);
    noiseEnv.trigger (velocity * (0.62f + 0.28f * (1.0f - tone * 0.4f)), decayT, sampleRate);
    wireEnv.trigger (velocity * (0.18f + 0.42f * tone), decayT * 1.15f, sampleRate);
    tapEnv.trigger (velocity * (0.25f + 0.35f * tone), 0.012f, sampleRate);
    shellA.reset();
    shellB.reset();
}

void SnareVoice::updateLive (const VoiceControl& ctl, float globalTune, float globalDecay) noexcept
{
    tone = ctl.tone;
    freqA = 188.0f * semitoneRatio (ctl.tuneSemis + globalTune);
    freqB = 327.0f * semitoneRatio (ctl.tuneSemis + globalTune);
    const float decayT = decaySeconds (ctl.decay, 0.10f, 0.85f, globalDecay);
    shellEnv.setTime (decayT * 0.85f, sampleRate);
    noiseEnv.setTime (decayT, sampleRate);
    wireEnv.setTime (decayT * 1.15f, sampleRate);
}

float SnareVoice::process() noexcept
{
    const float sr = static_cast<float> (sampleRate);
    const float shellAenv = shellEnv.process();
    const float nEnv = noiseEnv.process();
    const float wEnv = wireEnv.process();
    const float tap = tapEnv.process();

    phaseA += freqA / sr;
    phaseB += freqB / sr;
    if (phaseA >= 1.0f) phaseA -= 1.0f;
    if (phaseB >= 1.0f) phaseB -= 1.0f;

    float lp = 0, bp = 0, hp = 0;
    const float shellOsc = std::sin (kTwoPi * phaseA) * 0.7f + std::sin (kTwoPi * phaseB) * 0.3f;
    shellA.process (shellOsc, freqA, 2.2f, sampleRate, lp, bp, hp);
    const float wood = lp * shellAenv;

    const float velvet = noise.pink();
    const float bpHz = 900.0f + 2800.0f * tone;
    noiseBP.process (velvet, bpHz, 0.85f + 0.7f * tone, sampleRate, lp, bp, hp);
    const float brush = bp * nEnv;

    wireHP.process (noise.white(), 4200.0f + 2800.0f * tone, 0.7f, sampleRate, lp, bp, hp);
    const float wires = hp * wEnv * (0.35f + 0.65f * tone);

    const float rim = noise.white() * tap * (0.15f + 0.25f * tone);
    return (wood * 0.55f + brush * 0.70f + wires * 0.38f + rim) * 0.78f;
}

void TomVoice::prepare (double sr) noexcept
{
    sampleRate = sr;
    noise.seed (0x70A11u);
    skinLP.setLowpass (2400.0f, sr);
}

void TomVoice::trigger (float vel, const VoiceControl& ctl, float globalTune, float globalDecay) noexcept
{
    velocity = velAmp (vel);
    tone = ctl.tone;
    f0 = 96.0f * semitoneRatio (ctl.tuneSemis + globalTune);
    droop = 1.16f + 0.06f * (1.0f - ctl.tone);
    phase0 = phase1 = phase2 = 0.0f;

    const float decayT = decaySeconds (ctl.decay, 0.22f, 1.70f, globalDecay);
    env0.trigger (velocity, decayT, sampleRate);
    env1.trigger (velocity * (0.42f + 0.18f * tone), decayT * 0.62f, sampleRate);
    env2.trigger (velocity * (0.22f + 0.20f * tone), decayT * 0.40f, sampleRate);
    skinEnv.trigger (velocity * (0.20f + 0.16f * tone), 0.020f, sampleRate);
    skinLP.setLowpass (1400.0f + 2600.0f * tone, sampleRate);
}

void TomVoice::updateLive (const VoiceControl& ctl, float globalTune, float globalDecay) noexcept
{
    tone = ctl.tone;
    f0 = 96.0f * semitoneRatio (ctl.tuneSemis + globalTune);
    const float decayT = decaySeconds (ctl.decay, 0.22f, 1.70f, globalDecay);
    env0.setTime (decayT, sampleRate);
    env1.setTime (decayT * 0.62f, sampleRate);
    env2.setTime (decayT * 0.40f, sampleRate);
}

float TomVoice::process() noexcept
{
    const float sr = static_cast<float> (sampleRate);
    droop += (1.0f - droop) * (1.0f - std::exp (-1.0f / (0.09f * sr)));

    const float f = f0 * droop;
    phase0 += f / sr;
    phase1 += (f * 1.59f) / sr;
    phase2 += (f * 2.14f) / sr;
    if (phase0 >= 1.0f) phase0 -= 1.0f;
    if (phase1 >= 1.0f) phase1 -= 1.0f;
    if (phase2 >= 1.0f) phase2 -= 1.0f;

    const float a0 = env0.process();
    const float a1 = env1.process();
    const float a2 = env2.process();
    const float skin = skinLP.processLP (noise.pink()) * skinEnv.process();

    const float membrane = std::sin (kTwoPi * phase0) * a0
                         + std::sin (kTwoPi * phase1) * a1 * (0.35f + 0.25f * tone)
                         + std::sin (kTwoPi * phase2) * a2 * (0.18f + 0.22f * tone);
    return (membrane + skin * 0.45f) * 0.80f;
}

void DustVoice::prepare (double sr) noexcept
{
    sampleRate = sr;
    noise.seed (0xD057u);
    colourLP.setLowpass (6000.0f, sr);
    colourHP.setLowpass (800.0f, sr);
    grainLP.setLowpass (3500.0f, sr);
    metalBP.reset();
}

void DustVoice::trigger (float vel, const VoiceControl& ctl, float globalTune, float globalDecay) noexcept
{
    velocity = velAmp (vel);
    tone = ctl.tone;
    grainPhase = 0.0f;
    grainRate = (11.0f + 22.0f * ctl.tone) * semitoneRatio (ctl.tuneSemis * 0.35f + globalTune * 0.15f);
    crackle = 0.0f;
    crackleHold = 0;
    const float decayT = decaySeconds (ctl.decay, 0.06f, 0.55f, globalDecay);
    env.trigger (velocity, decayT, sampleRate);
    colourLP.setLowpass (1800.0f + 7000.0f * ctl.tone, sampleRate);
    colourHP.setLowpass (400.0f + 900.0f * (1.0f - ctl.tone), sampleRate);
}

void DustVoice::updateLive (const VoiceControl& ctl, float globalTune, float globalDecay) noexcept
{
    tone = ctl.tone;
    grainRate = (11.0f + 22.0f * ctl.tone) * semitoneRatio (ctl.tuneSemis * 0.35f + globalTune * 0.15f);
    env.setTime (decaySeconds (ctl.decay, 0.06f, 0.55f, globalDecay), sampleRate);
}

float DustVoice::process() noexcept
{
    const float a = env.process();
    const float sr = static_cast<float> (sampleRate);
    grainPhase += grainRate / sr;
    if (grainPhase >= 1.0f)
        grainPhase -= 1.0f;

    const float grain = 0.35f + 0.65f * std::pow (std::max (0.0f, std::sin (kTwoPi * grainPhase)), 2.4f);

    if (crackleHold <= 0 && std::abs (noise.white()) > 0.992f)
    {
        crackle = noise.white() * 0.7f;
        crackleHold = 8 + static_cast<int> (std::abs (noise.white()) * 18.0f);
    }
    if (crackleHold > 0)
        --crackleHold;
    crackle *= 0.86f;

    const float vinyl = colourHP.processHP (colourLP.processLP (noise.pink() + crackle * 0.8f));

    float lp = 0, bp = 0, hp = 0;
    metalBP.process (noise.white(), 1800.0f + 3200.0f * tone, 3.5f, sampleRate, lp, bp, hp);
    const float scrape = bp * (0.4f + 0.6f * grain);

    const float shaker = grainLP.processLP (noise.white()) * grain;

    const float vinylAmt = clamp (1.0f - tone * 1.4f, 0.0f, 1.0f);
    const float metalAmt = 1.0f - std::abs (tone - 0.5f) * 2.0f;
    const float shakerAmt = clamp ((tone - 0.35f) * 1.6f, 0.0f, 1.0f);

    const float mix = vinyl * vinylAmt * 0.85f
                    + scrape * std::max (0.0f, metalAmt) * 0.70f
                    + shaker * shakerAmt * 0.55f;
    return mix * a * 0.62f;
}

void AnvilVoice::prepare (double sr) noexcept
{
    sampleRate = sr;
    noise.seed (0xA4711u);
    strikeLP.setLowpass (6500.0f, sr);
}

void AnvilVoice::trigger (float vel, const VoiceControl& ctl, float globalTune, float globalDecay) noexcept
{
    velocity = velAmp (vel);
    tone = ctl.tone;
    shimmer = velocity * (0.25f + 0.75f * vel);
    const float f0 = midiToHz (48.0f + ctl.tuneSemis + globalTune);
    static constexpr float ratios[kPartials] = { 1.00f, 2.14f, 2.76f, 3.91f, 5.40f, 6.27f, 7.82f, 8.93f };

    const float decayT = decaySeconds (ctl.decay, 0.35f, 3.40f, globalDecay);
    for (int i = 0; i < kPartials; ++i)
    {
        const auto idx = static_cast<size_t> (i);
        freq[idx] = f0 * ratios[i];
        phase[idx] = 0.07f * static_cast<float> (i);
        const float bright = 0.35f + 0.65f * tone;
        const float partialGain = std::pow (0.78f, static_cast<float> (i)) * (i == 0 ? 1.0f : bright);
        amp[idx] = velocity * partialGain * (i >= 4 ? (0.55f + 0.45f * shimmer) : 1.0f);
        const float t = decayT * std::pow (0.72f, static_cast<float> (i) * (1.15f - 0.35f * tone));
        coeff[idx] = std::exp (-1.0f / (std::max (0.02f, t) * static_cast<float> (sampleRate)));
    }

    strikeEnv.trigger (velocity * (0.28f + 0.22f * tone), 0.014f, sampleRate);
    strikeLP.setLowpass (2800.0f + 5200.0f * tone, sampleRate);
}

void AnvilVoice::updateLive (const VoiceControl& ctl, float globalTune, float globalDecay) noexcept
{
    tone = ctl.tone;
    const float f0 = midiToHz (48.0f + ctl.tuneSemis + globalTune);
    static constexpr float ratios[kPartials] = { 1.00f, 2.14f, 2.76f, 3.91f, 5.40f, 6.27f, 7.82f, 8.93f };
    const float decayT = decaySeconds (ctl.decay, 0.35f, 3.40f, globalDecay);
    for (int i = 0; i < kPartials; ++i)
    {
        const auto idx = static_cast<size_t> (i);
        freq[idx] = f0 * ratios[i];
        const float t = decayT * std::pow (0.72f, static_cast<float> (i) * (1.15f - 0.35f * tone));
        coeff[idx] = std::exp (-1.0f / (std::max (0.02f, t) * static_cast<float> (sampleRate)));
    }
}

bool AnvilVoice::isActive() const noexcept
{
    if (strikeEnv.active)
        return true;
    for (float a : amp)
        if (a > 1.0e-5f)
            return true;
    return false;
}

float AnvilVoice::process() noexcept
{
    const float sr = static_cast<float> (sampleRate);
    float sum = 0.0f;
    for (int i = 0; i < kPartials; ++i)
    {
        const auto idx = static_cast<size_t> (i);
        phase[idx] += freq[idx] / sr;
        if (phase[idx] >= 1.0f)
            phase[idx] -= 1.0f;
        sum += std::sin (kTwoPi * phase[idx]) * amp[idx];
        amp[idx] *= coeff[idx];
        if (amp[idx] < 1.0e-5f)
            amp[idx] = 0.0f;
    }

    const float strike = strikeLP.processLP (noise.white()) * strikeEnv.process();
    return (sum * 0.22f + strike * 0.40f);
}

} // namespace toll

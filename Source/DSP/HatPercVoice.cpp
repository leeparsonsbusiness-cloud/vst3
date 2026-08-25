#include "HatPercVoice.h"

// ==================== HI-HAT VOICE ====================

constexpr float HiHatVoice::baseFreqs[6];

HiHatVoice::HiHatVoice()
{
}

void HiHatVoice::prepare(const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;
    hpfFilter1.prepare(spec);
    hpfFilter2.prepare(spec);
    reset();
}

void HiHatVoice::reset()
{
    active = false;
    ampEnv = 0.0f;
    for (int i = 0; i < NumOscs; ++i) phases[i] = 0.0;
    hpfFilter1.reset();
    hpfFilter2.reset();
}

void HiHatVoice::trigger(float velocity, float pitchFactor, float cutoffHz, float decayMs, bool isOpenHat)
{
    currentVelocity = velocity;
    openHatMode = isOpenHat;
    pitchFactorVal = juce::jlimit(0.2f, 4.0f, pitchFactor);

    // 24dB High-Pass filter coefficients (4-pole = two 2-pole cascaded filters)
    float safeCutoff = juce::jlimit(2000.0f, 18000.0f, cutoffHz * pitchFactorVal);
    auto coeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRate, safeCutoff);
    hpfFilter1.coefficients = coeffs;
    hpfFilter2.coefficients = coeffs;

    float dSec = juce::jmax(0.01f, decayMs * 0.001f);
    decayRate = std::exp(-1.0f / (dSec * (float)sampleRate));

    ampEnv = 1.0f;
    active = true;
}

void HiHatVoice::choke()
{
    if (openHatMode && active)
    {
        // Rapid choke fade out (~5ms)
        decayRate = std::exp(-1.0f / (0.005f * (float)sampleRate));
    }
}

float HiHatVoice::processSample()
{
    if (!active) return 0.0f;

    // 6-oscillator square wave cluster scaled by pitch factor
    float clusterSum = 0.0f;
    for (int i = 0; i < NumOscs; ++i)
    {
        double freq = baseFreqs[i] * pitchFactorVal;
        phases[i] += (juce::MathConstants<double>::twoPi * freq) / sampleRate;
        if (phases[i] >= juce::MathConstants<double>::twoPi) phases[i] -= juce::MathConstants<double>::twoPi;

        // Square wave generation (-1 or +1)
        float sq = (phases[i] < juce::MathConstants<double>::pi) ? 1.0f : -1.0f;
        clusterSum += sq;
    }

    clusterSum /= (float)NumOscs; // Normalize cluster mix

    // 24dB High-pass filter processing (cascaded 2-pole filters)
    float filtered = hpfFilter2.processSample(hpfFilter1.processSample(clusterSum));

    ampEnv *= decayRate;
    if (ampEnv < 0.0001f)
    {
        active = false;
        ampEnv = 0.0f;
    }

    return filtered * ampEnv * currentVelocity;
}

// ==================== PERC / TOM VOICE ====================

PercTomVoice::PercTomVoice()
{
}

void PercTomVoice::prepare(const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;
    filter.prepare(spec);
    filter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    filter.setCutoffFrequency(3000.0f);
    reset();
}

void PercTomVoice::reset()
{
    active = false;
    phase = 0.0;
    ampEnv = 0.0f;
    pitchEnv = 0.0f;
    filter.reset();
}

void PercTomVoice::trigger(float velocity, float basePitchHz, float pitchSweepAmount, float decayMs, float toneColor)
{
    currentVelocity = velocity;
    targetFreq = basePitchHz;
    startFreq = targetFreq * (1.0f + pitchSweepAmount * 3.0f);
    toneColorVal = toneColor;

    filter.setCutoffFrequency(juce::jlimit(400.0f, 16000.0f, basePitchHz * (2.0f + toneColor * 8.0f)));

    float pSec = 0.03f; // 30ms pitch envelope
    pitchDecayRate = std::exp(-1.0f / (pSec * (float)sampleRate));

    float aSec = juce::jmax(0.01f, decayMs * 0.001f);
    ampDecayRate = std::exp(-1.0f / (aSec * (float)sampleRate));

    phase = 0.0;
    pitchEnv = 1.0f;
    ampEnv = 1.0f;
    active = true;
}

float PercTomVoice::processSample()
{
    if (!active) return 0.0f;

    pitchEnv *= pitchDecayRate;
    currentFreq = targetFreq + (startFreq - targetFreq) * pitchEnv;

    phase += (juce::MathConstants<double>::twoPi * currentFreq) / sampleRate;
    if (phase >= juce::MathConstants<double>::twoPi) phase -= juce::MathConstants<double>::twoPi;

    // Blend between pure sine wave and triangle wave for pitch body
    float sineVal = std::sin((float)phase);
    float triVal = (float)(2.0 * std::abs(2.0 * (phase / juce::MathConstants<double>::twoPi - std::floor(phase / juce::MathConstants<double>::twoPi + 0.5))) - 1.0);
    float osc = sineVal * (1.0f - toneColorVal * 0.5f) + triVal * (toneColorVal * 0.5f);

    float filtered = filter.processSample(0, osc);

    ampEnv *= ampDecayRate;
    if (ampEnv < 0.0001f)
    {
        active = false;
        ampEnv = 0.0f;
    }

    return filtered * ampEnv * currentVelocity;
}

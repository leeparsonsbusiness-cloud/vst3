#include "RiserVoice.h"

RiserVoice::RiserVoice()
{
}

void RiserVoice::prepare(const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;
    reset();
}

void RiserVoice::reset()
{
    active = false;
    currentSampleIndex = 0.0;
    totalSamples = 44100.0;
    nextHitSample = 0.0;
    hitEnv = 0.0f;
    phase = 0.0;
}

void RiserVoice::trigger(float velocity, float pitchSweepUp, float totalDurationMs, double bpm)
{
    juce::ignoreUnused(bpm);
    currentVelocity = velocity;
    basePitch = 120.0f;
    // Pitch sweeps upward by up to 3 octaves (8x) depending on sweep knob
    targetPitch = basePitch * (1.0f + pitchSweepUp * 7.0f);

    float durSec = juce::jmax(0.2f, totalDurationMs * 0.001f);
    totalSamples = durSec * sampleRate;

    currentSampleIndex = 0.0;
    nextHitSample = 0.0;

    // Sub-hit rapid decay envelope (~15ms)
    hitDecayRate = std::exp(-1.0f / (0.015f * (float)sampleRate));

    phase = 0.0;
    hitEnv = 1.0f;
    active = true;
}

float RiserVoice::processSample()
{
    if (!active) return 0.0f;

    float progress = (float)(currentSampleIndex / totalSamples);
    if (progress >= 1.0f)
    {
        active = false;
        return 0.0f;
    }

    // Upward pitch sweep calculation
    currentPitch = basePitch + (targetPitch - basePitch) * (progress * progress); // Exponential sweep

    // Calculate auto-accelerating roll interval (1/4 note down to 1/64 note)
    // Progress 0.0 -> 1/4 note interval, Progress 1.0 -> 1/64 note interval
    double quarterNoteSamples = (60.0 / 120.0) * sampleRate; // Assume 120 BPM base tempo or host BPM
    double startInterval = quarterNoteSamples; // 1/4 note
    double endInterval = quarterNoteSamples / 16.0; // 1/64 note

    double currentInterval = startInterval + (endInterval - startInterval) * std::pow(progress, 1.5);

    // Trigger hit burst when reaching next hit sample mark
    if (currentSampleIndex >= nextHitSample)
    {
        hitEnv = 1.0f;
        nextHitSample = currentSampleIndex + currentInterval;
    }

    // Main oscillator (swept pitched sine wave + small noise transient)
    phase += (juce::MathConstants<double>::twoPi * currentPitch) / sampleRate;
    if (phase >= juce::MathConstants<double>::twoPi) phase -= juce::MathConstants<double>::twoPi;

    float tone = std::sin((float)phase);
    float noiseBurst = (random.nextFloat() * 2.0f - 1.0f) * 0.3f;

    float sample = (tone + noiseBurst) * hitEnv * (0.3f + 0.7f * progress); // Crescendo volume build up

    hitEnv *= hitDecayRate;
    currentSampleIndex += 1.0;

    return sample * currentVelocity;
}

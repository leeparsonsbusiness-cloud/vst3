#include "SubBoomVoice.h"

SubBoomVoice::SubBoomVoice()
{
}

void SubBoomVoice::prepare(const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;
    reset();
}

void SubBoomVoice::reset()
{
    active = false;
    phase = 0.0;
    ampEnv = 0.0f;
    pitchEnv = 0.0f;
}

void SubBoomVoice::trigger(float velocity, float pitchHz, float pitchSweep, float drive, float decayMs)
{
    currentVelocity = velocity;
    targetFreq = pitchHz;
    startFreq = targetFreq * (1.0f + pitchSweep * 4.0f);
    driveAmount = drive;

    float pDecaySec = 0.04f; // 40ms pitch drop
    pitchDecayRate = std::exp(-1.0f / (pDecaySec * (float)sampleRate));

    float aDecaySec = juce::jmax(0.05f, decayMs * 0.001f);
    ampDecayRate = std::exp(-1.0f / (aDecaySec * (float)sampleRate));

    pitchEnv = 1.0f;
    ampEnv = 1.0f;
    phase = 0.0;
    active = true;
}

float SubBoomVoice::processSample()
{
    if (!active) return 0.0f;

    pitchEnv *= pitchDecayRate;
    currentFreq = targetFreq + (startFreq - targetFreq) * pitchEnv;

    double phaseInc = (juce::MathConstants<double>::twoPi * currentFreq) / sampleRate;
    phase += phaseInc;
    if (phase >= juce::MathConstants<double>::twoPi)
        phase -= juce::MathConstants<double>::twoPi;

    float subSine = std::sin((float)phase);

    // Warm sub saturation / drive formula (tanh foldover)
    if (driveAmount > 0.01f)
    {
        float driven = subSine * (1.0f + driveAmount * 3.0f);
        subSine = std::tanh(driven) / (1.0f + driveAmount * 0.5f);
    }

    ampEnv *= ampDecayRate;
    if (ampEnv < 0.0001f)
    {
        active = false;
        ampEnv = 0.0f;
    }

    return subSine * ampEnv * currentVelocity;
}

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>

// 808-style resonant sub drop: exponential pitch fall from startHz to endHz
// with a soft-clipping tanh saturator and slow amplitude decay
class SubDropVoice
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        phase = 0.0;
        envGain = 0.0f;
        pitchEnv = 0.0f;
        active = false;
    }

    // startHz: pitch at trigger (e.g. 80 Hz), endHz: floor pitch (e.g. 30 Hz)
    // decayMs: total amplitude decay, pitchDecayMs: how fast pitch falls
    // drive: 0..1 tanh saturation amount
    void trigger(float velocity, float startHz, float endHz,
                 float decayMs, float pitchDecayMs, float drive)
    {
        vel = velocity;
        startFreq = startHz;
        endFreq = endHz;
        ampDecayCoeff = std::exp(-1.0 / (sampleRate * decayMs * 0.001));
        pitchDecayCoeff = std::exp(-1.0 / (sampleRate * pitchDecayMs * 0.001));
        driveAmt = drive;
        envGain = 1.0f;
        pitchEnv = 1.0f;
        phase = 0.0;
        active = true;
    }

    float processSample()
    {
        if (!active) return 0.0f;

        // Current frequency: interpolate between startFreq and endFreq via pitchEnv
        float curFreq = endFreq + (startFreq - endFreq) * pitchEnv;
        pitchEnv *= (float)pitchDecayCoeff;

        // Advance oscillator phase
        phase += (double)curFreq / sampleRate;
        if (phase >= 1.0) phase -= 1.0;

        float s = std::sin(juce::MathConstants<float>::twoPi * (float)phase);

        // Tanh saturation (808 warmth/distortion)
        float driven = s * (1.0f + driveAmt * 8.0f);
        float saturated = std::tanh(driven) / std::tanh(1.0f + driveAmt * 8.0f);

        // Amplitude envelope
        float out = saturated * envGain * vel;
        envGain *= (float)ampDecayCoeff;

        if (envGain < 0.0001f) { active = false; envGain = 0.0f; }
        return out;
    }

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    double phase = 0.0;
    float vel = 1.0f;
    float startFreq = 80.0f, endFreq = 30.0f;
    float driveAmt = 0.5f;
    float envGain = 0.0f, pitchEnv = 0.0f;
    double ampDecayCoeff = 0.999;
    double pitchDecayCoeff = 0.999;
    bool active = false;
};

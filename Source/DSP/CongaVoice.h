#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <random>

// Conga voice: sine body with fast pitch sweep + bandpass noise slap layer
// Inspired by Flo Rida / Capital Cities Latin percussion
class CongaVoice
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        envGain = 0.0f;
        noiseEnv = 0.0f;
        phase = 0.0;
        active = false;
        rng.seed(31);

        bpf.reset();
    }

    // pitchHz: fundamental (e.g. 200-600 Hz for hi conga, 100-300 for lo)
    // sweepAmt: pitch drop amount (0=flat, 1=big drop)
    // decayMs: body decay
    // slapLevel: 0..1 ratio of noise slap attack
    void trigger(float velocity, float pitchHz, float sweepAmt,
                 float decayMs, float slapLevel)
    {
        vel = velocity;
        startFreq = pitchHz * (1.0f + sweepAmt * 2.0f);
        endFreq = pitchHz;
        pitchDecayCoeff = std::exp(-1.0 / (sampleRate * 25.0 * 0.001)); // 25ms pitch fall
        ampDecayCoeff = std::exp(-1.0 / (sampleRate * decayMs * 0.001));
        noiseDecayCoeff = std::exp(-1.0 / (sampleRate * 12.0 * 0.001)); // 12ms slap
        slap = slapLevel;
        pitchEnv = 1.0f;
        envGain = 1.0f;
        noiseEnv = slapLevel;
        phase = 0.0;
        active = true;

        // BPF centred around pitch for noise slap coloring
        auto bpCoeffs = juce::dsp::IIR::Coefficients<float>::makeBandPass(
            sampleRate, juce::jlimit(300.0f, 8000.0f, pitchHz * 3.0f), 1.5f);
        bpf.coefficients = bpCoeffs;
        bpf.reset();
    }

    float processSample()
    {
        if (!active) return 0.0f;

        // Pitch envelope
        float curFreq = endFreq + (startFreq - endFreq) * pitchEnv;
        pitchEnv *= (float)pitchDecayCoeff;

        // Sine body
        phase += (double)curFreq / sampleRate;
        if (phase >= 1.0) phase -= 1.0;
        float body = std::sin(juce::MathConstants<float>::twoPi * (float)phase);

        // Noise slap
        float noise = bpf.processSample(dist(rng)) * noiseEnv;
        noiseEnv *= (float)noiseDecayCoeff;

        float out = (body * envGain + noise) * vel;
        envGain *= (float)ampDecayCoeff;

        if (envGain < 0.0001f) { active = false; envGain = 0.0f; }
        return out;
    }

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    double phase = 0.0;
    float vel = 1.0f;
    float startFreq = 300.0f, endFreq = 200.0f;
    float slap = 0.5f;
    float envGain = 0.0f, noiseEnv = 0.0f, pitchEnv = 0.0f;
    double ampDecayCoeff = 0.999, pitchDecayCoeff = 0.999, noiseDecayCoeff = 0.999;
    bool active = false;

    juce::dsp::IIR::Filter<float> bpf;
    std::mt19937 rng;
    std::uniform_real_distribution<float> dist { -1.0f, 1.0f };
};

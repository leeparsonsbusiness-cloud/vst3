#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <random>

// Shaker voice: bright HPF white noise burst — very short, high-frequency
// Inspired by Kesha "TiK ToK" 16th-note shaker groove
class ShakerVoice
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        envGain = 0.0f;
        active = false;
        rng.seed(55);
        hpf.reset();
    }

    // cutoffHz: typically 5000-9000 Hz for a bright shaker
    // decayMs: 8-40ms (very short)
    // brightness: 0..1, higher HPF cutoff multiplier
    void trigger(float velocity, float cutoffHz, float decayMs, float brightness)
    {
        vel = velocity;
        ampDecayCoeff = std::exp(-1.0 / (sampleRate * decayMs * 0.001));
        envGain = 1.0f;
        active = true;

        float actualCutoff = cutoffHz * (1.0f + brightness * 0.8f);
        auto hpCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass(
            sampleRate, juce::jlimit(2000.0f, 18000.0f, actualCutoff), 0.9f);
        hpf.coefficients = hpCoeffs;
        hpf.reset();
    }

    float processSample()
    {
        if (!active) return 0.0f;

        float noise = dist(rng);
        float filtered = hpf.processSample(noise);

        float out = filtered * envGain * vel;
        envGain *= (float)ampDecayCoeff;

        if (envGain < 0.0001f) { active = false; envGain = 0.0f; }
        return out;
    }

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    float vel = 1.0f;
    float envGain = 0.0f;
    double ampDecayCoeff = 0.999;
    bool active = false;

    juce::dsp::IIR::Filter<float> hpf;
    std::mt19937 rng;
    std::uniform_real_distribution<float> dist { -1.0f, 1.0f };
};

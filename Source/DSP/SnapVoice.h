#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <random>

// Electronic Snap/Finger-snap voice: ultra-short HPF noise burst at 3–8kHz
// Inspired by Kevin Rudolf electro-pop snappy transients
class SnapVoice
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        envGain = 0.0f;
        active = false;
        rng.seed(77);

        auto hpCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass(spec.sampleRate, 4000.0f, 0.8f);
        hpFilter.coefficients = hpCoeffs;
        hpFilter.reset();
    }

    // cutoffHz: HPF cutoff (2000-8000 Hz)
    // decayMs: ultra-short (5-40 ms)
    // sharpness: 0..1, higher = more transient clip hardness
    void trigger(float velocity, float cutoffHz, float decayMs, float sharpness)
    {
        vel = velocity;
        snap = sharpness;
        ampDecayCoeff = std::exp(-1.0 / (sampleRate * decayMs * 0.001));
        envGain = 1.0f;
        active = true;

        auto hpCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass(
            sampleRate, juce::jlimit(1000.0f, 10000.0f, cutoffHz), 0.8f);
        hpFilter.coefficients = hpCoeffs;
        hpFilter.reset();
    }

    float processSample()
    {
        if (!active) return 0.0f;

        float noise = dist(rng);
        float filtered = hpFilter.processSample(noise);

        // Asymmetric hard clip for "snap" character
        float driven = filtered * (1.0f + snap * 12.0f);
        float clipped = driven / (1.0f + std::abs(driven)); // soft diode clip

        float out = clipped * envGain * vel;
        envGain *= (float)ampDecayCoeff;

        if (envGain < 0.0001f) { active = false; envGain = 0.0f; }
        return out;
    }

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    float vel = 1.0f;
    float snap = 0.5f;
    float envGain = 0.0f;
    double ampDecayCoeff = 0.999;
    bool active = false;

    juce::dsp::IIR::Filter<float> hpFilter;
    std::mt19937 rng;
    std::uniform_real_distribution<float> dist { -1.0f, 1.0f };
};

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <random>

// Rimshot voice: very short bandpass-filtered noise burst + a pitched sine "tick"
// Inspired by Capital Cities / funk tight rimshots
class RimshotVoice
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        envGain = 0.0f;
        phase = 0.0;
        active = false;
        rng.seed(42);

        // Bandpass filter for noise body
        auto bpCoeffs = juce::dsp::IIR::Coefficients<float>::makeBandPass(
            spec.sampleRate, 2500.0f, 1.2f);
        bpFilter.coefficients = bpCoeffs;
        bpFilter.reset();
    }

    // pitchHz: rimshot fundamental tick (e.g. 800-2000 Hz)
    // decayMs: total decay (typically 15-60ms for tight rimshot)
    // noiseLevel: 0..1 noise body mix vs. sine tick
    void trigger(float velocity, float pitchHz, float decayMs, float noiseLevel)
    {
        vel = velocity;
        tickFreq = pitchHz;
        noiseMix = noiseLevel;
        ampDecayCoeff = std::exp(-1.0 / (sampleRate * decayMs * 0.001));
        envGain = 1.0f;
        phase = 0.0;
        active = true;

        // Refresh bandpass filter at triggered pitch-related cutoff
        auto bpCoeffs = juce::dsp::IIR::Coefficients<float>::makeBandPass(
            sampleRate, juce::jlimit(500.0f, 8000.0f, pitchHz * 2.5f), 1.5f);
        bpFilter.coefficients = bpCoeffs;
        bpFilter.reset();
    }

    float processSample()
    {
        if (!active) return 0.0f;

        // Sine tick component
        phase += tickFreq / sampleRate;
        if (phase >= 1.0) phase -= 1.0;
        float tick = std::sin(juce::MathConstants<float>::twoPi * (float)phase);

        // Noise component filtered through bandpass
        float noise = dist(rng);
        float filteredNoise = bpFilter.processSample(noise);

        float out = (tick * (1.0f - noiseMix) + filteredNoise * noiseMix) * envGain * vel;
        envGain *= (float)ampDecayCoeff;

        if (envGain < 0.0001f) { active = false; envGain = 0.0f; }
        return out;
    }

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    double phase = 0.0;
    float vel = 1.0f;
    float tickFreq = 1200.0f;
    float noiseMix = 0.6f;
    float envGain = 0.0f;
    double ampDecayCoeff = 0.999;
    bool active = false;

    juce::dsp::IIR::Filter<float> bpFilter;
    std::mt19937 rng;
    std::uniform_real_distribution<float> dist { -1.0f, 1.0f };
};

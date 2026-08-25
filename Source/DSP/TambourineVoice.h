#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <random>

// Tambourine voice: HPF noise burst + short metallic ring (2-osc)
// Inspired by Kesha "Blow" jingle-like percussion
class TambourineVoice
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        envGain = 0.0f;
        ringEnv = 0.0f;
        phase1 = 0.0; phase2 = 0.0;
        active = false;
        rng.seed(99);
        hpf.reset();
    }

    // cutoffHz: noise HPF (4000-9000 Hz)
    // decayMs: noise decay (20-80ms)
    // ringHz: metallic ring pitch (3000-7000 Hz)
    // ringDecayMs: ring decay (15-50ms)
    void trigger(float velocity, float cutoffHz, float decayMs,
                 float ringHz, float ringDecayMs)
    {
        vel = velocity;
        ampDecayCoeff = std::exp(-1.0 / (sampleRate * decayMs * 0.001));
        ringDecayCoeff = std::exp(-1.0 / (sampleRate * ringDecayMs * 0.001));
        freq1 = ringHz;
        freq2 = ringHz * 1.37f; // inharmonic jingle ring
        envGain = 1.0f;
        ringEnv = 0.6f;
        phase1 = 0.0; phase2 = 0.0;
        active = true;

        auto hpCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass(
            sampleRate, juce::jlimit(2000.0f, 18000.0f, cutoffHz), 0.8f);
        hpf.coefficients = hpCoeffs;
        hpf.reset();
    }

    float processSample()
    {
        if (!active) return 0.0f;

        // Noise jingle
        float noise = hpf.processSample(dist(rng)) * envGain;
        envGain *= (float)ampDecayCoeff;

        // Metallic ring tones
        phase1 += freq1 / sampleRate;
        if (phase1 >= 1.0) phase1 -= 1.0;
        phase2 += freq2 / sampleRate;
        if (phase2 >= 1.0) phase2 -= 1.0;

        float ring = (std::sin(juce::MathConstants<float>::twoPi * (float)phase1) +
                      std::sin(juce::MathConstants<float>::twoPi * (float)phase2)) * 0.5f;
        ring *= ringEnv;
        ringEnv *= (float)ringDecayCoeff;

        float out = (noise + ring) * vel;

        if (envGain < 0.0001f && ringEnv < 0.0001f) { active = false; }
        return out;
    }

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    double phase1 = 0.0, phase2 = 0.0;
    float vel = 1.0f;
    float freq1 = 4000.0f, freq2 = 5480.0f;
    float envGain = 0.0f, ringEnv = 0.0f;
    double ampDecayCoeff = 0.999, ringDecayCoeff = 0.999;
    bool active = false;

    juce::dsp::IIR::Filter<float> hpf;
    std::mt19937 rng;
    std::uniform_real_distribution<float> dist { -1.0f, 1.0f };
};

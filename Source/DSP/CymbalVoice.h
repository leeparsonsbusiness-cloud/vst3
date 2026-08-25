#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <random>
#include <array>

// Cymbal voice: 8 inharmonic square-wave oscillators through a cascaded 24dB HPF
// Used for Crash (long decay, lower cutoff) and Ride (medium, bell-like ping)
class CymbalVoice
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        for (int i = 0; i < NumOsc; ++i) phases[i] = 0.0;
        envGain = 0.0f;
        active = false;

        for (auto& f : hpf1) { f.reset(); }
        for (auto& f : hpf2) { f.reset(); }
    }

    // pitchFactor: overall frequency scaling (0.5=darker, 2.0=brighter)
    // cutoffHz: HPF cutoff frequency
    // decayMs: amplitude decay (100ms=crash-short, 1800ms=crash-long)
    // isBell: if true, adds a sharper attack envelope for bell-mode (ride)
    void trigger(float velocity, float pitchFactor, float cutoffHz, float decayMs, bool isBell)
    {
        vel = velocity;
        ampDecayCoeff = std::exp(-1.0 / (sampleRate * decayMs * 0.001));

        // Inharmonic frequency ratios for metallic sound (same as hi-hat cluster but 8 oscs)
        static const float ratios[NumOsc] = { 1.0f, 1.483f, 1.929f, 2.397f, 2.755f, 3.137f, 3.722f, 4.316f };
        float baseFreq = 50.0f * pitchFactor;
        for (int i = 0; i < NumOsc; ++i)
            freqs[i] = baseFreq * ratios[i];

        // Update HPF cutoff
        double sr = sampleRate;
        auto c1 = juce::dsp::IIR::Coefficients<float>::makeHighPass(sr, cutoffHz, 0.707f);
        auto c2 = juce::dsp::IIR::Coefficients<float>::makeHighPass(sr, cutoffHz * 1.1f, 0.707f);
        for (int ch = 0; ch < 2; ++ch)
        {
            hpf1[ch].coefficients = c1;
            hpf2[ch].coefficients = c2;
            hpf1[ch].reset();
            hpf2[ch].reset();
        }

        envGain = 1.0f;
        bellAttack = isBell ? 0.0f : 1.0f; // bell mode has a sharp initial spike
        bellEnvGain = isBell ? 1.0f : 0.0f;
        bellDecayCoeff = (float)std::exp(-1.0 / (sampleRate * 0.010)); // 10ms bell spike
        active = true;
    }

    float processSample()
    {
        if (!active) return 0.0f;

        float mix = 0.0f;
        for (int i = 0; i < NumOsc; ++i)
        {
            phases[i] += freqs[i] / sampleRate;
            if (phases[i] >= 1.0) phases[i] -= 1.0;
            // Square wave
            mix += (phases[i] < 0.5) ? 1.0f : -1.0f;
        }
        mix /= (float)NumOsc;

        // Cascade HPF (24dB/oct)
        float s = hpf1[0].processSample(mix);
        s = hpf2[0].processSample(s);

        float bellComp = bellEnvGain * 0.5f;
        bellEnvGain *= bellDecayCoeff;

        float out = s * (envGain + bellComp) * vel;
        envGain *= (float)ampDecayCoeff;

        if (envGain < 0.0001f) { active = false; envGain = 0.0f; }
        return out;
    }

    bool isActive() const { return active; }

private:
    static constexpr int NumOsc = 8;
    double sampleRate = 44100.0;
    double phases[NumOsc] = {};
    float freqs[NumOsc] = {};
    float vel = 1.0f;
    float envGain = 0.0f;
    float bellAttack = 1.0f, bellEnvGain = 0.0f;
    float bellDecayCoeff = 0.999f;
    double ampDecayCoeff = 0.999;
    bool active = false;

    std::array<juce::dsp::IIR::Filter<float>, 2> hpf1, hpf2;
};

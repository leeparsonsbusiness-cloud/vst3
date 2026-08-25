#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>

// Cowbell voice: two detuned square-wave oscillators + bandpass filter
// Inspired by Capital Cities "Safe and Sound" — classic analog cowbell
class CowbellVoice
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        phase1 = 0.0; phase2 = 0.0;
        envGain = 0.0f;
        active = false;
        bpf.reset();
    }

    // pitchHz: fundamental frequency (540 Hz is classic cowbell)
    // detuneHz: slight detune of second osc (2-8 Hz creates the "clang")
    // decayMs: amplitude decay (100-600ms)
    void trigger(float velocity, float pitchHz, float detuneHz, float decayMs)
    {
        vel = velocity;
        freq1 = pitchHz;
        freq2 = pitchHz + detuneHz;
        ampDecayCoeff = std::exp(-1.0 / (sampleRate * decayMs * 0.001));
        envGain = 1.0f;
        phase1 = 0.0; phase2 = 0.0;
        active = true;

        // Bandpass to shape the metallic cowbell tone
        auto bpCoeffs = juce::dsp::IIR::Coefficients<float>::makeBandPass(
            sampleRate, pitchHz * 1.4f, 1.8f);
        bpf.coefficients = bpCoeffs;
        bpf.reset();
    }

    float processSample()
    {
        if (!active) return 0.0f;

        phase1 += freq1 / sampleRate;
        if (phase1 >= 1.0) phase1 -= 1.0;
        phase2 += freq2 / sampleRate;
        if (phase2 >= 1.0) phase2 -= 1.0;

        float sq1 = (phase1 < 0.5) ? 1.0f : -1.0f;
        float sq2 = (phase2 < 0.5) ? 1.0f : -1.0f;
        float mix = (sq1 + sq2) * 0.5f;

        // Bandpass shapes the harsh square waves into cowbell "clang"
        float filtered = bpf.processSample(mix);

        float out = filtered * envGain * vel;
        envGain *= (float)ampDecayCoeff;

        if (envGain < 0.0001f) { active = false; envGain = 0.0f; }
        return out;
    }

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    double phase1 = 0.0, phase2 = 0.0;
    float vel = 1.0f;
    float freq1 = 540.0f, freq2 = 545.0f;
    float envGain = 0.0f;
    double ampDecayCoeff = 0.999;
    bool active = false;

    juce::dsp::IIR::Filter<float> bpf;
};

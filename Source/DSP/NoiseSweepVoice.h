#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <random>

// Noise Sweep voice: white noise through a time-varying bandpass filter
// Direction: upward (buildup) or downward (downlifter/drop impact)
// Inspired by Zedd "Beautiful Now" white noise tension sweeps
class NoiseSweepVoice
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        envGain = 0.0f;
        sweepPhase = 0.0f;
        active = false;
        rng.seed(11);
        bpf.reset();
    }

    // startHz / endHz: sweep frequency range
    // durationMs: total sweep duration
    // sweepUp: true = low→high (buildup), false = high→low (downlift)
    // bandwidth: BPF Q (0.5=wide, 3.0=narrow laser)
    void trigger(float velocity, float startHz, float endHz,
                 float durationMs, bool sweepUp, float bandwidth)
    {
        vel = velocity;
        freqStart = sweepUp ? startHz : endHz;
        freqEnd   = sweepUp ? endHz   : startHz;
        totalSamples = (int)(sampleRate * durationMs * 0.001);
        currentSample = 0;
        bw = bandwidth;
        envGain = 1.0f;
        sweepPhase = 0.0f;
        isUp = sweepUp;
        active = true;

        updateFilter(freqStart);
    }

    float processSample()
    {
        if (!active) return 0.0f;

        // Sweep progress (0..1)
        float t = juce::jlimit(0.0f, 1.0f, (float)currentSample / (float)juce::jmax(1, totalSamples));
        // Exponential sweep (sounds more natural than linear)
        float curFreq = freqStart * std::pow(freqEnd / juce::jmax(freqStart, 1.0f), t);
        updateFilter(curFreq);

        // Amplitude envelope: ramp up then fade out at the end
        float ampEnv = (t < 0.8f) ? (t / 0.8f) : ((1.0f - t) / 0.2f);
        ampEnv = juce::jlimit(0.0f, 1.0f, ampEnv);

        float noise = dist(rng);
        float out = bpf.processSample(noise) * ampEnv * vel;

        ++currentSample;
        if (currentSample >= totalSamples) { active = false; }
        return out;
    }

    bool isActive() const { return active; }

private:
    void updateFilter(float centerFreq)
    {
        float cf = juce::jlimit(80.0f, 18000.0f, centerFreq);
        auto c = juce::dsp::IIR::Coefficients<float>::makeBandPass(sampleRate, cf, bw);
        bpf.coefficients = c;
    }

    double sampleRate = 44100.0;
    float vel = 1.0f;
    float freqStart = 200.0f, freqEnd = 8000.0f;
    float bw = 1.5f;
    float envGain = 0.0f, sweepPhase = 0.0f;
    int totalSamples = 44100, currentSample = 0;
    bool isUp = true, active = false;

    juce::dsp::IIR::Filter<float> bpf;
    std::mt19937 rng;
    std::uniform_real_distribution<float> dist { -1.0f, 1.0f };
};

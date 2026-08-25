#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "DrumEngine.h"

// 6-Oscillator metallic cluster (TR-808/909 style)
class HiHatVoice
{
public:
    HiHatVoice();
    ~HiHatVoice() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    void trigger(float velocity, float pitchFactor, float cutoffHz, float decayMs, bool isOpenHat);
    void choke(); // Used when Closed Hat chokes Open Hat

    float processSample();
    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    bool active = false;
    bool openHatMode = false;

    // 6-oscillator cluster phases & base frequencies
    static constexpr int NumOscs = 6;
    double phases[NumOscs] = {0.0};
    static constexpr float baseFreqs[NumOscs] = { 205.0f, 305.0f, 369.0f, 414.0f, 540.0f, 800.0f };

    // 24dB (4-pole) High-pass filter (cascaded 2-pole IIR stages)
    juce::dsp::IIR::Filter<float> hpfFilter1;
    juce::dsp::IIR::Filter<float> hpfFilter2;

    float pitchFactorVal = 1.0f;
    float ampEnv = 0.0f;
    float decayRate = 0.0f;
    float currentVelocity = 1.0f;
};

// Tunable Perc / Tom Voice
class PercTomVoice
{
public:
    PercTomVoice();
    ~PercTomVoice() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    void trigger(float velocity, float basePitchHz, float pitchSweepAmount, float decayMs, float toneColor);
    float processSample();

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    bool active = false;

    double phase = 0.0;
    float startFreq = 200.0f;
    float targetFreq = 100.0f;
    float currentFreq = 100.0f;

    float pitchEnv = 1.0f;
    float pitchDecayRate = 0.0f;

    float ampEnv = 0.0f;
    float ampDecayRate = 0.0f;

    float toneColorVal = 0.5f;
    float currentVelocity = 1.0f;

    juce::dsp::StateVariableTPTFilter<float> filter;
};

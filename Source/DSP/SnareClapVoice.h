#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "DrumEngine.h"

class SnareVoice
{
public:
    SnareVoice();
    ~SnareVoice() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    void trigger(float velocity, float tonePitchHz, float noiseFilterCutoff, float noiseDecayMs, float toneDecayMs, float drive);
    float processSample();

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    bool active = false;

    // Body oscillator
    double phase = 0.0;
    float bodyFreq = 180.0f;
    float bodyStartFreq = 300.0f;
    float pitchEnv = 1.0f;
    float pitchDecayRate = 0.0f;
    float toneAmpEnv = 0.0f;
    float toneDecayRate = 0.0f;

    // Noise layer
    float noiseAmpEnv = 0.0f;
    float noiseDecayRate = 0.0f;
    juce::dsp::StateVariableTPTFilter<float> noiseFilter;

    float driveVal = 0.0f;
    float currentVelocity = 1.0f;
    juce::Random random;
};

class ClapVoice
{
public:
    ClapVoice();
    ~ClapVoice() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    // 4 micro-clap delays (5-25ms spread), noise generator, diode soft-clipper
    void trigger(float velocity, float spreadMs, float cutoffHz, float decayMs, float diodeDrive);
    float processSample();

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    bool active = false;

    // Delay timers for 4 micro-claps
    int sampleCounter = 0;
    int clapTriggers[4] = {0, 0, 0, 0};
    float clapEnvelopes[4] = {0.0f, 0.0f, 0.0f, 0.0f};

    float microClapDecayRate = 0.0f;
    float mainTailEnv = 0.0f;
    float mainTailDecayRate = 0.0f;

    juce::dsp::StateVariableTPTFilter<float> bandpassFilter;
    float driveVal = 0.0f;
    float currentVelocity = 1.0f;
    juce::Random random;

    // Diode soft clipper helper function
    static inline float diodeSoftClip(float x, float drive)
    {
        // Asymmetric diode clipping model: V_out = tanh(x * drive + 0.15 * x^2)
        float in = x * (1.0f + drive * 2.5f);
        float asymmetric = in + 0.12f * in * in;
        return std::tanh(asymmetric) / (1.0f + drive * 0.5f);
    }
};

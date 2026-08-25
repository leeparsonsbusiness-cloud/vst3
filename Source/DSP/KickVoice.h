#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "DrumEngine.h"

class KickVoice
{
public:
    KickVoice();
    ~KickVoice() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    void trigger(float velocity, int noteIndex, int semitoneOffset, float phaseDegrees,
                 float pitchSweepAmount, float pitchSweepDecayMs,
                 float clickLevel, float ampDecayMs);

    float processSample();
    void renderBlock(juce::AudioBuffer<float>& buffer, int startSample, int numSamples);

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    bool active = false;

    // Sub sine oscillator
    double phase = 0.0;
    float currentFreq = 50.0f;
    float startFreq = 50.0f;
    float targetFreq = 50.0f;

    // Pitch envelope
    float pitchEnv = 1.0f;
    float pitchEnvDecayRate = 0.0f;

    // Amp envelope
    float ampEnv = 0.0f;
    float ampEnvDecayRate = 0.0f;

    // Click generator
    float clickEnv = 0.0f;
    float clickDecayRate = 0.0f;
    float clickLevelVal = 0.5f;

    // Filter for click
    juce::dsp::StateVariableTPTFilter<float> clickFilter;

    float currentVelocity = 1.0f;
    juce::Random random;
};

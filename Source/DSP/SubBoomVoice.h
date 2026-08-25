#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "DrumEngine.h"

class SubBoomVoice
{
public:
    SubBoomVoice();
    ~SubBoomVoice() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    void trigger(float velocity, float pitchHz, float pitchSweep, float drive, float decayMs);
    float processSample();

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    bool active = false;

    double phase = 0.0;
    float startFreq = 40.0f;
    float targetFreq = 40.0f;
    float currentFreq = 40.0f;

    float pitchEnv = 1.0f;
    float pitchDecayRate = 0.0f;

    float ampEnv = 0.0f;
    float ampDecayRate = 0.0f;

    float driveAmount = 0.0f;
    float currentVelocity = 1.0f;
};

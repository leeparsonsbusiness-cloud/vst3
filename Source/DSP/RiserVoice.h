#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "DrumEngine.h"

class RiserVoice
{
public:
    RiserVoice();
    ~RiserVoice() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    void trigger(float velocity, float pitchSweepUp, float totalDurationMs, double bpm);
    float processSample();

    bool isActive() const { return active; }

private:
    double sampleRate = 44100.0;
    bool active = false;

    // Timeline counters
    double currentSampleIndex = 0.0;
    double totalSamples = 44100.0;

    // Pitch sweep
    float basePitch = 100.0f;
    float targetPitch = 800.0f;
    float currentPitch = 100.0f;

    // Roll subdivision generator
    double nextHitSample = 0.0;
    float hitEnv = 0.0f;
    float hitDecayRate = 0.0f;

    // Oscillator
    double phase = 0.0;
    float currentVelocity = 1.0f;
    juce::Random random;
};

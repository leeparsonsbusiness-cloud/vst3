#include "KickVoice.h"

KickVoice::KickVoice()
{
}

void KickVoice::prepare(const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;
    clickFilter.prepare(spec);
    clickFilter.setType(juce::dsp::StateVariableTPTFilterType::bandpass);
    clickFilter.setCutoffFrequency(2500.0f);
    clickFilter.setResonance(1.5f);
    reset();
}

void KickVoice::reset()
{
    active = false;
    phase = 0.0;
    ampEnv = 0.0f;
    pitchEnv = 0.0f;
    clickEnv = 0.0f;
    clickFilter.reset();
}

void KickVoice::trigger(float velocity, int noteIndex, int semitoneOffset, float phaseDegrees,
                        float pitchSweepAmount, float pitchSweepDecayMs,
                        float clickLevel, float ampDecayMs)
{
    currentVelocity = velocity;

    // Target sub pitch locked to musical note (C1-B1)
    targetFreq = DrumEngine::noteIndexToFreq(noteIndex, semitoneOffset);
    // Pitch sweep starting frequency (up to 8x base pitch)
    startFreq = targetFreq * (1.0f + pitchSweepAmount * 7.0f);

    // Initial phase alignment setting (0 to 360 deg)
    phase = (double)(phaseDegrees / 360.0f) * juce::MathConstants<double>::twoPi;

    // Calculate exponential decay rates per sample
    float pDecaySec = juce::jmax(0.002f, pitchSweepDecayMs * 0.001f);
    pitchEnvDecayRate = std::exp(-1.0f / (pDecaySec * (float)sampleRate));

    float aDecaySec = juce::jmax(0.01f, ampDecayMs * 0.001f);
    ampEnvDecayRate = std::exp(-1.0f / (aDecaySec * (float)sampleRate));

    // Transient attack click burst (very short: ~3ms decay)
    clickDecayRate = std::exp(-1.0f / (0.003f * (float)sampleRate));
    clickLevelVal = clickLevel;
    clickEnv = 1.0f;

    pitchEnv = 1.0f;
    ampEnv = 1.0f;
    active = true;
}

float KickVoice::processSample()
{
    if (!active) return 0.0f;

    // Update pitch sweep envelope
    pitchEnv *= pitchEnvDecayRate;
    currentFreq = targetFreq + (startFreq - targetFreq) * pitchEnv;

    // Advance sub sine oscillator phase
    double phaseInc = (juce::MathConstants<double>::twoPi * currentFreq) / sampleRate;
    phase += phaseInc;
    if (phase >= juce::MathConstants<double>::twoPi)
        phase -= juce::MathConstants<double>::twoPi;

    float subSine = std::sin((float)phase);

    // Transient attack click generator
    float rawClick = (clickEnv > 0.001f) ? (random.nextFloat() * 2.0f - 1.0f) * clickEnv : 0.0f;
    float filteredClick = clickFilter.processSample(0, rawClick);
    clickEnv *= clickDecayRate;

    // Amplitude decay envelope
    ampEnv *= ampEnvDecayRate;
    if (ampEnv < 0.0001f)
    {
        active = false;
        ampEnv = 0.0f;
    }

    float sample = (subSine + filteredClick * clickLevelVal * 1.5f) * ampEnv * currentVelocity;
    return sample;
}

void KickVoice::renderBlock(juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (!active) return;

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        float* channelData = buffer.getWritePointer(ch, startSample);
        for (int i = 0; i < numSamples; ++i)
        {
            if (ch == 0)
            {
                float s = processSample();
                channelData[i] += s;
            }
            else
            {
                // Mirror left channel to right for mono kick voice
                channelData[i] += buffer.getSample(0, startSample + i);
            }
        }
    }
}

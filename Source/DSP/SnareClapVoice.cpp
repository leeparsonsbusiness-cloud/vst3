#include "SnareClapVoice.h"

// ==================== SNARE VOICE ====================

SnareVoice::SnareVoice()
{
}

void SnareVoice::prepare(const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;
    noiseFilter.prepare(spec);
    noiseFilter.setType(juce::dsp::StateVariableTPTFilterType::bandpass);
    noiseFilter.setCutoffFrequency(2000.0f);
    noiseFilter.setResonance(1.0f);
    reset();
}

void SnareVoice::reset()
{
    active = false;
    phase = 0.0;
    toneAmpEnv = 0.0f;
    noiseAmpEnv = 0.0f;
    pitchEnv = 0.0f;
    noiseFilter.reset();
}

void SnareVoice::trigger(float velocity, float tonePitchHz, float noiseFilterCutoff, float noiseDecayMs, float toneDecayMs, float drive)
{
    currentVelocity = velocity;
    bodyFreq = tonePitchHz;
    bodyStartFreq = bodyFreq * 1.8f;
    driveVal = drive;

    noiseFilter.setCutoffFrequency(juce::jlimit(200.0f, 15000.0f, noiseFilterCutoff));

    float pSec = 0.015f; // 15ms pitch drop
    pitchDecayRate = std::exp(-1.0f / (pSec * (float)sampleRate));

    float tSec = juce::jmax(0.01f, toneDecayMs * 0.001f);
    toneDecayRate = std::exp(-1.0f / (tSec * (float)sampleRate));

    float nSec = juce::jmax(0.01f, noiseDecayMs * 0.001f);
    noiseDecayRate = std::exp(-1.0f / (nSec * (float)sampleRate));

    phase = 0.0;
    pitchEnv = 1.0f;
    toneAmpEnv = 1.0f;
    noiseAmpEnv = 1.0f;
    active = true;
}

float SnareVoice::processSample()
{
    if (!active) return 0.0f;

    // Body sine tone
    pitchEnv *= pitchDecayRate;
    float freq = bodyFreq + (bodyStartFreq - bodyFreq) * pitchEnv;
    phase += (juce::MathConstants<double>::twoPi * freq) / sampleRate;
    if (phase >= juce::MathConstants<double>::twoPi) phase -= juce::MathConstants<double>::twoPi;

    float body = std::sin((float)phase) * toneAmpEnv;
    toneAmpEnv *= toneDecayRate;

    // Noise layer
    float rawNoise = random.nextFloat() * 2.0f - 1.0f;
    float filteredNoise = noiseFilter.processSample(0, rawNoise) * noiseAmpEnv;
    noiseAmpEnv *= noiseDecayRate;

    if (toneAmpEnv < 0.0001f && noiseAmpEnv < 0.0001f)
    {
        active = false;
    }

    float mix = body * 0.6f + filteredNoise * 0.8f;

    // Diode soft clipper saturation
    float in = mix * (1.0f + driveVal * 2.0f);
    float diodeOut = std::tanh(in + 0.1f * in * in);

    return diodeOut * currentVelocity;
}

// ==================== CLAP VOICE ====================

ClapVoice::ClapVoice()
{
}

void ClapVoice::prepare(const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;
    bandpassFilter.prepare(spec);
    bandpassFilter.setType(juce::dsp::StateVariableTPTFilterType::bandpass);
    bandpassFilter.setCutoffFrequency(1200.0f);
    bandpassFilter.setResonance(1.8f);
    reset();
}

void ClapVoice::reset()
{
    active = false;
    sampleCounter = 0;
    mainTailEnv = 0.0f;
    for (int i = 0; i < 4; ++i)
    {
        clapTriggers[i] = 0;
        clapEnvelopes[i] = 0.0f;
    }
    bandpassFilter.reset();
}

void ClapVoice::trigger(float velocity, float spreadMs, float cutoffHz, float decayMs, float diodeDrive)
{
    currentVelocity = velocity;
    driveVal = diodeDrive;

    bandpassFilter.setCutoffFrequency(juce::jlimit(300.0f, 10000.0f, cutoffHz));

    // 4 micro-clap delays spread across 5ms to 25ms
    float spreadSec = juce::jlimit(0.005f, 0.025f, spreadMs * 0.001f);
    int spreadSamples = (int)(spreadSec * sampleRate);

    clapTriggers[0] = 0;
    clapTriggers[1] = (int)(spreadSamples * 0.33f);
    clapTriggers[2] = (int)(spreadSamples * 0.66f);
    clapTriggers[3] = spreadSamples;

    // Each micro clap has rapid 3ms burst decay
    microClapDecayRate = std::exp(-1.0f / (0.003f * (float)sampleRate));

    // Main tail decay envelope
    float tailSec = juce::jmax(0.02f, decayMs * 0.001f);
    mainTailDecayRate = std::exp(-1.0f / (tailSec * (float)sampleRate));

    sampleCounter = 0;
    for (int i = 0; i < 4; ++i)
        clapEnvelopes[i] = 0.0f;

    mainTailEnv = 0.0f;
    active = true;
}

float ClapVoice::processSample()
{
    if (!active) return 0.0f;

    // Check micro-clap triggers
    for (int i = 0; i < 4; ++i)
    {
        if (sampleCounter == clapTriggers[i])
        {
            clapEnvelopes[i] = 1.0f;
            if (i == 3) // Final clap trigger starts main tail decay
            {
                mainTailEnv = 1.0f;
            }
        }
    }

    float rawNoise = random.nextFloat() * 2.0f - 1.0f;

    // Sum micro-clap impulses + main tail envelope
    float totalEnv = 0.0f;
    for (int i = 0; i < 4; ++i)
    {
        totalEnv += clapEnvelopes[i];
        clapEnvelopes[i] *= microClapDecayRate;
    }

    totalEnv += mainTailEnv * 0.8f;
    mainTailEnv *= mainTailDecayRate;

    float clapSignal = rawNoise * totalEnv;
    float filteredClap = bandpassFilter.processSample(0, clapSignal);

    sampleCounter++;

    if (totalEnv < 0.0001f && sampleCounter > clapTriggers[3])
    {
        active = false;
    }

    // Diode soft clipping saturation
    float clipped = diodeSoftClip(filteredClap, driveVal);
    return clipped * currentVelocity;
}

#include "MasterBusDSP.h"

MasterBusDSP::MasterBusDSP()
{
}

void MasterBusDSP::prepare(const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;
    sideHpfFilter.prepare(spec);

    // Fast envelope follower (~1ms attack/decay) for transients
    fastCoeff = std::exp(-1.0f / (0.001f * (float)sampleRate));
    // Slow envelope follower (~50ms attack/decay) for sustain body
    slowCoeff = std::exp(-1.0f / (0.050f * (float)sampleRate));

    setMonoMaker(true, 120.0f);
    reset();
}

void MasterBusDSP::reset()
{
    fastEnv = 0.0f;
    slowEnv = 0.0f;
    sideHpfFilter.reset();
    clipperGainReductionDb.store(0.0f);
    outputPeakLevel.store(0.0f);
}

void MasterBusDSP::setTransientEnhancer(float attackBoostDb, float sustainControlDb)
{
    attackGain = juce::Decibels::decibelsToGain(attackBoostDb);
    sustainGain = juce::Decibels::decibelsToGain(sustainControlDb);
}

void MasterBusDSP::setMonoMaker(bool enabled, float cutoffHz)
{
    monoMakerEnabled = enabled;
    monoMakerCutoff = juce::jlimit(20.0f, 300.0f, cutoffHz);
    sideHpfFilter.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRate, monoMakerCutoff);
}

void MasterBusDSP::setSoftClipper(float driveDb, float ceilingDb, bool enabled)
{
    clipperEnabled = enabled;
    clipperDrive = juce::Decibels::decibelsToGain(driveDb);
    clipperCeiling = juce::Decibels::decibelsToGain(ceilingDb);
}

void MasterBusDSP::processBlock(juce::AudioBuffer<float>& buffer)
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    if (numChannels == 0 || numSamples == 0) return;

    float maxPeak = 0.0f;
    float maxGainReduction = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float left = buffer.getSample(0, i);
        float right = (numChannels > 1) ? buffer.getSample(1, i) : left;

        // -------------------------------------------------------------
        // 1. TRANSIENT ENHANCER (Attack Boost + Sustain Control)
        // -------------------------------------------------------------
        float inputAbs = 0.5f * (std::abs(left) + std::abs(right));

        // Fast peak envelope vs Slow RMS envelope
        fastEnv = inputAbs + fastCoeff * (fastEnv - inputAbs);
        slowEnv = inputAbs + slowCoeff * (slowEnv - inputAbs);

        float transientWeight = juce::jmax(0.0f, fastEnv - slowEnv);
        float sustainWeight = slowEnv;

        // Process combined gain modification
        float mod = 1.0f;
        if (inputAbs > 0.0001f)
        {
            mod = (transientWeight * attackGain + sustainWeight * sustainGain) / (transientWeight + sustainWeight + 0.0001f);
        }

        left *= mod;
        right *= mod;

        // -------------------------------------------------------------
        // 2. SMART MONO-MAKER (< 120 Hz Mid/Side HPF filter on Side channel)
        // -------------------------------------------------------------
        if (monoMakerEnabled && numChannels > 1)
        {
            float mid = 0.5f * (left + right);
            float side = 0.5f * (left - right);

            // Filter out side frequencies below 120Hz using high-pass filter
            float filteredSide = sideHpfFilter.processSample(side);

            // Reconstruct stereo channels (low frequencies under 120Hz are 100% mono Mid)
            left = mid + filteredSide;
            right = mid - filteredSide;
        }

        // -------------------------------------------------------------
        // 3. MASTER SOFT-CLIPPER (Asymmetric tanh saturation)
        // -------------------------------------------------------------
        if (clipperEnabled)
        {
            float unclippedLeft = left * clipperDrive;
            float unclippedRight = right * clipperDrive;

            float clippedLeft = asymmetricSoftClip(left, clipperDrive) * clipperCeiling;
            float clippedRight = asymmetricSoftClip(right, clipperDrive) * clipperCeiling;

            // Measure gain reduction
            float inputPeak = std::max(std::abs(unclippedLeft), std::abs(unclippedRight));
            float outputPeak = std::max(std::abs(clippedLeft), std::abs(clippedRight));

            if (inputPeak > outputPeak && inputPeak > 0.001f)
            {
                float grRatio = outputPeak / inputPeak;
                float grDb = juce::Decibels::gainToDecibels(grRatio); // negative value
                if (std::abs(grDb) > maxGainReduction)
                    maxGainReduction = std::abs(grDb);
            }

            left = clippedLeft;
            right = clippedRight;
        }

        maxPeak = std::max(maxPeak, std::max(std::abs(left), std::abs(right)));

        buffer.setSample(0, i, left);
        if (numChannels > 1)
            buffer.setSample(1, i, right);
    }

    clipperGainReductionDb.store(maxGainReduction);
    outputPeakLevel.store(maxPeak);
}

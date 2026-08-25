#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

class MasterBusDSP
{
public:
    MasterBusDSP();
    ~MasterBusDSP() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    void setTransientEnhancer(float attackBoostDb, float sustainControlDb);
    void setMonoMaker(bool enabled, float cutoffHz = 120.0f);
    void setSoftClipper(float driveDb, float ceilingDb, bool enabled = true);

    void processBlock(juce::AudioBuffer<float>& buffer);

    float getClipperGainReductionDb() const { return clipperGainReductionDb.load(); }
    float getOutputPeakLevel() const { return outputPeakLevel.load(); }

private:
    double sampleRate = 44100.0;

    // 1. Transient Enhancer State
    float attackGain = 1.0f;  // Linear multiplier
    float sustainGain = 1.0f; // Linear multiplier
    float fastEnv = 0.0f;
    float slowEnv = 0.0f;
    float fastCoeff = 0.0f;
    float slowCoeff = 0.0f;

    // 2. Smart Mono-Maker Mid/Side Crossover Filter
    bool monoMakerEnabled = true;
    float monoMakerCutoff = 120.0f;
    juce::dsp::IIR::Filter<float> sideHpfFilter;

    // 3. Master Soft-Clipper Parameters
    bool clipperEnabled = true;
    float clipperDrive = 1.0f;
    float clipperCeiling = 0.98f;
    std::atomic<float> clipperGainReductionDb { 0.0f };
    std::atomic<float> outputPeakLevel { 0.0f };

    // Asymmetric soft-clipper saturation formula
    static inline float asymmetricSoftClip(float sample, float drive)
    {
        float in = sample * drive;
        // Asymmetric polynomial transfer curve before tanh
        float poly = in + 0.15f * in * in - 0.05f * in * in * in;
        return std::tanh(poly);
    }
};

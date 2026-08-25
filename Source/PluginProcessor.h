#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "DSP/DrumEngine.h"
#include "DSP/KickVoice.h"
#include "DSP/SubBoomVoice.h"
#include "DSP/SnareClapVoice.h"
#include "DSP/HatPercVoice.h"
#include "DSP/RiserVoice.h"
#include "DSP/MasterBusDSP.h"
// New voices
#include "DSP/SubDropVoice.h"
#include "DSP/RimshotVoice.h"
#include "DSP/SnapVoice.h"
#include "DSP/CymbalVoice.h"
#include "DSP/CongaVoice.h"
#include "DSP/CowbellVoice.h"
#include "DSP/ShakerVoice.h"
#include "DSP/TambourineVoice.h"
#include "DSP/NoiseSweepVoice.h"

class DrumSynthesizerAudioProcessor  : public juce::AudioProcessor,
                                       public juce::AudioProcessorValueTreeState::Listener
{
public:
    DrumSynthesizerAudioProcessor();
    ~DrumSynthesizerAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void parameterChanged(const juce::String& parameterID, float newValue) override;

    // Trigger pad manually from GUI (velocity 0..1)
    void triggerPad(int slotIndex, float velocity);

    // Selected pad state for GUI waveform editor
    int getSelectedPadIndex() const { return selectedPadIndex.load(); }
    void setSelectedPadIndex(int index) { selectedPadIndex.store(juce::jlimit(0, (int)DrumEngine::NumSlots - 1, index)); }

    // Waveform visualization buffer for GUI (2048 samples per slot)
    static constexpr int WaveformSize = 2048;
    const juce::AudioBuffer<float>& getPadWaveformBuffer(int slotIndex) const
    {
        return padWaveformBuffers[(size_t)juce::jlimit(0, (int)DrumEngine::NumSlots - 1, slotIndex)];
    }

    // Master DSP meter readouts
    float getClipperGainReductionDb() const { return masterDSP.getClipperGainReductionDb(); }
    float getOutputPeakLevel() const { return masterDSP.getOutputPeakLevel(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateDSPParameters();

    // ======================================================
    // Bank A — KICKS (slots 0-7)
    // ======================================================
    KickVoice   kickDeepHouse;      // 0 Deep House Kick
    KickVoice   kickFestival;       // 1 Festival Kick
    KickVoice   kickElectro;        // 2 Electro Kick
    SubBoomVoice subBoom;           // 3 Sub Boom
    KickVoice   kickPop;            // 4 Pop Kick
    KickVoice   kickLayered;        // 5 Layered Kick (kick layer)
    SubBoomVoice kickLayeredSub;    // 5 Layered Kick (sub layer)
    SubDropVoice drop808;           // 6 808 Drop
    KickVoice   kickThump;          // 7 Thump Kick

    // ======================================================
    // Bank B — SNARES / CLAPS (slots 8-15)
    // ======================================================
    SnareVoice  snarePopVoice;      // 8  Pop Snare
    SnareVoice  snareFestivalVoice; // 9  Festival Snare
    RimshotVoice rimshotVoice;      // 10 Rimshot
    SnapVoice   snapVoice;          // 11 Electro Snap
    ClapVoice   multiClapVoice;     // 12 Multi-Clap
    ClapVoice   handClapVoice;      // 13 Hand Clap
    ClapVoice   houseClapVoice;     // 14 House Clap
    SnareVoice  snareRollFX;        // 15 Snare Roll FX

    // ======================================================
    // Bank C — HATS / CYMBALS (slots 16-23)
    // ======================================================
    HiHatVoice  closedHatTight;     // 16 Closed Hat Tight
    HiHatVoice  closedHatLoose;     // 17 Open-ish Hat (choked by 16)
    HiHatVoice  openHat;            // 18 Open Hat
    HiHatVoice  pedalHat;           // 19 Pedal Hat
    CymbalVoice crashCymbal;        // 20 Crash Cymbal
    CymbalVoice rideCymbal;         // 21 Ride Cymbal
    CongaVoice  congaHi;            // 22 Conga Hi
    CongaVoice  congaLo;            // 23 Conga Lo

    // ======================================================
    // Bank D — FX / PERCS (slots 24-31)
    // ======================================================
    CowbellVoice   cowbell;         // 24 Cowbell
    ShakerVoice    shaker;          // 25 Shaker
    TambourineVoice tambourine;     // 26 Tambourine
    PercTomVoice   tomHi;           // 27 Tom Hi
    PercTomVoice   tomLo;           // 28 Tom Lo
    NoiseSweepVoice sweepUp;        // 29 Sweep Up
    NoiseSweepVoice sweepDown;      // 30 Sweep Down
    RiserVoice     riserRoll;       // 31 Riser Roll

    // ======================================================
    // Bank E — DEMO TRACKS (slots 32-39)
    // ======================================================
    KickVoice    blowKick;          // 32 Blow Kick
    SnareVoice   blowSnare;         // 33 Blow Snare
    ClapVoice    blowClap;          // 34 Blow Clap
    HiHatVoice   blowHat;          // 35 Blow Hat
    KickVoice    zeddKick;          // 36 Zedd Kick
    SnareVoice   zeddSnare;         // 37 Zedd Snare
    SubDropVoice zeddImpact;        // 38 Zedd Impact
    NoiseSweepVoice zeddRiser;      // 39 Zedd Riser

    // Master DSP
    MasterBusDSP masterDSP;

    // Selected pad index for GUI editor view
    std::atomic<int> selectedPadIndex { 0 };

    // Waveform visualization capture buffers for 40 pads
    std::array<juce::AudioBuffer<float>, DrumEngine::NumSlots> padWaveformBuffers;
    std::array<int, DrumEngine::NumSlots> padBufferWritePos {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrumSynthesizerAudioProcessor)
};

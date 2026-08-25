#include "PluginProcessor.h"
#include "PluginEditor.h"

DrumSynthesizerAudioProcessor::DrumSynthesizerAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       apvts(*this, nullptr, "Parameters", createParameterLayout())
#endif
{
    for (size_t i = 0; i < DrumEngine::NumSlots; ++i)
    {
        padWaveformBuffers[i].setSize(1, WaveformSize);
        padWaveformBuffers[i].clear();
        padBufferWritePos[i] = 0;
    }
}

DrumSynthesizerAudioProcessor::~DrumSynthesizerAudioProcessor() {}

const juce::String DrumSynthesizerAudioProcessor::getName() const { return JucePlugin_Name; }
bool DrumSynthesizerAudioProcessor::acceptsMidi() const { return true; }
bool DrumSynthesizerAudioProcessor::producesMidi() const { return false; }
bool DrumSynthesizerAudioProcessor::isMidiEffect() const { return false; }
double DrumSynthesizerAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int DrumSynthesizerAudioProcessor::getNumPrograms() { return 1; }
int DrumSynthesizerAudioProcessor::getCurrentProgram() { return 0; }
void DrumSynthesizerAudioProcessor::setCurrentProgram(int i) { juce::ignoreUnused(i); }
const juce::String DrumSynthesizerAudioProcessor::getProgramName(int i) { juce::ignoreUnused(i); return {}; }
void DrumSynthesizerAudioProcessor::changeProgramName(int i, const juce::String& n) { juce::ignoreUnused(i, n); }

// ============================================================
// PARAMETER LAYOUT — All 40 voices
// ============================================================
juce::AudioProcessorValueTreeState::ParameterLayout DrumSynthesizerAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Master / Global
    juce::StringArray keys = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("master_key", 1), "Master Key", keys, 0));
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID("master_pitch", 1), "Master Pitch", -12, 12, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("master_volume", 1), "Master Volume", -60.0f, 6.0f, 0.0f));

    // Master DSP Chain
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("transient_attack", 1), "Transient Attack", -12.0f, 12.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("transient_sustain", 1), "Transient Sustain", -12.0f, 12.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("mono_maker_enabled", 1), "Mono Maker Enabled", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mono_maker_cutoff", 1), "Mono Maker Cutoff", 20.0f, 200.0f, 120.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("clipper_drive", 1), "Clipper Drive", 0.0f, 18.0f, 3.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("clipper_ceiling", 1), "Clipper Ceiling", -3.0f, 0.0f, -0.2f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("clipper_enabled", 1), "Clipper Enabled", true));

    // Per-Slot common params (level/mute/solo × 40)
    for (int i = 0; i < DrumEngine::NumSlots; ++i)
    {
        juce::String pfx = "slot_" + juce::String(i) + "_";
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(pfx + "level", 1), "Slot " + juce::String(i+1) + " Level", -60.0f, 6.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(pfx + "mute", 1), "Slot " + juce::String(i+1) + " Mute", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(pfx + "solo", 1), "Slot " + juce::String(i+1) + " Solo", false));
    }

    // ---- BANK A: KICKS ----
    // Slot 0 Deep House Kick
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("dk_sweep", 1),   "DK Sweep",    0.0f, 1.0f,   0.6f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("dk_sweep_ms", 1),"DK SweepMs",  5.0f, 200.0f, 50.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("dk_click", 1),   "DK Click",    0.0f, 1.0f,   0.25f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("dk_phase", 1),   "DK Phase",    0.0f, 360.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("dk_decay", 1),   "DK Decay",    50.0f,1500.0f,600.0f));
    // Slot 1 Festival Kick
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("fk_sweep", 1),   "FK Sweep",    0.0f, 1.0f,   0.85f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("fk_sweep_ms", 1),"FK SweepMs",  5.0f, 200.0f, 25.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("fk_click", 1),   "FK Click",    0.0f, 1.0f,   0.7f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("fk_phase", 1),   "FK Phase",    0.0f, 360.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("fk_decay", 1),   "FK Decay",    50.0f,1500.0f,380.0f));
    // Slot 2 Electro Kick
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ek_sweep", 1),   "EK Sweep",    0.0f, 1.0f,   0.95f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ek_sweep_ms", 1),"EK SweepMs",  5.0f, 200.0f, 12.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ek_click", 1),   "EK Click",    0.0f, 1.0f,   0.9f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ek_phase", 1),   "EK Phase",    0.0f, 360.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ek_decay", 1),   "EK Decay",    50.0f,1500.0f,200.0f));
    // Slot 3 Sub Boom
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("sub_pitch_hz", 1),"Sub Pitch",  30.0f, 90.0f,  45.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("sub_sweep", 1),  "Sub Sweep",   0.0f,  1.0f,   0.4f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("sub_drive", 1),  "Sub Drive",   0.0f,  1.0f,   0.3f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("sub_decay", 1),  "Sub Decay",   100.0f,3000.0f,800.0f));
    // Slot 4 Pop Kick
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("pk_sweep", 1),   "PK Sweep",    0.0f, 1.0f,   0.7f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("pk_sweep_ms", 1),"PK SweepMs",  5.0f, 200.0f, 20.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("pk_click", 1),   "PK Click",    0.0f, 1.0f,   0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("pk_decay", 1),   "PK Decay",    50.0f,1500.0f,280.0f));
    // Slot 5 Layered Kick
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("lk_sweep", 1),   "LK Sweep",    0.0f, 1.0f,   0.9f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("lk_click", 1),   "LK Click",    0.0f, 1.0f,   0.65f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("lk_decay", 1),   "LK Decay",    50.0f,1500.0f,400.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("lk_sub_decay", 1),"LK SubDec",  100.0f,3000.0f,900.0f));
    // Slot 6 808 Drop
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("d808_start", 1), "808 Start",   40.0f, 200.0f, 90.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("d808_end", 1),   "808 End",     20.0f, 80.0f,  38.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("d808_decay", 1), "808 Decay",   100.0f,3000.0f,1200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("d808_pitch_dec", 1),"808 PitDec",50.0f,600.0f,200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("d808_drive", 1), "808 Drive",   0.0f, 1.0f,   0.6f));
    // Slot 7 Thump Kick
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("tk_sweep", 1),   "TK Sweep",    0.0f, 1.0f,   0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("tk_click", 1),   "TK Click",    0.0f, 1.0f,   0.2f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("tk_decay", 1),   "TK Decay",    50.0f,1500.0f,500.0f));

    // ---- BANK B: SNARES / CLAPS ----
    // Slot 8 Pop Snare
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ps_pitch", 1),   "PS Pitch",    100.0f,350.0f,200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ps_noise_cut", 1),"PS NoiseCut",500.0f,12000.0f,4500.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ps_noise_dec", 1),"PS NoiseDec",20.0f,800.0f,160.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ps_tone_dec", 1),"PS ToneDec",  10.0f,400.0f,80.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ps_drive", 1),   "PS Drive",    0.0f, 1.0f,   0.35f));
    // Slot 9 Festival Snare
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("fs_pitch", 1),   "FS Pitch",    100.0f,350.0f,160.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("fs_noise_cut", 1),"FS NoiseCut",500.0f,12000.0f,2500.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("fs_noise_dec", 1),"FS NoiseDec",20.0f,800.0f,400.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("fs_tone_dec", 1),"FS ToneDec",  10.0f,400.0f,180.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("fs_drive", 1),   "FS Drive",    0.0f, 1.0f,   0.5f));
    // Slot 10 Rimshot
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("rim_pitch", 1),  "Rim Pitch",   400.0f,3000.0f,1200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("rim_decay", 1),  "Rim Decay",   5.0f,120.0f,28.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("rim_noise", 1),  "Rim Noise",   0.0f,1.0f,0.65f));
    // Slot 11 Electro Snap
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("snap_cut", 1),   "Snap Cutoff", 2000.0f,10000.0f,5500.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("snap_decay", 1), "Snap Decay",  5.0f,60.0f,18.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("snap_sharp", 1), "Snap Sharp",  0.0f,1.0f,0.7f));
    // Slot 12 Multi-Clap
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("mc_spread", 1),  "MC Spread",   5.0f,25.0f,14.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("mc_cutoff", 1),  "MC Cutoff",   400.0f,8000.0f,2000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("mc_decay", 1),   "MC Decay",    50.0f,1000.0f,300.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("mc_drive", 1),   "MC Drive",    0.0f,1.0f,0.55f));
    // Slot 13 Hand Clap
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("hc_spread", 1),  "HC Spread",   5.0f,25.0f,6.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("hc_cutoff", 1),  "HC Cutoff",   400.0f,8000.0f,1200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("hc_decay", 1),   "HC Decay",    50.0f,1000.0f,150.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("hc_drive", 1),   "HC Drive",    0.0f,1.0f,0.25f));
    // Slot 14 House Clap
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("hsc_spread", 1), "HSC Spread",  5.0f,25.0f,10.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("hsc_cutoff", 1), "HSC Cutoff",  400.0f,8000.0f,1600.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("hsc_decay", 1),  "HSC Decay",   50.0f,1000.0f,220.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("hsc_drive", 1),  "HSC Drive",   0.0f,1.0f,0.45f));
    // Slot 15 Snare Roll FX
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("srf_pitch", 1),  "SRF Pitch",   100.0f,350.0f,220.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("srf_noise_dec", 1),"SRF NDec",  20.0f,200.0f,60.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("srf_drive", 1),  "SRF Drive",   0.0f,1.0f,0.6f));

    // ---- BANK C: HATS / CYMBALS ----
    // Slot 16 Closed Hat Tight
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cht_pitch", 1),  "CHT Pitch",   0.5f,2.0f,1.1f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cht_cutoff", 1), "CHT Cutoff",  2000.0f,16000.0f,8000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cht_decay", 1),  "CHT Decay",   10.0f,300.0f,45.0f));
    // Slot 17 Open-ish Hat
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("chl_pitch", 1),  "CHL Pitch",   0.5f,2.0f,0.95f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("chl_cutoff", 1), "CHL Cutoff",  2000.0f,16000.0f,6500.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("chl_decay", 1),  "CHL Decay",   10.0f,300.0f,120.0f));
    // Slot 18 Open Hat
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("oh_pitch", 1),   "OH Pitch",    0.5f,2.0f,1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("oh_cutoff", 1),  "OH Cutoff",   2000.0f,16000.0f,6000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("oh_decay", 1),   "OH Decay",    100.0f,1500.0f,480.0f));
    // Slot 19 Pedal Hat
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ped_pitch", 1),  "PED Pitch",   0.5f,2.0f,0.85f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ped_cutoff", 1), "PED Cutoff",  2000.0f,16000.0f,7000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ped_decay", 1),  "PED Decay",   10.0f,120.0f,22.0f));
    // Slot 20 Crash Cymbal
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("crash_pitch", 1),"Crash Pitch", 0.5f,2.0f,1.3f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("crash_cut", 1),  "Crash Cut",   2000.0f,14000.0f,5000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("crash_decay", 1),"Crash Decay", 500.0f,4000.0f,1800.0f));
    // Slot 21 Ride Cymbal
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ride_pitch", 1), "Ride Pitch",  0.5f,2.0f,1.6f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ride_cut", 1),   "Ride Cut",    3000.0f,16000.0f,8000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("ride_decay", 1), "Ride Decay",  200.0f,2000.0f,700.0f));
    // Slot 22 Conga Hi
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cgh_pitch", 1),  "CGH Pitch",   150.0f,600.0f,380.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cgh_sweep", 1),  "CGH Sweep",   0.0f,1.0f,0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cgh_decay", 1),  "CGH Decay",   30.0f,800.0f,160.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cgh_slap", 1),   "CGH Slap",    0.0f,1.0f,0.6f));
    // Slot 23 Conga Lo
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cgl_pitch", 1),  "CGL Pitch",   80.0f,300.0f,160.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cgl_sweep", 1),  "CGL Sweep",   0.0f,1.0f,0.4f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cgl_decay", 1),  "CGL Decay",   30.0f,800.0f,260.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cgl_slap", 1),   "CGL Slap",    0.0f,1.0f,0.4f));

    // ---- BANK D: FX / PERCS ----
    // Slot 24 Cowbell
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cow_pitch", 1),  "Cow Pitch",   300.0f,900.0f,540.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cow_detune", 1), "Cow Detune",  1.0f,15.0f,5.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("cow_decay", 1),  "Cow Decay",   50.0f,800.0f,280.0f));
    // Slot 25 Shaker
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("shk_cut", 1),    "Shk Cutoff",  3000.0f,12000.0f,7000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("shk_decay", 1),  "Shk Decay",   5.0f,60.0f,18.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("shk_bright", 1), "Shk Bright",  0.0f,1.0f,0.5f));
    // Slot 26 Tambourine
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("tam_cut", 1),    "Tam Cutoff",  2000.0f,10000.0f,5000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("tam_decay", 1),  "Tam Decay",   15.0f,120.0f,45.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("tam_ring", 1),   "Tam Ring Hz", 2000.0f,8000.0f,4500.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("tam_ring_dec", 1),"Tam RingDec",10.0f,80.0f,30.0f));
    // Slot 27 Tom Hi
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("thi_pitch", 1),  "Tom Hi Pitch",150.0f,800.0f,350.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("thi_sweep", 1),  "Tom Hi Sweep",0.0f,1.0f,0.55f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("thi_decay", 1),  "Tom Hi Decay",30.0f,600.0f,200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("thi_color", 1),  "Tom Hi Color",0.0f,1.0f,0.4f));
    // Slot 28 Tom Lo
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("tlo_pitch", 1),  "Tom Lo Pitch",60.0f,300.0f,120.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("tlo_sweep", 1),  "Tom Lo Sweep",0.0f,1.0f,0.6f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("tlo_decay", 1),  "Tom Lo Decay",50.0f,1000.0f,350.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("tlo_color", 1),  "Tom Lo Color",0.0f,1.0f,0.3f));
    // Slot 29 Sweep Up
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("swu_start", 1),  "SwpU Start",  80.0f,1000.0f,200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("swu_end", 1),    "SwpU End",    2000.0f,18000.0f,10000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("swu_dur", 1),    "SwpU Dur",    200.0f,4000.0f,1500.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("swu_bw", 1),     "SwpU BW",     0.3f,3.0f,1.5f));
    // Slot 30 Sweep Down
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("swd_start", 1),  "SwpD Start",  80.0f,1000.0f,200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("swd_end", 1),    "SwpD End",    2000.0f,18000.0f,10000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("swd_dur", 1),    "SwpD Dur",    200.0f,4000.0f,1200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("swd_bw", 1),     "SwpD BW",     0.3f,3.0f,2.0f));
    // Slot 31 Riser Roll
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("riser_sweep", 1),"Riser Sweep", 0.0f,1.0f,0.8f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("riser_dur", 1),  "Riser Dur",   200.0f,4000.0f,1500.0f));

    // ---- BANK E: DEMO TRACKS ----
    // Slot 32 Blow Kick — sharp electro, matching Kesha Blow energy
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bk_sweep", 1),   "BK Sweep",    0.0f,1.0f,0.92f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bk_sweep_ms", 1),"BK SweepMs",  5.0f,200.0f,15.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bk_click", 1),   "BK Click",    0.0f,1.0f,0.8f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bk_decay", 1),   "BK Decay",    50.0f,1500.0f,320.0f));
    // Slot 33 Blow Snare
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bsn_pitch", 1),  "BSn Pitch",   100.0f,350.0f,210.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bsn_noise_dec", 1),"BSn NDec",  20.0f,800.0f,180.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bsn_drive", 1),  "BSn Drive",   0.0f,1.0f,0.45f));
    // Slot 34 Blow Clap
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bcp_spread", 1), "BCp Spread",  5.0f,25.0f,18.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bcp_decay", 1),  "BCp Decay",   50.0f,1000.0f,280.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bcp_drive", 1),  "BCp Drive",   0.0f,1.0f,0.65f));
    // Slot 35 Blow Hat
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bht_pitch", 1),  "BHt Pitch",   0.5f,2.0f,1.2f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bht_cutoff", 1), "BHt Cutoff",  2000.0f,16000.0f,9000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("bht_decay", 1),  "BHt Decay",   10.0f,200.0f,50.0f));
    // Slot 36 Zedd Kick — massive festival kick
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zk_sweep", 1),   "ZK Sweep",    0.0f,1.0f,0.88f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zk_sweep_ms", 1),"ZK SweepMs",  5.0f,200.0f,30.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zk_click", 1),   "ZK Click",    0.0f,1.0f,0.75f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zk_decay", 1),   "ZK Decay",    50.0f,1500.0f,420.0f));
    // Slot 37 Zedd Snare — wide stadium snare
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zsn_pitch", 1),  "ZSn Pitch",   100.0f,350.0f,155.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zsn_noise_dec", 1),"ZSn NDec",  20.0f,800.0f,450.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zsn_drive", 1),  "ZSn Drive",   0.0f,1.0f,0.55f));
    // Slot 38 Zedd Impact — 808-style drop impact
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zimp_start", 1), "ZImp Start",  60.0f,200.0f,110.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zimp_end", 1),   "ZImp End",    20.0f,80.0f,30.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zimp_decay", 1), "ZImp Decay",  200.0f,3000.0f,1500.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zimp_drive", 1), "ZImp Drive",  0.0f,1.0f,0.7f));
    // Slot 39 Zedd Riser — tension sweep up
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zris_dur", 1),   "ZRis Dur",    500.0f,8000.0f,3000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("zris_bw", 1),    "ZRis BW",     0.3f,3.0f,1.2f));

    return { params.begin(), params.end() };
}

// ============================================================
// PREPARE
// ============================================================
void DrumSynthesizerAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32)samplesPerBlock;
    spec.numChannels = (juce::uint32)getTotalNumOutputChannels();

    // Bank A
    kickDeepHouse.prepare(spec);
    kickFestival.prepare(spec);
    kickElectro.prepare(spec);
    subBoom.prepare(spec);
    kickPop.prepare(spec);
    kickLayered.prepare(spec);
    kickLayeredSub.prepare(spec);
    drop808.prepare(spec);
    kickThump.prepare(spec);
    // Bank B
    snarePopVoice.prepare(spec);
    snareFestivalVoice.prepare(spec);
    rimshotVoice.prepare(spec);
    snapVoice.prepare(spec);
    multiClapVoice.prepare(spec);
    handClapVoice.prepare(spec);
    houseClapVoice.prepare(spec);
    snareRollFX.prepare(spec);
    // Bank C
    closedHatTight.prepare(spec);
    closedHatLoose.prepare(spec);
    openHat.prepare(spec);
    pedalHat.prepare(spec);
    crashCymbal.prepare(spec);
    rideCymbal.prepare(spec);
    congaHi.prepare(spec);
    congaLo.prepare(spec);
    // Bank D
    cowbell.prepare(spec);
    shaker.prepare(spec);
    tambourine.prepare(spec);
    tomHi.prepare(spec);
    tomLo.prepare(spec);
    sweepUp.prepare(spec);
    sweepDown.prepare(spec);
    riserRoll.prepare(spec);
    // Bank E
    blowKick.prepare(spec);
    blowSnare.prepare(spec);
    blowClap.prepare(spec);
    blowHat.prepare(spec);
    zeddKick.prepare(spec);
    zeddSnare.prepare(spec);
    zeddImpact.prepare(spec);
    zeddRiser.prepare(spec);

    masterDSP.prepare(spec);

    for (size_t i = 0; i < DrumEngine::NumSlots; ++i)
    {
        padWaveformBuffers[i].clear();
        padBufferWritePos[i] = 0;
    }
}

void DrumSynthesizerAudioProcessor::releaseResources() {}

bool DrumSynthesizerAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

void DrumSynthesizerAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    juce::ignoreUnused(parameterID, newValue);
}

void DrumSynthesizerAudioProcessor::updateDSPParameters()
{
    float att = apvts.getRawParameterValue("transient_attack")->load();
    float sus = apvts.getRawParameterValue("transient_sustain")->load();
    masterDSP.setTransientEnhancer(att, sus);

    bool monoEnable = apvts.getRawParameterValue("mono_maker_enabled")->load() > 0.5f;
    float monoCutoff = apvts.getRawParameterValue("mono_maker_cutoff")->load();
    masterDSP.setMonoMaker(monoEnable, monoCutoff);

    bool clipEnable = apvts.getRawParameterValue("clipper_enabled")->load() > 0.5f;
    float clipDrive = apvts.getRawParameterValue("clipper_drive")->load();
    float clipCeiling = apvts.getRawParameterValue("clipper_ceiling")->load();
    masterDSP.setSoftClipper(clipDrive, clipCeiling, clipEnable);
}

// ============================================================
// TRIGGER PAD — All 40 cases
// ============================================================
void DrumSynthesizerAudioProcessor::triggerPad(int slotIndex, float velocity)
{
    int keyChoice = (int)apvts.getRawParameterValue("master_key")->load();
    int semitoneTranspose = (int)apvts.getRawParameterValue("master_pitch")->load();

    auto P = [&](const char* id) { return apvts.getRawParameterValue(id)->load(); };

    switch (slotIndex)
    {
    // ---- Bank A: KICKS ----
    case DrumEngine::Slot_DeepHouseKick:
        kickDeepHouse.trigger(velocity, keyChoice, semitoneTranspose, 0.0f, P("dk_sweep"), P("dk_sweep_ms"), P("dk_click"), P("dk_decay"));
        break;
    case DrumEngine::Slot_FestivalKick:
        kickFestival.trigger(velocity, keyChoice, semitoneTranspose, 0.0f, P("fk_sweep"), P("fk_sweep_ms"), P("fk_click"), P("fk_decay"));
        break;
    case DrumEngine::Slot_ElectroKick:
        kickElectro.trigger(velocity, keyChoice, semitoneTranspose, 0.0f, P("ek_sweep"), P("ek_sweep_ms"), P("ek_click"), P("ek_decay"));
        break;
    case DrumEngine::Slot_SubBoom:
        subBoom.trigger(velocity, P("sub_pitch_hz"), P("sub_sweep"), P("sub_drive"), P("sub_decay"));
        break;
    case DrumEngine::Slot_PopKick:
        kickPop.trigger(velocity, keyChoice, semitoneTranspose, 0.0f, P("pk_sweep"), P("pk_sweep_ms"), P("pk_click"), P("pk_decay"));
        break;
    case DrumEngine::Slot_LayeredKick:
        kickLayered.trigger(velocity, keyChoice, semitoneTranspose, 0.0f, P("lk_sweep"), 20.0f, P("lk_click"), P("lk_decay"));
        kickLayeredSub.trigger(velocity * 0.7f, 50.0f, 0.3f, 0.4f, P("lk_sub_decay"));
        break;
    case DrumEngine::Slot_808Drop:
        drop808.trigger(velocity, P("d808_start"), P("d808_end"), P("d808_decay"), P("d808_pitch_dec"), P("d808_drive"));
        break;
    case DrumEngine::Slot_ThumpKick:
        kickThump.trigger(velocity, keyChoice, semitoneTranspose, 0.0f, P("tk_sweep"), 40.0f, P("tk_click"), P("tk_decay"));
        break;

    // ---- Bank B: SNARES / CLAPS ----
    case DrumEngine::Slot_PopSnare:
        snarePopVoice.trigger(velocity, P("ps_pitch"), P("ps_noise_cut"), P("ps_noise_dec"), P("ps_tone_dec"), P("ps_drive"));
        break;
    case DrumEngine::Slot_FestivalSnare:
        snareFestivalVoice.trigger(velocity, P("fs_pitch"), P("fs_noise_cut"), P("fs_noise_dec"), P("fs_tone_dec"), P("fs_drive"));
        break;
    case DrumEngine::Slot_Rimshot:
        rimshotVoice.trigger(velocity, P("rim_pitch"), P("rim_decay"), P("rim_noise"));
        break;
    case DrumEngine::Slot_ElectroSnap:
        snapVoice.trigger(velocity, P("snap_cut"), P("snap_decay"), P("snap_sharp"));
        break;
    case DrumEngine::Slot_MultiClap:
        multiClapVoice.trigger(velocity, P("mc_spread"), P("mc_cutoff"), P("mc_decay"), P("mc_drive"));
        break;
    case DrumEngine::Slot_HandClap:
        handClapVoice.trigger(velocity, P("hc_spread"), P("hc_cutoff"), P("hc_decay"), P("hc_drive"));
        break;
    case DrumEngine::Slot_HouseClap:
        houseClapVoice.trigger(velocity, P("hsc_spread"), P("hsc_cutoff"), P("hsc_decay"), P("hsc_drive"));
        break;
    case DrumEngine::Slot_SnareRollFX:
        snareRollFX.trigger(velocity, P("srf_pitch"), P("srf_pitch") * 10.0f, P("srf_noise_dec") * 2.0f, P("srf_noise_dec"), P("srf_drive"));
        break;

    // ---- Bank C: HATS / CYMBALS ----
    case DrumEngine::Slot_ClosedHatTight:
        closedHatLoose.choke();
        openHat.choke();
        closedHatTight.trigger(velocity, P("cht_pitch"), P("cht_cutoff"), P("cht_decay"), false);
        break;
    case DrumEngine::Slot_ClosedHatLoose:
        openHat.choke();
        closedHatLoose.trigger(velocity, P("chl_pitch"), P("chl_cutoff"), P("chl_decay"), false);
        break;
    case DrumEngine::Slot_OpenHat:
        openHat.trigger(velocity, P("oh_pitch"), P("oh_cutoff"), P("oh_decay"), true);
        break;
    case DrumEngine::Slot_PedalHat:
        pedalHat.trigger(velocity, P("ped_pitch"), P("ped_cutoff"), P("ped_decay"), false);
        break;
    case DrumEngine::Slot_CrashCymbal:
        crashCymbal.trigger(velocity, P("crash_pitch"), P("crash_cut"), P("crash_decay"), false);
        break;
    case DrumEngine::Slot_RideCymbal:
        rideCymbal.trigger(velocity, P("ride_pitch"), P("ride_cut"), P("ride_decay"), true);
        break;
    case DrumEngine::Slot_CongaHi:
        congaHi.trigger(velocity, P("cgh_pitch"), P("cgh_sweep"), P("cgh_decay"), P("cgh_slap"));
        break;
    case DrumEngine::Slot_CongaLo:
        congaLo.trigger(velocity, P("cgl_pitch"), P("cgl_sweep"), P("cgl_decay"), P("cgl_slap"));
        break;

    // ---- Bank D: FX / PERCS ----
    case DrumEngine::Slot_Cowbell:
        cowbell.trigger(velocity, P("cow_pitch"), P("cow_detune"), P("cow_decay"));
        break;
    case DrumEngine::Slot_Shaker:
        shaker.trigger(velocity, P("shk_cut"), P("shk_decay"), P("shk_bright"));
        break;
    case DrumEngine::Slot_Tambourine:
        tambourine.trigger(velocity, P("tam_cut"), P("tam_decay"), P("tam_ring"), P("tam_ring_dec"));
        break;
    case DrumEngine::Slot_TomHi:
        tomHi.trigger(velocity, P("thi_pitch"), P("thi_sweep"), P("thi_decay"), P("thi_color"));
        break;
    case DrumEngine::Slot_TomLo:
        tomLo.trigger(velocity, P("tlo_pitch"), P("tlo_sweep"), P("tlo_decay"), P("tlo_color"));
        break;
    case DrumEngine::Slot_SweepUp:
        sweepUp.trigger(velocity, P("swu_start"), P("swu_end"), P("swu_dur"), true, P("swu_bw"));
        break;
    case DrumEngine::Slot_SweepDown:
        sweepDown.trigger(velocity, P("swd_start"), P("swd_end"), P("swd_dur"), false, P("swd_bw"));
        break;
    case DrumEngine::Slot_RiserRoll:
        riserRoll.trigger(velocity, P("riser_sweep"), P("riser_dur"), 120.0);
        break;

    // ---- Bank E: DEMO TRACKS ----
    case DrumEngine::Slot_BlowKick:
        blowKick.trigger(velocity, keyChoice, semitoneTranspose, 0.0f, P("bk_sweep"), P("bk_sweep_ms"), P("bk_click"), P("bk_decay"));
        break;
    case DrumEngine::Slot_BlowSnare:
        blowSnare.trigger(velocity, P("bsn_pitch"), 4000.0f, P("bsn_noise_dec"), 80.0f, P("bsn_drive"));
        break;
    case DrumEngine::Slot_BlowClap:
        blowClap.trigger(velocity, P("bcp_spread"), 2000.0f, P("bcp_decay"), P("bcp_drive"));
        break;
    case DrumEngine::Slot_BlowHat:
        blowHat.trigger(velocity, P("bht_pitch"), P("bht_cutoff"), P("bht_decay"), false);
        break;
    case DrumEngine::Slot_ZeddKick:
        zeddKick.trigger(velocity, keyChoice, semitoneTranspose, 0.0f, P("zk_sweep"), P("zk_sweep_ms"), P("zk_click"), P("zk_decay"));
        break;
    case DrumEngine::Slot_ZeddSnare:
        zeddSnare.trigger(velocity, P("zsn_pitch"), 2800.0f, P("zsn_noise_dec"), 160.0f, P("zsn_drive"));
        break;
    case DrumEngine::Slot_ZeddImpact:
        zeddImpact.trigger(velocity, P("zimp_start"), P("zimp_end"), P("zimp_decay"), 200.0f, P("zimp_drive"));
        break;
    case DrumEngine::Slot_ZeddRiser:
        zeddRiser.trigger(velocity, 150.0f, 12000.0f, P("zris_dur"), true, P("zris_bw"));
        break;

    default: break;
    }

    // Reset capture buffer write index on new trigger for clean visual
    padBufferWritePos[(size_t)slotIndex] = 0;
}

// ============================================================
// PROCESS BLOCK
// ============================================================
void DrumSynthesizerAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, numSamples);

    // 1. Process MIDI
    for (const auto metadata : midiMessages)
    {
        auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            int noteNumber = msg.getNoteNumber();
            float velocity = msg.getFloatVelocity();
            // 40 consecutive notes starting from MIDI 36 (C1)
            int slot = noteNumber - DrumEngine::MidiBase;
            if (slot >= 0 && slot < DrumEngine::NumSlots)
                triggerPad(slot, velocity);
        }
    }

    updateDSPParameters();

    // 2. Mute/Solo state
    bool anySolo = false;
    std::array<bool,  DrumEngine::NumSlots> slotMuted  {};
    std::array<bool,  DrumEngine::NumSlots> slotSoloed {};
    std::array<float, DrumEngine::NumSlots> slotGains  {};

    for (int i = 0; i < DrumEngine::NumSlots; ++i)
    {
        juce::String pfx = "slot_" + juce::String(i) + "_";
        slotMuted[(size_t)i]  = apvts.getRawParameterValue(pfx + "mute")->load() > 0.5f;
        slotSoloed[(size_t)i] = apvts.getRawParameterValue(pfx + "solo")->load() > 0.5f;
        float db = apvts.getRawParameterValue(pfx + "level")->load();
        slotGains[(size_t)i]  = juce::Decibels::decibelsToGain(db);
        if (slotSoloed[(size_t)i]) anySolo = true;
    }

    std::array<float, DrumEngine::NumSlots> voiceSamples {};

    float masterVolDb = apvts.getRawParameterValue("master_volume")->load();
    float masterGain  = juce::Decibels::decibelsToGain(masterVolDb);

    // 3. Render voice sample by sample
    for (int s = 0; s < numSamples; ++s)
    {
        // Bank A
        voiceSamples[0]  = kickDeepHouse.processSample();
        voiceSamples[1]  = kickFestival.processSample();
        voiceSamples[2]  = kickElectro.processSample();
        voiceSamples[3]  = subBoom.processSample();
        voiceSamples[4]  = kickPop.processSample();
        voiceSamples[5]  = kickLayered.processSample() + kickLayeredSub.processSample();
        voiceSamples[6]  = drop808.processSample();
        voiceSamples[7]  = kickThump.processSample();
        // Bank B
        voiceSamples[8]  = snarePopVoice.processSample();
        voiceSamples[9]  = snareFestivalVoice.processSample();
        voiceSamples[10] = rimshotVoice.processSample();
        voiceSamples[11] = snapVoice.processSample();
        voiceSamples[12] = multiClapVoice.processSample();
        voiceSamples[13] = handClapVoice.processSample();
        voiceSamples[14] = houseClapVoice.processSample();
        voiceSamples[15] = snareRollFX.processSample();
        // Bank C
        voiceSamples[16] = closedHatTight.processSample();
        voiceSamples[17] = closedHatLoose.processSample();
        voiceSamples[18] = openHat.processSample();
        voiceSamples[19] = pedalHat.processSample();
        voiceSamples[20] = crashCymbal.processSample();
        voiceSamples[21] = rideCymbal.processSample();
        voiceSamples[22] = congaHi.processSample();
        voiceSamples[23] = congaLo.processSample();
        // Bank D
        voiceSamples[24] = cowbell.processSample();
        voiceSamples[25] = shaker.processSample();
        voiceSamples[26] = tambourine.processSample();
        voiceSamples[27] = tomHi.processSample();
        voiceSamples[28] = tomLo.processSample();
        voiceSamples[29] = sweepUp.processSample();
        voiceSamples[30] = sweepDown.processSample();
        voiceSamples[31] = riserRoll.processSample();
        // Bank E
        voiceSamples[32] = blowKick.processSample();
        voiceSamples[33] = blowSnare.processSample();
        voiceSamples[34] = blowClap.processSample();
        voiceSamples[35] = blowHat.processSample();
        voiceSamples[36] = zeddKick.processSample();
        voiceSamples[37] = zeddSnare.processSample();
        voiceSamples[38] = zeddImpact.processSample();
        voiceSamples[39] = zeddRiser.processSample();

        float mixLeft = 0.0f, mixRight = 0.0f;

        for (int i = 0; i < DrumEngine::NumSlots; ++i)
        {
            bool isAudible = true;
            if (slotMuted[(size_t)i]) isAudible = false;
            if (anySolo && !slotSoloed[(size_t)i]) isAudible = false;

            float vSample = voiceSamples[(size_t)i] * slotGains[(size_t)i];

            // Fill waveform buffer for GUI
            int wPos = padBufferWritePos[(size_t)i];
            if (wPos < WaveformSize)
            {
                padWaveformBuffers[(size_t)i].setSample(0, wPos, vSample);
                padBufferWritePos[(size_t)i] = wPos + 1;
            }

            if (isAudible)
            {
                mixLeft  += vSample;
                mixRight += vSample;
            }
        }

        buffer.setSample(0, s, mixLeft * masterGain);
        if (totalNumOutputChannels > 1)
            buffer.setSample(1, s, mixRight * masterGain);
    }

    // 4. Master Bus DSP
    masterDSP.processBlock(buffer);
}

bool DrumSynthesizerAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* DrumSynthesizerAudioProcessor::createEditor()
{
    return new DrumSynthesizerAudioProcessorEditor(*this);
}

void DrumSynthesizerAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void DrumSynthesizerAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DrumSynthesizerAudioProcessor();
}

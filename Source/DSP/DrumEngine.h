#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>

namespace DrumEngine
{

// ============================================================
// 40 Drum Slots — 5 Banks of 8
// Bank A (0-7):   KICKS          — MIDI 36-43  (C1-G1)
// Bank B (8-15):  SNARES/CLAPS   — MIDI 44-51  (G#1-D#2)
// Bank C (16-23): HATS/CYMBALS   — MIDI 52-59  (E2-B2)
// Bank D (24-31): FX/PERCS       — MIDI 60-67  (C3-G3)
// Bank E (32-39): DEMO TRACKS    — MIDI 68-75  (G#3-D#4)
// ============================================================

static constexpr int NumSlots = 40;
static constexpr int NumBanks = 5;
static constexpr int SlotsPerBank = 8;
static constexpr int MidiBase = 36; // C1

enum SlotIndex
{
    // Bank A — KICKS
    Slot_DeepHouseKick   = 0,
    Slot_FestivalKick    = 1,
    Slot_ElectroKick     = 2,
    Slot_SubBoom         = 3,
    Slot_PopKick         = 4,
    Slot_LayeredKick     = 5,
    Slot_808Drop         = 6,
    Slot_ThumpKick       = 7,

    // Bank B — SNARES / CLAPS
    Slot_PopSnare        = 8,
    Slot_FestivalSnare   = 9,
    Slot_Rimshot         = 10,
    Slot_ElectroSnap     = 11,
    Slot_MultiClap       = 12,
    Slot_HandClap        = 13,
    Slot_HouseClap       = 14,
    Slot_SnareRollFX     = 15,

    // Bank C — HATS / CYMBALS
    Slot_ClosedHatTight  = 16,
    Slot_ClosedHatLoose  = 17,
    Slot_OpenHat         = 18,
    Slot_PedalHat        = 19,
    Slot_CrashCymbal     = 20,
    Slot_RideCymbal      = 21,
    Slot_CongaHi         = 22,
    Slot_CongaLo         = 23,

    // Bank D — FX / PERCS
    Slot_Cowbell         = 24,
    Slot_Shaker          = 25,
    Slot_Tambourine      = 26,
    Slot_TomHi           = 27,
    Slot_TomLo           = 28,
    Slot_SweepUp         = 29,
    Slot_SweepDown       = 30,
    Slot_RiserRoll       = 31,

    // Bank E — DEMO TRACKS (matched to Synth VST 1 presets)
    Slot_BlowKick        = 32,  // Matches "Blow (Glitter Squelch Lead)" — sharp electro kick
    Slot_BlowSnare       = 33,  // Matches "Blow - Pumping Anthem Chords" — bright pop snare
    Slot_BlowClap        = 34,  // Matches "Blow - Staccato Party Pluck" — glittery crowd clap
    Slot_BlowHat         = 35,  // Matches "Blow - Screaming Laser Lead" — driving 16th hat
    Slot_ZeddKick        = 36,  // Matches "Beautiful Now - Euphoric Drop Chords" — massive festival kick
    Slot_ZeddSnare       = 37,  // Matches "Beautiful Now - Soaring Festival Lead" — stadium snare
    Slot_ZeddImpact      = 38,  // Matches "Beautiful Now - White Noise Tension Sweep" — drop impact
    Slot_ZeddRiser       = 39,  // Matches "Beautiful Now - Stadium Punch Kick" — tension sweep riser
};

static constexpr int BankStart[NumBanks] = { 0, 8, 16, 24, 32 };
static const char* BankNames[NumBanks] = { "KICKS", "SNARES", "HATS", "FX / PERCS", "DEMO TRACKS" };

inline int getSlotBank(int index)
{
    if (index < 8)  return 0;
    if (index < 16) return 1;
    if (index < 24) return 2;
    if (index < 32) return 3;
    return 4;
}

inline const char* getSlotName(int index)
{
    static const char* names[NumSlots] = {
        // Bank A
        "Deep House Kick", "Festival Kick",  "Electro Kick",  "Sub Boom",
        "Pop Kick",        "Layered Kick",   "808 Drop",      "Thump Kick",
        // Bank B
        "Pop Snare",       "Festival Snare", "Rimshot",       "Electro Snap",
        "Multi-Clap",      "Hand Clap",      "House Clap",    "Snare Roll FX",
        // Bank C
        "Closed Hat",      "Open-ish Hat",   "Open Hat",      "Pedal Hat",
        "Crash Cymbal",    "Ride Cymbal",    "Conga Hi",      "Conga Lo",
        // Bank D
        "Cowbell",         "Shaker",         "Tambourine",    "Tom Hi",
        "Tom Lo",          "Sweep Up",       "Sweep Down",    "Riser Roll",
        // Bank E
        "Blow Kick",       "Blow Snare",     "Blow Clap",     "Blow Hat",
        "Zedd Kick",       "Zedd Snare",     "Zedd Impact",   "Zedd Riser",
    };
    if (index >= 0 && index < NumSlots) return names[index];
    return "Unknown";
}

inline const char* getBankName(int bank)
{
    if (bank >= 0 && bank < NumBanks) return BankNames[bank];
    return "Unknown";
}

// Convert note index 0..11 (C to B) at octave 1 to frequency Hz
inline float noteIndexToFreq(int noteIndex, int semitoneOffset = 0)
{
    int midiNote = 24 + noteIndex + semitoneOffset;
    return 440.0f * std::pow(2.0f, (midiNote - 69) / 12.0f);
}

inline float midiNoteToFreq(int midiNote)
{
    return 440.0f * std::pow(2.0f, (midiNote - 69) / 12.0f);
}

struct PlayheadInfo
{
    bool isPlaying = false;
    double bpm = 120.0;
    double ppqPosition = 0.0;
    int timeSigNumerator = 4;
    int timeSigDenominator = 4;
};

} // namespace DrumEngine

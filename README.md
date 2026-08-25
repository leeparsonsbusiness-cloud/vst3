# Drum Synthesizer VST3 & Standalone (Beach Festival Edition)

A high-performance 64-bit VST3 and Standalone drum synthesizer built in C++20 with JUCE 8 and CMake. Designed for electro-pop, festival progressive house, and beach party anthems inspired by Kesha, Zedd, Kevin Rudolf, Flo Rida, and Capital Cities.

## 🥁 Features & Architecture

### 40 Drum Voices in 5 Categorized Banks
- **Bank A — KICKS (8 sounds, MIDI 36–43 / C1–G1)**
  - `Deep House Kick`: Long sub tail, smooth click for 4-on-the-floor grooves
  - `Festival Kick`: Punchy mid-forward transient, fast sweep, heavy click (Zedd-style)
  - `Electro Kick`: Tight, sharp, clicky electro punch
  - `Sub Boom`: Massive sub sine with warm tanh saturation drive
  - `Pop Kick`: Short, punchy pop hit (Kesha "TiK ToK")
  - `Layered Kick`: Dual-engine kick with punch top + deep sub layer
  - `808 Drop`: Resonant exponential pitch-falling sub drop
  - `Thump Kick`: Warm, lo-fi round thumper
- **Bank B — SNARES & CLAPS (8 sounds, MIDI 44–51 / G#1–D#2)**
  - `Pop Snare`, `Festival Snare`, `Tight Rimshot`, `Electro Snap`, `Multi-Clap` (4 micro-burst delays), `Hand Clap`, `House Clap`, `Snare Roll FX`
- **Bank C — HATS & CYMBALS (8 sounds, MIDI 52–59 / E2–B2)**
  - `Closed Hat (Tight)`, `Closed Hat (Loose)`, `Open Hat` (with choke group), `Pedal Hat`, `Crash Cymbal`, `Ride Cymbal`, `Conga Hi`, `Conga Lo`
- **Bank D — FX & PERCUSSION (8 sounds, MIDI 60–67 / C3–G3)**
  - `Cowbell` (dual detuned square), `Shaker` (16th-note bright noise), `Tambourine` (noise + ring), `Tom Hi`, `Tom Lo`, `Sweep Up`, `Sweep Down`, `Riser Roll` (tempo-synced roll)
- **Bank E — DEMO TRACKS (8 sounds, MIDI 68–75 / G#3–D#4)**
  - Perfectly matched to the presets from **Synth VST 1**:
    - `Blow Kick`, `Blow Snare`, `Blow Clap`, `Blow Hat` (Kesha "Blow" drop suite)
    - `Zedd Kick`, `Zedd Snare`, `Zedd Impact`, `Zedd Riser` ("Beautiful Now" festival suite)

### Master Bus DSP
- **Transient Enhancer**: Fast & slow envelope followers for attack boost & sustain shaping
- **Smart Mono-Maker (<120 Hz)**: Mid/Side filtering collapses sub frequencies to mono while preserving stereo high-end width
- **Master Soft-Clipper**: Asymmetric `tanh()` saturation with real-time Gain Reduction meter readout

## 🚀 Building & Installation

```bash
# Configure and build Release
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j4

# Install to system VST3 directory (macOS)
mkdir -p ~/Library/Audio/Plug-Ins/VST3
cp -R "build/DrumSynthesizer_artefacts/Release/VST3/Drum Synthesizer.vst3" ~/Library/Audio/Plug-Ins/VST3/
```

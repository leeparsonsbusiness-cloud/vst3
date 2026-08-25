#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "GUI/CustomLookandFeel.h"
#include "GUI/DrumPadComponent.h"
#include "GUI/WaveformEditorComponent.h"

class DrumSynthesizerAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                             public juce::Timer
{
public:
    DrumSynthesizerAudioProcessorEditor(DrumSynthesizerAudioProcessor&);
    ~DrumSynthesizerAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    DrumSynthesizerAudioProcessor& audioProcessor;
    CustomLookandFeel customLookAndFeel;

    // ---- Header Controls ----
    juce::ComboBox keyComboBox;
    juce::Slider semitoneSlider;
    juce::Label semitoneLabel;
    juce::Slider masterVolumeSlider;
    juce::Label masterVolumeLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   semitoneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   masterVolumeAttachment;

    // ---- Bank Tab Buttons ----
    static constexpr int NumBankTabs = DrumEngine::NumBanks; // 5
    std::array<juce::TextButton, NumBankTabs> bankTabs;
    int currentBank = 0; // 0=KICKS, 1=SNARES, 2=HATS, 3=FX, 4=DEMO

    // Bank accent colours (match synth VST 1 palette)
    static juce::Colour getBankColour(int bank)
    {
        switch (bank)
        {
            case 0: return juce::Colour(0xffff4466); // Red  — KICKS
            case 1: return juce::Colour(0xffffcc00); // Gold — SNARES
            case 2: return juce::Colour(0xff44ff88); // Green — HATS
            case 3: return juce::Colour(0xff44aaff); // Blue  — FX
            case 4: return juce::Colour(0xffee44ff); // Purple — DEMO TRACKS
            default: return juce::Colours::white;
        }
    }

    // ---- 40 Drum Pads (only 8 visible at a time) ----
    std::array<std::unique_ptr<DrumPadComponent>, DrumEngine::NumSlots> drumPads;

    // ---- Waveform Editor ----
    WaveformEditorComponent waveformEditor;

    // ---- Per-Pad Knobs (5 dynamic) ----
    static constexpr int NumPadKnobs = 5;
    std::array<juce::Slider, NumPadKnobs> padKnobs;
    std::array<juce::Label,  NumPadKnobs> padKnobLabels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, NumPadKnobs> padKnobAttachments;

    // ---- Master FX Knobs ----
    juce::Slider transientAttackSlider, transientSustainSlider;
    juce::Label  transientAttackLabel,  transientSustainLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAttachment, sustainAttachment;

    juce::ToggleButton monoMakerToggle;
    juce::Slider       monoMakerCutoffSlider;
    juce::Label        monoMakerCutoffLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoToggleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> monoCutoffAttachment;

    juce::ToggleButton clipperToggle;
    juce::Slider       clipperDriveSlider, clipperCeilingSlider;
    juce::Label        clipperDriveLabel,  clipperCeilingLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> clipperToggleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clipperDriveAttachment, clipperCeilingAttachment;

    // ---- Helpers ----
    void switchBank(int newBank);
    void updateSelectedPadKnobs(int slotIndex);
    void selectPad(int slotIndex);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrumSynthesizerAudioProcessorEditor)
};

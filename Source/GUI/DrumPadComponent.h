#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/DrumEngine.h"

class DrumPadComponent  : public juce::Component,
                          public juce::Timer
{
public:
    DrumPadComponent(int slotIndex, juce::AudioProcessorValueTreeState& apvts,
                     std::function<void(int, float)> onTrigger,
                     std::function<void(int)> onSelect);
    ~DrumPadComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void timerCallback() override;

    void setSelected(bool selected);
    bool isSelected() const { return padSelected; }

    void triggerFlash(float velocity);

private:
    int slotIndex = 0;
    juce::AudioProcessorValueTreeState& apvts;
    std::function<void(int, float)> triggerCallback;
    std::function<void(int)> selectCallback;

    bool padSelected = false;
    float flashAlpha = 0.0f;
    int lastVelocity = 127;

    // Solo & Mute buttons
    juce::ToggleButton muteButton;
    juce::ToggleButton soloButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> soloAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrumPadComponent)
};

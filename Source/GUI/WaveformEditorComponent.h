#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>

class WaveformEditorComponent : public juce::Component,
                                public juce::Timer
{
public:
    WaveformEditorComponent();
    ~WaveformEditorComponent() override;

    void paint(juce::Graphics& g) override;
    void timerCallback() override;

    void updateWaveform(const juce::AudioBuffer<float>& buffer, const juce::String& padName);

private:
    juce::AudioBuffer<float> displayBuffer;
    juce::String currentPadName = "Kick";
    float peakTransientVal = 0.0f;
    int peakTransientSample = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformEditorComponent)
};

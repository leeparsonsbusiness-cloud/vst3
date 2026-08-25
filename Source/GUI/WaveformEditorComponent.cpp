#include "WaveformEditorComponent.h"
#include "CustomLookandFeel.h"

WaveformEditorComponent::WaveformEditorComponent()
{
    displayBuffer.setSize(1, 2048);
    displayBuffer.clear();
    startTimerHz(30); // 30 FPS redraw timer for smooth waveform rendering
}

WaveformEditorComponent::~WaveformEditorComponent()
{
    stopTimer();
}

void WaveformEditorComponent::updateWaveform(const juce::AudioBuffer<float>& buffer, const juce::String& padName)
{
    currentPadName = padName;
    int numSamples = juce::jmin(buffer.getNumSamples(), displayBuffer.getNumSamples());
    if (numSamples > 0)
    {
        displayBuffer.copyFrom(0, 0, buffer.getReadPointer(0), numSamples);
    }
}

void WaveformEditorComponent::timerCallback()
{
    repaint();
}

void WaveformEditorComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Dark background box
    g.setColour(CustomLookandFeel::panelBackground);
    g.fillRoundedRectangle(bounds, 6.0f);

    g.setColour(juce::Colour(0xff2a3242));
    g.drawRoundedRectangle(bounds, 6.0f, 1.5f);

    // Title overlay
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.setColour(CustomLookandFeel::accentCyan);
    g.drawText("WAVEFORM & TRANSIENT EDITOR - " + currentPadName.toUpperCase(),
               bounds.reduced(10.0f, 6.0f), juce::Justification::topLeft, true);

    // Draw background grid lines
    g.setColour(juce::Colour(0xff222936));
    float midY = bounds.getCentreY();
    g.drawHorizontalLine((int)midY, bounds.getX(), bounds.getRight());

    int gridDivs = 8;
    float divWidth = bounds.getWidth() / (float)gridDivs;
    for (int i = 1; i < gridDivs; ++i)
    {
        float x = bounds.getX() + i * divWidth;
        g.drawVerticalLine((int)x, bounds.getY() + 24.0f, bounds.getBottom() - 10.0f);
    }

    // Render Waveform Path
    const float* samples = displayBuffer.getReadPointer(0);
    const int totalSamples = displayBuffer.getNumSamples();

    if (totalSamples <= 0) return;

    juce::Path wavePath;
    float peakVal = 0.0f;
    int peakIndex = 0;

    float drawWidth = bounds.getWidth() - 20.0f;
    float drawHeight = bounds.getHeight() - 40.0f;
    float startX = bounds.getX() + 10.0f;

    wavePath.startNewSubPath(startX, midY);

    for (int i = 0; i < totalSamples; i += 2)
    {
        float sample = samples[i];
        float absSamp = std::abs(sample);
        if (absSamp > peakVal)
        {
            peakVal = absSamp;
            peakIndex = i;
        }

        float x = startX + ((float)i / (float)totalSamples) * drawWidth;
        float y = midY - sample * (drawHeight * 0.45f);
        wavePath.lineTo(x, y);
    }

    // Filled glowing waveform gradient
    g.setColour(CustomLookandFeel::accentCyan.withAlpha(0.85f));
    g.strokePath(wavePath, juce::PathStrokeType(1.5f));

    // Transient attack peak marker
    if (peakVal > 0.01f)
    {
        float peakX = startX + ((float)peakIndex / (float)totalSamples) * drawWidth;

        // Glowing vertical transient marker line
        g.setColour(CustomLookandFeel::accentOrange);
        g.drawVerticalLine((int)peakX, bounds.getY() + 26.0f, bounds.getBottom() - 10.0f);

        // Peak transient readout label
        g.setFont(juce::FontOptions(10.0f, juce::Font::plain));
        g.setColour(CustomLookandFeel::accentOrange);
        juce::String peakText = "Transient Peak: " + juce::String(juce::Decibels::gainToDecibels(peakVal), 1) + " dB";
        g.drawText(peakText, (int)peakX + 6, (int)bounds.getY() + 28, 140, 16, juce::Justification::left, true);
    }
}

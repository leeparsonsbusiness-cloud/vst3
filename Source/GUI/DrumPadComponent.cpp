#include "DrumPadComponent.h"
#include "CustomLookandFeel.h"

DrumPadComponent::DrumPadComponent(int slot, juce::AudioProcessorValueTreeState& state,
                                   std::function<void(int, float)> onTrigger,
                                   std::function<void(int)> onSelect)
    : slotIndex(slot), apvts(state), triggerCallback(onTrigger), selectCallback(onSelect)
{
    juce::String prefix = "slot_" + juce::String(slotIndex) + "_";

    muteButton.setButtonText("M");
    muteButton.setTooltip("Mute slot");
    addAndMakeVisible(muteButton);
    muteAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, prefix + "mute", muteButton);

    soloButton.setButtonText("S");
    soloButton.setTooltip("Solo slot");
    addAndMakeVisible(soloButton);
    soloAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, prefix + "solo", soloButton);

    startTimerHz(30); // 30 FPS timer for pad trigger flash decay
}

DrumPadComponent::~DrumPadComponent()
{
    stopTimer();
}

void DrumPadComponent::setSelected(bool selected)
{
    if (padSelected != selected)
    {
        padSelected = selected;
        repaint();
    }
}

void DrumPadComponent::triggerFlash(float velocity)
{
    flashAlpha = 1.0f;
    lastVelocity = (int)(velocity * 127.0f);
    repaint();
}

void DrumPadComponent::timerCallback()
{
    if (flashAlpha > 0.01f)
    {
        flashAlpha *= 0.85f;
        repaint();
    }
}

void DrumPadComponent::mouseDown(const juce::MouseEvent& e)
{
    // Don't intercept clicks on Mute/Solo buttons
    if (muteButton.getBounds().contains(e.getPosition()) || soloButton.getBounds().contains(e.getPosition()))
        return;

    // Calculate velocity based on vertical position of click (top = 1.0, bottom = 0.3)
    float relY = (float)e.y / (float)getHeight();
    float vel = juce::jlimit(0.2f, 1.0f, 1.0f - relY * 0.7f);

    triggerFlash(vel);

    if (selectCallback) selectCallback(slotIndex);
    if (triggerCallback) triggerCallback(slotIndex, vel);
}

void DrumPadComponent::resized()
{
    auto bounds = getLocalBounds();
    auto topRow = bounds.removeFromTop(22);
    muteButton.setBounds(topRow.removeFromLeft(24).reduced(2, 2));
    soloButton.setBounds(topRow.removeFromRight(24).reduced(2, 2));
}

void DrumPadComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(2.0f);

    // Background base
    bool isMuted = muteButton.getToggleState();
    bool isSoloed = soloButton.getToggleState();

    juce::Colour padColor = juce::Colour(0xff1a202c);
    if (isSoloed) padColor = juce::Colour(0xff2d2212);
    if (isMuted) padColor = juce::Colour(0xff12141a);

    g.setColour(padColor);
    g.fillRoundedRectangle(bounds, 8.0f);

    // Trigger flash overlay
    if (flashAlpha > 0.01f)
    {
        g.setColour(CustomLookandFeel::accentOrange.withAlpha(flashAlpha * 0.6f));
        g.fillRoundedRectangle(bounds, 8.0f);
    }

    // Selected pad border highlight ring
    if (padSelected)
    {
        g.setColour(CustomLookandFeel::accentCyan);
        g.drawRoundedRectangle(bounds, 8.0f, 2.5f);
    }
    else
    {
        g.setColour(juce::Colour(0xff2d3748));
        g.drawRoundedRectangle(bounds, 8.0f, 1.0f);
    }

    // Pad slot title & note
    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.setColour(padSelected ? CustomLookandFeel::accentCyan : CustomLookandFeel::textLight);

    juce::String padTitle = DrumEngine::getSlotName(slotIndex);
    g.drawText(padTitle, bounds.removeFromTop(36), juce::Justification::centred, true);

    // Velocity readout
    g.setFont(juce::FontOptions(11.0f, juce::Font::plain));
    g.setColour(CustomLookandFeel::textMuted);
    juce::String velText = "Vel: " + juce::String(lastVelocity);
    g.drawText(velText, bounds.removeFromBottom(24), juce::Justification::centred, true);
}

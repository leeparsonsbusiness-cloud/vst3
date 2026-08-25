#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class CustomLookandFeel : public juce::LookAndFeel_V4
{
public:
    CustomLookandFeel();
    ~CustomLookandFeel() override = default;

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    // Color Palette Definitions
    static const juce::Colour darkBackground;
    static const juce::Colour panelBackground;
    static const juce::Colour accentCyan;
    static const juce::Colour accentOrange;
    static const juce::Colour accentGold;
    static const juce::Colour textLight;
    static const juce::Colour textMuted;
};

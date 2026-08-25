#include "CustomLookandFeel.h"

const juce::Colour CustomLookandFeel::darkBackground   = juce::Colour(0xff0d0f14);
const juce::Colour CustomLookandFeel::panelBackground  = juce::Colour(0xff161a22);
const juce::Colour CustomLookandFeel::accentCyan       = juce::Colour(0xff00e5ff);
const juce::Colour CustomLookandFeel::accentOrange     = juce::Colour(0xffff5500);
const juce::Colour CustomLookandFeel::accentGold       = juce::Colour(0xffffcc00);
const juce::Colour CustomLookandFeel::textLight        = juce::Colour(0xfff0f4f8);
const juce::Colour CustomLookandFeel::textMuted        = juce::Colour(0xff8a96a8);

CustomLookandFeel::CustomLookandFeel()
{
    setColour(juce::Slider::rotarySliderFillColourId, accentCyan);
    setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff252b36));
    setColour(juce::Slider::thumbColourId, accentOrange);
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff1e2430));
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff343e50));
    setColour(juce::ComboBox::textColourId, textLight);
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff161a22));
    setColour(juce::PopupMenu::headerTextColourId, accentCyan);
    setColour(juce::PopupMenu::textColourId, textLight);
}

void CustomLookandFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPosProportional, float rotaryStartAngle,
                                          float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(4.0f);
    auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto toAngle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    auto center = bounds.getCentre();

    // Outer shadow / glow ring
    g.setColour(juce::Colour(0xff101318));
    g.fillEllipse(bounds);

    // Track arc background
    juce::Path backgroundArc;
    backgroundArc.addCentredArc(center.x, center.y, radius - 4.0f, radius - 4.0f, 0.0f,
                                rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(slider.findColour(juce::Slider::rotarySliderOutlineColourId));
    g.strokePath(backgroundArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active value arc
    if (slider.isEnabled())
    {
        juce::Path valueArc;
        valueArc.addCentredArc(center.x, center.y, radius - 4.0f, radius - 4.0f, 0.0f,
                               rotaryStartAngle, toAngle, true);
        g.setColour(slider.findColour(juce::Slider::rotarySliderFillColourId));
        g.strokePath(valueArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Inner dial body
    auto innerRect = bounds.reduced(8.0f);
    juce::ColourGradient dialGrad(juce::Colour(0xff2a3240), innerRect.getX(), innerRect.getY(),
                                  juce::Colour(0xff181d26), innerRect.getRight(), innerRect.getBottom(), true);
    g.setGradientFill(dialGrad);
    g.fillEllipse(innerRect);

    g.setColour(juce::Colour(0xff3c475a));
    g.drawEllipse(innerRect, 1.5f);

    // Pointer line
    juce::Path p;
    auto pointerLength = radius * 0.5f;
    p.addRectangle(-2.0f, -pointerLength, 4.0f, pointerLength * 0.6f);
    p.applyTransform(juce::AffineTransform::rotation(toAngle).translated(center.x, center.y));

    g.setColour(accentOrange);
    g.fillPath(p);
}

void CustomLookandFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
    auto bounds = button.getLocalBounds().toFloat();
    bool state = button.getToggleState();

    g.setColour(state ? accentCyan.withAlpha(0.25f) : juce::Colour(0xff1c222d));
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(state ? accentCyan : juce::Colour(0xff384356));
    g.drawRoundedRectangle(bounds, 4.0f, 1.5f);

    g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    g.setColour(state ? textLight : textMuted);
    g.drawText(button.getButtonText(), bounds, juce::Justification::centred, true);
}

void CustomLookandFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                      int buttonX, int buttonY, int buttonW, int buttonH,
                                      juce::ComboBox& box)
{
    juce::ignoreUnused(isButtonDown, buttonX, buttonY, buttonW, buttonH);
    auto bounds = juce::Rectangle<int>(0, 0, width, height).toFloat();

    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

    // Draw dropdown arrow
    juce::Path arrow;
    auto arrowArea = juce::Rectangle<float>((float)width - 20.0f, 0.0f, 15.0f, (float)height);
    arrow.addTriangle(arrowArea.getCentreX() - 4.0f, arrowArea.getCentreY() - 2.0f,
                      arrowArea.getCentreX() + 4.0f, arrowArea.getCentreY() - 2.0f,
                      arrowArea.getCentreX(), arrowArea.getCentreY() + 3.0f);

    g.setColour(accentCyan);
    g.fillPath(arrow);
}

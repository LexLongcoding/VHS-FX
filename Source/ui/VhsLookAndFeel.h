#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** Late-80s hi-fi hardware look: knurled black knobs with machined aluminium caps,
    VFD-style combo boxes, dark popup menus.

    Slider properties used:
      "accent" (int64 ARGB)  pointer / LED colour
      "big"    (bool)        draws the stepped Generations knob with an LED ring */
class VhsLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VhsLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool isMouseOverButton, bool isButtonDown) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getAlertWindowTitleFont() override;
    juce::Font getAlertWindowMessageFont() override;
    juce::Font getAlertWindowFont() override;

    static void setAccent (juce::Slider&, juce::Colour);
    static juce::Colour getAccent (const juce::Slider&);

private:
    void drawSmallKnob (juce::Graphics&, juce::Rectangle<float>, float pos, float a0, float a1, juce::Colour accent);
    void drawBigKnob   (juce::Graphics&, juce::Rectangle<float>, float pos, float a0, float a1, juce::Colour accent);
    static void drawKnobBody (juce::Graphics&, juce::Point<float> c, float rBody, int flutes);
    static void drawCap (juce::Graphics&, juce::Point<float> c, float rCap);
};

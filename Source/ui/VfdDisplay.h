#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class VhsFxAudioProcessor;

/** Vacuum-fluorescent display, like the front of a late-80s VCR:
    transport + format annunciators, a 7-segment generation readout, a tape counter,
    L/R level bars, a message line (preset / knob readouts) and a flashing TRACKING warning. */
class VfdDisplay : public juce::Component, private juce::Timer
{
public:
    explicit VfdDisplay (VhsFxAudioProcessor&);
    ~VfdDisplay() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void showMessage (const juce::String& text);       // temporary (knob readout)
    void setPresetName (const juce::String& name);     // resting message

private:
    void timerCallback() override;
    void renderGlass();

    static void drawDigit (juce::Graphics&, int digit, juce::Rectangle<float> r, juce::Colour on, juce::Colour off);
    static void drawColon (juce::Graphics&, juce::Rectangle<float> r, juce::Colour c);
    static void lamp (juce::Graphics&, const juce::String& text, juce::Rectangle<float> r, bool lit,
                      juce::Colour c, float size, juce::Justification j = juce::Justification::centredLeft);

    VhsFxAudioProcessor& proc;
    juce::Image glass;
    juce::String message, presetName;
    double messageUntil = 0.0;
    int frame = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VfdDisplay)
};

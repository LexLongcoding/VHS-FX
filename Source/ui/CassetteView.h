#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class VhsFxAudioProcessor;

/** Smoked-glass cassette window with a T-120 tape whose reels spin while audio plays.
    Reels follow real tape physics (constant linear speed -> the fuller reel turns slower),
    the transport slows for LP/EP, wobbles with Wow, and the picture tears with VHS
    tracking lines whenever the engine produces a dropout or tracking error. */
class CassetteView : public juce::Component, private juce::Timer
{
public:
    explicit CassetteView (VhsFxAudioProcessor&);
    ~CassetteView() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    void drawCassette (juce::Graphics&, juce::Rectangle<float> body);
    void drawReel (juce::Graphics&, juce::Point<float> centre, float packRadius, float hubRadius, float angle);
    void drawOsd (juce::Graphics&, juce::Rectangle<float> area);

    VhsFxAudioProcessor& proc;
    double lastTime = 0.0;
    float t = 0.0f;
    float spin = 0.0f;           // 0 = stopped, 1 = full speed (with inertia)
    float progress = 0.32f;      // fraction of tape on the take-up reel
    float angleL = 0.0f, angleR = 0.0f;
    float glitch = 0.0f;
    juce::Random rnd;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CassetteView)
};

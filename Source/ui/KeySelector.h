#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Palette.h"

/** A row of VCR-style piano keys bound to an AudioParameterChoice.
    The selected key is latched down and its LED is lit. */
class KeySelector : public juce::Component
{
public:
    KeySelector (juce::RangedAudioParameter& param, juce::StringArray keyLabels, juce::Colour ledColour)
        : labels (std::move (keyLabels)), led (ledColour),
          attachment (param, [this] (float v) { selected = juce::roundToInt (v); repaint(); }, nullptr)
    {
        attachment.sendInitialUpdate();
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    int getSelected() const noexcept { return selected; }

    void paint (juce::Graphics& g) override
    {
        const int n = labels.size();
        const float gap = 4.0f;
        const float kw = ((float) getWidth() - gap * (float) (n - 1)) / (float) n;
        const float kh = (float) getHeight();

        for (int i = 0; i < n; ++i)
        {
            const bool down = (i == selected) || (i == pressed);
            auto r = juce::Rectangle<float> ((float) i * (kw + gap), 0.0f, kw, kh - 3.0f);

            // shadow / plinth
            g.setColour (juce::Colours::black.withAlpha (0.7f));
            g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 3.0f);

            if (down) r.translate (0.0f, 2.0f);

            juce::ColourGradient body (down ? juce::Colour (0xff9da1a8) : juce::Colour (0xffe1e4e8), r.getX(), r.getY(),
                                       down ? juce::Colour (0xff6d7178) : juce::Colour (0xff9ea2aa), r.getX(), r.getBottom(), false);
            g.setGradientFill (body);
            g.fillRoundedRectangle (r, 3.0f);
            g.setColour (juce::Colours::white.withAlpha (down ? 0.15f : 0.5f));
            g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 3.0f, r.getRight() - 3.0f);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawRoundedRectangle (r, 3.0f, 1.0f);

            // LED
            auto ledR = juce::Rectangle<float> (r.getCentreX() - 7.0f, r.getY() + 5.0f, 14.0f, 4.0f);
            if (i == selected)
            {
                g.setColour (led.withAlpha (0.35f));
                g.fillRoundedRectangle (ledR.expanded (3.0f, 2.0f), 3.0f);
            }
            g.setColour (i == selected ? led : juce::Colour (0xff3a1d1d));
            g.fillRoundedRectangle (ledR, 1.5f);

            g.setColour (juce::Colour (0xff1b1c20));
            g.setFont (ui::font (juce::jmin (13.0f, kh * 0.32f)).withExtraKerningFactor (0.06f));
            g.drawText (labels[i], r.withTrimmedTop (10.0f), juce::Justification::centred, false);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        pressed = keyAt (e.position.x);
        if (pressed >= 0 && pressed != selected)
            attachment.setValueAsCompleteGesture ((float) pressed);
        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override { pressed = -1; repaint(); }

private:
    int keyAt (float x) const
    {
        const int n = labels.size();
        return n > 0 ? juce::jlimit (0, n - 1, (int) (x / ((float) getWidth() / (float) n))) : -1;
    }

    juce::StringArray labels;
    juce::Colour led;
    int selected = 0, pressed = -1;
    juce::ParameterAttachment attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KeySelector)
};

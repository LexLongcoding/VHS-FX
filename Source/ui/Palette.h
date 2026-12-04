#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace ui
{
namespace col
{
    // packaging stripes (top -> bottom)
    inline const juce::Colour yellow   { 0xffffc20e };
    inline const juce::Colour orange   { 0xffff7a00 };
    inline const juce::Colour red      { 0xffff2d3a };
    inline const juce::Colour magenta  { 0xffc42bd9 };
    inline const juce::Colour purple   { 0xff5b2bd9 };

    inline const juce::Colour cover    { 0xff121214 };
    inline const juce::Colour panelTop { 0xff2a2b30 };
    inline const juce::Colour panelBot { 0xff15161a };
    inline const juce::Colour silver   { 0xffc9ccd2 };
    inline const juce::Colour label    { 0xffeceef2 };
    inline const juce::Colour dim      { 0xff858891 };

    // vacuum fluorescent display
    inline const juce::Colour vfd      { 0xff6ff7e6 };
    inline const juce::Colour vfdGhost { 0xff0f2d2c };
    inline const juce::Colour vfdBg    { 0xff050a0c };
    inline const juce::Colour amber    { 0xffffb347 };
}

inline juce::Colour stripe (int i)
{
    static const juce::Colour s[] = { col::yellow, col::orange, col::red, col::magenta, col::purple };
    return s[juce::jlimit (0, 4, i)];
}

/** Interpolate across the 5 packaging stripes, t in 0..1. */
inline juce::Colour stripeGradient (float t)
{
    t = juce::jlimit (0.0f, 1.0f, t) * 4.0f;
    const int i = juce::jmin (3, (int) t);
    return stripe (i).interpolatedWith (stripe (i + 1), t - (float) i);
}

inline juce::Font font (float height, bool bold = true)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font monoFont (float height, bool bold = true)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), height,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

/** Draws text with a soft glow (VFD / OSD look). */
inline void glowText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                      juce::Justification just, juce::Colour c, float glow = 0.22f)
{
    g.setColour (c.withAlpha (glow));
    for (auto [dx, dy] : { std::pair { -1.0f, 0.0f }, { 1.0f, 0.0f }, { 0.0f, -1.0f }, { 0.0f, 1.0f } })
        g.drawText (text, area.translated (dx, dy), just, false);
    g.setColour (c);
    g.drawText (text, area, just, false);
}

/** Five tiny stripe chips, like the corner of the cassette sleeve. */
inline void stripeChips (juce::Graphics& g, float x, float y, float w = 7.0f, float h = 3.0f, float gap = 2.0f)
{
    for (int i = 0; i < 5; ++i)
    {
        g.setColour (stripe (i));
        g.fillRect (x + (float) i * (w + gap), y, w, h);
    }
}
} // namespace ui

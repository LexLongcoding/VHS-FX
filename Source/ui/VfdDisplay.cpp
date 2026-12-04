#include "VfdDisplay.h"
#include "Palette.h"
#include "../PluginProcessor.h"

using namespace juce;

VfdDisplay::VfdDisplay (VhsFxAudioProcessor& p) : proc (p)
{
    setOpaque (true);
    startTimerHz (30);
}

VfdDisplay::~VfdDisplay() { stopTimer(); }

void VfdDisplay::timerCallback()
{
    ++frame;
    repaint();
}

void VfdDisplay::showMessage (const String& text)
{
    message = text;
    messageUntil = Time::getMillisecondCounterHiRes() + 1500.0;
}

void VfdDisplay::setPresetName (const String& name) { presetName = name; }

void VfdDisplay::resized() { renderGlass(); }

void VfdDisplay::renderGlass()
{
    const int w = jmax (1, getWidth()), h = jmax (1, getHeight());
    glass = Image (Image::ARGB, w * 2, h * 2, true);
    Graphics g (glass);
    g.addTransform (AffineTransform::scale (2.0f));
    auto b = Rectangle<float> (0, 0, (float) w, (float) h);

    g.fillAll (ui::col::panelTop);
    // bezel
    g.setGradientFill (ColourGradient (Colour (0xff0b0b0d), 0, 0, Colour (0xff3b3c42), 0, (float) h, false));
    g.fillRoundedRectangle (b, 6.0f);
    auto glassR = b.reduced (4.0f);
    g.setGradientFill (ColourGradient (Colour (0xff0a1316), 0, glassR.getY(), ui::col::vfdBg, 0, glassR.getBottom(), false));
    g.fillRoundedRectangle (glassR, 4.0f);

    // VFD grid mesh
    g.setColour (ui::col::vfd.withAlpha (0.035f));
    for (float y = glassR.getY() + 2.0f; y < glassR.getBottom(); y += 3.0f)
        for (float x = glassR.getX() + 2.0f; x < glassR.getRight(); x += 3.0f)
            g.fillRect (x, y, 1.0f, 1.0f);

    // section dividers
    g.setColour (ui::col::vfd.withAlpha (0.08f));
    g.drawVerticalLine (152, glassR.getY() + 10.0f, glassR.getBottom() - 10.0f);
    g.drawVerticalLine (304, glassR.getY() + 10.0f, glassR.getBottom() - 10.0f);
}

//==============================================================================
void VfdDisplay::lamp (Graphics& g, const String& text, Rectangle<float> r, bool lit, Colour c, float size, Justification j)
{
    g.setFont (ui::font (size).withExtraKerningFactor (0.08f));
    if (lit) ui::glowText (g, text, r, j, c);
    else
    {
        g.setColour (ui::col::vfdGhost);
        g.drawText (text, r, j, false);
    }
}

void VfdDisplay::drawDigit (Graphics& g, int digit, Rectangle<float> r, Colour on, Colour off)
{
    static const int seg[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    const int mask = (digit >= 0 && digit <= 9) ? seg[digit] : 0;

    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
    const float t = w * 0.17f, gp = jmax (0.8f, t * 0.15f);
    const Rectangle<float> rects[7] = {
        { x + t + gp,     y,                          w - 2 * t - 2 * gp, t },                          // a
        { x + w - t,      y + t * 0.5f + gp,          t, h * 0.5f - t * 0.5f - 2 * gp },                // b
        { x + w - t,      y + h * 0.5f + gp,          t, h * 0.5f - t * 0.5f - 2 * gp },                // c
        { x + t + gp,     y + h - t,                  w - 2 * t - 2 * gp, t },                          // d
        { x,              y + h * 0.5f + gp,          t, h * 0.5f - t * 0.5f - 2 * gp },                // e
        { x,              y + t * 0.5f + gp,          t, h * 0.5f - t * 0.5f - 2 * gp },                // f
        { x + t + gp,     y + h * 0.5f - t * 0.5f,    w - 2 * t - 2 * gp, t },                          // g
    };

    const auto shear = AffineTransform::translation (-r.getCentreX(), -r.getCentreY())
                           .sheared (-0.12f, 0.0f)
                           .translated (r.getCentreX(), r.getCentreY());
    Path litPath, offPath;
    for (int i = 0; i < 7; ++i)
        ((mask >> i) & 1 ? litPath : offPath).addRoundedRectangle (rects[i], t * 0.45f);
    litPath.applyTransform (shear);
    offPath.applyTransform (shear);

    g.setColour (off);
    g.fillPath (offPath);
    g.setColour (on.withAlpha (0.25f));
    g.strokePath (litPath, PathStrokeType (3.0f));
    g.setColour (on);
    g.fillPath (litPath);
}

void VfdDisplay::drawColon (Graphics& g, Rectangle<float> r, Colour c)
{
    const float d = r.getWidth() * 0.6f;
    g.setColour (c);
    g.fillEllipse (r.getCentreX() - d * 0.5f, r.getY() + r.getHeight() * 0.3f - d * 0.5f, d, d);
    g.fillEllipse (r.getCentreX() - d * 0.5f, r.getY() + r.getHeight() * 0.7f - d * 0.5f, d, d);
}

//==============================================================================
void VfdDisplay::paint (Graphics& g)
{
    g.drawImage (glass, getLocalBounds().toFloat());

    const auto on = ui::col::vfd, amber = ui::col::amber, ghost = ui::col::vfdGhost;
    auto raw = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };

    const bool rolling = proc.isTapeRolling();
    const bool hifi    = raw (ParamID::format) < 0.5f;
    const int  sp      = jlimit (0, 2, roundToInt (raw (ParamID::speed)));
    const int  gen     = jlimit (1, 10, roundToInt (raw (ParamID::generations)));
    const bool mono    = raw (ParamID::width) < 0.005f;
    const float act    = proc.getActivity();

    // ---- left: annunciators -----------------------------------------------
    lamp (g, "PLAY", { 18, 12, 50, 18 }, rolling, on, 13.0f);
    {
        Path tri;
        tri.addTriangle (66.0f, 15.0f, 66.0f, 27.0f, 76.0f, 21.0f);
        g.setColour (rolling ? on : ghost);
        g.fillPath (tri);
    }
    const bool recBlink = gen > 1 && rolling && (frame / 15) % 2 == 0;
    lamp (g, "REC", { 92, 12, 50, 18 }, recBlink, amber, 13.0f);
    lamp (g, "HI-FI",  { 18, 36, 56, 18 }, hifi, on, 13.0f);
    lamp (g, "LINEAR", { 76, 36, 70, 18 }, ! hifi, on, 13.0f);
    lamp (g, "SP", { 18, 60, 30, 18 }, sp == 0, on, 13.0f);
    lamp (g, "LP", { 50, 60, 30, 18 }, sp == 1, on, 13.0f);
    lamp (g, "EP", { 82, 60, 30, 18 }, sp == 2, on, 13.0f);
    lamp (g, mono ? "MONO" : "STEREO", { 18, 84, 70, 18 }, true, on, 12.0f);
    lamp (g, "DUB", { 92, 84, 50, 18 }, gen > 1, amber, 12.0f);

    // ---- middle: generation 7-seg --------------------------------------------
    lamp (g, "GENERATION", { 152, 8, 152, 14 }, true, on.withAlpha (0.8f), 10.0f, Justification::centred);
    drawDigit (g, gen / 10, { 186, 26, 36, 58 }, on, ghost);
    drawDigit (g, gen % 10, { 230, 26, 36, 58 }, on, ghost);
    lamp (g, "TRACKING", { 152, 90, 152, 16 }, act > 0.15f && (frame / 4) % 2 == 0, amber, 12.0f, Justification::centred);

    // ---- right: counter, meters, message ----------------------------------
    lamp (g, "COUNTER", { 318, 12, 70, 14 }, true, on.withAlpha (0.8f), 10.0f);
    const int secs = (int) proc.getCounterSeconds();
    const int hh = (secs / 3600) % 10, mm = (secs / 60) % 60, ss = secs % 60;
    float cx = 404.0f;
    const float dw = 15.0f, dh = 26.0f, cy = 8.0f;
    drawDigit (g, hh, { cx, cy, dw, dh }, on, ghost);                 cx += dw + 3.0f;
    drawColon (g, { cx, cy, 6.0f, dh }, on);                          cx += 9.0f;
    drawDigit (g, mm / 10, { cx, cy, dw, dh }, on, ghost);            cx += dw + 3.0f;
    drawDigit (g, mm % 10, { cx, cy, dw, dh }, on, ghost);            cx += dw + 3.0f;
    drawColon (g, { cx, cy, 6.0f, dh }, on);                          cx += 9.0f;
    drawDigit (g, ss / 10, { cx, cy, dw, dh }, on, ghost);            cx += dw + 3.0f;
    drawDigit (g, ss % 10, { cx, cy, dw, dh }, on, ghost);

    for (int c = 0; c < 2; ++c)
    {
        const float y = 44.0f + (float) c * 16.0f;
        lamp (g, c == 0 ? "L" : "R", { 318, y - 3.0f, 14, 14 }, true, on, 11.0f);
        const float db = Decibels::gainToDecibels (proc.getLevel (c), -60.0f);
        const int segs = 20;
        for (int i = 0; i < segs; ++i)
        {
            const float thr = -48.0f + 48.0f * (float) i / (float) (segs - 1);
            const bool lit = db >= thr;
            auto r = Rectangle<float> (336.0f + (float) i * 12.0f, y, 10.0f, 7.0f);
            const auto colour = i >= segs - 3 ? amber : on;
            g.setColour (lit ? colour : ghost);
            g.fillRect (r);
            if (lit)
            {
                g.setColour (colour.withAlpha (0.2f));
                g.drawRect (r.expanded (1.0f), 1.0f);
            }
        }
    }
    lamp (g, "-48", { 334, 74, 30, 10 }, true, on.withAlpha (0.5f), 8.0f);
    lamp (g, "0dB", { 548, 74, 30, 10 }, true, on.withAlpha (0.5f), 8.0f);

    const bool temp = Time::getMillisecondCounterHiRes() < messageUntil;
    g.setFont (ui::monoFont (14.0f));
    ui::glowText (g, (temp ? message : presetName).toUpperCase(), { 318, 88, 266, 18 },
                  Justification::centredLeft, temp ? amber : on);

    // top glass reflection
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.05f), 0, 4, Colours::transparentWhite, 0, (float) getHeight() * 0.5f, false));
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (4.0f).withHeight ((float) getHeight() * 0.45f), 4.0f);
}

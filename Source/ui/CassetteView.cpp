#include "CassetteView.h"
#include "Palette.h"
#include "../PluginProcessor.h"

using namespace juce;

namespace
{
constexpr float kHub  = 0.075f;   // hub radius, fraction of cassette width
constexpr float kPack = 0.205f;   // full tape pack radius
}

CassetteView::CassetteView (VhsFxAudioProcessor& p) : proc (p)
{
    setOpaque (true);
    startTimerHz (60);
}

CassetteView::~CassetteView() { stopTimer(); }

void CassetteView::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes() * 0.001;
    const float dt = lastTime > 0.0 ? (float) jlimit (0.0, 0.1, now - lastTime) : 1.0f / 60.0f;
    lastTime = now;
    t += dt;

    const bool rolling = proc.isTapeRolling();
    spin += ((rolling ? 1.0f : 0.0f) - spin) * (1.0f - std::exp (-dt / 0.4f));   // motor inertia

    static constexpr float speedFactor[3] = { 1.0f, 0.5f, 1.0f / 3.0f };          // SP / LP / EP
    const int  sp   = jlimit (0, 2, roundToInt (proc.apvts.getRawParameterValue (ParamID::speed)->load()));
    const bool hifi = proc.apvts.getRawParameterValue (ParamID::format)->load() < 0.5f;
    const float wow = proc.apvts.getRawParameterValue (ParamID::wow)->load();

    // T-120 = 2 hours at SP; auto-rewind when it runs out
    progress += dt * spin * speedFactor[sp] / 7200.0f;
    if (progress > 0.97f) progress = 0.03f;

    const float wobble = 1.0f + (hifi ? 0.1f : 1.0f) * wow * 0.3f * std::sin (MathConstants<float>::twoPi * 0.7f * t);
    const float v = kHub * MathConstants<float>::twoPi * 0.9f * speedFactor[sp] * spin * wobble;   // linear speed
    const float rL = std::sqrt (kHub * kHub + (1.0f - progress) * (kPack * kPack - kHub * kHub));
    const float rR = std::sqrt (kHub * kHub + progress * (kPack * kPack - kHub * kHub));
    angleL += v / rL * dt;
    angleR += v / rR * dt;

    glitch = jmax (glitch * std::exp (-dt / 0.12f), proc.getActivity());
    repaint();
}

//==============================================================================
void CassetteView::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    g.fillAll (ui::col::cover);
    g.setColour (Colour (0xff050506));
    g.fillRoundedRectangle (b, 10.0f);

    auto inner = b.reduced (6.0f);
    g.setGradientFill (ColourGradient (Colour (0xff1d1e25), inner.getX(), inner.getY(),
                                       Colour (0xff07070a), inner.getX(), inner.getBottom(), false));
    g.fillRoundedRectangle (inner, 7.0f);

    {
        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (inner.toNearestInt());

        const float jitter = glitch > 0.05f ? (rnd.nextFloat() - 0.5f) * 10.0f * glitch : 0.0f;
        const float cw = inner.getWidth() * 0.80f;
        const float ch = cw * 0.56f;
        auto body = Rectangle<float> (cw, ch).withCentre (inner.getCentre().translated (jitter, 4.0f));
        drawCassette (g, body);

        // smoked-glass reflection
        Path refl;
        refl.startNewSubPath (inner.getX() + inner.getWidth() * 0.55f, inner.getY());
        refl.lineTo (inner.getX() + inner.getWidth() * 0.75f, inner.getY());
        refl.lineTo (inner.getX() + inner.getWidth() * 0.45f, inner.getBottom());
        refl.lineTo (inner.getX() + inner.getWidth() * 0.25f, inner.getBottom());
        refl.closeSubPath();
        g.setColour (Colours::white.withAlpha (0.045f));
        g.fillPath (refl);

        // CRT / VHS scanlines
        g.setColour (Colours::black.withAlpha (0.14f));
        for (float y = inner.getY(); y < inner.getBottom(); y += 3.0f)
            g.fillRect (inner.getX(), y, inner.getWidth(), 1.0f);

        // tracking noise bars
        if (glitch > 0.04f)
        {
            const int bars = 2 + (int) (glitch * 7.0f);
            for (int i = 0; i < bars; ++i)
            {
                const float y = inner.getY() + rnd.nextFloat() * inner.getHeight();
                const float h = 1.0f + rnd.nextFloat() * 3.0f;
                const float x = inner.getX() + rnd.nextFloat() * inner.getWidth() * 0.4f;
                g.setColour (Colours::white.withAlpha ((0.15f + 0.5f * rnd.nextFloat()) * jmin (1.0f, glitch * 1.5f)));
                g.fillRect (x, y, inner.getRight() - x, h);
                for (int k = 0; k < 12; ++k)   // speckle along the bar
                    g.fillRect (inner.getX() + rnd.nextFloat() * inner.getWidth(), y + (rnd.nextFloat() - 0.5f) * 6.0f, 2.0f, 1.0f);
            }
        }

        drawOsd (g, inner.reduced (10.0f, 8.0f));
    }

    g.setColour (ui::col::silver.withAlpha (0.55f));
    g.drawRoundedRectangle (b.reduced (0.75f), 10.0f, 1.5f);
    g.setColour (Colours::black);
    g.drawRoundedRectangle (inner, 7.0f, 1.0f);
}

void CassetteView::drawCassette (Graphics& g, Rectangle<float> body)
{
    const float W = body.getWidth(), H = body.getHeight();
    const float x = body.getX(), y = body.getY();

    // shell
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (body.translated (0.0f, 4.0f), 6.0f);
    g.setGradientFill (ColourGradient (Colour (0xff2e2e34), x, y, Colour (0xff111114), x, y + H, false));
    g.fillRoundedRectangle (body, 6.0f);
    g.setColour (Colours::white.withAlpha (0.08f));
    g.drawHorizontalLine ((int) y + 1, x + 6.0f, x + W - 6.0f);

    // side grip grooves
    g.setColour (Colours::black.withAlpha (0.5f));
    for (int i = 0; i < 6; ++i)
    {
        const float gy = y + H * (0.36f + 0.06f * (float) i);
        g.drawLine (x + W * 0.03f, gy, x + W * 0.12f, gy, 1.0f);
        g.drawLine (x + W * 0.88f, gy, x + W * 0.97f, gy, 1.0f);
    }

    // label
    auto label = Rectangle<float> (x + W * 0.06f, y + H * 0.06f, W * 0.88f, H * 0.21f);
    g.setColour (Colour (0xffece7da));
    g.fillRoundedRectangle (label, 2.0f);
    for (int i = 0; i < 5; ++i)
    {
        g.setColour (ui::stripe (i));
        g.fillRect (label.getRight() - W * 0.30f, label.getY() + label.getHeight() * (0.18f + 0.13f * (float) i),
                    W * 0.28f, label.getHeight() * 0.11f);
    }
    g.setColour (Colour (0xff141416));
    g.setFont (ui::font (label.getHeight() * 0.52f).withHorizontalScale (1.1f));
    g.drawText ("T-120", label.withTrimmedLeft (W * 0.03f).withWidth (W * 0.25f), Justification::centredLeft, false);

    const int gen = roundToInt (proc.apvts.getRawParameterValue (ParamID::generations)->load());
    g.setColour (Colour (0xff1d3a9e));   // "ballpoint" handwriting
    g.setFont (Font (FontOptions (label.getHeight() * 0.42f, Font::bold | Font::italic)));
    g.drawText (gen <= 1 ? String ("MASTER") : "DUB #" + String (gen - 1),
                label.withTrimmedLeft (W * 0.30f).withWidth (W * 0.28f), Justification::centredLeft, false);

    // reel window
    auto win = Rectangle<float> (x + W * 0.17f, y + H * 0.34f, W * 0.66f, H * 0.40f);
    g.setColour (Colour (0xff050506));
    g.fillRoundedRectangle (win, 4.0f);
    {
        Graphics::ScopedSaveState s (g);
        Path clip;
        clip.addRoundedRectangle (win, 4.0f);
        g.reduceClipRegion (clip);

        const float hub = kHub * W, pack = kPack * W;
        const float rL = std::sqrt (hub * hub + (1.0f - progress) * (pack * pack - hub * hub));
        const float rR = std::sqrt (hub * hub + progress * (pack * pack - hub * hub));
        const float cy = win.getCentreY() + H * 0.02f;
        drawReel (g, { body.getCentreX() - W * 0.255f, cy }, rL, hub, angleL);
        drawReel (g, { body.getCentreX() + W * 0.255f, cy }, rR, hub, angleR);

        g.setColour (Colours::white.withAlpha (0.06f));   // window glass
        g.fillRect (win.withHeight (win.getHeight() * 0.35f));
    }
    g.setColour (Colours::black);
    g.drawRoundedRectangle (win, 4.0f, 1.2f);

    // front flap with exposed tape
    auto flap = Rectangle<float> (x + W * 0.04f, y + H * 0.82f, W * 0.92f, H * 0.14f);
    g.setGradientFill (ColourGradient (Colour (0xff1a1a1e), flap.getX(), flap.getY(),
                                       Colour (0xff0a0a0c), flap.getX(), flap.getBottom(), false));
    g.fillRoundedRectangle (flap, 2.0f);
    g.setColour (Colour (0xff3d2a1e));
    g.fillRect (flap.getX() + W * 0.03f, flap.getCentreY() - 1.0f, flap.getWidth() - W * 0.06f, 2.0f);
    g.setColour (ui::col::silver.withAlpha (0.7f));
    for (float gx : { flap.getX() + W * 0.03f, flap.getRight() - W * 0.03f })   // tape guides
        g.fillEllipse (gx - 3.0f, flap.getCentreY() - 3.0f, 6.0f, 6.0f);

    // screws
    for (auto pt : { Point<float> (x + W * 0.08f, y + H * 0.78f), Point<float> (x + W * 0.92f, y + H * 0.78f),
                     Point<float> (body.getCentreX(), y + H * 0.79f) })
    {
        g.setColour (Colour (0xff4a4b52));
        g.fillEllipse (pt.x - 3.5f, pt.y - 3.5f, 7.0f, 7.0f);
        g.setColour (Colours::black);
        g.drawLine (pt.x - 2.5f, pt.y, pt.x + 2.5f, pt.y, 1.0f);
        g.drawLine (pt.x, pt.y - 2.5f, pt.x, pt.y + 2.5f, 1.0f);
    }

    g.setColour (Colours::black);
    g.drawRoundedRectangle (body, 6.0f, 1.0f);
}

void CassetteView::drawReel (Graphics& g, Point<float> c, float pack, float hub, float angle)
{
    // wound tape
    ColourGradient tape (Colour (0xff4b3628), c.x, c.y, Colour (0xff1c130d), c.x + pack, c.y, true);
    g.setGradientFill (tape);
    g.fillEllipse (c.x - pack, c.y - pack, pack * 2.0f, pack * 2.0f);
    g.setColour (Colours::black.withAlpha (0.25f));
    for (float r = hub * 1.2f; r < pack; r += 4.0f)
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 0.5f);

    // hub flange
    g.setColour (Colour (0xffe8e3d7));
    g.fillEllipse (c.x - hub, c.y - hub, hub * 2.0f, hub * 2.0f);

    // three rotating windows in the flange (makes the spin readable)
    g.setColour (Colour (0xff23242a));
    for (int k = 0; k < 3; ++k)
    {
        const float a = angle + MathConstants<float>::twoPi * (float) k / 3.0f;
        const float r = hub * 0.74f, s = hub * 0.32f;
        g.fillEllipse (c.x + std::sin (a) * r - s * 0.5f, c.y - std::cos (a) * r - s * 0.5f, s, s);
    }

    // spindle hole with six drive teeth
    const float hole = hub * 0.48f;
    g.setColour (Colour (0xff0f0f12));
    g.fillEllipse (c.x - hole, c.y - hole, hole * 2.0f, hole * 2.0f);
    g.setColour (Colour (0xffe8e3d7));
    for (int k = 0; k < 6; ++k)
    {
        Path tooth;
        tooth.addRectangle (-hub * 0.06f, -hole, hub * 0.12f, hole * 0.38f);
        g.fillPath (tooth, AffineTransform::rotation (angle + MathConstants<float>::twoPi * (float) k / 6.0f).translated (c.x, c.y));
    }
}

void CassetteView::drawOsd (Graphics& g, Rectangle<float> area)
{
    // VCR on-screen-display: white blocky text with a black outline
    auto osd = [&g] (const String& s, Rectangle<float> r, Justification j)
    {
        g.setColour (Colours::black);
        for (auto [dx, dy] : { std::pair { -1.5f, 0.0f }, { 1.5f, 0.0f }, { 0.0f, -1.5f }, { 0.0f, 1.5f } })
            g.drawText (s, r.translated (dx, dy), j, false);
        g.setColour (Colours::white);
        g.drawText (s, r, j, false);
    };
    g.setFont (ui::monoFont (14.0f));

    const bool playing = spin > 0.5f;
    auto top = area.removeFromTop (16.0f);
    osd (playing ? "PLAY" : "STOP", top, Justification::centredLeft);

    // play triangle / stop square
    const float ix = top.getX() + 44.0f, iy = top.getCentreY();
    Path icon;
    if (playing) icon.addTriangle (ix, iy - 5.0f, ix, iy + 5.0f, ix + 9.0f, iy);
    else         icon.addRectangle (ix, iy - 4.5f, 9.0f, 9.0f);
    g.setColour (Colours::black);
    g.strokePath (icon, PathStrokeType (3.0f));
    g.setColour (Colours::white);
    g.fillPath (icon);

    static const char* speeds[] = { "SP", "LP", "EP" };
    const int sp = jlimit (0, 2, roundToInt (proc.apvts.getRawParameterValue (ParamID::speed)->load()));
    const bool hifi = proc.apvts.getRawParameterValue (ParamID::format)->load() < 0.5f;
    osd (String (hifi ? "HI-FI " : "") + speeds[sp], top, Justification::centredRight);

    if (glitch > 0.15f)
    {
        auto bottom = area.removeFromBottom (16.0f);
        osd ("TRACKING", bottom, Justification::centredLeft);
        const int blocks = jlimit (1, 10, (int) (glitch * 10.0f) + rnd.nextInt (2));
        for (int i = 0; i < 10; ++i)
        {
            auto r = Rectangle<float> (bottom.getX() + 92.0f + (float) i * 9.0f, bottom.getY() + 3.0f, 7.0f, 10.0f);
            g.setColour (Colours::black);
            g.fillRect (r.expanded (1.0f));
            g.setColour (i < blocks ? Colours::white : Colours::white.withAlpha (0.2f));
            g.fillRect (r);
        }
    }
}

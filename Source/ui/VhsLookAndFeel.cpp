#include "VhsLookAndFeel.h"
#include "Palette.h"

using namespace juce;

VhsLookAndFeel::VhsLookAndFeel()
{
    setColour (ComboBox::backgroundColourId, ui::col::vfdBg);
    setColour (ComboBox::textColourId, ui::col::vfd);
    setColour (ComboBox::outlineColourId, ui::col::silver.withAlpha (0.4f));
    setColour (ComboBox::arrowColourId, ui::col::vfd);
    setColour (PopupMenu::backgroundColourId, Colour (0xff17181c));
    setColour (PopupMenu::textColourId, ui::col::label);
    setColour (PopupMenu::highlightedBackgroundColourId, ui::col::orange);
    setColour (PopupMenu::highlightedTextColourId, Colours::black);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);

    // VCR-key text buttons (SAVE / DEL / dialog buttons)
    setColour (TextButton::textColourOffId, Colour (0xff1b1c20));
    setColour (TextButton::textColourOnId, Colour (0xff1b1c20));

    // save / delete dialogs
    setColour (AlertWindow::backgroundColourId, Colour (0xff1c1d22));
    setColour (AlertWindow::textColourId, ui::col::label);
    setColour (AlertWindow::outlineColourId, ui::col::silver.withAlpha (0.5f));
    setColour (TextEditor::backgroundColourId, ui::col::vfdBg);
    setColour (TextEditor::textColourId, ui::col::vfd);
    setColour (TextEditor::highlightColourId, ui::col::vfd.withAlpha (0.3f));
    setColour (TextEditor::highlightedTextColourId, ui::col::vfd);
    setColour (TextEditor::outlineColourId, ui::col::silver.withAlpha (0.4f));
    setColour (TextEditor::focusedOutlineColourId, ui::col::vfd);
    setColour (CaretComponent::caretColourId, ui::col::vfd);
}

void VhsLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    r.removeFromBottom (3.0f);
    g.setColour (Colours::black.withAlpha (0.7f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 3.0f);
    if (down) r.translate (0.0f, 2.0f);

    const float bright = b.isEnabled() ? (over ? 1.06f : 1.0f) : 0.6f;
    ColourGradient body (Colour (0xffe1e4e8).withMultipliedBrightness (bright), r.getX(), r.getY(),
                         Colour (0xff9ea2aa).withMultipliedBrightness (bright), r.getX(), r.getBottom(), false);
    g.setGradientFill (body);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (Colours::white.withAlpha (down ? 0.15f : 0.5f));
    g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 3.0f, r.getRight() - 3.0f);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
}

Font VhsLookAndFeel::getTextButtonFont (TextButton&, int h) { return ui::font (jmin (13.0f, (float) h * 0.5f)).withExtraKerningFactor (0.06f); }
Font VhsLookAndFeel::getAlertWindowTitleFont()            { return ui::font (15.0f).withExtraKerningFactor (0.12f); }
Font VhsLookAndFeel::getAlertWindowMessageFont()          { return ui::font (13.0f, false); }
Font VhsLookAndFeel::getAlertWindowFont()                 { return ui::font (13.0f, false); }

void VhsLookAndFeel::setAccent (Slider& s, Colour c)
{
    s.getProperties().set ("accent", (int64) c.getARGB());
}

Colour VhsLookAndFeel::getAccent (const Slider& s)
{
    const auto v = s.getProperties().getWithDefault ("accent", var ((int64) ui::col::orange.getARGB()));
    return Colour ((uint32) (int64) v);
}

//==============================================================================
void VhsLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h,
                                       float pos, float a0, float a1, Slider& s)
{
    auto area = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    if ((bool) s.getProperties().getWithDefault ("big", false))
        drawBigKnob (g, area, pos, a0, a1, getAccent (s));
    else
        drawSmallKnob (g, area, pos, a0, a1, getAccent (s));
}

void VhsLookAndFeel::drawKnobBody (Graphics& g, Point<float> c, float rb, int flutes)
{
    // drop shadow
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - rb, c.y - rb + 3.0f, rb * 2.0f, rb * 2.0f);

    // black body
    ColourGradient body (Colour (0xff3c3d43), c.x, c.y - rb, Colour (0xff0b0b0d), c.x, c.y + rb, false);
    g.setGradientFill (body);
    g.fillEllipse (c.x - rb, c.y - rb, rb * 2.0f, rb * 2.0f);

    // knurling / flutes around the skirt
    for (int i = 0; i < flutes; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / (float) flutes;
        const float sx = std::sin (a), cy = -std::cos (a);
        const float lightness = 0.5f + 0.5f * -cy;   // brighter on top
        g.setColour (Colours::white.withAlpha (0.05f + 0.10f * lightness));
        g.drawLine (c.x + sx * rb * 0.80f, c.y + cy * rb * 0.80f, c.x + sx * rb * 0.98f, c.y + cy * rb * 0.98f, 1.0f);
    }

    g.setColour (Colours::black.withAlpha (0.8f));
    g.drawEllipse (c.x - rb, c.y - rb, rb * 2.0f, rb * 2.0f, 1.0f);
}

void VhsLookAndFeel::drawCap (Graphics& g, Point<float> c, float rc)
{
    // machined aluminium cap with concentric "lathe" rings
    ColourGradient cap (Colour (0xfff0f2f5), c.x - rc * 0.7f, c.y - rc, Colour (0xff6f737b), c.x + rc * 0.7f, c.y + rc, false);
    cap.addColour (0.5, Colour (0xffb9bdc4));
    g.setGradientFill (cap);
    g.fillEllipse (c.x - rc, c.y - rc, rc * 2.0f, rc * 2.0f);

    for (float r = rc * 0.25f; r < rc; r += 2.0f)
    {
        g.setColour (((int) r % 4 == 0 ? Colours::white : Colours::black).withAlpha (0.06f));
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 0.8f);
    }
    g.setColour (Colours::black.withAlpha (0.5f));
    g.drawEllipse (c.x - rc, c.y - rc, rc * 2.0f, rc * 2.0f, 1.0f);
}

void VhsLookAndFeel::drawSmallKnob (Graphics& g, Rectangle<float> area, float pos, float a0, float a1, Colour accent)
{
    const float size = jmin (area.getWidth(), area.getHeight());
    const auto  c    = area.getCentre();
    const float R    = size * 0.5f - 2.0f;
    const float ang  = a0 + pos * (a1 - a0);

    // scale ticks 0..10
    for (int i = 0; i <= 10; ++i)
    {
        const float t = (float) i / 10.0f;
        const float a = a0 + t * (a1 - a0);
        const bool major = (i % 5) == 0;
        const bool lit = t <= pos + 0.001f;
        g.setColour (lit ? accent.withAlpha (0.95f) : ui::col::dim.withAlpha (0.6f));
        const float r0 = R * 0.86f, r1 = R * (major ? 1.0f : 0.95f);
        g.drawLine (c.x + std::sin (a) * r0, c.y - std::cos (a) * r0,
                    c.x + std::sin (a) * r1, c.y - std::cos (a) * r1, major ? 1.6f : 1.1f);
    }

    const float rb = R * 0.76f;
    drawKnobBody (g, c, rb, 36);
    const float rc = rb * 0.64f;
    drawCap (g, c, rc);

    // pointer: coloured line running from cap edge across the skirt
    Path p;
    p.addRoundedRectangle (-1.5f, -rb * 0.96f, 3.0f, rb * 0.62f, 1.5f);
    g.setColour (accent);
    g.fillPath (p, AffineTransform::rotation (ang).translated (c.x, c.y));
    // small dimple on the cap
    const float dr = rc * 0.62f;
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillEllipse (c.x + std::sin (ang) * dr - 2.0f, c.y - std::cos (ang) * dr - 2.0f, 4.0f, 4.0f);
}

void VhsLookAndFeel::drawBigKnob (Graphics& g, Rectangle<float> area, float pos, float a0, float a1, Colour)
{
    const float size = jmin (area.getWidth(), area.getHeight());
    const auto  c    = area.getCentre();
    const float R    = size * 0.5f - 2.0f;
    const int   steps = 10;
    const int   lit   = jlimit (1, steps, roundToInt (pos * (float) (steps - 1)) + 1);
    const float ang   = a0 + ((float) (lit - 1) / (float) (steps - 1)) * (a1 - a0);

    // LED ring + numerals
    g.setFont (ui::font (10.0f));
    for (int i = 0; i < steps; ++i)
    {
        const float t = (float) i / (float) (steps - 1);
        const float a = a0 + t * (a1 - a0);
        const auto colour = ui::stripeGradient (t);
        const bool on = i < lit;

        const float rl = R * 0.80f;
        const Point<float> led (c.x + std::sin (a) * rl, c.y - std::cos (a) * rl);
        if (on)
        {
            g.setColour (colour.withAlpha (0.28f));
            g.fillEllipse (led.x - 7.0f, led.y - 7.0f, 14.0f, 14.0f);
        }
        Path p;
        p.addRoundedRectangle (-2.5f, -5.0f, 5.0f, 10.0f, 1.5f);
        g.setColour (on ? colour : colour.withMultipliedBrightness (0.25f).withAlpha (0.6f));
        g.fillPath (p, AffineTransform::rotation (a).translated (led.x, led.y));

        const float rn = R * 0.97f;
        g.setColour (i == lit - 1 ? ui::col::label : ui::col::dim);
        g.drawText (String (i + 1), Rectangle<float> (c.x + std::sin (a) * rn - 9.0f, c.y - std::cos (a) * rn - 6.0f, 18.0f, 12.0f),
                    Justification::centred, false);
    }

    // chunky fluted knob
    const float rb = R * 0.62f;
    drawKnobBody (g, c, rb, 14);
    for (int i = 0; i < 14; ++i)    // raised grip ribs
    {
        const float a = MathConstants<float>::twoPi * (float) i / 14.0f + ang;
        Path rib;
        rib.addRoundedRectangle (-2.2f, -rb, 4.4f, rb * 0.2f, 2.0f);
        g.setColour (Colour (0xff2b2c31));
        g.fillPath (rib, AffineTransform::rotation (a).translated (c.x, c.y));
    }
    const float rc = rb * 0.70f;
    drawCap (g, c, rc);

    Path p;
    p.addRoundedRectangle (-2.0f, -rb * 0.98f, 4.0f, rb * 0.55f, 2.0f);
    g.setColour (ui::stripeGradient ((float) (lit - 1) / (float) (steps - 1)));
    g.fillPath (p, AffineTransform::rotation (ang).translated (c.x, c.y));
}

//==============================================================================
void VhsLookAndFeel::drawComboBox (Graphics& g, int width, int height, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) width, (float) height);
    g.setColour (ui::col::vfdBg);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (box.findColour (ComboBox::outlineColourId));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);

    // arrow
    const float ax = (float) width - 16.0f, ay = (float) height * 0.5f;
    Path tri;
    tri.addTriangle (ax - 5.0f, ay - 3.0f, ax + 5.0f, ay - 3.0f, ax, ay + 4.0f);
    g.setColour (ui::col::vfd);
    g.fillPath (tri);
}

Font VhsLookAndFeel::getComboBoxFont (ComboBox&)      { return ui::font (14.0f).withExtraKerningFactor (0.08f); }
Font VhsLookAndFeel::getPopupMenuFont()               { return ui::font (14.0f); }

void VhsLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (Justification::centredLeft);
}

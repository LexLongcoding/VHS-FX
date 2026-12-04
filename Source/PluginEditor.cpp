#include "PluginEditor.h"
#include "ui/Palette.h"

using namespace juce;

namespace
{
constexpr int kCover = 400;        // width of the cassette-sleeve panel
constexpr int kHw    = 406;        // x where the hardware fascia starts

float textWidth (const Font& f, const String& s)
{
    GlyphArrangement ga;
    ga.addLineOfText (f, s, 0.0f, 0.0f);
    return ga.getBoundingBox (0, -1, true).getWidth();
}
} // namespace

//==============================================================================
MainPanel::MainPanel (VhsFxAudioProcessor& p)
    : proc (p),
      cassette (p),
      vfd (p),
      formatKeys (*p.apvts.getParameter (ParamID::format), { "HI-FI", "LINEAR" }, ui::col::red),
      speedKeys  (*p.apvts.getParameter (ParamID::speed),  { "SP", "LP", "EP" }, ui::col::yellow)
{
    setLookAndFeel (&lnf);
    setSize (kWidth, kHeight);

    addAndMakeVisible (cassette);
    addAndMakeVisible (vfd);
    addAndMakeVisible (formatKeys);
    addAndMakeVisible (speedKeys);

    // ---- presets ------------------------------------------------------------
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > kUserIdBase)                     loadUserPreset (userPresets[id - kUserIdBase - 1]);
        else if (id > 0)                          selectPreset (id - 1);
    };
    addAndMakeVisible (presetBox);

    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (+1); };
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);

    saveButton.setTooltip ("Save the current settings as a user preset");
    saveButton.onClick = [this] { showSaveDialog(); };
    deleteButton.setTooltip ("Delete the selected user preset");
    deleteButton.onClick = [this] { confirmDelete(); };
    addAndMakeVisible (saveButton);
    addAndMakeVisible (deleteButton);

    rebuildPresetMenu();
    vfd.setPresetName (proc.getCurrentPresetName());

    // ---- generations -----------------------------------------------------
    genKnob.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    genKnob.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    genKnob.getProperties().set ("big", true);
    genKnob.setMouseDragSensitivity (220);
    genAttachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ParamID::generations, genKnob);
    genKnob.setDoubleClickReturnValue (true, 3.0);
    genKnob.onValueChange = [this]
    {
        if (genKnob.isMouseButtonDown())
        {
            const int g = roundToInt (genKnob.getValue());
            vfd.showMessage (g == 1 ? String ("GEN 1  MASTER") : "GEN " + String (g) + "  DUB #" + String (g - 1));
        }
    };
    addAndMakeVisible (genKnob);

    // ---- knobs -------------------------------------------------------------
    addKnob (ParamID::saturation, "Saturation", ui::col::red,     { 812, 214, 105, 110 });
    addKnob (ParamID::noise,      "Tape Noise", ui::col::red,     { 917, 214, 105, 110 });

    addKnob (ParamID::noiseColor, "Hiss Tone",  ui::col::yellow,  { 422, 390, 100, 100 });
    addKnob (ParamID::bandwidth,  "Bandwidth",  ui::col::yellow,  { 522, 390, 100, 100 });
    addKnob (ParamID::wow,        "Wow",        ui::col::orange,  { 622, 390, 100, 100 });
    addKnob (ParamID::flutter,    "Flutter",    ui::col::orange,  { 722, 390, 100, 100 });
    addKnob (ParamID::dropouts,   "Dropouts",   ui::col::orange,  { 822, 390, 100, 100 });
    addKnob (ParamID::tracking,   "Tracking",   ui::col::orange,  { 922, 390, 100, 100 });

    addKnob (ParamID::headSwitch, "Head Switch", ui::col::magenta, { 422, 512, 100, 100 });
    addKnob (ParamID::crosstalk,  "Crosstalk",   ui::col::magenta, { 522, 512, 100, 100 });
    addKnob (ParamID::width,      "Width",       ui::col::magenta, { 622, 512, 100, 100 });
    addKnob (ParamID::mix,        "Dry / Wet",   ui::col::purple,  { 822, 512, 100, 100 });
    addKnob (ParamID::output,     "Output",      ui::col::purple,  { 922, 512, 100, 100 });

    renderBackground();
    resized();
}

MainPanel::~MainPanel() { setLookAndFeel (nullptr); }

void MainPanel::addKnob (const char* id, const String& label, Colour accent, Rectangle<int> cell)
{
    auto k = std::make_unique<Knob>();
    k->id = id; k->label = label; k->accent = accent; k->cell = cell;

    auto& s = k->slider;
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    VhsLookAndFeel::setAccent (s, accent);
    k->attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, s);
    if (auto* prm = proc.apvts.getParameter (id))
        s.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));

    auto* kp = k.get();
    s.onValueChange = [this, kp]
    {
        if (kp->slider.isMouseButtonDown())
            if (auto* prm = proc.apvts.getParameter (kp->id))
                vfd.showMessage (kp->label + "  " + prm->getCurrentValueAsText());
    };
    addAndMakeVisible (s);
    knobs.push_back (std::move (k));
}

void MainPanel::selectPreset (int index)
{
    proc.setCurrentProgram (index);
    rebuildPresetMenu();
    vfd.setPresetName (proc.getCurrentPresetName());
}

void MainPanel::loadUserPreset (const String& name)
{
    if (! proc.loadUserPreset (name))
    {
        vfd.showMessage ("LOAD FAILED");
        rebuildPresetMenu();
        return;
    }
    rebuildPresetMenu();
    vfd.setPresetName (proc.getCurrentPresetName());
}

/** FACTORY section (ids 1..N), then USER section (ids kUserIdBase+1..), selection follows the processor. */
void MainPanel::rebuildPresetMenu()
{
    userPresets = proc.getUserPresetNames();

    presetBox.clear (dontSendNotification);
    presetBox.addSectionHeading ("FACTORY");
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);

    if (! userPresets.isEmpty())
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("USER");
        for (int i = 0; i < userPresets.size(); ++i)
            presetBox.addItem (userPresets[i], kUserIdBase + 1 + i);
    }

    const auto current = proc.getCurrentPresetName();
    int selectedId = 0;
    if (proc.isCurrentPresetUser())
    {
        const int idx = userPresets.indexOf (current);
        if (idx >= 0) selectedId = kUserIdBase + 1 + idx;
    }
    else
    {
        selectedId = proc.getCurrentProgram() + 1;
    }

    if (selectedId > 0) presetBox.setSelectedId (selectedId, dontSendNotification);
    else                presetBox.setText (current, dontSendNotification);   // e.g. a deleted user preset

    deleteButton.setEnabled (proc.isCurrentPresetUser() && userPresets.contains (current));
}

void MainPanel::stepPreset (int delta)
{
    Array<int> ids;
    for (int i = 0; i < presetBox.getNumItems(); ++i)
        ids.add (presetBox.getItemId (i));
    if (ids.isEmpty()) return;

    const int pos  = jmax (0, ids.indexOf (presetBox.getSelectedId()));
    const int next = ids[(pos + delta + ids.size()) % ids.size()];
    presetBox.setSelectedId (next, sendNotificationSync);
}

void MainPanel::showSaveDialog()
{
    const auto initial = proc.isCurrentPresetUser() ? proc.getCurrentPresetName() : String ("My Tape");
    showDialog ("SAVE PRESET", "Name this preset:", "Save", true, initial, [this] (const String& entered)
    {
        const auto name = File::createLegalFileName (entered.trim());
        if (name.isEmpty()) return;

        auto doSave = [this, name]
        {
            if (proc.saveUserPreset (name))
            {
                rebuildPresetMenu();
                vfd.setPresetName (name);
                vfd.showMessage ("SAVED");
            }
            else vfd.showMessage ("SAVE FAILED");
        };

        if (proc.userPresetExists (name) && ! (proc.isCurrentPresetUser() && proc.getCurrentPresetName() == name))
            showDialog ("OVERWRITE?", "A preset called \"" + name + "\" already exists. Replace it?", "Replace",
                        false, {}, [doSave] (const String&) { doSave(); });
        else
            doSave();
    });
}

void MainPanel::confirmDelete()
{
    if (! proc.isCurrentPresetUser()) return;
    const auto name = proc.getCurrentPresetName();
    showDialog ("DELETE PRESET", "Delete \"" + name + "\"? This can't be undone.", "Delete", false, {},
                [this, name] (const String&)
                {
                    if (proc.deleteUserPreset (name)) vfd.showMessage ("DELETED");
                    rebuildPresetMenu();
                });
}

void MainPanel::showDialog (const String& title, const String& message, const String& okText,
                            bool withNameField, const String& initialName,
                            std::function<void (const String&)> onOk)
{
    // Shown inside the plugin window (not as a desktop window) so it never hides behind the host.
    auto* w = new AlertWindow (title, message, MessageBoxIconType::NoIcon);
    if (withNameField)
        w->addTextEditor ("name", initialName, {});
    w->addButton (okText, 1, KeyPress (KeyPress::returnKey));
    w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));

    addAndMakeVisible (w);
    w->setCentrePosition (getLocalBounds().getCentre());
    if (withNameField)
        if (auto* ed = w->getTextEditor ("name"))
        {
            ed->selectAll();
            ed->grabKeyboardFocus();
        }

    SafePointer<MainPanel> safe (this);
    w->enterModalState (true, ModalCallbackFunction::create ([safe, w, withNameField, onOk] (int result)
    {
        if (safe == nullptr || result != 1) return;
        onOk (withNameField ? w->getTextEditorContents ("name") : String());
    }), true);
}

void MainPanel::resized()
{
    cassette.setBounds (24, 372, 352, 204);
    vfd.setBounds (422, 16, 600, 116);

    prevButton.setBounds (424, 158, 24, 24);
    presetBox.setBounds (456, 156, 410, 28);
    nextButton.setBounds (872, 158, 24, 24);
    saveButton.setBounds (904, 156, 60, 28);
    deleteButton.setBounds (968, 156, 54, 28);

    formatKeys.setBounds (422, 216, 180, 48);
    speedKeys.setBounds (422, 292, 180, 40);
    genKnob.setBounds (630, 210, 150, 150);

    for (auto& k : knobs)
        k->slider.setBounds (k->cell.withHeight (k->cell.getHeight() - 18).reduced (10, 2));
}

//==============================================================================
void MainPanel::renderBackground()
{
    background = Image (Image::ARGB, kWidth * 2, kHeight * 2, true);
    Graphics g (background);
    g.addTransform (AffineTransform::scale (2.0f));
    paintStatic (g);
}

void MainPanel::paint (Graphics& g)
{
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (background, getLocalBounds().toFloat());
}

void MainPanel::paintStatic (Graphics& g)
{
    const float W = (float) kWidth, H = (float) kHeight;

    // ======================= CASSETTE SLEEVE (left) ===========================
    g.setColour (ui::col::cover);
    g.fillRect (0.0f, 0.0f, (float) kCover, H);
    g.setColour (Colours::white.withAlpha (0.022f));
    for (float y = 0; y < H; y += 3.0f)
        g.fillRect (0.0f, y, (float) kCover, 1.0f);

    g.setColour (ui::col::label);
    g.setFont (ui::font (76.0f).withHorizontalScale (1.06f));
    g.drawText ("VHS FX", 24, 18, 370, 80, Justification::centredLeft, false);
    g.setFont (ui::font (13.0f).withExtraKerningFactor (0.12f));
    g.drawText ("PREMIUM GENERATION LOSS", 30, 92, 360, 18, Justification::centredLeft, false);

    g.setColour (ui::col::purple);
    g.fillRect (30, 118, 196, 26);
    g.setColour (Colours::white);
    g.setFont (ui::font (17.0f).withExtraKerningFactor (0.05f));
    g.drawText ("T-120  HQ", 40, 118, 180, 26, Justification::centredLeft, false);

    g.setColour (ui::col::dim);
    g.setFont (ui::font (10.5f, false));
    g.drawFittedText ("Hi-Fi FM and linear-track tape engines.\nCascaded dubbing up to ten generations.",
                      30, 150, 300, 28, Justification::topLeft, 2);

    // rainbow stripes: horizontal, then breaking 45 degrees down to the right
    {
        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (0, 0, kCover, kHeight);
        const float bend = std::tan (MathConstants<float>::pi / 8.0f) * 10.0f;   // miter offset per band
        for (int i = 0; i < 5; ++i)
        {
            const float yc = 191.0f + 10.0f * (float) i;
            const float xb = 270.0f - bend * (float) i;
            Path stripe;
            stripe.startNewSubPath (-10.0f, yc);
            stripe.lineTo (xb, yc);
            stripe.lineTo (xb + 220.0f, yc + 220.0f);
            g.setColour (ui::stripe (i));
            g.strokePath (stripe, PathStrokeType (10.2f, PathStrokeType::mitered, PathStrokeType::butt));
        }
    }

    // recording-time table, as printed on the back of the sleeve
    g.setColour (ui::col::label);
    g.setFont (ui::font (12.0f).withExtraKerningFactor (0.1f));
    g.drawText ("RECORDING TIME", 30, 262, 220, 16, Justification::centred, false);
    {
        const float tx = 30, ty = 282, colW[4] = { 70, 50, 50, 50 }, rowH = 22;
        g.drawRect (tx, ty, 220.0f, rowH * 2.0f, 1.0f);
        g.drawHorizontalLine ((int) (ty + rowH), tx, tx + 220.0f);
        const char* cells[2][4] = { { "REC MODE", "SP", "LP", "EP" }, { "T-120", "2hr", "4hr", "6hr" } };
        for (int r = 0; r < 2; ++r)
        {
            float x = tx;
            for (int c = 0; c < 4; ++c)
            {
                if (c > 0) g.drawVerticalLine ((int) x, ty, ty + rowH * 2.0f);
                g.setFont (ui::font (r == 0 && c > 0 ? 13.0f : 10.5f));
                g.drawText (cells[r][c], Rectangle<float> (x, ty + (float) r * rowH, colW[c], rowH), Justification::centred, false);
                x += colW[c];
            }
        }
    }
    g.setFont (ui::font (10.0f).withExtraKerningFactor (0.2f));
    g.drawText ("ULTRA HIGH QUALITY", 30, 332, 220, 16, Justification::centred, false);

    // footer
    g.setColour (ui::col::label);
    g.setFont (ui::font (22.0f));
    g.drawText ("120m", 28, 583, 70, 28, Justification::centredLeft, false);
    g.setColour (ui::col::dim);
    g.setFont (ui::font (9.0f).withExtraKerningFactor (0.15f));
    g.drawText ("VIDEOCASSETTE", 92, 591, 110, 14, Justification::centredLeft, false);
    {
        float x = 216.0f;
        g.setFont (ui::font (10.0f).withExtraKerningFactor (0.05f));
        for (auto* tag : { "HQ", "HI-FI", "STEREO" })
        {
            const float w = textWidth (g.getCurrentFont(), tag) + 12.0f;
            g.setColour (ui::col::label);
            g.drawRect (x, 589.0f, w, 18.0f, 1.0f);
            g.drawText (tag, Rectangle<float> (x, 589.0f, w, 18.0f), Justification::centred, false);
            x += w + 6.0f;
        }
    }

    // divider bevel
    {
        ColourGradient bevel (Colour (0xff55585f), (float) kCover, 0, Colour (0xff3a3c42), (float) kHw, 0, false);
        bevel.addColour (0.45, Colour (0xffd8dbe1));
        g.setGradientFill (bevel);
        g.fillRect ((float) kCover, 0.0f, (float) (kHw - kCover), H);
    }

    // ======================= HARDWARE FASCIA (right) ==========================
    g.setGradientFill (ColourGradient (ui::col::panelTop, 0, 0, ui::col::panelBot, 0, H, false));
    g.fillRect ((float) kHw, 0.0f, W - (float) kHw, H);
    {
        Random r (1987);   // brushed-metal grain
        for (int i = 0; i < 1100; ++i)
        {
            g.setColour ((i % 2 ? Colours::white : Colours::black).withAlpha (r.nextFloat() * 0.035f));
            g.fillRect ((float) kHw + r.nextFloat() * 120.0f, r.nextFloat() * H, W - (float) kHw, 0.6f);
        }
    }

    // corner screws
    for (auto pt : { Point<float> (414, 8), Point<float> (1031, 8), Point<float> (414, 611), Point<float> (1031, 611) })
    {
        g.setGradientFill (ColourGradient (Colour (0xffd0d3d8), pt.x - 4, pt.y - 4, Colour (0xff55575d), pt.x + 4, pt.y + 4, false));
        g.fillEllipse (pt.x - 4.0f, pt.y - 4.0f, 8.0f, 8.0f);
        g.setColour (Colours::black.withAlpha (0.7f));
        g.drawLine (pt.x - 3.0f, pt.y + 1.5f, pt.x + 3.0f, pt.y - 1.5f, 1.2f);
    }

    // feature badge under the display
    g.setColour (ui::col::silver.withAlpha (0.6f));
    g.setFont (ui::font (9.5f).withExtraKerningFactor (0.22f));
    g.drawText ("4-HEAD HI-FI STEREO   |   DIGITAL AUTO TRACKING   |   HQ   |   FLYING ERASE HEAD",
                422, 136, 600, 16, Justification::centred, false);

    // section headers: label, hairline, stripe chips
    auto section = [&g] (const String& text, float x, float y, float w)
    {
        g.setFont (ui::font (11.0f).withExtraKerningFactor (0.18f));
        g.setColour (ui::col::silver);
        g.drawText (text, Rectangle<float> (x, y, w, 14.0f), Justification::centredLeft, false);
        const float tw = textWidth (g.getCurrentFont(), text);
        g.setColour (ui::col::silver.withAlpha (0.25f));
        g.fillRect (x + tw + 8.0f, y + 7.0f, jmax (0.0f, w - tw - 64.0f), 1.0f);
        ui::stripeChips (g, x + w - 45.0f, y + 5.5f);
    };
    section ("FORMAT",      422, 196, 180);
    section ("SPEED",       422, 274, 180);
    section ("GENERATIONS", 618, 186, 176);   // sits above the LED ring numerals
    section ("RECORDING",   812, 196, 210);
    section ("TAPE",        422, 372, 192);
    section ("TRANSPORT",   622, 372, 400);
    section ("PLAYBACK",    422, 496, 292);
    section ("OUTPUT",      822, 496, 200);

    // recessed plate behind the Generations knob
    {
        const auto c = Point<float> (705.0f, 285.0f);
        const float r = 82.0f;
        g.setGradientFill (ColourGradient (Colour (0xff0c0c0e), c.x, c.y - r, Colour (0xff2c2d33), c.x, c.y + r, false));
        g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        g.setColour (Colours::white.withAlpha (0.07f));
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.0f);
    }
    g.setColour (ui::col::dim);
    g.setFont (ui::font (9.0f).withExtraKerningFactor (0.15f));
    g.drawText ("COPIES OF COPIES", 630, 364, 150, 12, Justification::centred, false);

    // knob captions
    g.setFont (ui::font (11.0f).withExtraKerningFactor (0.1f));
    g.setColour (ui::col::label);
    for (auto& k : knobs)
        g.drawText (k->label.toUpperCase(), Rectangle<int> (k->cell.getX(), k->cell.getBottom() - 18, k->cell.getWidth(), 16),
                    Justification::centred, false);

    // model plate in the gap between PLAYBACK and OUTPUT
    {
        auto plate = Rectangle<float> (732.0f, 524.0f, 80.0f, 70.0f);
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (plate, 4.0f);
        g.setColour (ui::col::silver.withAlpha (0.25f));
        g.drawRoundedRectangle (plate, 4.0f, 1.0f);
        g.setColour (ui::col::dim);
        g.setFont (ui::font (8.0f).withExtraKerningFactor (0.2f));
        g.drawText ("MODEL", plate.withHeight (22.0f).translated (0, 4), Justification::centred, false);
        g.setColour (ui::col::label);
        g.setFont (ui::font (17.0f).withHorizontalScale (1.05f));
        g.drawText ("FX-120", plate.withTrimmedTop (18.0f).withHeight (26.0f), Justification::centred, false);
        ui::stripeChips (g, plate.getCentreX() - 22.0f, plate.getBottom() - 16.0f);
    }
}

//==============================================================================
VhsFxAudioProcessorEditor::VhsFxAudioProcessorEditor (VhsFxAudioProcessor& p)
    : AudioProcessorEditor (&p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (728, 434, 1560, 930);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) MainPanel::kWidth / (double) MainPanel::kHeight);
    setSize (MainPanel::kWidth, MainPanel::kHeight);
}

void VhsFxAudioProcessorEditor::paint (Graphics& g) { g.fillAll (Colours::black); }

void VhsFxAudioProcessorEditor::resized()
{
    const float scale = (float) getWidth() / (float) MainPanel::kWidth;
    panel.setBounds (0, 0, MainPanel::kWidth, MainPanel::kHeight);
    panel.setTransform (AffineTransform::scale (scale));
}

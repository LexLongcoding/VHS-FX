#!/usr/bin/env python3
"""
Builds docs/VHS-FX-Owners-Manual.pdf.

The version, every control default and the factory preset table are read straight
from the source (CMakeLists.txt, Source/PluginProcessor.cpp, Source/Presets.h), so
the manual stays in step with the plugin. Requires: pip install reportlab pillow
Run from anywhere:  python3 docs/manual/make_manual.py

Panel screenshots live in docs/images/ and are rendered from the real editor.
"""
import os, re
from reportlab.lib.pagesizes import letter
from reportlab.lib.units import inch
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.utils import ImageReader
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer, Table, TableStyle,
                                Image, PageBreak, KeepTogether, NextPageTemplate, CondPageBreak)
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
OUT  = os.path.join(ROOT, "docs", "VHS-FX-Owners-Manual.pdf")
IMG  = os.path.join(ROOT, "docs", "images")
SRC  = os.path.join(ROOT, "Source")
VERSION = re.search(r"project\(VHSFX VERSION ([0-9.]+)", open(os.path.join(ROOT, "CMakeLists.txt")).read()).group(1)

# ---------------------------------------------------------------- fonts & colours (from Source/ui/Palette.h)
FONTS = os.path.join(HERE, "fonts")
pdfmetrics.registerFont(TTFont("Display", os.path.join(FONTS, "ArchivoBlack-Regular.ttf")))
pdfmetrics.registerFont(TTFont("Mono",    os.path.join(FONTS, "ShareTechMono-Regular.ttf")))

YELLOW  = colors.HexColor("#FFC20E")
ORANGE  = colors.HexColor("#FF7A00")
RED     = colors.HexColor("#FF2D3A")
MAGENTA = colors.HexColor("#C42BD9")
PURPLE  = colors.HexColor("#5B2BD9")
STRIPES = [YELLOW, ORANGE, RED, MAGENTA, PURPLE]
COVER   = colors.HexColor("#121214")
PANEL   = colors.HexColor("#2A2B30")
VFD     = colors.HexColor("#6FF7E6")
AMBER   = colors.HexColor("#FFB347")
SILVER  = colors.HexColor("#C9CCD2")
INK     = colors.HexColor("#1B1C21")
SOFT    = colors.HexColor("#F3F3F6")
RULE    = colors.HexColor("#DADBE0")
MUTED   = colors.HexColor("#6B6E78")
VFDDARK = colors.HexColor("#0E6E66")   # readable cyan on white

S = {
    "h1":   ParagraphStyle("h1", fontName="Display", fontSize=20, leading=25, textColor=INK, spaceBefore=2, spaceAfter=10),
    "h2":   ParagraphStyle("h2", fontName="Display", fontSize=12.5, leading=17, textColor=PURPLE, spaceBefore=12, spaceAfter=5),
    "h3":   ParagraphStyle("h3", fontName="Helvetica-Bold", fontSize=10.5, leading=14, textColor=INK, spaceBefore=8, spaceAfter=3),
    "body": ParagraphStyle("body", fontName="Helvetica", fontSize=9.6, leading=13.6, textColor=INK, spaceAfter=6),
    "bul":  ParagraphStyle("bul", fontName="Helvetica", fontSize=9.6, leading=13.4, textColor=INK, leftIndent=14,
                           bulletIndent=3, spaceAfter=2.5),
    "cell": ParagraphStyle("cell", fontName="Helvetica", fontSize=8.6, leading=11, textColor=INK),
    "head": ParagraphStyle("head", fontName="Mono", fontSize=8.8, leading=11, textColor=colors.white),
    "cap":  ParagraphStyle("cap", fontName="Helvetica-Oblique", fontSize=8.4, leading=11, textColor=MUTED,
                           alignment=TA_CENTER, spaceBefore=3, spaceAfter=10),
    "note": ParagraphStyle("note", fontName="Helvetica", fontSize=9, leading=12.6, textColor=INK),
    "toc":  ParagraphStyle("toc", fontName="Helvetica", fontSize=10.5, leading=18.5, textColor=INK),
    "code": ParagraphStyle("code", fontName="Mono", fontSize=9.4, leading=13, textColor=VFD),
}

def P(t, s="body"): return Paragraph(t, S[s])
def bullets(items): return [Paragraph(i, S["bul"], bulletText="\u2022") for i in items]
def mono(t): return f"<font face='Mono'>{t}</font>"

def note(text, colour=PURPLE):
    t = Table([[Paragraph(text, S["note"])]], colWidths=[6.5 * inch])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), SOFT), ("LINEBEFORE", (0, 0), (0, -1), 3, colour),
                           ("LEFTPADDING", (0, 0), (-1, -1), 10), ("RIGHTPADDING", (0, 0), (-1, -1), 10),
                           ("TOPPADDING", (0, 0), (-1, -1), 7), ("BOTTOMPADDING", (0, 0), (-1, -1), 7)]))
    return t

def code(lines):
    t = Table([[Paragraph("<br/>".join(lines), S["code"])]], colWidths=[6.5 * inch])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), colors.HexColor("#050A0C")),
                           ("LEFTPADDING", (0, 0), (-1, -1), 10), ("TOPPADDING", (0, 0), (-1, -1), 7),
                           ("BOTTOMPADDING", (0, 0), (-1, -1), 7)]))
    return t

def table(rows, widths, header=True, accent=PANEL):
    data = []
    for r, row in enumerate(rows):
        style = "head" if (header and r == 0) else "cell"
        data.append([c if not isinstance(c, str) else Paragraph(c, S[style]) for c in row])
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    st = [("VALIGN", (0, 0), (-1, -1), "TOP"), ("LINEBELOW", (0, 0), (-1, -1), 0.4, RULE),
          ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
          ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5)]
    if header:
        st += [("BACKGROUND", (0, 0), (-1, 0), accent)]
    for r in range(1 if header else 0, len(rows)):
        if r % 2 == 0:
            st.append(("BACKGROUND", (0, r), (-1, r), SOFT))
    t.setStyle(TableStyle(st))
    return t

def shot(name, width=6.5 * inch, caption=None):
    path = os.path.join(IMG, name)
    iw, ih = ImageReader(path).getSize()
    out = [Image(path, width=width, height=width * ih / iw)]
    if caption: out.append(P(caption, "cap"))
    return KeepTogether(out)

# ---------------------------------------------------------------- data from source
proc = open(os.path.join(SRC, "PluginProcessor.cpp")).read()
DEFAULTS = {name: float(v) for name, v in re.findall(r'pct \(ParamID::\w+,\s*"([^"]+)",\s*([0-9.]+)f\)', proc)}
DEFAULTS["Dry/Wet"] = DEFAULTS.get("Dry/Wet", 1.0)
GEN_DEFAULT = int(float(re.search(r'"Generations",\s*juce::NormalisableRange<float> \([^)]*\),\s*([0-9.]+)f', proc).group(1)))

def dflt(name): return f"{round(DEFAULTS[name] * 100)}%"

PRESET_RE = re.compile(r'\{\s*"([^"]+)",\s*(\d),\s*(\d),\s*([0-9.]+)f?,')
PRESETS = [(n, int(f), int(s), int(float(g))) for n, f, s, g in
           PRESET_RE.findall(open(os.path.join(SRC, "Presets.h")).read())]
PRESET_CHAR = {
    "First Generation VHS": "A clean starting point: gentle VHS tone with light hiss",
    "Home Video": "A camcorder tape played back on the family VCR: soft, noisy and imperfect",
    "5th Generation Dub": "A copied bootleg: clearly darker and hissier",
    "Dubbing - 10th Gen": "The copy of a copy of a copy, at maximum generation loss",
    "Worn Rental Tape": "A tape everyone in town has watched: wobble, dropouts, tracking trouble",
    "Tracking Problems": "Frequent mistracking: crackle, warble and hiccups",
    "Extended Play Recording": "Six hours on one tape: very dull, narrow stereo, more wobble",
    "Mono Linear Track": "Mono audio, like a basic VCR",
    "1989 Music Video": "Taped off TV: wide and glossy, with a little grit and buzz",
    "VHS Hi-Fi Master": "The format at its best, with subtle analog colour",
    "Studio Hi-Fi": "Subtle character with a 70% wet mix, for parallel use on a bus",
    "Hi-Fi Dub Chain": "Hi-Fi copied several times: the breathing noise floor and buzz pile up",
}

# ---------------------------------------------------------------- page decoration
def stripe_rule(c, x, y, w, h):
    seg = w / 5.0
    for i, col in enumerate(STRIPES):
        c.setFillColor(col); c.rect(x + i * seg, y, seg + 0.3, h, stroke=0, fill=1)

def chips(c, x, y, w=7, h=3, gap=2):
    for i, col in enumerate(STRIPES):
        c.setFillColor(col); c.rect(x + i * (w + gap), y, w, h, stroke=0, fill=1)

def on_cover(c, doc):
    w, h = letter
    c.setFillColor(COVER); c.rect(0, 0, w, h, stroke=0, fill=1)
    c.setFillColor(colors.Color(1, 1, 1, alpha=0.025))
    for y in range(0, int(h), 3): c.rect(0, y, w, 1, stroke=0, fill=1)

    # the sleeve's diagonal stripe band, running off the right edge
    band_top, sh = h - 3.35 * inch, 13
    for i, col in enumerate(STRIPES):
        y0 = band_top - i * sh
        p = c.beginPath()
        p.moveTo(0, y0); p.lineTo(w * 0.62 + i * sh * 0.0, y0)
        p.lineTo(w + 40, y0 - (w * 0.38 + 40)); p.lineTo(w + 40, y0 - (w * 0.38 + 40) - sh)
        p.lineTo(w * 0.62 - sh * 0.0, y0 - sh); p.lineTo(0, y0 - sh); p.close()
        c.setFillColor(col); c.drawPath(p, stroke=0, fill=1)

    x = 0.75 * inch
    c.setFillColor(colors.HexColor("#F0F1F4")); c.setFont("Display", 76)
    c.drawString(x - 4, h - 1.75 * inch, "VHS FX")
    c.setFillColor(colors.HexColor("#ECEEF2")); c.setFont("Helvetica-Bold", 13)
    c.drawString(x, h - 2.12 * inch, "P R E M I U M   G E N E R A T I O N   L O S S")
    c.setFillColor(PURPLE); c.rect(x, h - 2.62 * inch, 2.35 * inch, 0.33 * inch, stroke=0, fill=1)
    c.setFillColor(colors.white); c.setFont("Helvetica-Bold", 14)
    c.drawString(x + 10, h - 2.53 * inch, "T-120   HQ")

    c.setFont("Display", 24); c.setFillColor(colors.white)
    c.drawString(x, h - 4.55 * inch, "OWNER'S MANUAL")
    c.setFont("Mono", 11); c.setFillColor(VFD)
    c.drawString(x + 2, h - 4.88 * inch, f"MODEL FX-120  //  VERSION {VERSION}  //  VST3 + AU + STANDALONE")

    img = os.path.join(IMG, "panel_linear.png")
    iw0, ih0 = ImageReader(img).getSize()
    iw = w - 1.5 * inch; ih = iw * ih0 / iw0
    y_img = 1.35 * inch
    c.drawImage(img, x, y_img, iw, ih)
    c.setStrokeColor(colors.HexColor("#3A3B42")); c.setLineWidth(1); c.rect(x, y_img, iw, ih)

    c.setFont("Mono", 8.5); c.setFillColor(colors.HexColor("#858891"))
    c.drawString(x + 2, 0.8 * inch, "VHS AUDIO DEGRADATION PROCESSOR  //  HI-FI + LINEAR  //  GITHUB.COM/LEXLONGCODING/VHS-FX")
    chips(c, w - 0.75 * inch - 43, 0.8 * inch + 2)

def on_page(c, doc):
    w, h = letter
    c.setFillColor(COVER); c.rect(0, h - 0.42 * inch, w, 0.42 * inch, stroke=0, fill=1)
    c.setFont("Display", 11.5); c.setFillColor(colors.white); c.drawString(0.75 * inch, h - 0.285 * inch, "VHS FX")
    chips(c, 0.75 * inch + pdfmetrics.stringWidth("VHS FX", "Display", 11.5) + 8, h - 0.24 * inch, 6, 2.5, 2)
    c.setFont("Mono", 8.5); c.setFillColor(SILVER)
    c.drawRightString(w - 0.75 * inch, h - 0.28 * inch, "OWNER'S MANUAL  //  v" + VERSION)
    stripe_rule(c, 0, h - 0.45 * inch, w, 2.2)
    c.setFont("Mono", 8.5); c.setFillColor(MUTED)
    c.drawCentredString(w / 2, 0.45 * inch, str(doc.page))

# ---------------------------------------------------------------- content
story = [NextPageTemplate("body"), PageBreak()]

story += [P("Contents", "h1")]
toc = ["1  Introduction", "2  Installation", "3  Quick start", "4  The front panel", "5  Controls reference",
       "6  The display and the cassette window", "7  Presets", "8  Recipes", "9  Tips and things to know",
       "10  Troubleshooting", "11  Specifications"]
story += [P(t, "toc") for t in toc]
story += [Spacer(1, 14), note("<b>In a hurry?</b> Sections 2 and 3 get you from download to hearing your first dub in "
                              "a couple of minutes. Everything after that is reference you can dip into.", ORANGE),
          PageBreak()]

# 1 introduction
story += [P("1  Introduction", "h1"),
          P("VHS FX recreates what happens to sound on videotape: the softened top end, the hiss, the slow pitch drift, "
            "the moments where the tape gets worn or the heads lose track. It also recreates what happens when a tape "
            "gets <b>copied again and again</b>."),
          P("VHS recorded audio in two very different ways, and VHS FX gives you both:"),
          table([["FORMAT", "WHAT IT WAS", "WHAT IT SOUNDS LIKE"],
                 ["<b>Linear</b>", "The original audio track, written along the edge of the tape by a fixed head",
                  "Dull, hissy, wobbly. The sound most people think of as \"VHS\"."],
                 ["<b>Hi-Fi</b>", "The later FM system, recorded by the spinning video heads",
                  "Surprisingly clean and wide, with a subtle \"breathing\" noise floor, a faint buzz and the odd "
                  "tracking glitch"]], [0.9 * inch, 2.6 * inch, 3.0 * inch]),
          Spacer(1, 8),
          P("The <b>Generations</b> control is what makes VHS FX different. Each step adds another complete "
            "record-and-playback pass, through a different virtual deck with its own small flaws. The damage builds "
            "up the way a real chain of dubs does, not as one effect getting louder."),
          P("What's inside", "h2")]
story += bullets([
    "<b>Two tape engines</b> - Linear and Hi-Fi, modelled separately rather than as one model at two settings.",
    "<b>Three tape speeds</b> - SP, LP and EP, each trading recording time for quality.",
    "<b>Up to ten generations</b> - a true cascade of independent decks, crossfaded smoothly as you turn the knob.",
    "<b>Transport faults</b> - wow, flutter, dropouts and tracking errors, plus head-switching buzz and crosstalk.",
    f"<b>{len(PRESETS)} factory presets</b> and your own user presets.",
    "<b>A live front panel</b> - a VFD display with meters and a tape counter, and a cassette window that spins, "
    "wobbles and tears with the sound.",
])
story += [PageBreak()]

# 2 installation
story += [P("2  Installation", "h1"),
          P("VHS FX comes as a <b>VST3 plug-in</b> (plus <b>AU</b> on macOS) that you load in a DAW, and a "
            "<b>Standalone</b> app you can try without one. Ready-made builds for Windows, macOS and Linux are attached "
            "to each release on GitHub."),
          P("Installing the plug-in", "h2"),
          P("Unzip the download and copy <b>" + mono("VHS FX.vst3") + "</b> to your system's plug-in folder:"),
          table([["SYSTEM", "FOLDER"],
                 ["Windows", mono("C:\\Program Files\\Common Files\\VST3\\")],
                 ["macOS", mono("~/Library/Audio/Plug-Ins/VST3/") + "  (AU: " + mono("~/Library/Audio/Plug-Ins/Components/") + ")"],
                 ["Linux", mono("~/.vst3/")]], [1.1 * inch, 5.4 * inch]),
          Spacer(1, 6),
          P("Then rescan plug-ins in your DAW. VHS FX appears under the maker name <b>VHS FX Audio</b>, in the "
            "Fx / Distortion category."),
          note("<b>macOS:</b> the builds aren't signed or notarized. If macOS blocks the plug-in, run " +
               mono("xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/\"VHS FX.vst3\"") +
               " (and the same for the " + mono(".component") + "), or approve it in <b>System Settings > Privacy "
               "&amp; Security</b>, then restart your DAW.", ORANGE),
          P("Standalone app", "h2"),
          P("The Standalone runs without a DAW. To choose your audio input and output, use its <b>Options</b> button at "
            "the top of the window."),
          P("Building from source", "h2"),
          P("See the README for full build steps. In short, from the project folder:"),
          code(["cmake -B build -DCMAKE_BUILD_TYPE=Release", "cmake --build build --config Release"]),
          Spacer(1, 4),
          P("The plug-in ends up in " + mono("build/VHSFX_artefacts/Release/VST3/VHS FX.vst3") + " and the Standalone "
            "in " + mono("build/VHSFX_artefacts/Release/Standalone/") + "."),
          PageBreak()]

# 3 quick start
story += [P("3  Quick start", "h1")]
story += bullets([
    "<b>1. Load it.</b> Put <b>VHS FX</b> on a track or bus: drums, a synth pad, vocals or a whole mix.",
    "<b>2. Pick a starting point.</b> Open the preset menu (the cyan bar under the display) and choose "
    "<b>First Generation VHS</b>.",
    "<b>3. Press play.</b> The cassette starts spinning and the display shows <b>PLAY</b>.",
    "<b>4. Dub it.</b> Turn the big <b>GENERATIONS</b> knob up one step at a time and listen. With each dub the top end "
    "gets darker, the hiss rises and the pitch wanders more.",
    "<b>5. Switch formats.</b> Press <b>HI-FI</b> to hear the cleaner Hi-Fi format, then <b>LINEAR</b> to go back.",
    "<b>6. Blend.</b> Turn <b>DRY / WET</b> down if you want to mix the effect with the original.",
])
story += [Spacer(1, 10),
          note("<b>Turn it freely.</b> Generations can be moved or automated during playback. The plug-in's delay stays "
               "the same at every setting, so your DAW never has to re-sync.", VFDDARK),
          PageBreak()]

# 4 front panel
story += [P("4  The front panel", "h1"),
          shot("panel_linear.png", caption="The front panel in Linear mode, playing the Worn Rental Tape preset at "
                                           "generation 4."),
          P("The <b>left half</b> is the cassette sleeve. It's decoration, apart from the live cassette window. "
            "The <b>right half</b> is the deck, where all the controls are."),
          table([["AREA", "WHAT'S THERE"],
                 ["<b>VFD display</b>", "Transport, format, speed, the generation number, counter, meters and the "
                                        "preset name (section 6)."],
                 ["<b>Preset bar</b>", "The preset menu, the arrows that step through presets, and SAVE / DEL "
                                       "(section 7)."],
                 ["<b>Format / Speed</b>", "Piano-key switches for HI-FI / LINEAR and SP / LP / EP."],
                 ["<b>Generations</b>", "The big centre knob, with an LED ring showing generations 1 to 10."],
                 ["<b>Recording, Tape, Transport, Playback, Output</b>", "The knob sections, described in section 5."],
                 ["<b>Cassette window</b>", "The live tape on the sleeve: reels, label and tracking glitches."]],
                [1.9 * inch, 4.6 * inch]),
          P("Using the controls", "h2")]
story += bullets([
    "<b>Knobs:</b> drag up or down (or left or right) to turn them. The mouse wheel also works.",
    "<b>Double-click</b> any knob to reset it to its default.",
    "<b>While you drag a knob,</b> its exact value appears in amber on the bottom line of the display.",
    "<b>Piano keys</b> (Format and Speed) latch down when selected, and their LED lights up.",
    "<b>Resizing:</b> drag the bottom-right corner of the window. The panel scales and keeps its shape.",
])
story += [PageBreak()]

# 5 controls
def ctl(rows, accent=PANEL, title=None):
    t = table([["KNOB", "DEFAULT", "WHAT IT DOES"]] + rows, [1.25 * inch, 0.75 * inch, 4.5 * inch], accent=accent)
    return KeepTogether([P(title, "h2"), t]) if title else t

story += [P("5  Controls reference", "h1"),
          P("FORMAT  <font face='Mono' size='9' color='#6B6E78'>// HI-FI / LINEAR</font>", "h2"),
          P("Chooses the tape engine. These are two separate models, not one model at two settings.")]
story += bullets([
    "<b>LINEAR:</b> roughly 70 Hz-10 kHz at SP. Strong hiss, obvious wow and flutter, a slight time offset between left "
    "and right, and bleed between the two channels. Dropouts take out the highs first.",
    "<b>HI-FI:</b> roughly 20 Hz-19 kHz, with almost no wow or flutter. Its noise reduction lets the hiss nearly vanish "
    "in quiet passages and rise under loud ones (the \"breathing\"). When tracking fails, the sound drops out to a "
    "narrow, noisy version of itself, just as real Hi-Fi decks fell back to the linear track.",
])
story += [P("Switching format fades the effect out and back in over a few milliseconds, so it never clicks."),
          P("SPEED  <font face='Mono' size='9' color='#6B6E78'>// SP / LP / EP</font>", "h2"),
          P("VHS tapes could record 2, 4 or 6 hours by running the tape slower, and slower tape costs quality."),
          table([["SPEED", "LINEAR TOP END", "EXTRA HISS", "WOW &amp; FLUTTER", "DROPOUTS"],
                 ["<b>SP</b> (standard play)", "~10 kHz", "-", "×1.0", "×1.0"],
                 ["<b>LP</b> (long play)", "~7 kHz", "+2.5 dB", "×1.3", "×1.3"],
                 ["<b>EP</b> (extended play)", "~5 kHz", "+5 dB", "×1.7", "×1.6"]],
                [1.7 * inch, 1.3 * inch, 1.1 * inch, 1.3 * inch, 1.1 * inch]),
          Spacer(1, 6),
          P("Hi-Fi barely changes with speed: you get slightly more noise, and more tracking trouble in EP. The "
            "cassette's reels also turn slower at LP and EP."),
          P(f"GENERATIONS  <font face='Mono' size='9' color='#6B6E78'>// 1 TO 10, DEFAULT {GEN_DEFAULT}</font>", "h2"),
          P("The number of tape passes the sound goes through, one after another.")]
story += bullets([
    "<b>1</b> = the master tape (one record and playback)",
    "<b>2</b> = a copy of the master (\"DUB #1\")",
    "<b>10</b> = a copy of a copy of a copy... nine times over",
])
story += [P("Each pass has its own slightly different settings: filter frequencies, emphasis mismatch, noise-reduction "
            "error, wow speed and head alignment. That makes the build-up sound natural. Moving the knob crossfades "
            "smoothly between generations, so you can automate it."),
          note("<b>What to expect:</b> generations 1-2 add subtle character. Generations 3-5 sound like a well-loved "
               "copy. Generations 6-10 are heavily degraded, with Linear getting very dark and hissy.", MAGENTA)]

story += [ctl(title="RECORDING", rows=[["<b>SATURATION</b>", dflt("Saturation"),
                "How hard the signal drives the record head. It adds warmth and gentle compression, then soft "
                "distortion. High frequencies saturate first, as on real tape. Linear distorts more readily than Hi-Fi."],
               ["<b>TAPE NOISE</b>", dflt("Tape Noise"),
                "The hiss level, added on every pass, so it builds up with Generations. In Hi-Fi the hiss \"breathes\" "
                "with the music instead of sitting at a steady level."]], accent=RED),
          ctl(title="TAPE", rows=[["<b>HISS TONE</b>", dflt("Noise Color"), "Changes the hiss from dark and rumbly (0%) to bright and fizzy (100%)."],
               ["<b>BANDWIDTH</b>", dflt("Bandwidth"),
                "Scales the format's frequency range. 50% is the accurate setting. Lower narrows it, down to half "
                "(darker and thinner); higher widens it, up to double."]], accent=colors.HexColor("#B07A00")),
          ctl(title="TRANSPORT", rows=[["<b>WOW</b>", dflt("Wow"),
                "Slow pitch drift (about 0.5-1 Hz), mixing a steady wobble with random wander. At 100% in Linear SP it "
                "reaches about ±1.2%, which is seasick territory."],
               ["<b>FLUTTER</b>", dflt("Flutter"),
                "Fast, subtle pitch shimmer (8-14 Hz) that makes sustained notes sound slightly grainy."],
               ["<b>DROPOUTS</b>", dflt("Dropouts"),
                "Random brief losses of signal where the oxide is worn. In Linear they are short, muffled dips. In "
                "Hi-Fi they are very short bursts and pops."],
               ["<b>TRACKING</b>", dflt("Tracking"),
                "Random spells of mistracking, lasting about 0.1-0.6 seconds. Linear goes wobbly and crackly, with "
                "small pitch hiccups. Hi-Fi drops out to a narrow, noisy fallback sound."]], accent=ORANGE),
          Spacer(1, 4),
          P("Wow and Flutter in Hi-Fi mode work at only 8% of their Linear strength, because real Hi-Fi decks were very "
            "stable. If you want obvious wobble, use Linear."),
          ctl(title="PLAYBACK", rows=[["<b>HEAD SWITCH</b>", dflt("Head Switch"),
                "The faint 60 Hz buzz made by the spinning video heads switching over. In Hi-Fi it mostly rides along "
                "under the music, as it did on real decks."],
               ["<b>CROSSTALK</b>", dflt("Crosstalk"),
                "Bleed between the left and right channels. Linear's tracks sat right next to each other, so it bleeds "
                "much more than Hi-Fi. The bleed builds up with each generation."],
               ["<b>WIDTH</b>", "100%",
                "Stereo width. 0% is mono (many VCRs only recorded mono audio), 100% leaves the width unchanged, and "
                "200% is extra wide. Linear also adds a slow wander to the stereo image."]], accent=MAGENTA),
          ctl(title="OUTPUT", rows=[["<b>DRY / WET</b>", dflt("Dry/Wet"),
                "Blends the original with the processed sound: 0% is fully dry and 100% is fully wet. The original is "
                "delayed to stay in time with the processed sound, so blending doesn't cause phasey comb filtering."],
               ["<b>OUTPUT</b>", "0 dB",
                "Final level, from -24 to +12 dB. The level stays fairly steady across generations, but heavy "
                "Saturation can change loudness."]], accent=PURPLE),
          PageBreak()]

# 6 display
story += [P("6  The display and the cassette window", "h1"),
          shot("vfd_display.png", caption="The VFD display: transport and format on the left, generation in the "
                                          "middle, counter, meters and preset name on the right."),
          table([["INDICATOR", "MEANING"],
                 ["<b>PLAY</b>", "The tape is rolling, either because your DAW is playing or because audio is coming in"],
                 ["<b>REC</b> (blinking amber)", "A dub is being made (Generations is 2 or more and audio is playing)"],
                 ["<b>HI-FI / LINEAR</b>", "Current format"],
                 ["<b>SP / LP / EP</b>", "Current tape speed"],
                 ["<b>STEREO / MONO</b>", "Shows MONO when Width is at 0%"],
                 ["<b>DUB</b>", "Lit when Generations is 2 or more"],
                 ["<b>GENERATION 01-10</b>", "The current generation, in 7-segment digits"],
                 ["<b>TRACKING</b> (flashing amber)", "A dropout or tracking error is happening right now"],
                 ["<b>COUNTER</b>", "Tape counter (h:mm:ss). It runs while audio plays and starts from zero each "
                                    "time the plug-in loads."],
                 ["<b>L / R meters</b>", "Output level from -48 to 0 dB. The last three segments (amber) are close "
                                         "to clipping."],
                 ["<b>Bottom line</b>", "The current preset name, or (in amber) the value of the knob you're turning"]],
                [1.9 * inch, 4.6 * inch]),
          CondPageBreak(3.6 * inch),
          P("The cassette window", "h2"),
          Table([[Image(os.path.join(IMG, "cassette_window.png"), width=2.6 * inch, height=2.6 * inch * 410 / 707),
                  bullets([
                      "The <b>reels spin</b> while audio plays and coast to a stop when it stops. The fuller reel turns "
                      "more slowly, like real tape.",
                      "They turn <b>slower at LP and EP</b>, and <b>wobble</b> as you raise Wow (much less in Hi-Fi).",
                      "The <b>label</b> reads <b>MASTER</b> at generation 1 and <b>DUB #1</b>, <b>DUB #2</b> and so "
                      "on above that.",
                      "Top left shows <b>PLAY</b> or <b>STOP</b> in VCR on-screen style; top right shows the speed.",
                      "When a dropout or tracking error happens, the picture <b>tears with white tracking lines</b> and "
                      "a <b>TRACKING</b> meter appears. You see the glitches as you hear them.",
                  ])]],
                colWidths=[2.8 * inch, 3.7 * inch],
                style=TableStyle([("VALIGN", (0, 0), (-1, -1), "TOP"), ("LEFTPADDING", (0, 0), (-1, -1), 0)])),
          PageBreak()]

# 7 presets
FMT = {0: "Hi-Fi", 1: "Linear"}; SPD = {0: "SP", 1: "LP", 2: "EP"}
story += [P("7  Presets", "h1"),
          P("Choose them from the preset menu, or step through with the arrows. The menu has two sections: "
            "<b>FACTORY</b> (below) and <b>USER</b> (your own saved presets). Picking a preset changes every control."),
          table([["PRESET", "FORMAT", "SPEED", "GEN", "CHARACTER"]] +
                [[f"<b>{n}</b>", FMT[f], SPD[s], str(g), PRESET_CHAR.get(n, "")] for n, f, s, g in PRESETS],
                [1.65 * inch, 0.6 * inch, 0.5 * inch, 0.4 * inch, 3.35 * inch]),
          P("Saving your own presets", "h2")]
story += bullets([
    "<b>1.</b> Set the controls the way you like.",
    "<b>2.</b> Click <b>SAVE</b> (right of the preset menu), type a name and press <b>Save</b> (or Enter).",
    "<b>3.</b> Your preset appears in the <b>USER</b> section of the menu, and its name shows on the display.",
])
story += bullets([
    "<b>Update a preset:</b> load it, make changes and click <b>SAVE</b> again, keeping the same name.",
    "<b>Name already taken:</b> VHS FX asks before replacing another preset of that name.",
    "<b>Delete:</b> load the user preset and click <b>DEL</b>. Factory presets can't be deleted.",
    "Your DAW project also remembers the settings and the preset name, even if you never saved a preset.",
])
story += [P("Where presets are stored", "h3"),
          table([["SYSTEM", "PRESET FOLDER"],
                 ["Windows", mono("%APPDATA%\\VHS FX\\Presets")],
                 ["macOS", mono("~/Library/Application Support/VHS FX/Presets")],
                 ["Linux", mono("~/.config/VHS FX/Presets")]], [1.1 * inch, 5.4 * inch]),
          P("User presets are small " + mono(".vhsfx") + " files, so you can back them up, copy them to another "
            "computer or share them."),
          PageBreak()]

# 8 recipes
story += [P("8  Recipes", "h1"),
          shot("panel_hifi.png", width=5.2 * inch, caption="Hi-Fi mode with the 1989 Music Video preset."),
          table([["RECIPE", "SETTINGS", "GOOD FOR"],
                 ["<b>Lo-fi drum bus</b>", "Linear, SP, Generations 2-3, Saturation 45%, Tape Noise 20%, Wow 5%, "
                                           "Flutter 10%, Dry/Wet 60%", "Keeps the punch, softens cymbals, adds glue"],
                 ["<b>Dreamy pad wobble</b>", "Linear, LP, Generations 2, Wow 40%, Flutter 25%, Bandwidth 40%, "
                                              "Width 120%", "Long chords and ambient textures"],
                 ["<b>Faded memory vocal</b>", "Linear, EP, Generations 6, Tape Noise 35%, Hiss Tone 35%, Width 0% "
                                               "(mono), Tracking 15%", "Intros, interludes, \"found tape\" moments"],
                 ["<b>Polished 80s sheen</b>", "Hi-Fi, SP, Generations 1, Saturation 30%, Tape Noise 10%, Head Switch "
                                               "10%, Dry/Wet 50-70%", "Subtle enough for a whole mix"],
                 ["<b>Broken tape transition</b>", "Any preset, then automate Tracking 0 to 100% and Generations 1 to "
                                                   "10 over a few bars; add Dropouts for chaos",
                  "Builds, breakdowns and endings"]],
                [1.45 * inch, 3.35 * inch, 1.7 * inch]),
          PageBreak()]

# 9 tips
story += [P("9  Tips and things to know", "h1")]
story += bullets([
    "<b>Delay and timing (automatic):</b> every generation runs the sound through a short \"tape path\" of about "
    "12 ms, which wow and flutter need in order to bend the pitch. VHS FX always pads the signal to the full "
    "ten-generation length (about <b>120 ms</b>), whatever Generations is set to, and reports that fixed delay to your "
    "DAW. The DAW shifts the track earlier to compensate, so it stays in time with everything else, and because the "
    "delay never changes you can turn or automate Generations during playback without the DAW having to re-sync.",
    "<b>Bypass stays in time:</b> when the DAW bypasses the plug-in, the original sound is delayed by the same amount, "
    "so switching bypass on and off doesn't jump.",
    "<b>Live monitoring</b> through the plug-in (for example while recording) will hear the delay, so monitor without "
    "the plug-in while tracking.",
    "<b>Generation changes are smooth</b> but take about a quarter of a second to settle. That's fine for automation, "
    "but don't expect instant jumps.",
    "<b>Hi-Fi hiss in silence:</b> with Hi-Fi the hiss nearly disappears when nothing is playing. That's the noise "
    "reduction working, not a fault.",
    "<b>Each generation is a different deck,</b> but the decks are the same in every instance, so two copies of VHS FX "
    "with the same settings sound the same - useful for matched stereo pairs and recalls.",
    "<b>Gain staging:</b> at high Saturation, check the meters and use Output to match levels when comparing against "
    "bypass.",
    "<b>CPU:</b> ten generations is more work than one. It's still light, but if a large session gets tight, use fewer "
    "generations on less important tracks.",
])

# 10 troubleshooting
story += [Spacer(1, 6), P("10  Troubleshooting", "h1")]
trouble = [
    ("Plug-in doesn't appear in my DAW", "Check that VHS FX.vst3 is in the correct VST3 folder (section 2), then rescan "
                                         "plug-ins. On macOS, unsigned builds may need approving (section 2)."),
    ("The cassette doesn't spin", "It spins when your DAW is playing or audio is coming in. Check the track is armed or "
                                  "receiving signal."),
    ("Too much wobble / seasick", "Lower Wow, use SP, or switch to Hi-Fi. Also check Generations: wobble builds up "
                                  "with each pass."),
    ("Too dark, even at Generation 1", "Raise Bandwidth above 50%, use SP, or switch to Hi-Fi."),
    ("Clicks or crackles I didn't want", "Turn down Dropouts and Tracking. Both add random events on purpose."),
    ("Hum / buzz", "That's Head Switch. Turn it down to 0% to remove it."),
    ("Out of time with other tracks", "Make sure your DAW's plug-in delay compensation is switched on (it usually is by "
                                      "default)."),
    ("The window is too big or too small", "Drag the bottom-right corner to resize."),
]
story += [table([["PROBLEM", "WHAT TO DO"]] + [[f"<b>{a}</b>", b] for a, b in trouble], [2.1 * inch, 4.4 * inch])]
story += [PageBreak()]

# 11 specs
story += [P("11  Specifications", "h1"),
          table([["", ""],
                 ["<b>Formats</b>", "VST3, AU (macOS), Standalone"],
                 ["<b>Channels</b>", "Mono or stereo (input matches output)"],
                 ["<b>Internal processing</b>", "2× oversampled, 32-bit float"],
                 ["<b>Generations</b>", "1-10, each a full independent record and playback pass"],
                 ["<b>Linear bandwidth (SP / LP / EP)</b>", "~70 Hz-10 kHz / ~90 Hz-7 kHz / ~110 Hz-5 kHz (single "
                                                            "generation, Bandwidth 50%)"],
                 ["<b>Hi-Fi bandwidth</b>", "~20 Hz-19 kHz"],
                 ["<b>Noise floor, generation 1</b>", "Linear about -63 dBFS, Hi-Fi about -83 dBFS (default noise)"],
                 ["<b>Wow &amp; flutter (defaults)</b>", "Linear about ±0.10%, Hi-Fi about ±0.02%"],
                 ["<b>Head-switch buzz</b>", "59.94 Hz (NTSC field rate)"],
                 ["<b>Reported latency</b>", "A fixed ~120 ms (the tape path of all ten generations) plus a few samples "
                                             "for the oversampling filter. The same at every Generations setting."],
                 ["<b>Window</b>", "1040 × 620, resizable from 70% to 150%"]],
                [2.3 * inch, 4.2 * inch], accent=PANEL),
          Spacer(1, 18),
          P("VHS FX is an independent project and is not affiliated with JVC or with the VHS trademark holders. \"VHS\" "
            "is used here only to describe the format being emulated.", "cap"),
          P("Fonts: Archivo Black (Omnibus-Type) and Share Tech Mono (Carrois Type Design), both under the SIL Open "
            "Font License 1.1.", "cap"),
          P(f"VHS FX Owner's Manual - version {VERSION}.", "cap")]

# ---------------------------------------------------------------- build
doc = BaseDocTemplate(OUT, pagesize=letter, leftMargin=inch, rightMargin=inch, topMargin=0.85 * inch,
                      bottomMargin=0.8 * inch, title="VHS FX Owner's Manual", author="LexLongcoding",
                      subject=f"VHS FX {VERSION} - VHS audio degradation processor",
                      creator="docs/manual/make_manual.py")
frame = Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="f")
doc.addPageTemplates([PageTemplate(id="cover", frames=[frame], onPage=on_cover),
                      PageTemplate(id="body", frames=[frame], onPage=on_page)])
doc.build(story)
print("wrote", OUT, "-", len(DEFAULTS), "defaults and", len(PRESETS), "presets read from source")

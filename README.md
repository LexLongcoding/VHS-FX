# VHS FX

A VST3 (plus AU on macOS and a Standalone app) that recreates the warmth and wear of VHS audio. It has two tape engines, and its **Generations** control actually dubs the signal through up to 10 tape passes in a row.

The interface looks like a T-120 cassette sleeve on the left and a late-80s VCR front panel on the right. The right side has a vacuum-fluorescent (VFD) display, piano-key transport buttons, knurled knobs with aluminium caps, and a smoked-glass window where a cassette spins while audio plays.

📖 **[Owner's Manual (PDF)](docs/VHS-FX-Owners-Manual.pdf)** for every control, presets, recipes and troubleshooting ([online version](docs/MANUAL.md)).

![VHS FX front panel](docs/images/panel_linear.png)

---

## Build

Requirements: CMake 3.22+, a C++17 compiler (Visual Studio 2022, Xcode 14+, or GCC/Clang on Linux), and git. JUCE 8.0.4 downloads automatically when you configure.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

To use a JUCE checkout you already have instead of downloading: `cmake -B build -DJUCE_DIR=/path/to/JUCE`

The VST3 ends up in `build/VHSFX_artefacts/Release/VST3/VHS FX.vst3`. Copy it to:

| OS      | Folder |
|---------|--------|
| Windows | `C:\Program Files\Common Files\VST3\` |
| macOS   | `~/Library/Audio/Plug-Ins/VST3/` |
| Linux   | `~/.vst3/` |

Or set `COPY_PLUGIN_AFTER_BUILD TRUE` in `CMakeLists.txt` to have it installed every time you build.

**Linux packages** (Debian/Ubuntu): `libasound2-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev`

### Offline DSP test (no JUCE needed)
```bash
g++ -O2 -std=c++17 tests/dsp_test.cpp -o dsp_test && mkdir -p out && ./dsp_test out
```
This renders WAV files for every mode and generation count, does NaN/stability stress tests and a click test for generation and format switching, and reports the CPU realtime factor.

---

## Controls

| Section | Control | What it does |
|---|---|---|
| Format | **Hi-Fi / Linear** | Picks one of two separate engines (see below). Switching fades over about 10 ms, so it never clicks. |
| Speed | **SP / LP / EP** | Linear: the top end drops from 10 kHz to 7 kHz to 5 kHz as the tape slows, with more hiss, wow and dropouts. Hi-Fi: only a little extra noise and tracking trouble. The cassette's reels also turn slower. |
| Generations | **1–10** | The number of tape passes in series: 1 is the master and 2 or more are dubs. Changes cross-fade between passes. |
| Recording | Saturation, Tape Noise | Record-head drive (asymmetric soft clip after pre-emphasis, so highs saturate first) and hiss level |
| Tape | Hiss Tone, Bandwidth | How dark or bright the hiss is; scales the format's frequency band from half to double |
| Transport | Wow, Flutter, Dropouts, Tracking | Speed instability and random tape faults |
| Playback | Head Switch, Crosstalk, Width | Field-rate head buzz (59.94 Hz), leakage between L and R, stereo width (0 = mono) |
| Output | Dry/Wet, Output | The dry signal is delayed to stay in time with the wet signal, so mixing them doesn't comb-filter |

Double-click any knob to reset it. While you drag a knob, the VFD shows its value.

**Presets:** click **SAVE** to store your own settings as a user preset (DEL removes it); they appear in the USER section of the menu. Factory presets: First Generation VHS, Home Video, 5th Generation Dub, Dubbing - 10th Gen, Worn Rental Tape, Tracking Problems, Extended Play Recording, Mono Linear Track, 1989 Music Video, VHS Hi-Fi Master, Studio Hi-Fi, Hi-Fi Dub Chain.

---

## How the DSP works

All the DSP is in `Source/dsp/VhsEngine.h`, a header-only file with no framework dependency. The plugin runs it at **2x oversampling**.

Each generation is a complete `TapeStage`:

```
RECORD     [Hi-Fi: 2:1 compander encode] → pre-emphasis → saturation → record HP/LP
TRANSPORT  Hermite-interpolated fractional delay, modulated by
           wow (≈0.7 Hz sine + random) + flutter (8–14 Hz sine + random) + tracking hiccups
PLAYBACK   head loss LP / head bump → hiss + modulation noise → dropouts → de-emphasis
           → head-switch buzz → [Hi-Fi: compander decode, falls back to linear track on mistracking]
                                [Linear: tracking wobble + crackle]
           → crosstalk + slow channel-balance drift
```

**The two engines are different models, not one model at two settings:**

- **Linear** (fixed head): roughly 70 Hz–10 kHz at SP, strong pre- and de-emphasis, audible hiss and tape modulation noise, obvious wow and flutter, azimuth error between L and R, crosstalk between the adjacent tracks, and dropouts that kill the top end first.
- **Hi-Fi** (FM, rotary heads): 20 Hz–19 kHz, with very low wow and flutter (8% of the linear amounts, because the audio is locked to the drum servo). The hiss sits *inside* a 2:1 compander, so it nearly disappears in silence and "breathes" up under loud material. That breathing is the real Hi-Fi character. Head-switching buzz rides on the carrier and so gets expanded along with the music. When the deck mistracks, Hi-Fi drops out to a band-limited, noisy linear-style track, which is what real decks do.

**Generations are a true cascade.** Every stage acts like a different deck, with its own deterministic tolerances: spread in the cut-off frequencies, emphasis mismatch, compander gain error, wow rate, flutter rate, azimuth and head A/B mismatch. Bandwidth, noise and instability therefore pile up the way a real dub chain does, instead of one distortion amount being multiplied.

Measured with the test harness (88.2 kHz, default settings):

| | −3 dB band | Silence floor | Level vs input (music) |
|---|---|---|---|
| Linear gen 1 | 70 Hz – 8.3 kHz | −63 dBFS | −0.1 dB |
| Linear gen 3 | ~95 Hz – 5.5 kHz | −59 dBFS | +0.2 dB |
| Linear gen 10 | highs: −4.5 dB @ 5 kHz, −25 dB @ 8 kHz | −54 dBFS | +1.3 dB |
| Linear EP | 108 Hz – 4.1 kHz | −58 dBFS | −0.8 dB |
| Hi-Fi gen 1 | 23 Hz – 14.6 kHz (−3.2 dB @ 15 kHz) | −83 dBFS | −0.6 dB |
| Hi-Fi gen 10 | −8.9 dB @ 10 kHz | −81 dBFS | −0.4 dB |

Wow plus flutter at default settings: about ±0.10% for Linear and ±0.02% for Hi-Fi. CPU with all 10 generations, stereo, at the 2x rate: about 11x realtime on one core for Linear and about 7x for Hi-Fi.

**Latency:** a fixed ~120 ms (the tape-path delay of all ten generations), the same at every Generations setting, so turning the knob during playback never makes the DAW re-sync. The plugin reports this to the DAW, which compensates automatically, and host bypass is delayed by the same amount so it stays in time.

---

## Files

```
CMakeLists.txt
Source/
  dsp/VhsEngine.h          DSP engine (no JUCE)
  PluginProcessor.*        parameters, 2x oversampling, presets, state, meters
  PluginEditor.*           1040x620 design canvas, scales with the window
  Presets.h
  ui/Palette.h             sleeve colours, fonts, glow text
  ui/VhsLookAndFeel.*      knurled knobs, LED-ring Generations knob, VFD combo box
  ui/CassetteView.*        spinning cassette, OSD, tracking-noise bars
  ui/VfdDisplay.*          7-segment VFD: generation, counter, meters, annunciators
  ui/KeySelector.h         VCR piano keys bound to choice parameters
tests/dsp_test.cpp         offline renders + measurements
```

## Ideas for v2
- A PAL mode (50 Hz head switch, different speeds)
- A per-generation "deck quality" control, or a randomize-decks button
- Tape-age presets that slowly increase dropouts over time
- An optional Dolby-B-style NR on the Linear track (some decks had it)

## Manual

`docs/VHS-FX-Owners-Manual.pdf` is generated by `docs/manual/make_manual.py` (needs `pip install reportlab pillow`). It reads the version, control defaults and factory presets from the source, so rerun it after changing those: `python3 docs/manual/make_manual.py`. The panel screenshots are in `docs/images/`. The manual's fonts (Archivo Black and Share Tech Mono, both SIL Open Font License) are in `docs/manual/fonts/`.

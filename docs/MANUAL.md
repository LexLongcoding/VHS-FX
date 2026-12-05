# VHS FX — Owner's Manual

*Model FX-120 · VHS audio degradation processor · VST3 / AU / Standalone*

---

## Contents

1. [Introduction](#1-introduction)
2. [Installation](#2-installation)
3. [Quick Start](#3-quick-start)
4. [The Front Panel](#4-the-front-panel)
5. [Controls Reference](#5-controls-reference)
6. [The Display and the Cassette Window](#6-the-display-and-the-cassette-window)
7. [Presets](#7-presets)
8. [Recipes](#8-recipes)
9. [Tips and Things to Know](#9-tips-and-things-to-know)
10. [Troubleshooting](#10-troubleshooting)
11. [Specifications](#11-specifications)

---

## 1. Introduction

VHS FX recreates what happens to sound on videotape: the softened top end, the hiss, the slow pitch drift, the moments where the tape gets worn or the heads lose track. It also recreates what happens when a tape gets **copied again and again**.

VHS recorded audio in two very different ways, and VHS FX gives you both:

| Format | What it was | What it sounds like |
|---|---|---|
| **Linear** | The original audio track, written along the edge of the tape by a fixed head | Dull, hissy, wobbly. The sound most people think of as "VHS". |
| **Hi-Fi** | The later FM system, recorded by the spinning video heads | Surprisingly clean and wide, with a subtle "breathing" noise floor, a faint buzz and the odd tracking glitch |

The **Generations** control is what makes VHS FX different. Each step adds another complete record-and-playback pass, through a different virtual deck with its own small flaws. The damage builds up the way a real chain of dubs does, not as one effect getting louder.

---

## 2. Installation

### Building from source
See the [README](../README.md) for full build steps. In short, from the project folder:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### Installing the plugin
The build puts the plugin here: `build/VHSFX_artefacts/Release/VST3/VHS FX.vst3`

Copy it to your system's plugin folder:

| System | Folder |
|---|---|
| Windows | `C:\Program Files\Common Files\VST3\` |
| macOS | `~/Library/Audio/Plug-Ins/VST3/` (AU builds go in `~/Library/Audio/Plug-Ins/Components/`) |
| Linux | `~/.vst3/` |

Then rescan plugins in your DAW. VHS FX appears under the maker name **VHS FX Audio**, in the Fx / Distortion category.

### Standalone app
If you just want to try it out, the build also makes a standalone app in `build/VHSFX_artefacts/Release/Standalone/`. To choose your audio input and output, use its **Options** button at the top of the window.

---

## 3. Quick Start

1. Put **VHS FX** on a track or bus: drums, a synth pad, vocals or a whole mix.
2. Open the preset menu (the cyan bar under the display) and pick **First Generation VHS**.
3. Press play. The cassette starts spinning and the display shows **PLAY**.
4. Turn the big **GENERATIONS** knob up one step at a time and listen. With each dub the top end gets darker, the hiss rises and the pitch wanders more.
5. Press **HI-FI** to hear the cleaner Hi-Fi format, then **LINEAR** to go back.
6. Turn **DRY / WET** down if you want to blend the effect with the original.

---

## 4. The Front Panel

```
┌────────────────────────┬──────────────────────────────────────────────────┐
│ VHS FX                 │  ┌──────────────── VFD DISPLAY ───────────────┐  │
│ PREMIUM GENERATION     │  │ PLAY ▶ REC │ GENERATION │ COUNTER 0:00:00   │  │
│ LOSS                   │  │ HI-FI LIN  │    0 3     │ L ▮▮▮▮▮▮▮▯▯▯       │  │
│ [T-120 HQ]             │  │ SP LP EP   │  TRACKING  │ R ▮▮▮▮▮▮▯▯▯▯       │  │
│                        │  └────────────────────────────────────────────┘  │
│ ═════ stripes ═════╲   │   ◀ [ PRESET NAME              ▼ ] ▶ [SAVE][DEL] │
│ RECORDING TIME      ╲  │                                                  │
│ ┌───────────────┐    ╲ │  FORMAT        GENERATIONS        RECORDING      │
│ │REC│SP │LP │EP │      │  [HI-FI][LIN]     ( big     )   (SAT)  (NOISE)   │
│ └───────────────┘      │  SPEED            ( knob    )                    │
│ ┌────────────────────┐ │  [SP][LP][EP]                                    │
│ │  cassette window   │ │  TAPE            TRANSPORT                       │
│ │  (spinning tape)   │ │  (TONE)(BW)      (WOW)(FLUT)(DROP)(TRACK)        │
│ └────────────────────┘ │  PLAYBACK                        OUTPUT          │
│ 120m   [HQ][HI-FI]     │  (HEAD)(XTALK)(WIDTH)  [FX-120]  (MIX)(OUT)      │
└────────────────────────┴──────────────────────────────────────────────────┘
```

The **left half** is the cassette sleeve. It's decoration, apart from the live cassette window.
The **right half** is the deck, where all the controls are.

### Using the controls
- **Knobs:** drag up or down (or left or right) to turn them. The mouse wheel also works.
- **Double-click** any knob to reset it to its default.
- **While you drag a knob,** its exact value appears in amber on the bottom line of the display.
- **Piano keys** (Format and Speed) latch down when selected, and their LED lights up.
- **Resizing:** drag the bottom-right corner of the window. The panel scales and keeps its shape.

---

## 5. Controls Reference

### FORMAT — Hi-Fi / Linear
Chooses the tape engine. These are two separate models, not one model at two settings.

- **LINEAR:** roughly 70 Hz–10 kHz at SP. Strong hiss, obvious wow and flutter, a slight time offset between left and right, and bleed between the two channels. Dropouts take out the highs first.
- **HI-FI:** roughly 20 Hz–19 kHz, with almost no wow or flutter. Its noise reduction lets the hiss nearly vanish in quiet passages and rise under loud ones (the "breathing"). When tracking fails, the sound drops out to a narrow, noisy version of itself, just as real Hi-Fi decks fell back to the linear track.

Switching format fades the effect out and back in over a few milliseconds, so it never clicks.

### SPEED — SP / LP / EP
VHS tapes could record 2, 4 or 6 hours by running the tape slower, and slower tape costs quality.

| Speed | Linear top end | Extra hiss | Wow & flutter | Dropouts |
|---|---|---|---|---|
| **SP** (standard play) | ~10 kHz | — | ×1.0 | ×1.0 |
| **LP** (long play) | ~7 kHz | +2.5 dB | ×1.3 | ×1.3 |
| **EP** (extended play) | ~5 kHz | +5 dB | ×1.7 | ×1.6 |

Hi-Fi barely changes with speed: you get slightly more noise, and more tracking trouble in EP. The cassette's reels also turn slower at LP and EP.

### GENERATIONS — 1 to 10 (default 3)
The number of tape passes the sound goes through, one after another.

- **1** = the master tape (one record and playback)
- **2** = a copy of the master ("DUB #1")
- **10** = a copy of a copy of a copy… nine times over

Each pass has its own slightly different settings: filter frequencies, emphasis mismatch, noise-reduction error, wow speed and head alignment. That makes the build-up sound natural. Moving the knob crossfades smoothly between generations, so you can even automate it.

> **What to expect:** generations 1–2 add subtle character. Generations 3–5 sound like a well-loved copy. Generations 6–10 are heavily degraded, with Linear getting very dark and hissy.

### RECORDING

| Knob | Default | What it does |
|---|---|---|
| **SATURATION** | 25% | How hard the signal drives the record head. It adds warmth and gentle compression, then soft distortion. High frequencies saturate first, as on real tape. Linear distorts more readily than Hi-Fi. |
| **TAPE NOISE** | 18% | The hiss level, added on every pass, so it builds up with Generations. In Hi-Fi the hiss "breathes" with the music instead of sitting at a steady level. |

### TAPE

| Knob | Default | What it does |
|---|---|---|
| **HISS TONE** | 50% | Changes the hiss from dark and rumbly (0%) to bright and fizzy (100%). |
| **BANDWIDTH** | 50% | Scales the format's frequency range. 50% is the accurate setting. Lower narrows it, down to half (darker and thinner); higher widens it, up to double. |

### TRANSPORT

| Knob | Default | What it does |
|---|---|---|
| **WOW** | 12% | Slow pitch drift (about 0.5–1 Hz), mixing a steady wobble with random wander. At 100% in Linear SP it reaches about ±1.2%, which is seasick territory. |
| **FLUTTER** | 10% | Fast, subtle pitch shimmer (8–14 Hz) that makes sustained notes sound slightly grainy. |
| **DROPOUTS** | 5% | Random brief losses of signal where the oxide is worn. In Linear they are short, muffled dips. In Hi-Fi they are very short bursts and pops. |
| **TRACKING** | 0% | Random spells of mistracking, lasting about 0.1–0.6 seconds. Linear goes wobbly and crackly, with small pitch hiccups. Hi-Fi drops out to a narrow, noisy fallback sound. |

Wow and Flutter in Hi-Fi mode work at only 8% of their Linear strength, because real Hi-Fi decks were very stable. If you want obvious wobble, use Linear.

### PLAYBACK

| Knob | Default | What it does |
|---|---|---|
| **HEAD SWITCH** | 20% | The faint 60 Hz buzz made by the spinning video heads switching over. In Hi-Fi it mostly rides along under the music, as it did on real decks. |
| **CROSSTALK** | 20% | Bleed between the left and right channels. Linear's tracks sat right next to each other, so it bleeds much more than Hi-Fi. The bleed builds up with each generation. |
| **WIDTH** | 100% | Stereo width. 0% is mono (many VCRs only recorded mono audio), 100% leaves the width unchanged, and 200% is extra wide. Linear also adds a slow wander to the stereo image. |

### OUTPUT

| Knob | Default | What it does |
|---|---|---|
| **DRY / WET** | 100% | Blends the original with the processed sound: 0% is fully dry (the original only) and 100% is fully wet (processed only). The original is delayed to stay in time with the processed sound, so blending doesn't cause phasey comb filtering. |
| **OUTPUT** | 0 dB | Final level, from −24 to +12 dB. The level stays fairly steady across generations, but heavy Saturation can change loudness. |

---

## 6. The Display and the Cassette Window

### The VFD display

| Indicator | Meaning |
|---|---|
| **PLAY ▶** | The tape is rolling, either because your DAW is playing or because audio is coming in |
| **REC** (blinking amber) | A dub is being made (Generations is 2 or more and audio is playing) |
| **HI-FI / LINEAR** | Current format |
| **SP / LP / EP** | Current tape speed |
| **STEREO / MONO** | Shows MONO when Width is at 0% |
| **DUB** | Lit when Generations is 2 or more |
| **GENERATION 01–10** | The current generation, in 7-segment digits |
| **TRACKING** (flashing amber) | A dropout or tracking error is happening right now |
| **COUNTER** | Tape counter (h:mm:ss). It runs while audio plays and starts from zero each time the plugin loads. |
| **L / R meters** | Output level from −48 to 0 dB. The last three segments (amber) are close to clipping. |
| **Bottom line** | The current preset name, or (in amber) the value of the knob you're turning |

### The cassette window
- The **reels spin** while audio plays and coast to a stop when it stops. They follow real tape behaviour, so the fuller reel turns more slowly.
- They turn **slower at LP and EP**, and **wobble** as you raise Wow (much less so in Hi-Fi).
- The **label** reads **MASTER** at generation 1 and **DUB #1**, **DUB #2** and so on above that.
- The top-left corner shows **PLAY ▶** or **STOP ■** in VCR on-screen style. The top-right shows the format and speed.
- When a dropout or tracking error happens, the picture **tears with white tracking lines** and a **TRACKING** meter appears at the bottom. You can see the glitches as you hear them.

---

## 7. Presets

Choose them from the preset menu, or step through with the ◀ ▶ arrows. The menu has two sections: **FACTORY** (the presets below) and **USER** (your own saved presets). The name of the current preset appears on the bottom line of the display.

| Preset | Format | Speed | Gen | Character |
|---|---|---|---|---|
| **First Generation VHS** | Linear | SP | 1 | A clean starting point: gentle VHS tone with light hiss |
| **Home Video** | Linear | SP | 2 | A camcorder tape played back on the family VCR: soft, noisy and imperfect |
| **5th Generation Dub** | Linear | SP | 5 | A copied bootleg: clearly darker and hissier |
| **Dubbing - 10th Gen** | Linear | LP | 10 | The copy of a copy of a copy, at maximum generation loss |
| **Worn Rental Tape** | Linear | SP | 4 | A tape everyone in town has watched: wobble, dropouts, tracking trouble |
| **Tracking Problems** | Linear | SP | 2 | Frequent mistracking: crackle, warble and hiccups |
| **Extended Play Recording** | Linear | EP | 1 | Six hours on one tape: very dull, narrow stereo, more wobble |
| **Mono Linear Track** | Linear | SP | 2 | Mono audio, like a basic VCR |
| **1989 Music Video** | Hi-Fi | SP | 2 | Taped off TV: wide and glossy, with a little grit and buzz |
| **VHS Hi-Fi Master** | Hi-Fi | SP | 1 | The format at its best, with subtle analog colour |
| **Studio Hi-Fi** | Hi-Fi | SP | 1 | Subtle character with a 70% wet mix, for parallel use on a bus |
| **Hi-Fi Dub Chain** | Hi-Fi | LP | 6 | Hi-Fi copied several times: the breathing noise floor and buzz pile up |

> Picking a preset changes every control.

### Saving your own presets
1. Set the controls the way you like.
2. Click **SAVE** (to the right of the preset menu), type a name and press **Save** (or Enter).
3. Your preset appears in the **USER** section of the menu, and its name shows on the display.

- **Update a preset:** load it, make changes and click **SAVE** again, keeping the same name.
- **Name already taken:** VHS FX asks before replacing another preset of that name.
- **Delete:** load the user preset and click **DEL**. (DEL only works on user presets; factory presets can't be deleted.)
- Your DAW project also remembers the settings and the preset name, even if you never saved a preset.

User presets are stored as small `.vhsfx` files, so you can back them up, copy them to another computer or share them:

| System | Preset folder |
|---|---|
| Windows | `%APPDATA%\VHS FX\Presets` |
| macOS | `~/Library/Application Support/VHS FX/Presets` |
| Linux | `~/.config/VHS FX/Presets` |

---

## 8. Recipes

**Lo-fi drum bus**
Linear, SP, Generations 2–3, Saturation 45%, Tape Noise 20%, Wow 5%, Flutter 10%, Dry/Wet 60%.
This keeps the punch but softens cymbals and adds glue.

**Dreamy pad wobble**
Linear, LP, Generations 2, Wow 40%, Flutter 25%, Bandwidth 40%, Width 120%.
Nice on long chords and ambient textures.

**Faded memory vocal**
Linear, EP, Generations 6, Tape Noise 35%, Hiss Tone 35%, Width 0% (mono), Tracking 15%.
Good for intros, interludes and "found tape" moments.

**Polished 80s master sheen**
Hi-Fi, SP, Generations 1, Saturation 30%, Tape Noise 10%, Head Switch 10%, Dry/Wet 50–70%.
Subtle enough for a whole mix.

**Broken tape transition**
Start on any preset, then automate **Tracking** from 0% to 100% and **Generations** from 1 to 10 over a few bars.
Add **Dropouts** for extra chaos.

---

## 9. Tips and Things to Know

- **Delay and timing (automatic):** each generation passes the sound through a short "tape path" of about **12 ms**, which wow and flutter need in order to bend the pitch. That's 12 ms at generation 1, 36 ms at 3 and 120 ms at 10. VHS FX **reports this delay to your DAW**, and the DAW shifts the track earlier to compensate, so it stays in time with everything else. Because the delay depends on Generations, it changes when you turn that knob. Most DAWs adjust straight away; a few only re-sync after you stop and restart playback. When the DAW bypasses the plugin, the original sound is delayed by the same amount, so switching bypass on and off doesn't jump in time. Live monitoring through the plugin (for example while recording) will have this delay; use a low Generations setting while tracking, or monitor without the plugin.
- **Generation changes are smooth** but take about a quarter of a second to settle. That's fine for automation, but don't expect instant jumps.
- **Hi-Fi hiss in silence:** with Hi-Fi the hiss nearly disappears when nothing is playing. That's the noise reduction working, not a fault.
- **Each generation is a different deck,** so two instances of VHS FX with the same settings sound the same, which is useful for keeping stereo pairs or recalls matched.
- **Gain staging:** at high Saturation, check the meters and use Output to match levels when comparing against bypass.
- **CPU:** ten generations is more work than one. It's still light, but if a large session gets tight, use fewer generations on less important tracks.

---

## 10. Troubleshooting

| Problem | Fix |
|---|---|
| Plugin doesn't appear in my DAW | Check that `VHS FX.vst3` is in the correct VST3 folder (section 2), then rescan plugins. On macOS, unsigned builds may need approving in **System Settings → Privacy & Security**. |
| The cassette doesn't spin | It spins when your DAW is playing or audio is coming in. Check the track is armed or receiving signal. |
| Too much wobble / seasick | Lower **Wow**, use **SP**, or switch to **Hi-Fi**. Also check Generations: wobble builds up with each pass. |
| Too dark, even at Generation 1 | Raise **Bandwidth** above 50%, use **SP**, or switch to **Hi-Fi**. |
| Clicks or crackles I didn't want | Turn down **Dropouts** and **Tracking**. Both add random events on purpose. |
| Hum / buzz | That's **Head Switch**. Turn it down to 0% to remove it. |
| Out of time with other tracks | Make sure your DAW's plugin delay compensation is switched on (it usually is by default). If you just changed Generations, stop and restart playback. |
| The window is too big or too small | Drag the bottom-right corner to resize. |

---

## 11. Specifications

| | |
|---|---|
| Formats | VST3, AU (macOS), Standalone |
| Channels | Mono or stereo (input matches output) |
| Internal processing | 2× oversampled, 32-bit float |
| Generations | 1–10, each a full independent record and playback pass |
| Linear bandwidth (SP / LP / EP) | ~70 Hz–10 kHz / ~90 Hz–7 kHz / ~110 Hz–5 kHz (single generation, Bandwidth 50%) |
| Hi-Fi bandwidth | ~20 Hz–19 kHz |
| Noise floor, generation 1 (default noise) | Linear ≈ −63 dBFS · Hi-Fi ≈ −83 dBFS |
| Wow & flutter (defaults) | Linear ≈ ±0.10% · Hi-Fi ≈ ±0.02% |
| Head-switch buzz | 59.94 Hz (NTSC field rate) |
| Reported latency | A fixed ~120 ms (the tape path of all ten generations) plus the oversampling filter (a few samples). It is the same at every Generations setting, so moving the knob during playback doesn't make the DAW rebuild its delay compensation. |
| Window | 1040 × 620, resizable from 70% to 150% |

---

*VHS FX is an independent project and is not affiliated with JVC or with the VHS trademark holders. "VHS" is used here only to describe the format being emulated.*

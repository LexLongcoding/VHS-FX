#pragma once

namespace presets
{
struct Preset
{
    const char* name;
    int   format;       // 0 = Hi-Fi, 1 = Linear
    int   speed;        // 0 = SP, 1 = LP, 2 = EP
    float generations, saturation, noise, noiseColor, wow, flutter, dropouts, tracking,
          headSwitch, bandwidth, crosstalk, width, mix, output;
};

//                         name                     fmt sp  gen  sat   noise tone  wow   flut  drop  trk   head  bw    xtalk width mix   out
inline constexpr Preset list[] = {
    { "First Generation VHS",     1, 0,  1, 0.25f, 0.20f, 0.50f, 0.10f, 0.10f, 0.03f, 0.00f, 0.15f, 0.50f, 0.20f, 1.00f, 1.0f,  0.0f },
    { "Home Video",               1, 0,  2, 0.35f, 0.40f, 0.45f, 0.25f, 0.20f, 0.10f, 0.10f, 0.25f, 0.45f, 0.30f, 0.80f, 1.0f,  0.0f },
    { "5th Generation Dub",       1, 0,  5, 0.35f, 0.30f, 0.50f, 0.18f, 0.15f, 0.10f, 0.05f, 0.20f, 0.50f, 0.30f, 0.90f, 1.0f,  0.0f },
    { "Dubbing - 10th Gen",       1, 1, 10, 0.40f, 0.35f, 0.45f, 0.20f, 0.20f, 0.12f, 0.10f, 0.25f, 0.50f, 0.35f, 0.80f, 1.0f,  0.0f },
    { "Worn Rental Tape",         1, 0,  4, 0.45f, 0.50f, 0.40f, 0.45f, 0.35f, 0.35f, 0.30f, 0.30f, 0.40f, 0.40f, 0.70f, 1.0f,  0.0f },
    { "Tracking Problems",        1, 0,  2, 0.30f, 0.35f, 0.50f, 0.30f, 0.25f, 0.25f, 0.80f, 0.40f, 0.50f, 0.30f, 0.90f, 1.0f,  0.0f },
    { "Extended Play Recording",  1, 2,  1, 0.35f, 0.40f, 0.45f, 0.30f, 0.30f, 0.15f, 0.15f, 0.20f, 0.50f, 0.30f, 0.60f, 1.0f,  0.0f },
    { "Mono Linear Track",        1, 0,  2, 0.30f, 0.30f, 0.50f, 0.15f, 0.12f, 0.05f, 0.00f, 0.20f, 0.50f, 0.00f, 0.00f, 1.0f,  0.0f },
    { "1989 Music Video",         0, 0,  2, 0.40f, 0.30f, 0.55f, 0.20f, 0.15f, 0.05f, 0.10f, 0.35f, 0.50f, 0.15f, 1.10f, 1.0f,  0.0f },
    { "VHS Hi-Fi Master",         0, 0,  1, 0.20f, 0.15f, 0.50f, 0.05f, 0.05f, 0.00f, 0.00f, 0.15f, 0.55f, 0.05f, 1.00f, 1.0f,  0.0f },
    { "Studio Hi-Fi",             0, 0,  1, 0.30f, 0.10f, 0.50f, 0.10f, 0.10f, 0.00f, 0.00f, 0.10f, 0.50f, 0.05f, 1.00f, 0.7f,  0.0f },
    { "Hi-Fi Dub Chain",          0, 1,  6, 0.30f, 0.30f, 0.50f, 0.15f, 0.15f, 0.08f, 0.15f, 0.35f, 0.50f, 0.10f, 1.00f, 1.0f,  0.0f },
};

inline constexpr int count = (int) (sizeof (list) / sizeof (list[0]));
} // namespace presets

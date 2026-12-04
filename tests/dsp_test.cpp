// Offline test harness for the VHS engine (no JUCE needed).
// Build: g++ -O2 -std=c++17 tests/dsp_test.cpp -o dsp_test && ./dsp_test out_dir
#include "../Source/dsp/VhsEngine.h"
#include <chrono>
#include <cstdio>
#include <string>

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) return;
    const uint32_t n = (uint32_t) L.size(), dataBytes = n * 4;
    auto u32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + dataBytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 ((uint32_t) sr); u32 ((uint32_t) sr * 4); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (dataBytes);
    for (uint32_t i = 0; i < n; ++i)
        for (float s : { L[i], R[i] })
        {
            const int16_t v = (int16_t) std::lround (std::clamp (s, -1.0f, 1.0f) * 32767.0f);
            std::fwrite (&v, 2, 1, f);
        }
    std::fclose (f);
}

struct Result { bool finite = true; float peak = 0; };

static Result run (vhs::Params p, std::vector<float> L, std::vector<float> R, int sr,
                   const std::string& path, double* rtFactor = nullptr)
{
    vhs::Engine e;
    e.setParams (p);
    e.prepare (sr);
    const int block = 256;
    auto t0 = std::chrono::high_resolution_clock::now();
    for (size_t i = 0; i < L.size(); i += block)
    {
        const int n = (int) std::min ((size_t) block, L.size() - i);
        e.process (L.data() + i, R.data() + i, n);
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    if (rtFactor)
        *rtFactor = ((double) L.size() / sr) / std::chrono::duration<double> (t1 - t0).count();
    Result res;
    for (size_t i = 0; i < L.size(); ++i)
    {
        if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) res.finite = false;
        res.peak = std::max ({ res.peak, std::abs (L[i]), std::abs (R[i]) });
    }
    writeWav (path, L, R, sr);
    return res;
}

int main (int argc, char** argv)
{
    const std::string out = argc > 1 ? argv[1] : ".";
    const int sr = 88200;               // plugin runs the engine at 2x oversampling
    const int secs = 6;
    const size_t N = (size_t) sr * secs;
    vhs::Rng rng (42);

    // white noise (for frequency response), 3 kHz sine (for wow/flutter), music-ish, silence
    std::vector<float> noise (N), sine (N), music (N), silence (N, 0.0f);
    for (size_t i = 0; i < N; ++i)
    {
        const double t = (double) i / sr;
        noise[i] = rng.bi() * 0.25f;
        sine[i]  = (float) (0.3 * std::sin (vhs::kTwoPi * 3000.0 * t));
        double m = 0;
        for (double f0 : { 110.0, 164.8, 220.0, 329.6, 440.0, 880.0, 1760.0 })
            m += std::sin (vhs::kTwoPi * f0 * t) / (1.0 + f0 / 300.0);
        const double env = std::fmod (t, 0.5) < 0.25 ? 1.0 : 0.35;      // pumping to excite compander
        music[i] = (float) (0.22 * m * env) + (std::fmod (t, 0.25) < 0.003 ? rng.bi() * 0.6f : 0.0f);
    }

    struct Cfg { const char* name; vhs::Format fmt; vhs::Speed sp; float gen; float wow, flut, drop, track, noise; };
    const Cfg cfgs[] = {
        { "linear_g1",  vhs::Format::Linear, vhs::Speed::SP, 1,  0.12f, 0.10f, 0.0f, 0.0f, 0.18f },
        { "linear_g3",  vhs::Format::Linear, vhs::Speed::SP, 3,  0.12f, 0.10f, 0.0f, 0.0f, 0.18f },
        { "linear_g5",  vhs::Format::Linear, vhs::Speed::SP, 5,  0.12f, 0.10f, 0.0f, 0.0f, 0.18f },
        { "linear_g10", vhs::Format::Linear, vhs::Speed::SP, 10, 0.12f, 0.10f, 0.0f, 0.0f, 0.18f },
        { "linear_ep",  vhs::Format::Linear, vhs::Speed::EP, 1,  0.12f, 0.10f, 0.0f, 0.0f, 0.18f },
        { "hifi_g1",    vhs::Format::HiFi,   vhs::Speed::SP, 1,  0.12f, 0.10f, 0.0f, 0.0f, 0.18f },
        { "hifi_g10",   vhs::Format::HiFi,   vhs::Speed::SP, 10, 0.12f, 0.10f, 0.0f, 0.0f, 0.18f },
    };

    std::printf ("%-12s %-8s %8s %8s\n", "config", "signal", "finite", "peak");
    for (const auto& c : cfgs)
    {
        vhs::Params p;
        p.format = c.fmt; p.speed = c.sp; p.generations = c.gen;
        p.wow = c.wow; p.flutter = c.flut; p.dropouts = c.drop; p.tracking = c.track; p.noise = c.noise;

        // no noise/modulation for frequency response
        vhs::Params pr = p; pr.noise = 0; pr.wow = 0; pr.flutter = 0; pr.headSwitch = 0;
        auto r1 = run (pr, noise, noise, sr, out + "/" + c.name + "_noise.wav");
        auto r2 = run (p, sine, sine, sr, out + "/" + c.name + "_sine.wav");
        auto r3 = run (p, silence, silence, sr, out + "/" + c.name + "_silence.wav");
        auto r4 = run (p, music, music, sr, out + "/" + c.name + "_music.wav");
        for (auto [sig, r] : { std::pair { "noise", r1 }, { "sine", r2 }, { "silence", r3 }, { "music", r4 } })
            std::printf ("%-12s %-8s %8s %8.3f\n", c.name, sig, r.finite ? "yes" : "NO", r.peak);
    }
    writeWav (out + "/input_noise.wav", noise, noise, sr);
    writeWav (out + "/input_music.wav", music, music, sr);

    // stress: everything maxed, with tracking/dropouts, and a format switch mid-run
    {
        vhs::Params p; p.generations = 10; p.saturation = 1; p.noise = 1; p.wow = 1; p.flutter = 1;
        p.dropouts = 1; p.tracking = 1; p.headSwitch = 1; p.crosstalk = 1; p.width = 2; p.speed = vhs::Speed::EP;
        auto r = run (p, music, music, sr, out + "/stress_linear.wav");
        p.format = vhs::Format::HiFi;
        auto r2 = run (p, music, music, sr, out + "/stress_hifi.wav");
        std::printf ("stress linear finite=%d peak=%.3f | hifi finite=%d peak=%.3f\n", r.finite, r.peak, r2.finite, r2.peak);
    }
    // realistic presets with events for listening
    {
        vhs::Params p; p.generations = 4; p.saturation = 0.45f; p.noise = 0.5f; p.noiseColor = 0.4f; p.wow = 0.45f;
        p.flutter = 0.35f; p.dropouts = 0.35f; p.tracking = 0.3f; p.headSwitch = 0.3f; p.bandwidth = 0.4f; p.crosstalk = 0.4f; p.width = 0.7f;
        run (p, music, music, sr, out + "/preset_worn_rental.wav");
        vhs::Params h; h.format = vhs::Format::HiFi; h.generations = 2; h.tracking = 0.6f; h.headSwitch = 0.6f; h.noise = 0.5f;
        run (h, music, music, sr, out + "/preset_hifi_tracking.wav");
    }
    // generations sweep + format switch, block-by-block param change (click test)
    {
        vhs::Engine e; vhs::Params p; e.setParams (p); e.prepare (sr);
        std::vector<float> L = music, R = music;
        for (size_t i = 0; i < N; i += 256)
        {
            const double t = (double) i / sr;
            p.generations = (float) (1 + (int) (t * 1.5) % 10);
            p.format = t > secs * 0.5 ? vhs::Format::HiFi : vhs::Format::Linear;
            e.setParams (p);
            e.process (L.data() + i, R.data() + i, (int) std::min ((size_t) 256, N - i));
        }
        writeWav (out + "/sweep_generations.wav", L, R, sr);
    }
    // CPU
    {
        double rt = 0;
        vhs::Params p; p.generations = 10;
        run (p, music, music, sr, out + "/cpu.wav", &rt);
        std::printf ("CPU: 10 generations stereo @ %d Hz runs %.1fx realtime (one core)\n", sr, rt);
        p.format = vhs::Format::HiFi;
        run (p, music, music, sr, out + "/cpu.wav", &rt);
        std::printf ("CPU: 10 generations Hi-Fi @ %d Hz runs %.1fx realtime\n", sr, rt);
    }
    return 0;
}

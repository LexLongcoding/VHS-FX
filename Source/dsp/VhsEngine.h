/*
    VHS FX — VHS audio degradation engine
    ------------------------------------------------
    Header-only, no framework dependencies (JUCE wraps it in PluginProcessor).

    Signal flow per tape generation (TapeStage):

        RECORD    [Hi-Fi: 2:1 compander encode] -> pre-emphasis -> record-head
                  saturation -> record bandwidth (HP / LP)
        TRANSPORT fractional delay line modulated by wow (slow sine + random),
                  flutter (fast sine + random) and tracking "hiccups"
        PLAYBACK  playback head loss / head bump -> hiss + modulation noise ->
                  dropouts -> de-emphasis -> head-switch buzz ->
                  [Hi-Fi: compander decode + fallback-to-linear on mistracking]
                  [Linear: tracking wobble + crackle] -> crosstalk + balance drift

    Generations are a true cascade: N independent TapeStages run in series, each
    with its own deterministic per-machine tolerances (cut-off spread, emphasis
    mismatch, compander gain error, wow rate, azimuth error). The Generations
    control is smoothed and the output cross-fades between stage floor(g) and
    stage ceil(g), so changing it never clicks.
*/
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vhs
{
constexpr double kPi        = 3.14159265358979323846;
constexpr double kTwoPi     = 2.0 * kPi;
constexpr int kMaxGenerations = 10;

enum class Format : int { HiFi = 0, Linear = 1 };
enum class Speed  : int { SP = 0, LP = 1, EP = 2 };

/** User-facing parameters (all 0..1 unless noted). */
struct Params
{
    Format format     = Format::Linear;
    Speed  speed      = Speed::SP;
    float generations = 1.0f;   // 1..10
    float saturation  = 0.25f;
    float noise       = 0.18f;
    float noiseColor  = 0.5f;   // 0 = dark hiss, 1 = bright hiss
    float wow         = 0.12f;
    float flutter     = 0.10f;
    float dropouts    = 0.05f;
    float tracking    = 0.0f;
    float headSwitch  = 0.2f;
    float bandwidth   = 0.5f;   // 0.5 = format nominal; 0 = half, 1 = double
    float crosstalk   = 0.2f;
    float width       = 1.0f;   // 0..2, 1 = unchanged
    float mix         = 1.0f;
    float outputDb    = 0.0f;   // -24..+12
};

//==============================================================================
inline float dbToGain (float db) noexcept       { return std::pow (10.0f, db * 0.05f); }
inline float lerpf (float a, float b, float t)  { return a + (b - a) * t; }
inline float smoothstep (float t) noexcept      { t = std::clamp (t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }

/** Monotonic rational tanh approximation, exact at +-3. */
inline float fastTanh (float x) noexcept
{
    if (x >  3.0f) return  1.0f;
    if (x < -3.0f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

inline float onePoleCoef (double fs, double seconds) noexcept
{
    return (float) (1.0 - std::exp (-1.0 / (seconds * fs)));
}

//==============================================================================
class Rng
{
public:
    explicit Rng (uint32_t seed = 0x1234567u) { setSeed (seed); }
    void setSeed (uint32_t s) noexcept        { state = s != 0 ? s : 0x9E3779B9u; }
    uint32_t next() noexcept                  { uint32_t x = state; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return state = x; }
    float uni() noexcept                      { return (float) (next() >> 8) * (1.0f / 16777216.0f); }   // [0,1)
    float bi() noexcept                       { return uni() * 2.0f - 1.0f; }                           // [-1,1)
private:
    uint32_t state = 1;
};

//==============================================================================
/** RBJ biquad, transposed direct form II, double-precision state. */
class Biquad
{
public:
    enum class Type { LowPass, HighPass, Peak, HighShelf, LowShelf, Bypass };

    void set (Type type, double fs, double freq, double q, double gainDb = 0.0) noexcept
    {
        if (type == Type::Bypass) { b0 = 1; b1 = b2 = a1 = a2 = 0; return; }

        freq = std::clamp (freq, 10.0, fs * 0.49);
        const double w0 = kTwoPi * freq / fs, cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = sw / (2.0 * q);
        const double A = std::pow (10.0, gainDb / 40.0), sA = std::sqrt (A);
        double B0 = 1, B1 = 0, B2 = 0, A0 = 1, A1 = 0, A2 = 0;

        switch (type)
        {
            case Type::LowPass:  B0 = (1 - cw) * 0.5; B1 = 1 - cw;    B2 = B0; A0 = 1 + alpha; A1 = -2 * cw; A2 = 1 - alpha; break;
            case Type::HighPass: B0 = (1 + cw) * 0.5; B1 = -(1 + cw); B2 = B0; A0 = 1 + alpha; A1 = -2 * cw; A2 = 1 - alpha; break;
            case Type::Peak:
                B0 = 1 + alpha * A; B1 = -2 * cw; B2 = 1 - alpha * A;
                A0 = 1 + alpha / A; A1 = -2 * cw; A2 = 1 - alpha / A; break;
            case Type::LowShelf:
                B0 = A * ((A + 1) - (A - 1) * cw + 2 * sA * alpha);
                B1 = 2 * A * ((A - 1) - (A + 1) * cw);
                B2 = A * ((A + 1) - (A - 1) * cw - 2 * sA * alpha);
                A0 = (A + 1) + (A - 1) * cw + 2 * sA * alpha;
                A1 = -2 * ((A - 1) + (A + 1) * cw);
                A2 = (A + 1) + (A - 1) * cw - 2 * sA * alpha; break;
            case Type::HighShelf:
                B0 = A * ((A + 1) + (A - 1) * cw + 2 * sA * alpha);
                B1 = -2 * A * ((A - 1) + (A + 1) * cw);
                B2 = A * ((A + 1) + (A - 1) * cw - 2 * sA * alpha);
                A0 = (A + 1) - (A - 1) * cw + 2 * sA * alpha;
                A1 = 2 * ((A - 1) - (A + 1) * cw);
                A2 = (A + 1) - (A - 1) * cw - 2 * sA * alpha; break;
            case Type::Bypass: break;
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }

    inline float process (float xf) noexcept
    {
        const double x = xf;
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }

    void reset() noexcept { z1 = z2 = 0; }

private:
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
};

//==============================================================================
struct OnePole
{
    float a = 1.0f, z = 0.0f;
    void setCutoff (double fs, double hz) noexcept { a = (float) (1.0 - std::exp (-kTwoPi * hz / fs)); }
    inline float lp (float x) noexcept             { z += a * (x - z); return z; }
    void reset() noexcept                          { z = 0.0f; }
    /** RMS gain of this filter for unit-variance white noise input. */
    float noiseGain() const noexcept               { return std::sqrt (a / (2.0f - a)); }
};

struct DcBlocker
{
    float R = 0.999f, x1 = 0, y1 = 0;
    void prepare (double fs) noexcept { R = (float) (1.0 - kTwoPi * 12.0 / fs); }
    inline float process (float x) noexcept { const float y = x - x1 + R * y1; x1 = x; y1 = y; return y; }
    void reset() noexcept { x1 = y1 = 0; }
};

//==============================================================================
/** Circular buffer with 4-point Hermite fractional read. */
class FracDelay
{
public:
    void prepare (int minSize)
    {
        size = 1;
        while (size < minSize) size <<= 1;
        mask = size - 1;
        buf.assign ((size_t) size, 0.0f);
        w = 0;
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }

    inline void push (float x) noexcept { buf[(size_t) w] = x; w = (w + 1) & mask; }

    /** d = delay in samples relative to the most recently pushed sample (must be >= 2). */
    inline float read (float d) const noexcept
    {
        const float rp = (float) w - 1.0f - d;
        const float fl = std::floor (rp);
        const int   i  = (int) fl;
        const float f  = rp - fl;
        const float xm1 = buf[(size_t) ((i - 1) & mask)];
        const float x0  = buf[(size_t) ( i      & mask)];
        const float x1  = buf[(size_t) ((i + 1) & mask)];
        const float x2  = buf[(size_t) ((i + 2) & mask)];
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }

private:
    std::vector<float> buf;
    int size = 0, mask = 0, w = 0;
};

//==============================================================================
/** Bounded random modulation: random targets in [-1,1] joined with smoothstep curves. */
class SmoothRandom
{
public:
    void setRate (double fs, double hz) noexcept { inc = (float) (hz / fs); }
    inline float next (Rng& r) noexcept
    {
        phase += inc;
        if (phase >= 1.0f) { phase -= 1.0f; a = b; b = r.bi(); }
        return a + (b - a) * smoothstep (phase);
    }
    void reset (Rng& r) noexcept { a = r.bi(); b = r.bi(); phase = r.uni(); }
private:
    float inc = 0.0f, phase = 0.0f, a = 0.0f, b = 0.0f;
};

/** One-shot event envelope (dropouts, mistracking). */
struct EventEnvelope
{
    bool  active = false;
    float pos = 0, inc = 0, depth = 0, attack = 0.15f, release = 0.6f;

    void start (float durationSamples, float d, float att, float rel) noexcept
    {
        active = true; pos = 0; inc = 1.0f / std::max (durationSamples, 1.0f);
        depth = d; attack = att; release = rel;
    }
    inline float tick() noexcept
    {
        if (! active) return 0.0f;
        const float p = pos;
        pos += inc;
        if (pos >= 1.0f) active = false;
        const float up   = smoothstep (p / attack);
        const float down = smoothstep ((1.0f - p) / release);
        return depth * std::min (up, down);
    }
    void reset() noexcept { active = false; pos = 0; }
};

//==============================================================================
/** Per-sample values shared by all stages (smoothed by the Engine). */
struct Frame
{
    float headroom = 1.6f, asym = 0.0f;
    float noiseGain = 0.0f, modNoise = 0.0f;
    float wowSamples = 0.0f, flutterSamples = 0.0f;
    float dropProb = 0.0f, trackProb = 0.0f;
    float buzzGain = 0.0f, crosstalk = 0.0f, instability = 0.0f;

    void smoothToward (const Frame& t, float k) noexcept
    {
        headroom       += k * (t.headroom       - headroom);
        asym           += k * (t.asym           - asym);
        noiseGain      += k * (t.noiseGain      - noiseGain);
        modNoise       += k * (t.modNoise       - modNoise);
        wowSamples     += k * (t.wowSamples     - wowSamples);
        flutterSamples += k * (t.flutterSamples - flutterSamples);
        dropProb        = t.dropProb;           // probabilities need no smoothing
        trackProb       = t.trackProb;
        buzzGain       += k * (t.buzzGain       - buzzGain);
        crosstalk      += k * (t.crosstalk      - crosstalk);
        instability    += k * (t.instability    - instability);
    }
};

//==============================================================================
/** One record -> transport -> playback pass (= one tape generation). */
class TapeStage
{
public:
    static constexpr float kRef           = 0.25f;   // compander reference level
    static constexpr float kBaseDelaySec  = 0.012f;  // centre of wow/flutter delay

    void prepare (double sampleRate, uint32_t seed)
    {
        fs = sampleRate;
        rng.setSeed (seed * 2654435761u + 12345u);

        // Per-machine tolerances: deterministic so a session recalls identically.
        Rng j (seed * 747796405u + 2891336453u);
        cutJ      = 1.0f + 0.06f * j.bi();
        wowRateJ  = 0.75f + 0.55f * j.uni();
        flutHz    = 8.0f + 6.0f * j.uni();
        emphErrDb = 0.5f * j.bi();
        compErr   = dbToGain (0.6f * j.bi() + 0.1f);   // small trim offsets detector bias on real material
        azimuth   = (float) (0.00004 * fs) * j.bi();              // +-40 us between L/R heads
        const float detJ = 1.0f + 0.12f * j.bi();
        headB     = 0.7f + 0.25f * j.uni();                       // head A/B mismatch
        const double buzzHz = 59.94 * (1.0 + 0.0004 * j.bi());     // NTSC field rate
        wowPhase  = j.uni(); flutPhase = j.uni(); buzzPhase = j.uni();

        wowInc   = (float) (0.7 * wowRateJ / fs);
        flutInc  = (float) (flutHz / fs);
        buzzInc  = (float) (buzzHz / fs);
        buzzDecay = (float) std::exp (-1.0 / (0.00025 * fs));

        compAtk = onePoleCoef (fs, 0.008);        compRel = onePoleCoef (fs, 0.050);
        expAtk  = onePoleCoef (fs, 0.011 * detJ); expRel = onePoleCoef (fs, 0.050 * detJ);

        baseDelay = (float) (kBaseDelaySec * fs);
        for (auto& c : ch)
        {
            c.delay.prepare ((int) (0.032 * fs) + 8);
            c.dropLp.setCutoff (fs, 1500.0);
            c.modLp.setCutoff (fs, 300.0);
            c.hissHp.setCutoff (fs, 250.0);
            c.fbLp.set (Biquad::Type::LowPass,  fs, 8000.0, 0.707);
            c.fbHp.set (Biquad::Type::HighPass, fs, 120.0, 0.707);
        }
        modNorm = 1.0f / (0.57735f * ch[0].modLp.noiseGain());

        buzzLp.setCutoff (fs, 2500.0);
        buzzDc.setCutoff (fs, 40.0);

        wowRnd.setRate  (fs, 1.3 * wowRateJ);
        flutRnd.setRate (fs, 22.0);
        balRnd.setRate  (fs, 0.25);
        hicRnd.setRate  (fs, 6.0);
        wobRnd.setRate  (fs, 14.0);

        setNoiseColor (5000.0f);
        reset();
    }

    void configure (bool hifi, float hiCut, float loCut)
    {
        isHiFi = hifi;
        const double nyq = fs * 0.45;
        const double hc  = std::min ((double) hiCut * cutJ, nyq);
        const double lc  = (double) loCut * (2.0f - cutJ);

        for (auto& c : ch)
        {
            if (hifi)
            {
                c.pre.set    (Biquad::Type::HighShelf, fs, 4000.0, 0.707, 3.0 + emphErrDb * 0.4);
                c.de.set     (Biquad::Type::HighShelf, fs, 4000.0, 0.707, -3.0);
                c.hp.set     (Biquad::Type::HighPass,  fs, lc, 0.707);
                c.lpRec.set  (Biquad::Type::LowPass,   fs, hc, 0.707);
                c.lpPlay.set (Biquad::Type::LowPass,   fs, std::min (hc * 1.15, nyq), 0.6);
                c.bump.set   (Biquad::Type::Bypass,    fs, 0, 0);
                c.dropLp.setCutoff (fs, 3000.0);
            }
            else
            {
                // Fixed-head linear track: heavy record pre-emphasis, steep HF loss
                // from slow tape speed, low-frequency "head bump".
                c.pre.set    (Biquad::Type::HighShelf, fs, 2500.0, 0.707, 7.0 + emphErrDb);
                c.de.set     (Biquad::Type::HighShelf, fs, 2500.0, 0.707, -7.0);
                c.hp.set     (Biquad::Type::HighPass,  fs, lc, 0.707);
                c.lpRec.set  (Biquad::Type::LowPass,   fs, hc, 0.75);
                c.lpPlay.set (Biquad::Type::LowPass,   fs, std::min (hc * 1.05, nyq), 0.707);
                c.bump.set   (Biquad::Type::Peak,      fs, lc * 1.7, 1.2, 0.4);
                c.dropLp.setCutoff (fs, 1500.0);
            }
        }
    }

    void setNoiseColor (float cutoffHz)
    {
        for (auto& c : ch) c.hissLp.setCutoff (fs, cutoffHz);
        hissNorm = 1.0f / (0.57735f * ch[0].hissLp.noiseGain());
    }

    void reset()
    {
        for (auto& c : ch)
        {
            c.pre.reset(); c.de.reset(); c.hp.reset(); c.lpRec.reset(); c.lpPlay.reset(); c.bump.reset();
            c.fbLp.reset(); c.fbHp.reset(); c.hissLp.reset(); c.hissHp.reset(); c.modLp.reset(); c.dropLp.reset();
            c.delay.reset();
            c.compEnv = kRef * kRef; c.expEnv = kRef * kRef;
        }
        drop.reset(); track.reset();
        buzzPulse = 0; buzzLp.reset(); buzzDc.reset();
        wowRnd.reset (rng); flutRnd.reset (rng); balRnd.reset (rng); hicRnd.reset (rng); wobRnd.reset (rng);
        lastEvent = 0;
    }

    float getLastEvent() const noexcept { return lastEvent; }

    inline void process (const Frame& f, float& l, float& r) noexcept
    {
        // --- tape transport -------------------------------------------------
        wowPhase  += wowInc;  if (wowPhase  >= 1.0f) wowPhase  -= 1.0f;
        flutPhase += flutInc; if (flutPhase >= 1.0f) flutPhase -= 1.0f;
        const float wow  = f.wowSamples     * (0.65f * std::sin ((float) kTwoPi * wowPhase)  + 0.35f * wowRnd.next (rng));
        const float flut = f.flutterSamples * (0.60f * std::sin ((float) kTwoPi * flutPhase) + 0.40f * flutRnd.next (rng));

        // --- random events --------------------------------------------------
        if (! drop.active && rng.uni() < f.dropProb)
        {
            const float u = rng.uni();
            const float dur = isHiFi ? lerpf (0.002f, 0.012f, u) : lerpf (0.006f, 0.09f, u * u);
            drop.start (dur * (float) fs, lerpf (0.5f, 1.0f, rng.uni()), 0.1f, 0.6f);
        }
        if (! track.active && rng.uni() < f.trackProb)
            track.start (lerpf (0.08f, 0.6f, rng.uni()) * (float) fs, lerpf (0.4f, 1.0f, rng.uni()), 0.15f, 0.3f);

        const float dEnv = drop.tick();
        const float tEnv = track.tick();
        lastEvent = std::max (dEnv, tEnv);

        const float hiccup = tEnv * hicRnd.next (rng) * (float) (0.0005 * fs);
        const float delay  = baseDelay + wow + flut + hiccup;

        // --- rotary head switching (field-rate buzz) ------------------------
        buzzPhase += buzzInc;
        if (buzzPhase >= 1.0f) { buzzPhase -= 1.0f; buzzPulse = headToggle ? 1.0f : headB; headToggle = ! headToggle; }
        buzzPulse *= buzzDecay;
        const float bz   = buzzLp.lp (buzzPulse);
        const float buzz = (bz - buzzDc.lp (bz)) * f.buzzGain;

        const float bal = balRnd.next (rng) * f.instability;
        const float wob = 1.0f - tEnv * 0.55f * (0.5f + 0.5f * wobRnd.next (rng));

        const float yl = processChannel (ch[0], l, f, delay, dEnv, tEnv, wob, buzz);
        const float yr = processChannel (ch[1], r, f, delay + (isHiFi ? 0.0f : azimuth), dEnv, tEnv, wob, buzz);

        // --- crosstalk between adjacent tracks + channel balance drift ------
        const float ct = f.crosstalk;
        l = (yl + ct * yr) * (1.0f + bal);
        r = (yr + ct * yl) * (1.0f - bal);
    }

private:
    struct Channel
    {
        Biquad pre, de, hp, lpRec, lpPlay, bump, fbLp, fbHp;
        OnePole hissLp, hissHp, modLp, dropLp;
        FracDelay delay;
        float compEnv = 0.0f, expEnv = 0.0f;
    };

    static inline float saturate (float x, float headroom, float bias) noexcept
    {
        // Biased soft clip -> even + odd harmonics, monotonic; DC removed by the HP that follows.
        const float u = x / headroom;
        return headroom * (fastTanh (u + bias) - fastTanh (bias));
    }

    inline float processChannel (Channel& s, float x, const Frame& f, float delay,
                                 float dEnv, float tEnv, float wob, float buzz) noexcept
    {
        // ===== RECORD ========================================================
        if (isHiFi)
        {
            // Hi-Fi noise reduction: 2:1 log compressor on record.
            const float x2 = x * x;
            s.compEnv += (x2 > s.compEnv ? compAtk : compRel) * (x2 - s.compEnv);
            const float lvl = std::sqrt (s.compEnv) + 1.0e-6f;
            x *= std::min (std::sqrt (kRef / lvl), 31.6f);
        }
        x = s.pre.process (x);
        x = saturate (x, f.headroom, f.asym);
        x = s.hp.process (x);
        x = s.lpRec.process (x);
        s.delay.push (x);

        // ===== PLAYBACK ======================================================
        float y = s.delay.read (delay);
        y = s.lpPlay.process (y);
        y = s.bump.process (y);

        // hiss (shaped by de-emphasis below) + tape modulation noise
        const float h    = s.hissLp.lp (rng.bi());
        const float hiss = (h - s.hissHp.lp (h)) * hissNorm;
        const float mod  = s.modLp.lp (rng.bi()) * modNorm;
        y += hiss * f.noiseGain + y * mod * f.modNoise;

        // dropouts: oxide loss kills the top end first
        const float dl = s.dropLp.lp (y);
        if (isHiFi) y = y * (1.0f - dEnv) + dEnv * (0.3f * dl + rng.bi() * 0.02f);   // FM carrier loss: muffle + burst
        else        y += dEnv * (0.3f * dl - y);

        y = s.de.process (y);

        if (isHiFi)
        {
            y += buzz;                                      // buzz rides on the carrier -> gets expanded
            const float y2 = y * y;
            s.expEnv += (y2 > s.expEnv ? expAtk : expRel) * (y2 - s.expEnv);
            y *= std::min (std::sqrt (s.expEnv) * compErr / kRef, 2.0f);
            y += hiss * f.noiseGain * 0.05f + buzz * 0.1f;   // residual floor after the expander

            // mistracking: deck falls back to the noisy linear track
            const float fb = s.fbHp.process (s.fbLp.process (y)) + hiss * 0.004f;
            y += tEnv * (fb - y);
        }
        else
        {
            y += buzz;
            y *= wob;
        }

        if (tEnv > 0.0f && rng.uni() < tEnv * 0.003f)       // crackle
            y += rng.bi() * 0.25f * tEnv;

        return y;
    }

    double fs = 44100.0;
    Rng rng;
    std::array<Channel, 2> ch;
    bool isHiFi = false;

    // tolerances
    float cutJ = 1, wowRateJ = 1, flutHz = 10, emphErrDb = 0, compErr = 1, azimuth = 0, headB = 0.8f;

    float baseDelay = 0;
    float wowPhase = 0, wowInc = 0, flutPhase = 0, flutInc = 0;
    float buzzPhase = 0, buzzInc = 0, buzzPulse = 0, buzzDecay = 0.9f;
    bool  headToggle = false;
    OnePole buzzLp, buzzDc;
    float compAtk = 0, compRel = 0, expAtk = 0, expRel = 0;
    float hissNorm = 1, modNorm = 1;
    SmoothRandom wowRnd, flutRnd, balRnd, hicRnd, wobRnd;
    EventEnvelope drop, track;
    float lastEvent = 0;
};

//==============================================================================
class Engine
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (int k = 0; k < kMaxGenerations; ++k)
            stages[(size_t) k].prepare (fs, 1000u + (uint32_t) k * 7919u);

        // Constant-latency design: the output of generation k is padded by
        // (kMax - k) stage delays, so every generation setting has the same total
        // delay and the latency reported to the host never changes. (A latency
        // change makes most DAWs rebuild delay compensation -> audio dropouts.)
        const int dryLen = (int) (TapeStage::kBaseDelaySec * fs * (kMaxGenerations + 1)) + 64;
        for (auto& d : dry) d.prepare (dryLen);
        for (auto& pc : pad) for (auto& d : pc) d.prepare (dryLen);
        dcL.prepare (fs); dcR.prepare (fs);

        kFast  = onePoleCoef (fs, 0.02);
        kGen   = onePoleCoef (fs, 0.25);
        fadeInc = (float) (1.0 / (0.01 * fs));
        widthRnd.setRate (fs, 0.3);
        configured = false;
        reset();
    }

    void reset()
    {
        for (auto& s : stages) s.reset();
        for (auto& d : dry) d.reset();
        for (auto& pc : pad) for (auto& d : pc) d.reset();
        dcL.reset(); dcR.reset();
        widthRnd.reset (rng);
        gen = std::clamp (params.generations, 1.0f, (float) kMaxGenerations);
        activeStages = 0;
        fadeGain = 1.0f; pendingConfig = false;
        firstBlock = true;
    }

    void setParams (const Params& p) noexcept { params = p; }

    /** In-place stereo processing. */
    void process (float* L, float* R, int n) noexcept
    {
        updateBlockTargets();
        if (firstBlock) { cur = tgt; width = tgtWidth; mix = tgtMix; outG = tgtOut; firstBlock = false; }

        const float baseDelay = TapeStage::kBaseDelaySec * (float) fs;
        float act = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            cur.smoothToward (tgt, kFast);
            width += kFast * (tgtWidth - width);
            mix   += kFast * (tgtMix   - mix);
            outG  += kFast * (tgtOut   - outG);
            gen   += kGen  * (tgtGen   - gen);

            // click-free format switch: fade wet out, reconfigure, fade back in
            if (pendingConfig)
            {
                fadeGain -= fadeInc;
                if (fadeGain <= 0.0f)
                {
                    fadeGain = 0.0f;
                    applyConfig();
                    for (auto& s : stages) s.reset();
                    pendingConfig = false;
                }
            }
            else if (fadeGain < 1.0f) fadeGain = std::min (1.0f, fadeGain + fadeInc);

            float l = L[i], r = R[i];
            dry[0].push (l);
            dry[1].push (r);

            // generation cascade with fractional cross-fade
            int lo = std::clamp ((int) gen, 1, kMaxGenerations);
            float frac = std::clamp (gen - (float) lo, 0.0f, 1.0f);
            int nAct = (frac > 1.0e-4f && lo < kMaxGenerations) ? lo + 1 : lo;
            if (nAct == lo) frac = 0.0f;

            if (nAct > activeStages)
                for (int k = activeStages; k < nAct; ++k) stages[(size_t) k].reset();
            activeStages = nAct;

            for (int k = 0; k < kMaxGenerations; ++k)
            {
                if (k < nAct)
                {
                    stages[(size_t) k].process (cur, l, r);
                    act = std::max (act, stages[(size_t) k].getLastEvent());
                    pad[(size_t) k][0].push (l);
                    pad[(size_t) k][1].push (r);
                }
                else
                {
                    pad[(size_t) k][0].push (0.0f);
                    pad[(size_t) k][1].push (0.0f);
                }
            }

            // output of generation g, padded to the fixed total delay
            const float padLo = (float) (kMaxGenerations - lo) * baseDelay + kPadMin;
            const float loL = pad[(size_t) (lo - 1)][0].read (padLo);
            const float loR = pad[(size_t) (lo - 1)][1].read (padLo);
            float wl = loL, wr = loR;
            if (nAct > lo)
            {
                const float padHi = padLo - baseDelay;
                wl += frac * (pad[(size_t) lo][0].read (padHi) - loL);
                wr += frac * (pad[(size_t) lo][1].read (padHi) - loR);
            }

            // stereo width + slow image wander
            const float w = width * (1.0f + cur.instability * 6.0f * widthRnd.next (rng));
            const float m = 0.5f * (wl + wr), sd = 0.5f * (wl - wr) * w;
            wl = dcL.process (m + sd) * fadeGain;
            wr = dcR.process (m - sd) * fadeGain;

            // latency-matched dry path (fixed delay, no pitch glide when Generations moves)
            const float dd  = (float) kMaxGenerations * baseDelay + kPadMin;
            const float drl = dry[0].read (dd), drr = dry[1].read (dd);

            L[i] = (drl + mix * (wl - drl)) * outG;
            R[i] = (drr + mix * (wr - drr)) * outG;
        }
        activity = act;
    }

    float getActivity() const noexcept    { return activity; }
    float getGenerations() const noexcept { return gen; }

    /** Fixed engine delay in samples (at the engine rate), independent of Generations. */
    static double latencySamples (double sampleRate) noexcept
    {
        return (double) kMaxGenerations * (double) (TapeStage::kBaseDelaySec * (float) sampleRate) + kPadMin;
    }

private:
    void updateBlockTargets() noexcept
    {
        const bool hifi = params.format == Format::HiFi;
        const int  sp   = std::clamp ((int) params.speed, 0, 2);

        static constexpr float linHi[3]    = { 10000.0f, 7000.0f, 5000.0f };
        static constexpr float linLo[3]    = { 70.0f, 90.0f, 110.0f };
        static constexpr float linNoise[3] = { 0.0f, 2.5f, 5.0f };
        static constexpr float hfNoise[3]  = { 0.0f, 0.8f, 1.5f };
        static constexpr float wowMul[3]   = { 1.0f, 1.3f, 1.7f };
        static constexpr float dropMul[3]  = { 1.0f, 1.3f, 1.6f };

        const float bwMul = std::pow (2.0f, (params.bandwidth - 0.5f) * 2.0f);
        wantHiFi = hifi;
        wantHi   = hifi ? 19000.0f * bwMul : linHi[sp] * bwMul;
        wantLo   = hifi ? 20.0f / bwMul    : linLo[sp] / bwMul;

        if (! configured) { applyConfig(); configured = true; }
        else if (hifi != curHiFi)  pendingConfig = true;
        else if (std::abs (wantHi - curHi) > 0.5f || std::abs (wantLo - curLo) > 0.05f) applyConfig();

        const float colorHz = 1500.0f * std::pow (16000.0f / 1500.0f, params.noiseColor);
        if (std::abs (colorHz - curColor) > 1.0f)
        {
            curColor = colorHz;
            for (auto& s : stages) s.setNoiseColor (colorHz);
        }

        const float sat = params.saturation;
        tgt.headroom = hifi ? lerpf (3.0f, 0.8f, sat) : lerpf (1.6f, 0.28f, sat);
        tgt.asym     = hifi ? 0.04f * sat : 0.25f * sat;

        const float nominalDb = -50.0f + (hifi ? hfNoise[sp] : linNoise[sp]);
        tgt.noiseGain = params.noise > 1.0e-4f ? dbToGain (nominalDb + 20.0f * std::log10 (params.noise / 0.5f)) : 0.0f;
        tgt.modNoise  = hifi ? 0.0f : params.noise * 0.04f;

        const float wfScale = hifi ? 0.08f : 1.0f;   // Hi-Fi audio is locked to the drum servo
        const float wowDev  = params.wow     * 0.012f * wowMul[sp] * wfScale;
        const float flutDev = params.flutter * 0.004f * wowMul[sp] * wfScale;
        tgt.wowSamples     = (float) (wowDev  * fs / (kTwoPi * 0.7));
        tgt.flutterSamples = (float) (flutDev * fs / (kTwoPi * 11.0));

        tgt.dropProb  = (float) (params.dropouts * params.dropouts * (hifi ? 1.2 : 3.0) * dropMul[sp] / fs);
        tgt.trackProb = (float) (params.tracking * params.tracking * (hifi ? 0.7 : 0.6) * (sp == 2 ? 1.3 : 1.0) / fs);
        tgt.buzzGain  = params.headSwitch * (hifi ? 0.02f : 0.003f);
        tgt.crosstalk = params.crosstalk  * (hifi ? 0.06f : 0.22f);
        tgt.instability = hifi ? 0.003f : 0.004f + 0.02f * params.wow;

        tgtWidth = std::clamp (params.width, 0.0f, 2.0f);
        tgtMix   = std::clamp (params.mix, 0.0f, 1.0f);
        tgtOut   = dbToGain (params.outputDb);
        tgtGen   = std::clamp (params.generations, 1.0f, (float) kMaxGenerations);
    }

    void applyConfig() noexcept
    {
        curHiFi = wantHiFi; curHi = wantHi; curLo = wantLo;
        for (auto& s : stages) s.configure (curHiFi, curHi, curLo);
    }

    double fs = 44100.0;
    Params params;
    std::array<TapeStage, kMaxGenerations> stages;
    std::array<FracDelay, 2> dry;
    std::array<std::array<FracDelay, 2>, kMaxGenerations> pad;   // per-generation latency padding
    static constexpr float kPadMin = 2.0f;                        // FracDelay needs d >= 2
    DcBlocker dcL, dcR;
    Rng rng { 0xC0FFEEu };
    SmoothRandom widthRnd;

    Frame cur, tgt;
    float width = 1, mix = 1, outG = 1, gen = 1;
    float tgtWidth = 1, tgtMix = 1, tgtOut = 1, tgtGen = 1;
    float kFast = 0.001f, kGen = 0.0001f;

    bool  configured = false, pendingConfig = false, firstBlock = true;
    bool  wantHiFi = false, curHiFi = false;
    float wantHi = 10000, wantLo = 70, curHi = 0, curLo = 0, curColor = 0;
    float fadeGain = 1.0f, fadeInc = 0.001f;

    int   activeStages = 0;
    float activity = 0;
};

} // namespace vhs

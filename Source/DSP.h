#pragma once
#include <complex>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <array>
#include <atomic>
#include "Params.h"
#include "Link.h"

// All signal processing of the vocal chain. Everything here runs on the audio thread:
// no allocation outside prepare(), no locks.
namespace nv::dsp
{
inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
inline float gainToDb (float g)  { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }

// One-pole envelope follower with separate attack/release.
struct Envelope
{
    float a = 0, r = 0, y = 0;
    void setTimes (double sr, float attackMs, float releaseMs)
    {
        a = std::exp (-1.0f / (float) (sr * attackMs * 0.001));
        r = std::exp (-1.0f / (float) (sr * releaseMs * 0.001));
    }
    float process (float x)
    {
        x = std::abs (x);
        y = x > y ? a * y + (1 - a) * x : r * y + (1 - r) * x;
        return y;
    }
    void reset() { y = 0; }
};

// Simple TDF-II biquad (RBJ cookbook). Cheap to retune every block.
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline float process (float x)
    {
        float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
    void set (double B0, double B1, double B2, double A0, double A1, double A2)
    {
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0);
        a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
    }
    void highpass (double sr, double f, double q = 0.7071)
    {
        double w = juce::MathConstants<double>::twoPi * std::min (f, sr * 0.45) / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void lowpass (double sr, double f, double q = 0.7071)
    {
        double w = juce::MathConstants<double>::twoPi * std::min (f, sr * 0.45) / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void allpass (double sr, double f, double q = 0.7071)
    {
        double w = juce::MathConstants<double>::twoPi * std::min (f, sr * 0.45) / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 - al, -2 * c, 1 + al, 1 + al, -2 * c, 1 - al);
    }
    void bandpass (double sr, double f, double q)
    {
        double w = juce::MathConstants<double>::twoPi * std::min (f, sr * 0.45) / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set (al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
    void peak (double sr, double f, double q, double db)
    {
        double A = std::pow (10.0, db / 40.0), w = juce::MathConstants<double>::twoPi * std::min (f, sr * 0.45) / sr;
        double c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void lowShelf (double sr, double f, double db, double q = 0.7071)
    {
        double A = std::pow (10.0, db / 40.0), w = juce::MathConstants<double>::twoPi * std::min (f, sr * 0.45) / sr;
        double c = std::cos (w), al = std::sin (w) / (2 * q), sA = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * c + sA), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sA),
             (A + 1) + (A - 1) * c + sA, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sA);
    }
    void highShelf (double sr, double f, double db, double q = 0.7071)
    {
        double A = std::pow (10.0, db / 40.0), w = juce::MathConstants<double>::twoPi * std::min (f, sr * 0.45) / sr;
        double c = std::cos (w), al = std::sin (w) / (2 * q), sA = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + sA), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sA),
             (A + 1) - (A - 1) * c + sA, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sA);
    }
};

// Magnitude of a biquad at a frequency, dB
inline double magDb (const Biquad& b, double f, double rate)
{
    const double w = juce::MathConstants<double>::twoPi * f / rate;
    const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
    const double m = std::abs ((double) b.b0 + (double) b.b1 * z1 + (double) b.b2 * z2)
                   / std::abs (1.0 + (double) b.a1 * z1 + (double) b.a2 * z2);
    return 20.0 * std::log10 (std::max (m, 1e-9));
}

// Delay line with fractional (linear) read.
struct DelayLine
{
    std::vector<float> buf;
    int w = 0;
    void prepare (int maxSamples) { buf.assign ((size_t) maxSamples + 4, 0.0f); w = 0; }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) { buf[(size_t) w] = x; if (++w >= (int) buf.size()) w = 0; }
    float read (float delaySamples) const
    {
        const int n = (int) buf.size();
        // double precision + explicit index wrap: a float position like -1e-7 + n rounds to exactly n,
        // which would read one sample past the end of the buffer
        double pos = (double) w - 1.0 - (double) std::max (0.0f, delaySamples);
        pos -= std::floor (pos / (double) n) * (double) n;
        int i0 = (int) pos;
        const float fr = (float) (pos - (double) i0);
        if (i0 >= n) i0 -= n;
        if (i0 < 0) i0 += n;
        const int i1 = i0 + 1 >= n ? 0 : i0 + 1;
        return buf[(size_t) i0] + fr * (buf[(size_t) i1] - buf[(size_t) i0]);
    }
};

// ------------------------------------------------------------------------------------------------
// Loudness (ITU-R BS.1770 / EBU R128): K-weighting filter + momentary loudness (400 ms window)
// ------------------------------------------------------------------------------------------------
inline void kWeighting (Biquad& shelf, Biquad& hp, double fs)
{
    {   // stage 1: high shelf (+4 dB above ~1.7 kHz), "head" effect
        const double G = 3.999843853973347, f0 = 1681.974450955533, Q = 0.7071752369554196;
        const double K = std::tan (juce::MathConstants<double>::pi * f0 / fs);
        const double Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
        const double a0 = 1.0 + K / Q + K * K;
        shelf.set (Vh + Vb * K / Q + K * K, 2.0 * (K * K - Vh), Vh - Vb * K / Q + K * K, a0, 2.0 * (K * K - 1.0), 1.0 - K / Q + K * K);
    }
    {   // stage 2: RLB high-pass (~38 Hz)
        const double f0 = 38.13547087602444, Q = 0.5003270373238773;
        const double K = std::tan (juce::MathConstants<double>::pi * f0 / fs);
        const double a0 = 1.0 + K / Q + K * K;
        hp.set (1.0 * a0, -2.0 * a0, 1.0 * a0, a0, 2.0 * (K * K - 1.0), 1.0 - K / Q + K * K);
    }
}

// Mean square of K-weighted audio -> LUFS (sum over channels, per BS.1770)
inline float msToLufs (double channelSum) { return channelSum > 1.0e-12 ? (float) (-0.691 + 10.0 * std::log10 (channelSum)) : -100.0f; }

struct LoudnessMeter
{
    std::atomic<float> momentary { -100.0f };

    void prepare (double fs)
    {
        for (int c = 0; c < 2; ++c) { kWeighting (shelf[c], hp[c], fs); shelf[c].reset(); hp[c].reset(); }
        subLen = std::max (1, (int) (fs * 0.1));
        subCount = 0; acc = 0; idx = 0;
        std::fill (std::begin (subs), std::end (subs), 0.0);
        momentary.store (-100.0f);
    }

    void process (const float* L, const float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float l = hp[0].process (shelf[0].process (L[i]));
            const float r = hp[1].process (shelf[1].process (R[i]));
            acc += (double) l * l + (double) r * r;
            if (++subCount >= subLen)
            {
                subs[idx] = acc / subLen;
                idx = (idx + 1) % 4;
                acc = 0; subCount = 0;
                momentary.store (msToLufs ((subs[0] + subs[1] + subs[2] + subs[3]) * 0.25));
            }
        }
    }

private:
    Biquad shelf[2], hp[2];
    int subLen = 4800, subCount = 0, idx = 0;
    double acc = 0, subs[4] {};
};

// ------------------------------------------------------------------------------------------------
// Audio tap for the spectrum analyser: the audio thread writes a mono ring buffer, the UI reads the
// newest samples. One writer, one reader, no locks (a torn read only shows up as one noisy frame).
// ------------------------------------------------------------------------------------------------
struct AudioTap
{
    static constexpr int size = 1 << 15; // 32768 samples (~0.7 s at 48 kHz)
    void push (const float* L, const float* R, int n)
    {
        int w = write.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
            buf[(size_t) ((w + i) & (size - 1))] = 0.5f * (L[i] + R[i]);
        write.store ((w + n) & (size - 1), std::memory_order_release);
    }
    // copy the newest `count` samples (count <= size)
    void readLatest (float* dest, int count) const
    {
        const int w = write.load (std::memory_order_acquire);
        for (int i = 0; i < count; ++i)
            dest[i] = buf[(size_t) ((w - count + i + size) & (size - 1))];
    }
    std::vector<float> buf = std::vector<float> ((size_t) size, 0.0f);   // heap: many taps exist
    std::atomic<int> write { 0 };
};

// ------------------------------------------------------------------------------------------------
// Parametric EQ with up to 8 bands; every band can be dynamic (moves by Range when its frequency
// goes above Threshold). Used for the corrective EQ and the Tone EQ.
// ------------------------------------------------------------------------------------------------
struct EqBand { int type = EqBell; float freq = 1000, gain = 0, q = 1; bool dyn = false; float range = -6, thr = -30; };
struct EqSettings { int count = 0; float mix = 1; EqBand band[maxEqBands]; };

class ParamEq
{
public:
    std::atomic<float> dynDb[maxEqBands] {};      // how far each dynamic band moves right now (for the UI)

    void prepare (double rate) { sr = rate; reset(); }
    void reset()
    {
        for (auto& c : f) for (auto& b : c) for (auto& x : b) x.reset();
        for (auto& d : det) d.reset();
        for (auto& e : env) e.reset();
        for (int k = 0; k < maxEqBands; ++k) { dynCur[k] = 0; dynDb[k].store (0); }
    }

    // the filters of one band (gainDb already includes Mix and the dynamic movement)
    static void bandFilters (double rate, const EqBand& b, float gainDb, Biquad& f1, Biquad& f2, bool& two)
    {
        const double fr = juce::jlimit (20.0, rate * 0.45, (double) b.freq);
        two = false;
        switch (b.type)
        {
            case EqLowShelf:  f1.lowShelf (rate, fr, gainDb, juce::jlimit (0.3, 2.5, (double) b.q)); break;
            case EqHighShelf: f1.highShelf (rate, fr, gainDb, juce::jlimit (0.3, 2.5, (double) b.q)); break;
            case EqLowCut:    // 24 dB/oct; Q sets the resonance of the second stage (0.71 = Butterworth)
                f1.highpass (rate, fr, 0.54); f2.highpass (rate, fr, 1.31 * juce::jlimit (0.4, 2.5, (double) b.q) / 0.7071); two = true; break;
            case EqHighCut:
                f1.lowpass (rate, fr, 0.54); f2.lowpass (rate, fr, 1.31 * juce::jlimit (0.4, 2.5, (double) b.q) / 0.7071); two = true; break;
            default:          f1.peak (rate, fr, juce::jlimit (0.2, 12.0, (double) b.q), gainDb); break;
        }
    }
    static bool hasGain (int type) { return type == EqBell || type == EqLowShelf || type == EqHighShelf; }

    void process (float* L, float* R, int n, const EqSettings& s, bool on)
    {
        const int nb = juce::jlimit (0, maxEqBands, s.count);
        if (! on || nb == 0) { for (int k = 0; k < maxEqBands; ++k) { dynCur[k] = 0; dynDb[k].store (0); } return; }
        constexpr int sub = 32;
        for (int k = 0; k < nb; ++k) { det[k].bandpass (sr, juce::jlimit (20.0, sr * 0.45, (double) s.band[k].freq), juce::jlimit (0.5, 6.0, (double) s.band[k].q)); env[k].setTimes (sr, 5.0f, 120.0f); }
        for (int start = 0; start < n; start += sub)
        {
            const int len = std::min (sub, n - start);
            const float dt = (float) len / (float) sr;
            // dynamic bands: listen to their frequency in the input
            for (int k = 0; k < nb; ++k)
            {
                const auto& b = s.band[k];
                if (! (b.dyn && hasGain (b.type))) { dynCur[k] = 0; continue; }
                for (int i = start; i < start + len; ++i) env[k].process (det[k].process (0.5f * (L[i] + R[i])));
                const float over = gainToDb (env[k].y) - b.thr;
                // 2:1 above threshold, never further than Range (negative = down, positive = up)
                const float target = over > 0 ? std::copysign (std::min (std::abs (b.range), over * 0.5f), b.range) : 0.0f;
                const float tau = std::abs (target) > std::abs (dynCur[k]) ? 0.008f : 0.120f;
                dynCur[k] += (target - dynCur[k]) * (1.0f - std::exp (-dt / tau));
            }
            for (int k = 0; k < nb; ++k)
            {
                const auto& b = s.band[k];
                const float g = (b.gain + dynCur[k]) * s.mix;
                for (int c = 0; c < 2; ++c) bandFilters (sr, b, g, f[c][k][0], f[c][k][1], two[k]);
            }
            for (int c = 0; c < 2; ++c)
            {
                auto* x = c == 0 ? L : R;
                for (int i = start; i < start + len; ++i)
                {
                    float v = x[i];
                    for (int k = 0; k < nb; ++k)
                    {
                        v = f[c][k][0].process (v);
                        if (two[k]) v = f[c][k][1].process (v);
                    }
                    x[i] = v;
                }
            }
        }
        for (int k = 0; k < maxEqBands; ++k) dynDb[k].store (k < nb ? dynCur[k] : 0.0f);
    }

private:
    double sr = 44100;
    Biquad f[2][maxEqBands][2], det[maxEqBands];
    Envelope env[maxEqBands];
    bool two[maxEqBands] {};
    float dynCur[maxEqBands] {};
};

// ------------------------------------------------------------------------------------------------
struct Settings
{
    bool on[NumModules] {};
    float inGain = 0, gate = -80, gateRel = 80;
    EqSettings eq, tone;                       // corrective EQ, Tone EQ (preset)
    float dsAmount = 0.4f, dsFreq = 6500;
    float cpAmount = 0.5f, cpSpeed = 0.5f, cpMakeup = 0, cpLevel = 0.4f, cpCeiling = -3, cpMaxGr = 12;
    float stDrive = 0.2f, stMix = 0.5f, stTone = 0, stType = 0;
    float dlMix = 0.1f, dlTime = 1, dlFb = 0.25f, dlDuck = 6, dlTone = 4000;
    float rvMix = 0.12f, rvSize = 0.5f, rvPredelay = 25, rvDamp = 0.5f;
    float rvLowcut = 250, rvHighcut = 8000, rvMid = 0, rvMidFreq = 1000;
    float rvLowcutQ = 0.7071f, rvMidQ = 0.8f, rvHighcutQ = 0.7071f;
    float mfThr = -4, mfRatio = 2, mfAtk = 80, mfRel = 400;
    int mfCount = 4;
    float mfXover[7] { 150, 1000, 5000, 8000, 10000, 12000, 14000 };
    float mfLimit[8] { 3, 3, 3, 3, 3, 3, 3, 3 };
    float mfEnable[8] { 0, 1, 1, 1, 1, 1, 1, 1 };
    float swWidth = 1.1f, swDouble = 0.12f, swMono = 120;
    float outGain = 0;
    double bpm = 120;

    // processing order: core modules (Input..Stereo) and extra slots (slotItemBase + k)
    int orderCount = 0;
    int order[maxOrder] {};
    // extra effect slots (values already converted to real units)
    int slotType[numSlots] {};
    bool slotOn[numSlots] {};
    float slotVal[numSlots][slotParams] {};
};

inline void defaultOrder (int* order, int& count)
{
    const int def[] = { Input, EQ, DeEss, Comp, Sat, Tone, Delay, Reverb, Stereo };   // Stereo last, right before Mix fit
    count = 0;
    for (int m : def) order[count++] = m;
}

// Splits a signal into 1..8 bands with Linkwitz-Riley 24 dB/oct crossovers. Every band also runs
// through the all-passes of the crossovers above it, so the bands add up to a flat response.
class Crossover
{
public:
    void setup (double rate, int count, const float* xo)
    {
        count = juce::jlimit (1, link::maxFit, count);
        if (count != n) reset();
        n = count;
        float f[link::maxFit - 1] {};
        for (int k = 0; k < n - 1; ++k)   // keep them in order and apart
            f[k] = juce::jlimit (k == 0 ? 20.0f : f[k - 1] * 1.05f, (float) (rate * 0.45), xo[k]);
        for (int k = 0; k < n - 1; ++k)
        {
            if (f[k] == last[k] && rate == lastRate) continue;
            last[k] = f[k];
            for (auto& b : lp[k]) b.lowpass (rate, f[k], 0.7071);
            for (auto& b : hp[k]) b.highpass (rate, f[k], 0.7071);
            for (int band = 0; band < k; ++band) ap[band][k].allpass (rate, f[k], 0.7071);
        }
        lastRate = rate;
    }
    int bands() const { return n; }
    void process (float x, float* out)
    {
        float rest = x;
        for (int k = 0; k < n - 1; ++k)
        {
            float lo = lp[k][1].process (lp[k][0].process (rest));
            for (int j = k + 1; j < n - 1; ++j) lo = ap[k][j].process (lo);
            out[k] = lo;
            rest = hp[k][1].process (hp[k][0].process (rest));
        }
        out[n - 1] = rest;
    }
    void reset()
    {
        for (auto& a : lp) for (auto& b : a) b.reset();
        for (auto& a : hp) for (auto& b : a) b.reset();
        for (auto& a : ap) for (auto& b : a) b.reset();
    }
private:
    int n = 1;
    double lastRate = 0;
    float last[link::maxFit - 1] {};
    Biquad lp[link::maxFit - 1][2], hp[link::maxFit - 1][2], ap[link::maxFit][link::maxFit - 1];
};

// ------------------------------------------------------------------------------------------------
// tanh with first-order antiderivative anti-aliasing (for the extra saturation slots, no oversampling)
// ------------------------------------------------------------------------------------------------
struct AdaaTanh
{
    float x1 = 0;
    static double logCosh (double x) { const double a = std::abs (x); return a + std::log1p (std::exp (-2.0 * a)) - 0.6931471805599453; }
    float process (float x)
    {
        const double d = (double) x - (double) x1;
        float y;
        if (std::abs (d) < 1.0e-4) y = std::tanh (0.5f * (x + x1));
        else y = (float) ((logCosh (x) - logCosh (x1)) / d);
        x1 = x;
        return y;
    }
    void reset() { x1 = 0; }
};

// ------------------------------------------------------------------------------------------------
// One extra effect slot. Allocates everything any type needs in prepare(), so the type can change
// on the audio thread without allocating.
// ------------------------------------------------------------------------------------------------
class FxUnit
{
public:
    AudioTap tapPre, tapPost;                 // spectrum (EQ type)
    std::atomic<float> gr { 0.0f };           // gain reduction readout (dynamics types)

    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        for (auto& d : dl) d.prepare ((int) (sr * 3.2));
        for (auto& d : pd) d.prepare ((int) (sr * 0.15));
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlock, 2 };
        reverb.prepare (spec);
        wet.setSize (2, maxBlock);
        dlSamples.reset (sr, 0.25);
        gainSm.reset (sr, 0.03);
        reset();
    }

    void reset()
    {
        for (auto& c : eq) for (auto& b : c) b.reset();
        for (auto& b : tone) b.reset();
        for (auto& b : dsSplit) b.reset();
        dsDetect.reset();
        for (auto& a : sat) a.reset();
        env.reset(); envDuck.reset();
        for (auto& d : dl) d.reset();
        for (auto& d : pd) d.reset();
        for (auto& b : rvF) for (auto& f : b) f.reset();
        reverb.reset();
        gateGain = 1; compDb = 0;
        gainSm.setCurrentAndTargetValue (1.0f);
        gr.store (0);
    }

    void process (float* L, float* R, int n, int type, const float* v, double bpm)
    {
        if (type != lastType) { reset(); lastType = type; }
        switch (type)
        {
            case FxEQ:     doEq (L, R, n, v); break;
            case FxGate:   doGate (L, R, n, v); break;
            case FxComp:   doComp (L, R, n, v); break;
            case FxDeEss:  doDeEss (L, R, n, v); break;
            case FxSat:    doSat (L, R, n, v); break;
            case FxDelay:  doDelay (L, R, n, v, bpm); break;
            case FxReverb: doReverb (L, R, n, v); break;
            default: break;
        }
    }

    // filters of the EQ type at a given rate (used by the UI to draw the curve)
    static void eqFilters (double rate, const float* v, Biquad* f /* 6 */)
    {
        const float mix = v[11];
        f[0].highpass (rate, v[0], 0.7071);
        f[1].peak (rate, v[1], v[3], v[2] * mix);
        f[2].peak (rate, v[4], v[6], v[5] * mix);
        f[3].highShelf (rate, v[7], v[8] * mix, v[9]);
        f[4].lowpass (rate, v[10], 0.7071);
        f[5] = Biquad();
    }

private:
    void doEq (float* L, float* R, int n, const float* v)
    {
        tapPre.push (L, R, n);
        for (int c = 0; c < 2; ++c) eqFilters (sr, v, eq[c]);
        const bool lc = v[0] > 20.5f, hc = v[10] < 19900.0f;
        for (int c = 0; c < 2; ++c)
        {
            auto* x = c == 0 ? L : R;
            auto* f = eq[c];
            for (int i = 0; i < n; ++i)
            {
                float y = x[i];
                if (lc) y = f[0].process (y);
                y = f[3].process (f[2].process (f[1].process (y)));
                if (hc) y = f[4].process (y);
                x[i] = y;
            }
        }
        tapPost.push (L, R, n);
    }

    void doGate (float* L, float* R, int n, const float* v)
    {
        const float thr = dbToGain (v[0]);
        const float floorG = dbToGain (-v[1]);
        const bool active = v[0] > -89.5f;
        env.setTimes (sr, 1.0f, 30.0f);
        const float aCo = std::exp (-1.0f / (float) (sr * v[2] * 0.001)), rCo = std::exp (-1.0f / (float) (sr * v[3] * 0.001));
        gainSm.setTargetValue (dbToGain (v[4]));
        float minG = 1;
        for (int i = 0; i < n; ++i)
        {
            const float pre = gainSm.getNextValue();
            L[i] *= pre; R[i] *= pre;
            const float e = env.process (0.5f * (std::abs (L[i]) + std::abs (R[i])));
            const float target = ! active || e > thr ? 1.0f : floorG;
            gateGain = target > gateGain ? aCo * gateGain + (1 - aCo) * target : rCo * gateGain + (1 - rCo) * target;
            minG = std::min (minG, gateGain);
            L[i] *= gateGain; R[i] *= gateGain;
        }
        gr.store (-gainToDb (minG));
    }

    void doComp (float* L, float* R, int n, const float* v)
    {
        const float thr = v[0], ratio = std::max (1.0f, v[1]), knee = v[4], mix = v[6];
        const float aCo = std::exp (-1.0f / (float) (sr * v[2] * 0.001)), rCo = std::exp (-1.0f / (float) (sr * v[3] * 0.001));
        const float makeup = dbToGain (v[5]);
        float maxGr = 0;
        for (int i = 0; i < n; ++i)
        {
            const float lvl = gainToDb (std::max (std::abs (L[i]), std::abs (R[i])));
            const float over = lvl - thr;
            float tgt = 0;
            if (over > knee * 0.5f) tgt = over * (1.0f - 1.0f / ratio);
            else if (knee > 0.01f && over > -knee * 0.5f) { const float t = over + knee * 0.5f; tgt = (1.0f - 1.0f / ratio) * t * t / (2 * knee); }
            compDb = tgt > compDb ? aCo * compDb + (1 - aCo) * tgt : rCo * compDb + (1 - rCo) * tgt;
            maxGr = std::max (maxGr, compDb);
            const float g = dbToGain (-compDb) * makeup;
            const float k = 1.0f - mix + mix * g;
            L[i] *= k; R[i] *= k;
        }
        gr.store (maxGr);
    }

    void doDeEss (float* L, float* R, int n, const float* v)
    {
        if (v[0] < 0.001f) { gr.store (0); return; }
        dsDetect.bandpass (sr, v[1], 1.4);
        for (auto& b : dsSplit) b.highpass (sr, v[1] * 0.7, 0.7071);
        env.setTimes (sr, 0.5f, 60.0f);
        const float thrDb = -12.0f - v[0] * 26.0f, maxRed = v[2];
        float maxGr = 0;
        for (int i = 0; i < n; ++i)
        {
            const float det = env.process (dsDetect.process (0.5f * (L[i] + R[i])));
            const float over = gainToDb (det) - thrDb;
            const float red = over > 0 ? std::min (maxRed, over * 0.75f) : 0.0f;
            maxGr = std::max (maxGr, red);
            const float g = dbToGain (-red);
            for (int c = 0; c < 2; ++c)
            {
                float& x = c == 0 ? L[i] : R[i];
                const float high = dsSplit[c].process (x);
                x = (x - high) + high * g;
            }
        }
        gr.store (maxGr);
    }

    void doSat (float* L, float* R, int n, const float* v)
    {
        const float driveAmt = v[0], mix = v[2];
        const bool od = v[1] > 0.5f;
        const float drive = 1.0f + driveAmt * driveAmt * (od ? 30.0f : 14.0f);
        const float bias = od ? 0.0f : 0.12f * driveAmt;
        const float biasOut = std::tanh (drive * bias);
        for (auto& b : tone) b.highShelf (sr, 3000.0, v[3] * 6.0);
        const float out = dbToGain (v[4]);
        for (int c = 0; c < 2; ++c)
        {
            auto* x = c == 0 ? L : R;
            for (int i = 0; i < n; ++i)
            {
                const float shaped = (sat[c].process (drive * (x[i] + bias)) - biasOut) / drive * (od ? 1.5f : 1.0f);
                const float wet = tone[c].process (shaped);
                x[i] = (x[i] + mix * (wet - x[i])) * out;
            }
        }
    }

    void doDelay (float* L, float* R, int n, const float* v, double bpm)
    {
        const float beats = delayBeats[juce::jlimit (0, 5, (int) std::round (v[1]))];
        const double b = juce::jlimit (40.0, 300.0, bpm);
        dlSamples.setTargetValue ((float) std::min (sr * 3.0, 60.0 / b * beats * sr));
        envDuck.setTimes (sr, 5.0f, 250.0f);
        for (auto& f : tone) f.lowpass (sr, v[3], 0.7071);
        const float fb = v[2], mix = v[0], pp = v[5];
        for (int i = 0; i < n; ++i)
        {
            const float ds = dlSamples.getNextValue();
            const float yL = dl[0].read (ds), yR = dl[1].read (ds);
            const float in = 0.5f * (L[i] + R[i]);
            // ping-pong amount blends between a mono echo and left/right bouncing
            const float toL = in + fb * (pp * yR + (1 - pp) * yL);
            const float toR = (1 - pp) * in + fb * (pp * yL + (1 - pp) * yR);
            dl[0].push (tone[0].process (toL));
            dl[1].push (tone[1].process (toR));
            const float duck = dbToGain (-v[4] * juce::jlimit (0.0f, 1.0f, envDuck.process (in) * 6.0f));
            L[i] += mix * yL * duck;
            R[i] += mix * yR * duck;
        }
    }

    void doReverb (float* L, float* R, int n, const float* v)
    {
        juce::dsp::Reverb::Parameters p;
        p.roomSize = 0.3f + 0.68f * v[1];
        p.damping = v[2];
        p.wetLevel = 1.0f; p.dryLevel = 0.0f; p.width = v[6];
        reverb.setParameters (p);
        for (int c = 0; c < 2; ++c) { rvF[c][0].highpass (sr, v[4], 0.7071); rvF[c][1].lowpass (sr, v[5], 0.7071); }
        const float pdS = (float) (v[3] * 0.001 * sr);
        for (int i = 0; i < n; ++i)
        {
            pd[0].push (L[i]); pd[1].push (R[i]);
            wet.setSample (0, i, pd[0].read (pdS));
            wet.setSample (1, i, pd[1].read (pdS));
        }
        juce::dsp::AudioBlock<float> blk (wet.getArrayOfWritePointers(), 2, (size_t) n);
        reverb.process (juce::dsp::ProcessContextReplacing<float> (blk));
        const float mix = v[0] * 0.7f;
        for (int c = 0; c < 2; ++c)
        {
            auto* x = c == 0 ? L : R;
            auto* w = wet.getWritePointer (c);
            for (int i = 0; i < n; ++i) x[i] += mix * rvF[c][1].process (rvF[c][0].process (w[i]));
        }
    }

    double sr = 44100;
    int lastType = -1;
    Biquad eq[2][6], tone[2], dsSplit[2], dsDetect, rvF[2][2];
    AdaaTanh sat[2];
    Envelope env, envDuck;
    float gateGain = 1, compDb = 0;
    DelayLine dl[2], pd[2];
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> wet;
    juce::SmoothedValue<float> dlSamples, gainSm;
};

class Chain
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        maxBlockSize = maxBlock;
        for (auto& d : delayL) d.prepare ((int) (sr * 4.5));
        predelay[0].prepare ((int) (sr * 0.15));
        predelay[1].prepare ((int) (sr * 0.15));
        dbl[0].prepare ((int) (sr * 0.06));
        dbl[1].prepare ((int) (sr * 0.06));

        juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlock, 2 };
        reverb.prepare (spec);
        oversampler = std::make_unique<juce::dsp::Oversampling<float>> (2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
        oversampler->initProcessing ((size_t) maxBlock);

        dryBuf.setSize (2, maxBlock);
        dlBuf.setSize (2, maxBlock);
        rvBuf.setSize (2, maxBlock);

        for (auto* s : { &gIn, &gGate, &gOut, &gDsMix })
            s->reset (sr, 0.03);
        gIn.setCurrentAndTargetValue (1.0f);
        gGate.setCurrentAndTargetValue (1.0f);
        gOut.setCurrentAndTargetValue (1.0f);
        dlSamples.reset (sr, 0.25);
        for (auto& f : fx) f.prepare (sr, maxBlock);
        corrEq.prepare (sr); toneEq.prepare (sr);
        reset();
    }

    int latencySamples() const { return oversampler ? (int) std::round (oversampler->getLatencyInSamples()) : 0; }

    void reset()
    {
        corrEq.reset(); toneEq.reset();
        limGain = 1.0f; levMs = 0; levDb = 0; levLong = -200.0f; levSing = 0;
        for (auto* arr : { &dsSplit, &stTone, &dlToneF, &rvHp, &monoHp, &rvLc, &rvHc, &rvMidF, &odEmph, &odDeemph })
            for (auto& b : *arr) b.reset();
        for (auto& b : fitBp) b.reset();
        for (auto& e : fitEnv) e.reset();
        fitEnvAll.reset();
        dsDetect.reset();
        envGate.reset(); envDs.reset(); envComp.reset(); envDuck.reset();
        for (auto& d : delayL) d.reset();
        predelay[0].reset(); predelay[1].reset(); dbl[0].reset(); dbl[1].reset();
        reverb.reset();
        if (oversampler) oversampler->reset();
        for (auto& f : fx) f.reset();
        compGainDb = 0;
    }

    // Live readouts for the UI
    std::atomic<float> gateOpen { 1.0f }, compGr { 0.0f }, deessGr { 0.0f }, levelerDb { 0.0f }, ceilingGr { 0.0f };
    AudioTap tapPreEq, tapPostEq;     // spectrum before / after the corrective EQ
    AudioTap tapPreTone, tapPostTone; // ... and the Tone EQ
    ParamEq corrEq, toneEq;

    void process (juce::AudioBuffer<float>& buffer, const Settings& s)
    {
        const int n = buffer.getNumSamples();
        auto* L = buffer.getWritePointer (0);
        auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        if (R == nullptr) return; // processor always gives stereo

        updateFilters (s);

        // the chain runs in the order the user arranged the tiles; Mix fit measures the vocal
        // right before the first delay/reverb (so echoes and tails don't count as singing)
        bool measured = false;
        auto measure = [&] { if (! measured && s.on[MixFit]) fitAnalyse (L, R, n, s); measured = true; };
        bool hadSat = false;
        for (int o = 0; o < s.orderCount; ++o)
        {
            const int item = s.order[o];
            if (item >= slotItemBase)
            {
                const int k = item - slotItemBase;
                if (k < 0 || k >= numSlots) continue;
                const int type = s.slotType[k];
                if (type == FxDelay || type == FxReverb) measure();
                if (s.slotOn[k] && type != FxNone) fx[k].process (L, R, n, type, s.slotVal[k], s.bpm);
                else fx[k].gr.store (0);
                continue;
            }
            switch (item)
            {
                case Input:  stageInput (L, R, n, s); break;
                case EQ:     stageEq (L, R, n, s); break;
                case DeEss:  stageDeEss (L, R, n, s); break;
                case Comp:   stageComp (L, R, n, s); break;
                case Sat:    stageSat (buffer, n, s); hadSat = true; break;
                case Stereo: stageStereo (L, R, n, s); break;
                case Tone:   stageTone (L, R, n, s); break;
                case Delay:  measure(); stageDelay (L, R, n, s); break;
                case Reverb: measure(); stageReverb (L, R, n, s); break;
                default: break;
            }
        }
        if (! hadSat) stageSat (buffer, n, s);   // keeps the latency constant even with a broken order
        measure();

        // Ceiling (part of the compressor): the vocal's maximum - after everything else, so no later
        // stage can push a peak above it (instant attack, smooth release)
        if (s.on[Comp])
        {
            const float ceil = dbToGain (s.cpCeiling);
            const float relCo = std::exp (-1.0f / (float) (sr * 0.08));
            float maxLim = 0;
            for (int i = 0; i < n; ++i)
            {
                const float g = 1.0f - relCo * (1.0f - limGain);
                const float pk = std::max (std::abs (L[i]), std::abs (R[i]));
                limGain = pk * g > ceil ? ceil / pk : g;
                L[i] *= limGain; R[i] *= limGain;
                maxLim = std::max (maxLim, -gainToDb (limGain));
            }
            ceilingGr.store (maxLim);
        }
        else { limGain = 1.0f; ceilingGr.store (0); }

        // ---------------- OUTPUT ----------------
        gOut.setTargetValue (dbToGain (s.outGain));
        for (int i = 0; i < n; ++i)
        {
            const float g = gOut.getNextValue();
            L[i] *= g; R[i] *= g;
        }
    }

private:
    void stageInput (float* L, float* R, int n, const Settings& s)
    {
        // ---------------- 1. INPUT: gain staging + gate ----------------
        gIn.setTargetValue (s.on[0] ? dbToGain (s.inGain) : 1.0f);
        envGate.setTimes (sr, 1.0f, s.gateRel);
        const float gateThr = dbToGain (s.gate);
        const bool gateActive = s.on[0] && s.gate > -89.5f;
        float gateSum = 0;
        for (int i = 0; i < n; ++i)
        {
            const float g = gIn.getNextValue();
            L[i] *= g; R[i] *= g;
            if (gateActive)
            {
                const float e = envGate.process (0.5f * (std::abs (L[i]) + std::abs (R[i])));
                gGate.setTargetValue (e > gateThr ? 1.0f : 0.03f); // -30 dB floor sounds natural
            }
            else
                gGate.setTargetValue (1.0f);
            const float gg = gGate.getNextValue();
            gateSum += gg;
            L[i] *= gg; R[i] *= gg;
        }
        gateOpen.store (gateSum / (float) juce::jmax (1, n));

    }

    void stageEq (float* L, float* R, int n, const Settings& s)
    {
        // ---------------- 2. EQ ----------------
        tapPreEq.push (L, R, n);
        corrEq.process (L, R, n, s.eq, s.on[EQ]);
        tapPostEq.push (L, R, n);

    }

    void stageDeEss (float* L, float* R, int n, const Settings& s)
    {
        // ---------------- 3. DE-ESSER (split band) ----------------
        if (s.on[2] && s.dsAmount > 0.001f)
        {
            const float thrDb = -12.0f - s.dsAmount * 26.0f;
            const float maxRed = 2.0f + s.dsAmount * 12.0f;
            float maxGr = 0;
            for (int i = 0; i < n; ++i)
            {
                const float mono = 0.5f * (L[i] + R[i]);
                const float det = envDs.process (dsDetect.process (mono));
                const float over = gainToDb (det) - thrDb;
                const float red = over > 0 ? std::min (maxRed, over * 0.75f) : 0.0f;
                maxGr = std::max (maxGr, red);
                const float g = dbToGain (-red);
                for (int c = 0; c < 2; ++c)
                {
                    float& x = c == 0 ? L[i] : R[i];
                    const float high = dsSplit[c].process (x);
                    x = (x - high) + high * g; // exact reconstruction when g == 1
                }
            }
            deessGr.store (maxGr);
        }
        else deessGr.store (0);

    }

    void stageTone (float* L, float* R, int n, const Settings& s)
    {
        tapPreTone.push (L, R, n);
        toneEq.process (L, R, n, s.tone, s.on[Tone]);
        tapPostTone.push (L, R, n);
    }

    void stageComp (float* L, float* R, int n, const Settings& s)
    {
        // ---------------- 4. COMPRESSOR (feed-forward, stereo-linked, soft knee) ----------------
        if (s.on[3])
        {
            // Leveler: rides the volume slowly towards the gain-staged level (about -20 dBFS RMS),
            // so no line jumps out; holds still in pauses so it never pulls noise up
            if (s.cpLevel > 0.001f)
            {
                const float rmsCo = std::exp (-1.0f / (float) (sr * 0.3));
                for (int i = 0; i < n; ++i)
                {
                    levMs = rmsCo * levMs + (1.0f - rmsCo) * 0.5f * (L[i] * L[i] + R[i] * R[i]);
                    if ((i & 31) == 0)
                    {
                        const float lvl = 10.0f * std::log10 (levMs + 1e-12f);
                        // only while singing (not in gaps between syllables or phrases), and slowly,
                        // towards the vocal's own average level of the last ~8 s
                        if (lvl > -50.0f && (levLong < -150.0f || lvl > levLong - 12.0f))
                        {
                            levSing += 32.0f / (float) sr;
                            // the first second of singing only learns the level; then a slow 6 s memory
                            const float tc = levSing < 1.5f ? 0.3f : 6.0f;
                            levLong = levLong < -150.0f ? lvl : levLong + (lvl - levLong) * (1.0f - std::exp (-32.0f / (float) (sr * tc)));
                            const float want = levSing < 1.5f ? 0.0f : juce::jlimit (-9.0f, 9.0f, (levLong - lvl)) * s.cpLevel;
                            const float co = std::exp (-32.0f / (float) (sr * (want < levDb ? 0.5 : 1.5)));
                            levDb = co * levDb + (1.0f - co) * want;
                        }
                    }
                    const float g = dbToGain (levDb);
                    L[i] *= g; R[i] *= g;
                }
            }
            levelerDb.store (levDb);
            const float thr = -10.0f - s.cpAmount * 22.0f;
            const float ratio = 1.5f + s.cpAmount * 4.5f;
            const float knee = 6.0f;
            const float atk = juce::jmap (s.cpSpeed, 25.0f, 2.0f);
            const float rel = juce::jmap (s.cpSpeed, 300.0f, 50.0f);
            envComp.setTimes (sr, atk, rel);
            const float makeup = dbToGain (s.cpMakeup + std::min (autoMakeup (thr, ratio), s.cpMaxGr * 0.6f));
            float maxGr = 0;
            for (int i = 0; i < n; ++i)
            {
                const float lvl = gainToDb (envComp.process (std::max (std::abs (L[i]), std::abs (R[i]))));
                const float over = lvl - thr;
                float grDb = 0;
                if (over > knee * 0.5f)       grDb = over * (1.0f - 1.0f / ratio);
                else if (over > -knee * 0.5f) { const float t = over + knee * 0.5f; grDb = (1.0f - 1.0f / ratio) * t * t / (2 * knee); }
                // GR: the most the compressor may turn down (soft above 70 % of the limit)
                const float lim = s.cpMaxGr, k0 = lim * 0.7f;
                if (grDb > k0) grDb = k0 + (lim - k0) * (1.0f - std::exp (-(grDb - k0) / (lim - k0)));
                maxGr = std::max (maxGr, grDb);
                const float g = dbToGain (-grDb) * makeup;
                L[i] *= g; R[i] *= g;
            }
            compGr.store (maxGr + ceilingGr.load());
        }
        else compGr.store (0);

    }

    void stageSat (juce::AudioBuffer<float>& buffer, int n, const Settings& s)
    {
        // ---------------- 5. SATURATION (2x oversampled) ----------------
        // Always runs through the oversampler so the plugin latency stays constant.
        // Dry/wet mixing happens in the oversampled domain, so dry and wet stay phase-aligned.
        {
            juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), 2, (size_t) n);
            auto up = oversampler->processSamplesUp (block);
            if (s.on[4] && s.stMix > 0.001f && s.stDrive > 0.001f)
            {
                const float mix = s.stMix;
                const bool overdrive = s.stType > 0.5f;
                if (! overdrive)
                {
                    // TUBE: smooth, asymmetric curve -> mostly even harmonics, warm and dense
                    const float drive = 1.0f + s.stDrive * s.stDrive * 14.0f;
                    const float bias = 0.15f * s.stDrive;
                    const float biasOut = std::tanh (drive * bias) / drive;
                    for (size_t c = 0; c < up.getNumChannels(); ++c)
                    {
                        auto* x = up.getChannelPointer (c);
                        for (size_t i = 0; i < up.getNumSamples(); ++i)
                        {
                            const float u = x[i] + bias;
                            const float shaped = u >= 0 ? std::tanh (drive * u) : std::tanh (drive * u * 0.75f) / 0.75f;
                            const float wet = stTone[c].process (shaped / drive - biasOut);
                            x[i] += mix * (wet - x[i]);
                        }
                    }
                }
                else
                {
                    // OVERDRIVE: mid-forward, harder symmetric clipping -> odd harmonics, gritty
                    const float drive = 1.0f + s.stDrive * s.stDrive * 30.0f;
                    for (size_t c = 0; c < up.getNumChannels(); ++c)
                    {
                        auto* x = up.getChannelPointer (c);
                        for (size_t i = 0; i < up.getNumSamples(); ++i)
                        {
                            const float e = odEmph[c].process (x[i]);            // push the 1-2 kHz area into the clipper
                            float u = drive * e;
                            u = std::abs (u) < 1.0f ? u - u * u * u / 3.0f : (u > 0 ? 2.0f / 3.0f : -2.0f / 3.0f);
                            const float y = odDeemph[c].process (1.5f * u / drive); // take the emphasis back out
                            const float wet = stTone[c].process (y);
                            x[i] += mix * (wet - x[i]);
                        }
                    }
                }
            }
            oversampler->processSamplesDown (block);
        }

    }

    void stageStereo (float* L, float* R, int n, const Settings& s)
    {
        // ---------------- 6. STEREO (on the dry vocal) ----------------
        if (s.on[7])
        {
            lfoInc = 0.35 / sr;
            const float d0 = (float) (sr * 0.014), d1 = (float) (sr * 0.021), depth = (float) (sr * 0.0015);
            for (int i = 0; i < n; ++i)
            {
                const float mid = 0.5f * (L[i] + R[i]);
                float side = 0.5f * (L[i] - R[i]) * s.swWidth;
                dbl[0].push (mid); dbl[1].push (mid);
                lfo += lfoInc; if (lfo >= 1.0) lfo -= 1.0;
                const float m0 = (float) std::sin (lfo * juce::MathConstants<double>::twoPi);
                const float m1 = (float) std::cos (lfo * juce::MathConstants<double>::twoPi * 0.83);
                const float a = dbl[0].read (d0 + depth * m0), b = dbl[1].read (d1 + depth * m1);
                side += s.swDouble * 0.6f * (a - b);
                const float m = mid + s.swDouble * 0.15f * (a + b);
                side = monoHp[1].process (monoHp[0].process (side));
                L[i] = m + side; R[i] = m - side;
            }
        }

    }

    void stageDelay (float* L, float* R, int n, const Settings& s)
    {
        if (! (s.on[5] && s.dlMix > 0.001f)) return;
        const float beats = delayBeats[juce::jlimit (0, 5, (int) std::round (s.dlTime))];
        const double bpm = juce::jlimit (40.0, 300.0, s.bpm);
        dlSamples.setTargetValue ((float) std::min (sr * 4.0, 60.0 / bpm * beats * sr));
        envDuck.setTimes (sr, 5.0f, 250.0f);
        const float fb = s.dlFb, dm = s.dlMix;
        for (int i = 0; i < n; ++i)
        {
            const float ds = dlSamples.getNextValue();
            // ping-pong: left repeats on the right and back
            const float yL = delayL[0].read (ds), yR = delayL[1].read (ds);
            const float in = 0.5f * (L[i] + R[i]);
            delayL[0].push (dlToneF[0].process (in + fb * yR));
            delayL[1].push (dlToneF[1].process (fb * yL));
            // duck the echoes while the singer is singing
            const float duck = dbToGain (-s.dlDuck * juce::jlimit (0.0f, 1.0f, envDuck.process (in) * 6.0f));
            L[i] += dm * yL * duck;
            R[i] += dm * yR * duck;
        }
    }

    void stageReverb (float* L, float* R, int n, const Settings& s)
    {
        if (! (s.on[6] && s.rvMix > 0.001f)) return;
        juce::dsp::Reverb::Parameters p;
        p.roomSize = 0.3f + 0.68f * s.rvSize;
        p.damping = s.rvDamp;
        p.wetLevel = 1.0f; p.dryLevel = 0.0f; p.width = 1.0f;
        reverb.setParameters (p);
        const float pd = (float) (s.rvPredelay * 0.001 * sr);
        for (int i = 0; i < n; ++i)
            for (int c = 0; c < 2; ++c)
            {
                predelay[c].push (rvHp[c].process (c == 0 ? L[i] : R[i]));
                rvBuf.setSample (c, i, predelay[c].read (pd));
            }
        juce::dsp::AudioBlock<float> rb (rvBuf.getArrayOfWritePointers(), 2, (size_t) n);
        reverb.process (juce::dsp::ProcessContextReplacing<float> (rb));
        const float rm = s.rvMix * 0.7f;
        for (int c = 0; c < 2; ++c)
        {
            auto* x = c == 0 ? L : R;
            auto* r = rvBuf.getWritePointer (c);
            for (int i = 0; i < n; ++i)   // reverb EQ: which frequencies the space has
                x[i] += rm * rvMidF[c].process (rvHc[c].process (rvLc[c].process (r[i])));
        }
    }

public:
    FxUnit fx[numSlots];
public:
    // the EQ / reverb EQ filters, shared with the UI so the drawn curve is exactly what is heard
    static void reverbEqFilters (double rate, const Settings& s, Biquad& lc, Biquad& hc, Biquad& mid)
    {
        lc.highpass (rate, s.rvLowcut, s.rvLowcutQ);
        hc.lowpass (rate, s.rvHighcut, s.rvHighcutQ);
        mid.peak (rate, s.rvMidFreq, s.rvMidQ, s.rvMid);
    }
private:
    static float autoMakeup (float thr, float ratio)
    {
        // assume a gain-staged vocal sits around -18 dBFS RMS with peaks ~ -8 dBFS
        const float typicalPeak = -10.0f;
        const float over = std::max (0.0f, typicalPeak - thr);
        return 0.5f * over * (1.0f - 1.0f / ratio);
    }

    void updateFilters (const Settings& s)
    {
        for (int c = 0; c < 2; ++c)
        {
            reverbEqFilters (sr, s, rvLc[c], rvHc[c], rvMidF[c]);
            odEmph[c].peak (sr * 2.0, 1500.0, 0.7, 9.0);
            odDeemph[c].peak (sr * 2.0, 1500.0, 0.7, -9.0);
            dsSplit[c].highpass (sr, s.dsFreq * 0.7, 0.7071);
            stTone[c].highShelf (sr * 2.0, 3000.0, s.stTone * 6.0); // runs at the oversampled rate
            dlToneF[c].lowpass (sr, s.dlTone, 0.7071);
            rvHp[c].highpass (sr, 80.0, 0.7071);
        }
        monoHp[0].highpass (sr, s.swMono, 0.7071);
        monoHp[1].highpass (sr, s.swMono, 0.7071);
        dsDetect.bandpass (sr, s.dsFreq, 1.4);
        envDs.setTimes (sr, 0.5f, 60.0f);
    }

    double sr = 44100;
    int maxBlockSize = 512;

    juce::SmoothedValue<float> gIn, gGate, gOut, gDsMix;
    juce::SmoothedValue<float> dlSamples;
    Envelope envGate, envDs, envComp, envDuck;
    float compGainDb = 0, limGain = 1.0f, levMs = 0, levDb = 0, levLong = -200.0f, levSing = 0;

    Biquad dsSplit[2], stTone[2], dlToneF[2], rvHp[2], monoHp[2];
    Biquad rvLc[2], rvHc[2], rvMidF[2], odEmph[2], odDeemph[2];
    Biquad fitBp[link::numBands];
    Envelope fitEnv[link::numBands], fitEnvAll;

    void fitAnalyse (const float* L, const float* R, int n, const Settings& s)
    {
        // smooth, loudness-like envelopes: the beat must not follow every consonant
        for (int b = 0; b < link::numBands; ++b) { fitBp[b].bandpass (sr, link::bandCentres[b], 1.2); fitEnv[b].setTimes (sr, 12.0f, 280.0f); }
        for (auto& e : fitUEnv) e.setTimes (sr, 12.0f, 280.0f);
        fitEnvAll.setTimes (sr, 12.0f, 280.0f);
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (L[i] + R[i]);
            fitEnvAll.process (m);
            for (int b = 0; b < link::numBands; ++b)
                fitEnv[b].process (fitBp[b].process (m));
        }
        // The vocal's "normal" level per band is learned while it sings, so Threshold works the same
        // for a quiet and a loud vocal: activity = how far the band is above its normal level.
        const float dt = (float) n / (float) sr;
        const float lvl = gainToDb (fitEnvAll.y);
        fitPeak = std::max (lvl, fitPeak - 3.0f * dt);
        const bool active = lvl > -65.0f && lvl > fitPeak - 24.0f;
        const float k = 1.0f - std::exp (-dt / 2.5f), kk = k;
        float bandDb[link::numBands], top = -200.0f;
        for (int b = 0; b < link::numBands; ++b)
        {
            bandDb[b] = gainToDb (fitEnv[b].y);
            if (active) fitTypical[b] = fitTypicalInit ? fitTypical[b] + k * (bandDb[b] - fitTypical[b]) : bandDb[b];
            top = std::max (top, fitTypical[b]);
        }
        if (active) fitTypicalInit = true;
        for (int b = 0; b < link::numBands; ++b)
        {
            fitBandDb[(size_t) b].store (bandDb[b]);
            // bands where the vocal has (almost) nothing never count as "singing"
            const float significance = juce::jlimit (0.0f, 1.0f, (fitTypical[b] - top + 32.0f) / 12.0f);
            const float act = fitTypicalInit ? bandDb[b] - fitTypical[b] - 40.0f * (1.0f - significance) : -60.0f;
            fitActDb[(size_t) b].store (act);
        }
        fitLevelDb.store (lvl);
        fitActive.store (active);

        // the user's bands (same crossovers as on the beat), for the ducking itself
        const int nb = juce::jlimit (1, link::maxFit, s.mfCount);
        if (nb != fitUCount) { fitUInit = false; fitUCount = nb; }
        fitUXo.setup (sr, nb, s.mfXover);
        float bands[link::maxFit];
        for (int i = 0; i < n; ++i)
        {
            fitUXo.process (0.5f * (L[i] + R[i]), bands);
            for (int k = 0; k < nb; ++k) fitUEnv[k].process (bands[k]);
        }
        float uDb[link::maxFit], uTop = -200.0f;
        for (int k = 0; k < nb; ++k)
        {
            uDb[k] = gainToDb (fitUEnv[k].y);
            if (active) fitUTypical[k] = fitUInit ? fitUTypical[k] + kk * (uDb[k] - fitUTypical[k]) : uDb[k];
            uTop = std::max (uTop, fitUTypical[k]);
        }
        if (active) fitUInit = true;
        for (int k = 0; k < link::maxFit; ++k)
        {
            if (k >= nb) { fitULvlDb[(size_t) k].store (-100.0f); fitUActDb[(size_t) k].store (-60.0f); continue; }
            const float significance = juce::jlimit (0.0f, 1.0f, (fitUTypical[k] - uTop + 32.0f) / 12.0f);
            fitULvlDb[(size_t) k].store (uDb[k]);
            fitUActDb[(size_t) k].store (fitUInit ? uDb[k] - fitUTypical[k] - 40.0f * (1.0f - significance) : -60.0f);
        }
    }
    float fitPeak = -100.0f, fitTypical[link::numBands] {};
    bool fitTypicalInit = false;
    Crossover fitUXo;
    Envelope fitUEnv[link::maxFit];
    float fitUTypical[link::maxFit] {};
    bool fitUInit = false;
    int fitUCount = 0;

public:
    std::array<std::atomic<float>, link::numBands> fitBandDb {}, fitActDb {};
    std::array<std::atomic<float>, link::maxFit> fitULvlDb {}, fitUActDb {};
    std::atomic<float> fitLevelDb { -100.0f };
    std::atomic<bool> fitActive { false };
private:
    Biquad dsDetect;

    DelayLine delayL[2], predelay[2], dbl[2];
    double lfo = 0, lfoInc = 0;

    juce::dsp::Reverb reverb;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> dryBuf, dlBuf, rvBuf;
};

// ------------------------------------------------------------------------------------------------
// Mix fit on the beat track (VOCALIZER in Link mode): ducks the beat where the vocal needs room.
// ------------------------------------------------------------------------------------------------
struct FitInput
{
    bool active = false;
    int count = 4;
    float xover[link::maxFit - 1] { 150, 1000, 5000, 8000, 10000, 12000, 14000 };
    float vocalLvlDb[link::maxFit] {};         // dBFS per band (masking test)
    float vocalActDb[link::maxFit] {};         // relative to the vocal's normal level (threshold test)
    float limitDb[link::maxFit] { 3, 3, 3, 3, 3, 3, 3, 3 };
    int onMask = 0xfe;
    int muteMask = 0, soloMask = 0;            // listen: mute a band of the beat / hear only the soloed bands
    float thr = -4, ratio = 2, atk = 80, rel = 400;
};

class FitProcessor
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (int b = 0; b < link::numBands; ++b)
        {
            detect[b].bandpass (sr, link::bandCentres[b], 1.2);
            detect[b].reset();
            env[b].setTimes (sr, 60.0f, 900.0f); env[b].reset();
        }
        for (int k = 0; k < link::maxFit; ++k)
        {
            benv[k].setTimes (sr, 60.0f, 900.0f); benv[k].reset();   // slow: kicks and snares must not move the ducking
            red[k] = red2[k] = hold[k] = held[k] = 0;
            gain[k] = 1;
        }
        for (auto& x : xo) x.reset();
    }

    float reductionDb[link::maxFit] {};   // GR per band
    float beatLvlDb[link::maxFit] {};
    float beatBandDb[link::numBands] {};  // fixed grid for auto-tune

    // A multiband compressor on the beat, driven by the vocal: the beat is split into the user's
    // bands (LR4, flat sum); each band is turned down by how far the vocal is above Threshold,
    // through Ratio, never more than that band's Limit. Hold + two smoothing stages + a rate limit.
    void process (juce::AudioBuffer<float>& buffer, const FitInput& in)
    {
        const int n = buffer.getNumSamples();
        auto* L = buffer.getWritePointer (0);
        auto* R = buffer.getWritePointer (1);
        const int nb = juce::jlimit (1, link::maxFit, in.count);
        for (auto& x : xo) x.setup (sr, nb, in.xover);

        const float atkMs = juce::jlimit (1.0f, 2000.0f, in.atk), relMs = juce::jlimit (10.0f, 5000.0f, in.rel);
        const float holdMs = std::min (250.0f, relMs * 0.35f);
        const float slope = 1.0f - 1.0f / std::max (1.0f, in.ratio);
        constexpr int sub = 32;
        constexpr float knee = 6.0f;
        auto smoothstep = [] (float x) { x = juce::jlimit (0.0f, 1.0f, x); return x * x * (3.0f - 2.0f * x); };

        float bl[link::maxFit], br[link::maxFit];
        for (int start = 0; start < n; start += sub)
        {
            const int len = std::min (sub, n - start);
            const float dt = (float) len / (float) sr * 1000.0f;

            // new gains for this sub-block from the levels so far
            float target[link::maxFit] {};
            for (int k = 0; k < nb; ++k)
            {
                beatLvlDb[k] = gainToDb (benv[k].y);
                const bool on = (in.onMask >> k) & 1;
                if (! in.active || ! on) continue;
                const float over = in.vocalActDb[k] - in.thr;
                float gr = 0;
                if (over > knee * 0.5f) gr = slope * over;
                else if (over > -knee * 0.5f) { const float t = over + knee * 0.5f; gr = slope * t * t / (2.0f * knee); }
                // the beat must actually have energy there; levels are pre-fader, so stay generous
                const float mask = 0.5f + 0.5f * smoothstep ((beatLvlDb[k] - in.vocalLvlDb[k] + 24.0f) / 18.0f);
                const float alive = smoothstep ((beatLvlDb[k] + 80.0f) / 20.0f);
                target[k] = std::min (gr * mask * alive, std::max (0.0f, in.limitDb[k]));
            }
            float g1[link::maxFit];
            for (int k = 0; k < link::maxFit; ++k)
            {
                const bool on = k < nb && ((in.onMask >> k) & 1);
                const float lim = std::max (0.1f, in.limitDb[k]);
                const float slewAtk = std::max (10.0f, 2.5f * lim / (atkMs * 0.001f));   // dB per second
                const float slewRel = std::max (4.0f, 2.5f * lim / (relMs * 0.001f));
                follow (on ? target[k] : 0.0f, held[k], hold[k], red[k], red2[k], dt, atkMs, relMs, holdMs, slewAtk, slewRel);
                red2[k] = std::min (red2[k], std::max (0.0f, in.limitDb[k]));
                reductionDb[k] = k < nb ? red2[k] : 0.0f;
                const bool audible = in.soloMask != 0 ? ((in.soloMask >> k) & 1) : ! ((in.muteMask >> k) & 1);
                g1[k] = audible ? dbToGain (-red2[k]) : 0.0f;
            }

            for (int i = start; i < start + len; ++i)
            {
                const float t = (float) (i - start + 1) / (float) len;   // no steps inside the block
                const float m = 0.5f * (L[i] + R[i]);
                for (int b = 0; b < link::numBands; ++b) env[b].process (detect[b].process (m));
                xo[0].process (L[i], bl);
                xo[1].process (R[i], br);
                float l = 0, r = 0;
                for (int k = 0; k < nb; ++k)
                {
                    benv[k].process (0.5f * (bl[k] + br[k]));
                    const float g = gain[k] + (g1[k] - gain[k]) * t;
                    l += bl[k] * g; r += br[k] * g;
                }
                L[i] = l; R[i] = r;
            }
            for (int k = 0; k < link::maxFit; ++k) gain[k] = g1[k];
        }
        for (int b = 0; b < link::numBands; ++b) beatBandDb[b] = gainToDb (env[b].y);
    }

private:
    // hold -> one-pole attack/release -> second one-pole (S-shaped moves) -> slew limit
    static void follow (float tgt, float& heldV, float& holdT, float& s1, float& s2, float dt,
                        float atkMs, float relMs, float holdMs, float slewAtk, float slewRel)
    {
        if (tgt >= heldV) { heldV = tgt; holdT = holdMs; }
        else if ((holdT -= dt) <= 0) heldV = tgt;
        const float ms1 = heldV > s1 ? atkMs : relMs;
        s1 += (heldV - s1) * (1.0f - std::exp (-dt / ms1));
        const float ms2 = s1 > s2 ? atkMs * 0.5f : relMs * 0.5f;
        float step = (s1 - s2) * (1.0f - std::exp (-dt / ms2));
        const float maxStep = (step > 0 ? slewAtk : slewRel) * dt * 0.001f;
        step = juce::jlimit (-maxStep, maxStep, step);
        s2 += step;
    }

    double sr = 44100;
    Biquad detect[link::numBands];
    Envelope env[link::numBands], benv[link::maxFit];
    Crossover xo[2];
    float red[link::maxFit] {}, red2[link::maxFit] {}, held[link::maxFit] {}, hold[link::maxFit] {}, gain[link::maxFit] {};
};

} // namespace nv::dsp

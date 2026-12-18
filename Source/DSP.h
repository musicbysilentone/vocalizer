#pragma once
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
    void highShelf (double sr, double f, double db, double q = 0.7071)
    {
        double A = std::pow (10.0, db / 40.0), w = juce::MathConstants<double>::twoPi * std::min (f, sr * 0.45) / sr;
        double c = std::cos (w), al = std::sin (w) / (2 * q), sA = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + sA), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sA),
             (A + 1) - (A - 1) * c + sA, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sA);
    }
};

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
    std::array<float, size> buf {};
    std::atomic<int> write { 0 };
};

// ------------------------------------------------------------------------------------------------
struct Settings
{
    bool on[NumModules] {};
    float inGain = 0, gate = -80, gateRel = 80;
    float eqMix = 1, lowCut = 80, pres = 0, presFreq = 3200, air = 0, mud = 0, mudFreq = 320;
    float dsAmount = 0.4f, dsFreq = 6500;
    float cpAmount = 0.5f, cpSpeed = 0.5f, cpMakeup = 0;
    float stDrive = 0.2f, stMix = 0.5f, stTone = 0, stType = 0;
    float dlMix = 0.1f, dlTime = 1, dlFb = 0.25f, dlDuck = 6, dlTone = 4000;
    float rvMix = 0.12f, rvSize = 0.5f, rvPredelay = 25, rvDamp = 0.5f;
    float rvLowcut = 250, rvHighcut = 8000, rvMid = 0, rvMidFreq = 1000;
    float mfDepth = 4, mfSpeed = 0.5f, mfMode = 1, mfLo = 300, mfHi = 5000, mfSens = 0.5f;
    float swWidth = 1.1f, swDouble = 0.12f, swMono = 120;
    float outGain = 0;
    double bpm = 120;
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
        reset();
    }

    int latencySamples() const { return oversampler ? (int) std::round (oversampler->getLatencyInSamples()) : 0; }

    void reset()
    {
        for (auto& f : hp) for (auto& b : f) b.reset();
        for (auto* arr : { &mudF, &presF, &airF, &dsSplit, &stTone, &dlToneF, &rvHp, &monoHp, &rvLc, &rvHc, &rvMidF, &odEmph, &odDeemph })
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
        compGainDb = 0;
    }

    // Live readouts for the UI
    std::atomic<float> gateOpen { 1.0f }, compGr { 0.0f }, deessGr { 0.0f };
    AudioTap tapPreEq, tapPostEq;   // spectrum before / after the EQ

    void process (juce::AudioBuffer<float>& buffer, const Settings& s)
    {
        const int n = buffer.getNumSamples();
        auto* L = buffer.getWritePointer (0);
        auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        if (R == nullptr) return; // processor always gives stereo

        updateFilters (s);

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

        // ---------------- 2. EQ ----------------
        tapPreEq.push (L, R, n);
        if (s.on[1])
            for (int c = 0; c < 2; ++c)
            {
                auto* x = c == 0 ? L : R;
                for (int i = 0; i < n; ++i)
                {
                    float v = hp[c][0].process (x[i]);
                    v = hp[c][1].process (v);
                    v = mudF[c].process (v);
                    v = presF[c].process (v);
                    x[i] = airF[c].process (v);
                }
            }

        tapPostEq.push (L, R, n);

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

        // ---------------- 4. COMPRESSOR (feed-forward, stereo-linked, soft knee) ----------------
        if (s.on[3])
        {
            const float thr = -10.0f - s.cpAmount * 22.0f;
            const float ratio = 1.5f + s.cpAmount * 4.5f;
            const float knee = 6.0f;
            const float atk = juce::jmap (s.cpSpeed, 25.0f, 2.0f);
            const float rel = juce::jmap (s.cpSpeed, 300.0f, 50.0f);
            envComp.setTimes (sr, atk, rel);
            const float makeup = dbToGain (s.cpMakeup + autoMakeup (thr, ratio));
            float maxGr = 0;
            for (int i = 0; i < n; ++i)
            {
                const float lvl = gainToDb (envComp.process (std::max (std::abs (L[i]), std::abs (R[i]))));
                const float over = lvl - thr;
                float grDb = 0;
                if (over > knee * 0.5f)       grDb = over * (1.0f - 1.0f / ratio);
                else if (over > -knee * 0.5f) { const float t = over + knee * 0.5f; grDb = (1.0f - 1.0f / ratio) * t * t / (2 * knee); }
                maxGr = std::max (maxGr, grDb);
                const float g = dbToGain (-grDb) * makeup;
                L[i] *= g; R[i] *= g;
            }
            compGr.store (maxGr);
        }
        else compGr.store (0);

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

        // Mix fit: measure the dry vocal per band (sent to the linked beat track)
        if (s.on[MixFit])
            fitAnalyse (L, R, n);

        // ---------------- 7 + 8. DELAY and REVERB as parallel sends ----------------
        const bool doDelay = s.on[5] && s.dlMix > 0.001f;
        const bool doReverb = s.on[6] && s.rvMix > 0.001f;
        if (doDelay || doReverb)
        {
            dryBuf.makeCopyOf (buffer, true);
            dlBuf.clear(); rvBuf.clear();
            auto* dL = dryBuf.getReadPointer (0);
            auto* dR = dryBuf.getReadPointer (1);

            if (doDelay)
            {
                const float beats = delayBeats[juce::jlimit (0, 5, (int) std::round (s.dlTime))];
                const double bpm = juce::jlimit (40.0, 300.0, s.bpm);
                dlSamples.setTargetValue ((float) std::min (sr * 4.0, 60.0 / bpm * beats * sr));
                envDuck.setTimes (sr, 5.0f, 250.0f);
                const float fb = s.dlFb;
                for (int i = 0; i < n; ++i)
                {
                    const float ds = dlSamples.getNextValue();
                    // ping-pong: left repeats on the right and back
                    const float yL = delayL[0].read (ds), yR = delayL[1].read (ds);
                    const float in = 0.5f * (dL[i] + dR[i]);
                    delayL[0].push (dlToneF[0].process (in + fb * yR));
                    delayL[1].push (dlToneF[1].process (fb * yL));
                    // duck the echoes while the singer is singing
                    const float env = envDuck.process (in);
                    const float duck = dbToGain (-s.dlDuck * juce::jlimit (0.0f, 1.0f, env * 6.0f));
                    dlBuf.setSample (0, i, yL * duck);
                    dlBuf.setSample (1, i, yR * duck);
                }
            }

            if (doReverb)
            {
                juce::dsp::Reverb::Parameters p;
                p.roomSize = 0.3f + 0.68f * s.rvSize;
                p.damping = s.rvDamp;
                p.wetLevel = 1.0f; p.dryLevel = 0.0f; p.width = 1.0f;
                reverb.setParameters (p);
                const float pd = (float) (s.rvPredelay * 0.001 * sr);
                for (int i = 0; i < n; ++i)
                {
                    for (int c = 0; c < 2; ++c)
                    {
                        const float x = (c == 0 ? dL[i] : dR[i]) + 0.4f * dlBuf.getSample (c, i);
                        predelay[c].push (rvHp[c].process (x));
                        rvBuf.setSample (c, i, predelay[c].read (pd));
                    }
                }
                juce::dsp::AudioBlock<float> rb (rvBuf.getArrayOfWritePointers(), 2, (size_t) n);
                reverb.process (juce::dsp::ProcessContextReplacing<float> (rb));
                // reverb EQ: which frequencies the space has
                for (int c = 0; c < 2; ++c)
                {
                    auto* r = rvBuf.getWritePointer (c);
                    for (int i = 0; i < n; ++i)
                        r[i] = rvMidF[c].process (rvHc[c].process (rvLc[c].process (r[i])));
                }
            }

            const float dm = doDelay ? s.dlMix : 0.0f, rm = doReverb ? s.rvMix * 0.7f : 0.0f;
            for (int c = 0; c < 2; ++c)
            {
                auto* x = buffer.getWritePointer (c);
                auto* dl = dlBuf.getReadPointer (c);
                auto* rv = rvBuf.getReadPointer (c);
                for (int i = 0; i < n; ++i)
                    x[i] += dm * dl[i] + rm * rv[i];
            }
        }

        // ---------------- OUTPUT ----------------
        gOut.setTargetValue (dbToGain (s.outGain));
        for (int i = 0; i < n; ++i)
        {
            const float g = gOut.getNextValue();
            L[i] *= g; R[i] *= g;
        }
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
            hp[c][0].highpass (sr, s.lowCut, 0.54);
            hp[c][1].highpass (sr, s.lowCut, 1.31); // 4th-order Butterworth
            mudF[c].peak (sr, s.mudFreq, 1.0, s.mud * s.eqMix);
            presF[c].peak (sr, s.presFreq, 0.9, s.pres * s.eqMix);
            airF[c].highShelf (sr, 10000.0, s.air * s.eqMix);
            rvLc[c].highpass (sr, s.rvLowcut, 0.7071);
            rvHc[c].lowpass (sr, s.rvHighcut, 0.7071);
            rvMidF[c].peak (sr, s.rvMidFreq, 0.8, s.rvMid);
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
    float compGainDb = 0;

    Biquad hp[2][2], mudF[2], presF[2], airF[2], dsSplit[2], stTone[2], dlToneF[2], rvHp[2], monoHp[2];
    Biquad rvLc[2], rvHc[2], rvMidF[2], odEmph[2], odDeemph[2];
    Biquad fitBp[link::numBands];
    Envelope fitEnv[link::numBands], fitEnvAll;

    void fitAnalyse (const float* L, const float* R, int n)
    {
        for (int b = 0; b < link::numBands; ++b) { fitBp[b].bandpass (sr, link::bandCentres[b], 1.2); fitEnv[b].setTimes (sr, 5.0f, 120.0f); }
        fitEnvAll.setTimes (sr, 5.0f, 120.0f);
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (L[i] + R[i]);
            fitEnvAll.process (m);
            for (int b = 0; b < link::numBands; ++b)
                fitEnv[b].process (fitBp[b].process (m));
        }
        for (int b = 0; b < link::numBands; ++b)
            fitBandDb[(size_t) b].store (gainToDb (fitEnv[b].y));
        fitLevelDb.store (gainToDb (fitEnvAll.y));
    }

public:
    std::array<std::atomic<float>, link::numBands> fitBandDb {};
    std::atomic<float> fitLevelDb { -100.0f };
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
    int mode = 1;                               // 0 sidechain (whole beat), 1 frequency
    float vocalBandDb[link::numBands] {};
    float vocalLevelDb = -100;
    float depth = 4, speed = 0.5f, lo = 300, hi = 5000, sens = 0.5f;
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
            env[b].setTimes (sr, 5.0f, 120.0f); env[b].reset();
            red[b] = 0;
            for (int c = 0; c < 2; ++c) { eq[c][b].reset(); eq[c][b].peak (sr, link::bandCentres[b], 1.4, 0.0); }
        }
        broad = 0;
    }

    float reductionDb[link::numBands] {};
    float beatBandDb[link::numBands] {};
    float broadbandDb = 0;

    void process (juce::AudioBuffer<float>& buffer, const FitInput& in)
    {
        const int n = buffer.getNumSamples();
        auto* L = buffer.getWritePointer (0);
        auto* R = buffer.getWritePointer (1);
        const float atkMs = juce::jmap (in.speed, 30.0f, 3.0f), relMs = juce::jmap (in.speed, 400.0f, 80.0f);
        const float vocalThr = -50.0f + 25.0f * (1.0f - in.sens);     // vocal band level that counts as "singing"
        constexpr int sub = 32;

        for (int start = 0; start < n; start += sub)
        {
            const int len = std::min (sub, n - start);
            const float dt = (float) len / (float) sr * 1000.0f;
            // 1) beat level per band
            for (int i = start; i < start + len; ++i)
            {
                const float m = 0.5f * (L[i] + R[i]);
                for (int b = 0; b < link::numBands; ++b) env[b].process (detect[b].process (m));
            }
            // 2) target reduction per band
            float target[link::numBands] {};
            float bandWeightSum = 0, broadTarget = 0;
            for (int b = 0; b < link::numBands; ++b)
            {
                beatBandDb[b] = gainToDb (env[b].y);
                if (! in.active) continue;
                const float f = link::bandCentres[b];
                // soft edges of the focus range (half an octave)
                const float inRange = juce::jlimit (0.0f, 1.0f, std::min ((float) std::log2 (f / in.lo) * 2.0f + 1.0f,
                                                                          (float) std::log2 (in.hi / f) * 2.0f + 1.0f));
                const float act = juce::jlimit (0.0f, 1.0f, (in.vocalBandDb[b] - vocalThr) / 12.0f);
                // the beat must actually have energy there; levels are pre-fader, so stay generous
                const float mask = juce::jlimit (0.3f, 1.0f, (beatBandDb[b] - in.vocalBandDb[b] + 24.0f) / 12.0f)
                                 * juce::jlimit (0.0f, 1.0f, (beatBandDb[b] + 80.0f) / 20.0f);
                target[b] = in.depth * inRange * act * mask;
                bandWeightSum += inRange;
            }
            if (in.active && in.mode == 0)
                broadTarget = in.depth * juce::jlimit (0.0f, 1.0f, (in.vocalLevelDb - (vocalThr + 6.0f)) / 12.0f);

            // 3) smooth (attack / release) and apply
            auto smooth = [&] (float& cur, float tgt)
            {
                const float ms = tgt > cur ? atkMs : relMs;
                cur += (tgt - cur) * (1.0f - std::exp (-dt / ms));
            };
            const bool freqMode = in.mode != 0;
            for (int b = 0; b < link::numBands; ++b)
            {
                smooth (red[b], freqMode ? target[b] : 0.0f);
                reductionDb[b] = red[b];
                for (int c = 0; c < 2; ++c) eq[c][b].peak (sr, link::bandCentres[b], 1.4, -red[b]);
            }
            smooth (broad, freqMode ? 0.0f : broadTarget);
            broadbandDb = broad;
            const float g = dbToGain (-broad);
            for (int i = start; i < start + len; ++i)
            {
                float l = L[i], r = R[i];
                for (int b = 0; b < link::numBands; ++b) { l = eq[0][b].process (l); r = eq[1][b].process (r); }
                L[i] = l * g; R[i] = r * g;
            }
            juce::ignoreUnused (bandWeightSum);
        }
    }

private:
    double sr = 44100;
    Biquad detect[link::numBands], eq[2][link::numBands];
    Envelope env[link::numBands];
    float red[link::numBands] {};
    float broad = 0;
};
} // namespace nv::dsp

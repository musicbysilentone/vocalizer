#include "Analyzer.h"
#include "DSP.h"

namespace nv
{
static float percentile (std::vector<float> v, float p)
{
    if (v.empty()) return -100.0f;
    std::sort (v.begin(), v.end());
    const auto idx = (size_t) juce::jlimit (0, (int) v.size() - 1, (int) std::round (p * (float) (v.size() - 1)));
    return v[idx];
}

AnalysisResult analyseVocal (const float* x, int n, double sr)
{
    AnalysisResult r;
    const int order = sr > 60000 ? 13 : 12;
    const int size = 1 << order, hop = size / 2;
    if (n < size * 4) return r; // not enough audio

    juce::dsp::FFT fft (order);
    juce::dsp::WindowingFunction<float> window ((size_t) size, juce::dsp::WindowingFunction<float>::hann, false);
    std::vector<float> frame ((size_t) size * 2);

    const int numBins = size / 2;
    const double binHz = sr / size;
    auto binOf = [&] (double hz) { return juce::jlimit (1, numBins - 1, (int) std::round (hz / binHz)); };

    struct Frame { float rmsDb; std::vector<float> power; };
    std::vector<Frame> frames;
    for (int start = 0; start + size <= n; start += hop)
    {
        double sum = 0;
        for (int i = 0; i < size; ++i) sum += (double) x[start + i] * x[start + i];
        const float rmsDb = 10.0f * (float) std::log10 (sum / size + 1e-12);

        std::fill (frame.begin(), frame.end(), 0.0f);
        std::copy (x + start, x + start + size, frame.begin());
        window.multiplyWithWindowingTable (frame.data(), (size_t) size);
        fft.performFrequencyOnlyForwardTransform (frame.data(), true);

        Frame f { rmsDb, std::vector<float> ((size_t) numBins) };
        for (int b = 0; b < numBins; ++b) f.power[(size_t) b] = frame[(size_t) b] * frame[(size_t) b];
        frames.push_back (std::move (f));
    }

    // ---- loudness (BS.1770): the mono capture is treated as a centred vocal (same signal L and R) ----
    {
        dsp::Biquad shelf, hp;
        dsp::kWeighting (shelf, hp, sr);
        const int blockLen = (int) (sr * 0.4), step = (int) (sr * 0.1);
        std::vector<double> sq ((size_t) n);
        for (int i = 0; i < n; ++i) { const float k = hp.process (shelf.process (x[i])); sq[(size_t) i] = (double) k * k; }
        std::vector<double> prefix ((size_t) n + 1, 0.0);
        for (int i = 0; i < n; ++i) prefix[(size_t) i + 1] = prefix[(size_t) i] + sq[(size_t) i];
        std::vector<double> z;     // mean square per 400 ms block (both channels summed)
        std::vector<float> lufs;
        for (int s = 0; s + blockLen <= n; s += step)
        {
            const double ms = 2.0 * (prefix[(size_t) (s + blockLen)] - prefix[(size_t) s]) / blockLen;
            z.push_back (ms);
            lufs.push_back (dsp::msToLufs (ms));
        }
        auto gatedMean = [&] (float threshold)
        {
            double sum = 0; int cnt = 0;
            for (size_t j = 0; j < z.size(); ++j) if (lufs[j] > threshold) { sum += z[j]; ++cnt; }
            return cnt > 0 ? dsp::msToLufs (sum / cnt) : -100.0f;
        };
        const float ungated = gatedMean (-70.0f);              // absolute gate
        r.levelLufs = ungated > -100.0f ? gatedMean (ungated - 10.0f) : -100.0f;   // relative gate
        // noise between phrases: short 100 ms blocks so pauses are not mixed with singing
        std::vector<float> shortLufs;
        for (int s = 0; s + step <= n; s += step)
            shortLufs.push_back (dsp::msToLufs (2.0 * (prefix[(size_t) (s + step)] - prefix[(size_t) s]) / step));
        r.noiseLufs = percentile (shortLufs, 0.10f);
    }

    // ---- levels ----
    std::vector<float> all;
    for (auto& f : frames) all.push_back (f.rmsDb);
    r.noiseDb = std::max (-100.0f, percentile (all, 0.10f));
    const float activeThr = std::max (r.noiseDb + 12.0f, -65.0f);

    std::vector<const Frame*> active;
    std::vector<float> activeDb;
    for (auto& f : frames)
        if (f.rmsDb > activeThr) { active.push_back (&f); activeDb.push_back (f.rmsDb); }
    if (active.size() < 10) return r; // basically silence

    double pw = 0;
    for (auto v : activeDb) pw += std::pow (10.0, v / 10.0);
    r.levelDb = 10.0f * (float) std::log10 (pw / (double) activeDb.size());
    r.dynRangeDb = percentile (activeDb, 0.90f) - percentile (activeDb, 0.20f);

    // ---- average spectrum of the singing parts ----
    std::vector<double> spec ((size_t) numBins, 0.0);
    for (auto* f : active)
        for (int b = 0; b < numBins; ++b) spec[(size_t) b] += f->power[(size_t) b];

    auto bandDb = [&] (const std::vector<double>& s, double f1, double f2)
    {
        f2 = std::min (f2, sr * 0.45);
        if (f2 <= f1) return -100.0f;
        double sum = 0; int cnt = 0;
        for (int b = binOf (f1); b <= binOf (f2); ++b) { sum += s[(size_t) b]; ++cnt; }
        return 10.0f * (float) std::log10 (sum / std::max (1, cnt) + 1e-20);
    };
    // smoothed (about 1/3 octave) level at a frequency
    auto smoothDb = [&] (const std::vector<double>& s, double hz) { return bandDb (s, hz / 1.12, hz * 1.12); };

    const float ref = bandDb (spec, 500, 2000);

    // mud
    r.mudExcessDb = bandDb (spec, 200, 500) - ref - 3.0f;
    {
        float best = -1000; double bestHz = 320;
        for (double hz = 180; hz <= 600; hz *= 1.03)
        {
            const float v = smoothDb (spec, hz);
            if (v > best) { best = v; bestHz = hz; }
        }
        r.mudFreq = (float) bestHz;
    }

    // lowest useful frequency
    {
        float mx = -1000;
        for (double hz = 80; hz <= 1000; hz *= 1.03) mx = std::max (mx, smoothDb (spec, hz));
        double lowHz = 80;
        for (double hz = 50; hz <= 400; hz *= 1.03)
            if (smoothDb (spec, hz) > mx - 24.0f) { lowHz = hz; break; }
        r.lowFreq = (float) lowHz;
    }

    // presence / air relative to the mid range of a balanced vocal
    r.relMud = bandDb (spec, 200, 500) - ref;
    r.relPres = bandDb (spec, 2000, 5000) - ref;
    r.relAir = bandDb (spec, 10000, 15000) - ref;
    r.hasAir = sr > 32000;
    const float presDiff = r.relPres + 4.0f;
    const float airDiff = r.relAir + 18.0f;

    // ---- sibilance: look at the most sibilant 15 % of frames ----
    std::vector<std::pair<float, const Frame*>> sibRank;
    for (auto* f : active)
    {
        double hi = 0, full = 0;
        for (int b = binOf (5000); b <= binOf (std::min (10000.0, sr * 0.45)); ++b) hi += f->power[(size_t) b];
        for (int b = binOf (100); b <= binOf (std::min (10000.0, sr * 0.45)); ++b) full += f->power[(size_t) b];
        sibRank.push_back ({ (float) (10.0 * std::log10 ((hi + 1e-20) / (full + 1e-20))), f });
    }
    std::sort (sibRank.begin(), sibRank.end(), [] (auto& a, auto& b) { return a.first > b.first; });
    const size_t topN = std::max<size_t> (3, sibRank.size() * 15 / 100);
    std::vector<double> sibSpec ((size_t) numBins, 0.0);
    float sibRatio = 0;
    for (size_t i = 0; i < topN && i < sibRank.size(); ++i)
    {
        sibRatio += sibRank[i].first;
        for (int b = 0; b < numBins; ++b) sibSpec[(size_t) b] += sibRank[i].second->power[(size_t) b];
    }
    sibRatio /= (float) std::min (topN, sibRank.size());
    {
        float best = -1000; double bestHz = 6500;
        for (double hz = 4500; hz <= std::min (10000.0, sr * 0.44); hz *= 1.02)
        {
            const float v = smoothDb (sibSpec, hz);
            if (v > best) { best = v; bestHz = hz; }
        }
        r.sibFreq = (float) bestHz;
    }

    // ---- suggested settings ----
    r.inGain = juce::jlimit (-24.0f, 24.0f, -20.0f - r.levelDb);
    {
        const float noiseAfter = r.noiseDb + r.inGain;
        float g = noiseAfter + 8.0f;
        g = std::min (g, -20.0f - 18.0f);     // never close on quiet singing
        r.gate = g < -75.0f ? -80.0f : juce::jlimit (-90.0f, -38.0f, g);
    }
    r.lowCut   = juce::jlimit (60.0f, 180.0f, r.lowFreq * 0.75f);
    r.mud      = juce::jlimit (-6.0f, 0.0f, -0.7f * r.mudExcessDb);
    r.pres     = juce::jlimit (-2.0f, 5.0f, -0.6f * presDiff);
    r.air      = sr > 32000 ? juce::jlimit (0.0f, 6.0f, -0.5f * airDiff) : 0.0f;
    r.dsFreq   = juce::jlimit (4500.0f, 10000.0f, r.sibFreq);
    r.dsAmount = juce::jlimit (0.15f, 0.9f, (sibRatio + 22.0f) / 16.0f);
    r.cpAmount = juce::jlimit (0.25f, 0.8f, (r.dynRangeDb - 6.0f) / 16.0f);
    r.cpLevel  = juce::jlimit (0.2f, 0.8f, (r.dynRangeDb - 6.0f) / 14.0f);
    r.quietDb  = percentile (activeDb, 0.05f);

    // ---- gate: above the background noise, below the quietest singing ----
    {
        const float noiseAfter = r.noiseDb + r.inGain, quietAfter = r.quietDb + r.inGain;
        float g = std::min (noiseAfter + 8.0f, quietAfter - 10.0f);
        g = std::max (g, noiseAfter + 3.0f);
        r.gate = noiseAfter < -82.0f ? -80.0f : juce::jlimit (-89.0f, -30.0f, g);
    }

    // ---- corrective EQ: make the spectrum flat ----
    // "Flat" for a voice = the long-term spectrum of a well-balanced, professionally mixed vocal.
    // Target = 70 % that reference curve, 30 % the voice's own 1-octave trend (so the voice keeps
    // its character); the deviations from it are straightened with up to 7 bands (+ the low cut).
    {
        static const float refHz[] = { 100, 150, 200, 300, 500, 800, 1000, 1500, 2000, 3000, 4000, 6000, 8000, 10000, 12000, 16000 };
        static const float refDb[] = { -8, -3, -1, 0, 0, -0.5f, -1, -2.5f, -4, -6, -7.5f, -10, -12.5f, -14.5f, -17, -22 };
        auto ref = [] (double hz)
        {
            const int n = (int) (sizeof (refHz) / sizeof (refHz[0]));
            if (hz <= refHz[0]) return refDb[0];
            for (int i = 1; i < n; ++i)
                if (hz <= refHz[i])
                {
                    const double t = std::log (hz / refHz[i - 1]) / std::log ((double) refHz[i] / refHz[i - 1]);
                    return (float) (refDb[i - 1] + t * (refDb[i] - refDb[i - 1]));
                }
            return refDb[n - 1];
        };
        const double top = std::min (14000.0, sr * 0.42), bottom = std::max (90.0, (double) r.lowCut * 1.4);
        std::vector<double> gf;
        for (double f = 40.0; f <= top * 1.06; f *= std::pow (2.0, 1.0 / 12.0)) gf.push_back (f);
        const int G = (int) gf.size();
        std::vector<float> meas ((size_t) G), target ((size_t) G), res ((size_t) G, 0.0f);
        // smoothing: 1/3 octave, but never narrower than +-150 Hz, so the gaps between the
        // harmonics of the voice are not mistaken for holes in the spectrum
        for (int i = 0; i < G; ++i)
        {
            const double f = gf[(size_t) i];
            const double lo = std::min (f / 1.122, std::max (20.0, f - 150.0)), hi = std::max (f * 1.122, f + 150.0);
            meas[(size_t) i] = bandDb (spec, lo, hi);
        }
        // align the reference with the voice in the 300 Hz - 3 kHz range
        double off = 0; int cnt = 0;
        for (int i = 0; i < G; ++i) if (gf[(size_t) i] >= 300 && gf[(size_t) i] <= 3000) { off += meas[(size_t) i] - ref (gf[(size_t) i]); ++cnt; }
        off /= std::max (1, cnt);
        for (int i = 0; i < G; ++i)
        {
            double w = 0; int c = 0;
            for (int j = std::max (0, i - 6); j <= std::min (G - 1, i + 6); ++j) { w += meas[(size_t) j]; ++c; }
            target[(size_t) i] = (float) (0.7 * (ref (gf[(size_t) i]) + off) + 0.3 * (w / c));
            if (gf[(size_t) i] >= bottom && gf[(size_t) i] <= top) res[(size_t) i] = meas[(size_t) i] - target[(size_t) i];
        }
        r.spectrumDev = res;

        // band 1: the low cut
        r.eqCount = 0;
        r.eqBand[r.eqCount++] = { EqLowCut, r.lowCut, 0.0f, 0.7071f, false, 0.0f, -30.0f };

        auto applyBand = [&] (const AnalysisResult::EqBandResult& b)
        {
            dsp::Biquad f1, f2; bool two = false;
            dsp::EqBand eb { b.type, b.freq, b.gain, b.q, false, 0, 0 };
            dsp::ParamEq::bandFilters (sr, eb, b.gain, f1, f2, two);
            for (int i = 0; i < G; ++i)
                if (gf[(size_t) i] >= bottom && gf[(size_t) i] <= top)
                    res[(size_t) i] += (float) dsp::magDb (f1, gf[(size_t) i], sr) + (two ? dsp::magDb (f2, gf[(size_t) i], sr) : 0.0);
        };
        while (r.eqCount < maxEqBands)
        {
            int pk = -1; float best = 1.2f;   // smaller deviations are not worth a band
            for (int i = 0; i < G; ++i) if (std::abs (res[(size_t) i]) > best) { best = std::abs (res[(size_t) i]); pk = i; }
            if (pk < 0) break;
            const float v = res[(size_t) pk];
            int lo = pk, hi = pk;
            while (lo > 0 && res[(size_t) lo - 1] * v > 0 && std::abs (res[(size_t) lo - 1]) > std::abs (v) * 0.5f) --lo;
            while (hi < G - 1 && res[(size_t) hi + 1] * v > 0 && std::abs (res[(size_t) hi + 1]) > std::abs (v) * 0.5f) ++hi;
            // one band per area: nothing within 1/3 octave of a band that is already there
            bool taken = false;
            for (int k = 1; k < r.eqCount; ++k) taken = taken || std::abs (std::log2 (gf[(size_t) pk] / r.eqBand[k].freq)) < 1.0 / 3.0;
            if (taken) { for (int i = std::max (0, pk - 4); i <= std::min (G - 1, pk + 4); ++i) res[(size_t) i] = 0; continue; }
            const double bw = std::max (1.0 / 3.0, std::log2 (gf[(size_t) hi] / gf[(size_t) lo]));
            const double pq = std::sqrt (std::pow (2.0, bw)) / (std::pow (2.0, bw) - 1.0);
            AnalysisResult::EqBandResult b;
            b.freq = (float) gf[(size_t) pk];
            b.q = (float) juce::jlimit (0.5, 4.0, pq);
            b.type = EqBell;
            if (gf[(size_t) hi] >= top * 0.94 && b.freq > 6000) { b.type = EqHighShelf; b.freq = (float) gf[(size_t) lo]; b.q = 0.7071f; }
            else if (gf[(size_t) lo] <= bottom * 1.06 && b.freq < 250) { b.type = EqLowShelf; b.freq = (float) gf[(size_t) hi]; b.q = 0.7071f; }
            const bool sib = b.freq > 4500 && b.freq < 10000;               // the de-esser handles S sounds
            b.gain = juce::jlimit (sib ? -6.0f : -15.0f, 6.0f, -v);
            if (b.gain > 0) b.q = std::min (b.q, 2.0f);                     // boosts only wide and gentle
            applyBand (b);
            r.eqBand[r.eqCount++] = b;
            if (std::abs (b.gain) < 0.3f) break;
        }

        // dynamic bands: a cut whose frequency only jumps out sometimes (resonance on loud notes,
        // harsh vowels, boomy low notes) is only applied when that frequency is loud
        std::vector<float> fullDb;
        for (auto* f : active)
        {
            double full = 0;
            for (int bb = binOf (200); bb <= binOf (std::min (8000.0, sr * 0.45)); ++bb) full += f->power[(size_t) bb];
            fullDb.push_back ((float) (10.0 * std::log10 (full + 1e-20)));
        }
        for (int k = 1; k < r.eqCount; ++k)
        {
            auto& b = r.eqBand[k];
            if (b.type != EqBell || b.gain > -1.0f || b.freq < 150 || b.freq > 9000) continue;
            const double half = std::pow (2.0, 0.5 / std::max (0.7f, b.q));
            std::vector<float> rel;
            for (size_t i = 0; i < active.size(); ++i)
            {
                double e = 0;
                for (int bb = binOf (b.freq / half); bb <= binOf (b.freq * half); ++bb) e += active[i]->power[(size_t) bb];
                rel.push_back ((float) (10.0 * std::log10 (e + 1e-20)) - fullDb[i]);
            }
            const float spread = percentile (rel, 0.90f) - percentile (rel, 0.50f);
            if (spread < 5.0f) continue;
            // threshold measured the way the plugin's detector hears it (band-pass + envelope)
            dsp::Biquad bp; bp.bandpass (sr, b.freq, juce::jlimit (0.5, 6.0, (double) b.q));
            dsp::Envelope env; env.setTimes (sr, 5.0f, 120.0f);
            std::vector<float> lv;
            const int hopS = (int) (sr * 0.02);
            for (int i = 0; i < n; ++i)
            {
                env.process (bp.process (x[i]));
                if (i % hopS == 0) lv.push_back (dsp::gainToDb (env.y));
            }
            std::vector<float> loud;
            const float floorLv = percentile (lv, 0.3f);
            for (auto v : lv) if (v > floorLv) loud.push_back (v);
            b.dyn = true;
            b.thr = percentile (loud, 0.6f);
            b.range = -juce::jlimit (2.0f, 9.0f, 0.6f * spread);
            b.gain *= 0.5f;                      // a little always, the rest only when it jumps out
        }
        std::sort (r.eqBand + 1, r.eqBand + r.eqCount, [] (auto& a, auto& b2) { return a.freq < b2.freq; });
    }

    r.valid = true;
    return r;
}

// ---- persistence ----
static const char* fieldNames[] = { "relMud", "relPres", "relAir", "levelDb", "noiseDb", "levelLufs", "noiseLufs", "dynRangeDb", "mudFreq", "mudExcessDb", "sibFreq", "lowFreq",
                                    "inGain", "gate", "lowCut", "mud", "pres", "presFreq", "air", "dsAmount", "dsFreq", "cpAmount", "cpLevel", "quietDb" };

static std::vector<float*> fields (AnalysisResult& r)
{
    return { &r.relMud, &r.relPres, &r.relAir, &r.levelDb, &r.noiseDb, &r.levelLufs, &r.noiseLufs, &r.dynRangeDb, &r.mudFreq, &r.mudExcessDb, &r.sibFreq, &r.lowFreq,
             &r.inGain, &r.gate, &r.lowCut, &r.mud, &r.pres, &r.presFreq, &r.air, &r.dsAmount, &r.dsFreq, &r.cpAmount, &r.cpLevel, &r.quietDb };
}

juce::ValueTree AnalysisResult::toTree() const
{
    juce::ValueTree t ("Analysis");
    t.setProperty ("valid", valid, nullptr);
    t.setProperty ("hasAir", hasAir, nullptr);
    auto copy = *this;
    auto f = fields (copy);
    for (size_t i = 0; i < f.size(); ++i) t.setProperty (fieldNames[i], *f[i], nullptr);
    juce::StringArray bands;
    for (int k = 0; k < eqCount; ++k)
    {
        const auto& b = eqBand[k];
        bands.add (juce::String (b.type) + " " + juce::String (b.freq) + " " + juce::String (b.gain) + " " + juce::String (b.q) + " "
                   + juce::String (b.dyn ? 1 : 0) + " " + juce::String (b.range) + " " + juce::String (b.thr));
    }
    t.setProperty ("eqBands", bands.joinIntoString (";"), nullptr);
    juce::StringArray dev;
    for (auto d : spectrumDev) dev.add (juce::String (d, 2));
    t.setProperty ("spectrumDev", dev.joinIntoString (" "), nullptr);
    return t;
}

AnalysisResult AnalysisResult::fromTree (const juce::ValueTree& t)
{
    AnalysisResult r;
    if (! t.isValid()) return r;
    r.valid = t.getProperty ("valid", false);
    auto f = fields (r);
    for (size_t i = 0; i < f.size(); ++i)
        if (t.hasProperty (fieldNames[i])) *f[i] = (float) t.getProperty (fieldNames[i]);
    r.hasAir = t.getProperty ("hasAir", true);
    juce::StringArray bands;
    bands.addTokens (t.getProperty ("eqBands", "").toString(), ";", "");
    bands.removeEmptyStrings();
    r.eqCount = 0;
    for (auto& bs : bands)
    {
        juce::StringArray v; v.addTokens (bs, " ", ""); v.removeEmptyStrings();
        if (v.size() < 7 || r.eqCount >= 8) continue;
        r.eqBand[r.eqCount++] = { v[0].getIntValue(), v[1].getFloatValue(), v[2].getFloatValue(), v[3].getFloatValue(),
                                  v[4].getIntValue() != 0, v[5].getFloatValue(), v[6].getFloatValue() };
    }
    if (r.valid && r.eqCount == 0)   // project from before 1.7: rebuild the bands from the old suggestions
    {
        r.eqBand[r.eqCount++] = { EqLowCut, r.lowCut, 0.0f, 0.7071f, false, 0.0f, -30.0f };
        if (std::abs (r.mud) > 0.1f) r.eqBand[r.eqCount++] = { EqBell, r.mudFreq, r.mud, 1.0f, false, -6.0f, -30.0f };
        if (std::abs (r.pres) > 0.1f) r.eqBand[r.eqCount++] = { EqBell, r.presFreq, r.pres, 0.9f, false, -6.0f, -30.0f };
        if (std::abs (r.air) > 0.1f) r.eqBand[r.eqCount++] = { EqHighShelf, 10000.0f, r.air, 0.7071f, false, -6.0f, -30.0f };
    }
    {
        juce::StringArray dev; dev.addTokens (t.getProperty ("spectrumDev", "").toString(), " ", ""); dev.removeEmptyStrings();
        for (auto& d : dev) r.spectrumDev.push_back (d.getFloatValue());
    }
    if (! t.hasProperty ("relMud"))
    {   // project saved by 1.0: derive the tonal balance from the old suggestions
        r.relMud = 3.0f + r.mudExcessDb;
        r.relPres = -4.0f - r.pres / 0.6f;
        r.relAir = -18.0f - r.air / 0.5f;
    }
    return r;
}
}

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
    r.valid = true;
    return r;
}

// ---- persistence ----
static const char* fieldNames[] = { "relMud", "relPres", "relAir", "levelDb", "noiseDb", "levelLufs", "noiseLufs", "dynRangeDb", "mudFreq", "mudExcessDb", "sibFreq", "lowFreq",
                                    "inGain", "gate", "lowCut", "mud", "pres", "presFreq", "air", "dsAmount", "dsFreq", "cpAmount" };

static std::vector<float*> fields (AnalysisResult& r)
{
    return { &r.relMud, &r.relPres, &r.relAir, &r.levelDb, &r.noiseDb, &r.levelLufs, &r.noiseLufs, &r.dynRangeDb, &r.mudFreq, &r.mudExcessDb, &r.sibFreq, &r.lowFreq,
             &r.inGain, &r.gate, &r.lowCut, &r.mud, &r.pres, &r.presFreq, &r.air, &r.dsAmount, &r.dsFreq, &r.cpAmount };
}

juce::ValueTree AnalysisResult::toTree() const
{
    juce::ValueTree t ("Analysis");
    t.setProperty ("valid", valid, nullptr);
    t.setProperty ("hasAir", hasAir, nullptr);
    auto copy = *this;
    auto f = fields (copy);
    for (size_t i = 0; i < f.size(); ++i) t.setProperty (fieldNames[i], *f[i], nullptr);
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
    if (! t.hasProperty ("relMud"))
    {   // project saved by 1.0: derive the tonal balance from the old suggestions
        r.relMud = 3.0f + r.mudExcessDb;
        r.relPres = -4.0f - r.pres / 0.6f;
        r.relAir = -18.0f - r.air / 0.5f;
    }
    return r;
}
}

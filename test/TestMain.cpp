// Offline test harness: runs the plugin without a DAW.
//  - feeds a synthetic "vocal" (harmonics + vibrato + breaths/noise + sibilant bursts)
//  - runs the 30 s analysis
//  - checks the output is finite and sensible, checks state save/restore
//  - renders the UI to PNG files (needs a display, e.g. xvfb-run)
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>

using namespace juce;

static int failures = 0;
#define CHECK(cond, msg) do { if (! (cond)) { ++failures; std::cout << "FAIL: " << msg << "\n"; } else std::cout << "ok:   " << msg << "\n"; } while (0)

static AudioBuffer<float> makeVocal (double sr, double seconds, float levelDb)
{
    const int n = (int) (sr * seconds);
    AudioBuffer<float> b (2, n);
    Random rnd (42);
    double ph = 0;
    const float amp = std::pow (10.0f, levelDb / 20.0f);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr;
        const double phrase = std::fmod (t, 3.0);                 // 2.4 s singing, 0.6 s pause
        const bool singing = phrase < 2.4;
        const double env = singing ? std::min (1.0, phrase * 8) * std::min (1.0, (2.4 - phrase) * 8) * (0.6 + 0.4 * std::sin (t * 1.3)) : 0.0;
        const double f0 = 196.0 * (1.0 + 0.25 * std::floor (std::fmod (t, 6.0) / 1.5) / 3.0) * (1.0 + 0.008 * std::sin (t * 2 * MathConstants<double>::pi * 5.5));
        ph += 2 * MathConstants<double>::pi * f0 / sr;
        double v = 0;
        for (int h = 1; h <= 30; ++h)
        {
            const double fh = f0 * h;
            if (fh > sr * 0.45) break;
            // vowel-ish formants + a muddy bump near 300 Hz
            const double form = 1.0 / h + 0.6 * std::exp (-std::pow ((fh - 700) / 200, 2)) + 0.4 * std::exp (-std::pow ((fh - 2800) / 500, 2))
                              + 0.5 * std::exp (-std::pow ((fh - 300) / 80, 2));
            v += form * std::sin (ph * h);
        }
        double s = v * env * 0.25;
        // sibilant burst at the start of each phrase
        if (singing && phrase < 0.12) s += (rnd.nextFloat() * 2 - 1) * 0.25 * (1.0 - phrase / 0.12);
        s += (rnd.nextFloat() * 2 - 1) * 0.0015; // room noise / hiss
        b.setSample (0, i, (float) (s * amp));
        b.setSample (1, i, (float) (s * amp));
    }
    return b;
}

static void sibilanceFilter (AudioBuffer<float>& b, double sr) // make the bursts sound like "s" (high-passed)
{
    nv::dsp::Biquad hp[2];
    for (auto& h : hp) h.highpass (sr, 300, 0.7);
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (c, i, hp[c].process (b.getSample (c, i)));
}

static bool allFinite (const AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i))) return false;
    return true;
}

static float rmsDb (const AudioBuffer<float>& b)
{
    double s = 0;
    for (int i = 0; i < b.getNumSamples(); ++i) s += (double) b.getSample (0, i) * b.getSample (0, i);
    return 10.0f * (float) std::log10 (s / b.getNumSamples() + 1e-20);
}

static AudioBuffer<float> runThrough (VocalizerProcessor& p, const AudioBuffer<float>& in, int block)
{
    AudioBuffer<float> out (in);
    MidiBuffer midi;
    for (int pos = 0; pos < out.getNumSamples(); pos += block)
    {
        const int n = std::min (block, out.getNumSamples() - pos);
        AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, n);
        p.processBlock (view, midi);
    }
    return out;
}

static void writeWav (const AudioBuffer<float>& b, double sr, const File& f)
{
    f.deleteFile();
    WavAudioFormat wav;
    std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (f), sr, 2, 24, {}, 0));
    if (w) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

static void snapshot (Component& c, const File& f)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
    f.deleteFile();
    FileOutputStream os (f);
    PNGImageFormat().writeImageToStream (img, os);
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    const File outDir = argc > 1 ? File (argv[1]) : File::getCurrentWorkingDirectory();
    outDir.createDirectory();
    const double sr = 48000;

    for (double rate : { 44100.0, 48000.0, 96000.0 })
    {
        VocalizerProcessor p;
        p.setPlayConfigDetails (2, 2, rate, 256);
        p.prepareToPlay (rate, 256);
        auto in = makeVocal (rate, 4.0, -30.0f);
        auto out = runThrough (p, in, 256);
        CHECK (allFinite (out), "finite output at " + String (rate) + " Hz");
        CHECK (out.getMagnitude (0, out.getNumSamples()) < 4.0f, "no runaway level at " + String (rate) + " Hz");
    }

    // ---- stability: long runs, all sample rates, random block sizes (regression for a delay-line overrun) ----
    for (double rate : { 44100.0, 48000.0, 88200.0, 96000.0 })
    {
        VocalizerProcessor sp;
        sp.setPlayConfigDetails (2, 2, rate, 1024);
        sp.prepareToPlay (rate, 1024);
        auto in = makeVocal (rate, 20.0, -20.0f);
        Random rnd (7);
        MidiBuffer midi;
        float peak = 0; bool finite = true;
        for (int pos = 0; pos < in.getNumSamples();)
        {
            const int n = std::min (1 + rnd.nextInt (1024), in.getNumSamples() - pos);
            AudioBuffer<float> view (in.getArrayOfWritePointers(), 2, pos, n);
            sp.processBlock (view, midi);
            const float m = view.getMagnitude (0, n);
            finite = finite && std::isfinite (m);
            peak = std::max (peak, m);
            pos += n;
        }
        CHECK (finite && peak < 2.0f, "stable for 20 s at " + String (rate) + " Hz with random block sizes (peak " + String (peak, 3) + ")");
    }

    // ---- LUFS calibration: 997 Hz sine, -20 dBFS peak on both channels = -20 LUFS (BS.1770) ----
    {
        nv::dsp::LoudnessMeter m;
        m.prepare (sr);
        AudioBuffer<float> sine (2, (int) sr * 2);
        for (int i = 0; i < sine.getNumSamples(); ++i)
        {
            const float v = 0.1f * (float) std::sin (2.0 * MathConstants<double>::pi * 997.0 * i / sr);
            sine.setSample (0, i, v); sine.setSample (1, i, v);
        }
        m.process (sine.getReadPointer (0), sine.getReadPointer (1), sine.getNumSamples());
        std::cout << "      997 Hz @ -20 dBFS -> " << m.momentary.load() << " LUFS\n";
        CHECK (std::abs (m.momentary.load() + 20.0f) < 0.3f, "LUFS meter calibrated (997 Hz sine)");
    }

    // ---- analysis on a quiet, muddy, sibilant vocal ----
    VocalizerProcessor p;
    p.setPlayConfigDetails (2, 2, sr, 512);
    p.prepareToPlay (sr, 512);
    auto vocal = makeVocal (sr, 42.0, -32.0f);
    auto result = nv::analyseVocal (vocal.getReadPointer (0), (int) (sr * 30), sr);
    CHECK (result.valid, "analysis produced a result");
    std::cout << "      level " << result.levelDb << " dBFS, noise " << result.noiseDb << ", dyn " << result.dynRangeDb
              << ", loudness " << result.levelLufs << " LUFS (noise " << result.noiseLufs << ")"
              << ", mud " << result.mudFreq << " Hz (" << result.mudExcessDb << " dB), sib " << result.sibFreq
              << " Hz, low " << result.lowFreq << " Hz\n"
              << "      -> gain " << result.inGain << ", gate " << result.gate << ", lowcut " << result.lowCut << ", mud " << result.mud
              << ", pres " << result.pres << ", air " << result.air << ", ds " << result.dsAmount << " @ " << result.dsFreq << ", comp " << result.cpAmount << "\n";
    CHECK (result.inGain > 6.0f, "quiet vocal gets positive gain staging");
    CHECK (result.gate > -90.0f && result.gate < -38.0f, "gate threshold in a safe range");
    CHECK (result.mudFreq > 200 && result.mudFreq < 450, "mud found near the 300 Hz bump");

    // full capture flow through the processor
    p.startCapture();
    runThrough (p, vocal, 512);
    CHECK (p.getCaptureState() != VocalizerProcessor::CaptureState::Capturing, "capture finishes after 30 s of audio");
    for (int i = 0; i < 200 && ! p.getAnalysis().valid; ++i)
        MessageManager::getInstance()->runDispatchLoopUntil (20);
    CHECK (p.getAnalysis().valid, "analysis applied through the processor");
    const float gainAfter = p.apvts.getRawParameterValue ("in_gain")->load();
    CHECK (std::abs (gainAfter - p.getAnalysis().inGain) < 0.2f, "in_gain parameter set by the analysis");

    // processed level should now sit near the target
    auto processed = runThrough (p, vocal, 512);
    CHECK (allFinite (processed), "finite output after analysis");
    std::cout << "      input RMS " << rmsDb (vocal) << " dBFS -> output RMS " << rmsDb (processed) << " dBFS\n";
    CHECK (rmsDb (processed) > rmsDb (vocal) + 6.0f, "gain staging raised the quiet vocal");
    writeWav (vocal, sr, outDir.getChildFile ("test_in.wav"));
    writeWav (processed, sr, outDir.getChildFile ("test_out.wav"));

    // edited / reset
    p.apvts.getParameter ("cp_amount")->setValueNotifyingHost (0.95f);
    CHECK (p.isModuleEdited (nv::Comp), "moving a control marks the module as edited");
    p.resetModuleToAuto (nv::Comp);
    CHECK (! p.isModuleEdited (nv::Comp), "reset to auto clears the edited mark");

    // state round trip
    p.uiState.setProperty ("lang", 1, nullptr);
    p.apvts.getParameter ("rv_mix")->setValueNotifyingHost (0.7f);
    MemoryBlock state;
    p.getStateInformation (state);
    VocalizerProcessor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    MessageManager::getInstance()->runDispatchLoopUntil (50);
    std::cout << "      rv_mix p=" << p.apvts.getRawParameterValue ("rv_mix")->load() << " q=" << q.apvts.getRawParameterValue ("rv_mix")->load() << "\n";
    CHECK (std::abs (q.apvts.getRawParameterValue ("rv_mix")->load() - p.apvts.getRawParameterValue ("rv_mix")->load()) < 1e-4f, "parameters restored");
    CHECK (q.getAnalysis().valid, "analysis restored");
    CHECK (q.getLang() == nv::Lang::CZ, "language restored");

    // ---- saturation types and reverb EQ stay stable ----
    for (float type : { 0.0f, 1.0f })
    {
        VocalizerProcessor sp;
        sp.setPlayConfigDetails (2, 2, sr, 512);
        sp.prepareToPlay (sr, 512);
        auto setP = [&] (const char* id, float v) { auto* prm = sp.apvts.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
        setP ("st_type", type); setP ("st_drive", 1.0f); setP ("st_mix", 1.0f);
        setP ("rv_mix", 0.6f); setP ("rv_lowcut", 900.0f); setP ("rv_highcut", 1500.0f); setP ("rv_mid", 12.0f);
        auto out = runThrough (sp, makeVocal (sr, 6.0, -12.0f), 512);
        CHECK (allFinite (out) && out.getMagnitude (0, out.getNumSamples()) < 2.0f,
               String ("saturation ") + nv::satTypeNames[(int) type] + " at full drive + extreme reverb EQ stays stable");
    }

    auto setV = [] (VocalizerProcessor& q, const String& id, float v)
    {
        auto* prm = q.apvts.getParameter (id);
        if (prm == nullptr) { std::cout << "missing parameter " << id << "\n"; return; }
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    auto eqBell = [&] (VocalizerProcessor& q, const char* pre, int k, float f, float gdb, float qv)
    {
        setV (q, nv::eqParamId (pre, k, "type"), (float) nv::EqBell); setV (q, nv::eqParamId (pre, k, "freq"), f);
        setV (q, nv::eqParamId (pre, k, "gain"), gdb); setV (q, nv::eqParamId (pre, k, "q"), qv);
        if (q.getParam (nv::eqParamId (pre, -1, "n")) < (float) (k + 1)) setV (q, nv::eqParamId (pre, -1, "n"), (float) (k + 1));
    };

    // ---- EQ Mix: 0 % = flat EQ ----
    {
        VocalizerProcessor a, b;
        for (auto* q : { &a, &b }) { q->setPlayConfigDetails (2, 2, sr, 512); q->prepareToPlay (sr, 512); }
        for (auto* q : { &a, &b }) { eqBell (*q, "eq", 1, 400, 12.0f, 1.0f); eqBell (*q, "eq", 2, 3000, 12.0f, 1.0f); }
        b.apvts.getParameter ("eq_mix")->setValueNotifyingHost (0.0f);
        const auto in = makeVocal (sr, 3.0, -24.0f);
        CHECK (rmsDb (runThrough (a, in, 512)) > rmsDb (runThrough (b, in, 512)) + 1.0f, "EQ Mix 0 % removes the EQ boosts");
    }

    // ---- style changes the automatic setup ----
    {
        for (int m = 0; m < nv::NumModules; ++m) p.resetModuleToAuto (m);   // edited modules are kept by design
        auto styleParam = p.apvts.getParameter (nv::id::style);
        styleParam->setValueNotifyingHost (styleParam->convertTo0to1 (2.0f));   // Hip-hop
        MessageManager::getInstance()->runDispatchLoopUntil (100);
        const float hipType = p.apvts.getRawParameterValue ("st_type")->load();
        const float hipRv = p.apvts.getRawParameterValue ("rv_mix")->load();
        styleParam->setValueNotifyingHost (styleParam->convertTo0to1 (4.0f));   // Acoustic
        MessageManager::getInstance()->runDispatchLoopUntil (100);
        CHECK (hipType > 0.5f && p.apvts.getRawParameterValue ("st_type")->load() < 0.5f, "style picks the saturation type (Hip-hop: Overdrive, Acoustic: Tube)");
        CHECK (p.apvts.getRawParameterValue ("rv_mix")->load() > hipRv, "Acoustic gets more reverb than Hip-hop");
        {
            auto g = [&] (const String& id) { return p.apvts.getRawParameterValue (id)->load(); };
            const float acGr = g ("cp_maxgr");
            styleParam->setValueNotifyingHost (styleParam->convertTo0to1 (0.0f));   // Pop
            MessageManager::getInstance()->runDispatchLoopUntil (100);
            int dyn = 0;
            for (int k = 0; k < (int) g ("te_n"); ++k) dyn += g (nv::eqParamId ("te", k, "dyn")) > 0.5f ? 1 : 0;
            std::cout << "      pop: GR " << g ("cp_maxgr") << " dB (acoustic " << acGr << "), pre-delay " << g ("rv_predelay")
                      << " ms, low cut " << g ("eq0_freq") << " Hz, Tone EQ " << (int) g ("te_n") << " bands (" << dyn << " dynamic), speed " << g ("cp_speed") << "\n";
            CHECK (g ("cp_maxgr") > acGr && g ("cp_maxgr") < 9.0f, "Pop: more compression than Acoustic, but at most ~6 dB GR");
            CHECK (std::abs (g ("rv_predelay") - 25.0f) < 1.0f && g ("rv_lowcut") >= 350.0f, "Pop: 25 ms pre-delay, reverb low cut keeps the low mids clean");
            CHECK (dyn == 2 && (int) g ("te_n") >= 5, "Pop: Tone EQ tames boom and air dynamically, the bright boosts stay static");
            CHECK (g ("eq0_freq") >= 85.0f, "Pop: high-pass around 100 Hz against plosives");
        }
        styleParam->setValueNotifyingHost (styleParam->convertTo0to1 (0.0f));
        MessageManager::getInstance()->runDispatchLoopUntil (100);
    }

    // ---- presets: a goal for the sound on top of the analysis ----
    {
        auto pr = p.apvts.getParameter (nv::id::preset);
        auto get = [&] (const char* id) { return p.apvts.getRawParameterValue (id)->load(); };
        { auto* rv = p.apvts.getParameter ("rv_mix"); rv->setValueNotifyingHost (rv->convertTo0to1 (0.9f)); }   // an edit the preset must overwrite
        pr->setValueNotifyingHost (pr->convertTo0to1 (3.0f));                    // Dreamy
        MessageManager::getInstance()->runDispatchLoopUntil (100);
        auto toneShelf = [&]
        {
            for (int k = 0; k < (int) get ("te_n"); ++k)
                if ((int) get (nv::eqParamId ("te", k, "type").toRawUTF8()) == nv::EqHighShelf) return get (nv::eqParamId ("te", k, "gain").toRawUTF8());
            return 0.0f;
        };
        const float dreamyRv = get ("rv_mix"), dreamyW = get ("sw_width"), dreamyAir = toneShelf();
        pr->setValueNotifyingHost (pr->convertTo0to1 (1.0f));                    // Warm
        MessageManager::getInstance()->runDispatchLoopUntil (100);
        const float warmRv = get ("rv_mix"), warmAir = toneShelf(), warmDrive = get ("st_drive");
        pr->setValueNotifyingHost (pr->convertTo0to1 (8.0f));                    // Radio
        MessageManager::getInstance()->runDispatchLoopUntil (100);
        std::cout << "      presets: Dreamy rv " << dreamyRv << " width " << dreamyW << " air " << dreamyAir
                  << " | Warm rv " << warmRv << " air " << warmAir << " drive " << warmDrive << " | Radio Tone EQ low cut " << get ("te0_freq") << "\n";
        CHECK (dreamyRv > 0.3f && dreamyRv < 0.5f && dreamyW > 1.3f, "Dreamy preset: long reverb, wide (and overwrites edits)");
        CHECK (warmAir < dreamyAir && warmDrive > 0.25f && warmRv < dreamyRv, "Warm preset: darker top, more drive, less space than Dreamy");
        CHECK ((int) get ("te0_type") == nv::EqLowCut && get ("te0_freq") > 350.0f && get ("st_type") > 0.5f, "Radio preset: narrow band (Tone EQ) and overdrive");
        pr->setValueNotifyingHost (pr->convertTo0to1 (0.0f));
        MessageManager::getInstance()->runDispatchLoopUntil (100);
        for (int m = 0; m < nv::NumModules; ++m) p.resetModuleToAuto (m);
    }

    // ---- Mix fit: a vocal instance makes room in a beat instance (same process) ----
    auto makeBeat = [&] (double seconds)
    {
        AudioBuffer<float> b (2, (int) (sr * seconds));
        Random rnd (3);
        nv::dsp::Biquad lp[2];
        for (auto& f : lp) f.lowpass (sr, 6000, 0.7);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = i / sr;
            float v = 0.05f * (rnd.nextFloat() * 2 - 1) + 0.08f * (float) std::sin (2 * MathConstants<double>::pi * 55 * t)
                    + 0.04f * (float) std::sin (2 * MathConstants<double>::pi * 660 * t) + 0.03f * (float) std::sin (2 * MathConstants<double>::pi * 1300 * t);
            b.setSample (0, i, lp[0].process (v)); b.setSample (1, i, lp[1].process (v));
        }
        return b;
    };
    auto runPair = [&] (VocalizerProcessor& voc, VocalizerProcessor& beat, AudioBuffer<float> v, AudioBuffer<float> bt)
    {
        MidiBuffer midi;
        for (int pos = 0; pos + 512 <= v.getNumSamples(); pos += 512)
        {
            AudioBuffer<float> vv (v.getArrayOfWritePointers(), 2, pos, 512);
            AudioBuffer<float> bb (bt.getArrayOfWritePointers(), 2, pos, 512);
            voc.processBlock (vv, midi);
            beat.processBlock (bb, midi);
        }
        return bt;
    };
    auto bandRmsDb = [&] (const AudioBuffer<float>& b, double f1, double f2, int from)
    {
        nv::dsp::Biquad hp, lp; hp.highpass (sr, f1, 0.7); lp.lowpass (sr, f2, 0.7);
        double s2 = 0; int cnt = 0;
        for (int i = from; i < b.getNumSamples(); ++i) { const float x = lp.process (hp.process (b.getSample (0, i))); if (i > from + 4800) { s2 += x * x; ++cnt; } }
        return 10.0f * (float) std::log10 (s2 / std::max (1, cnt) + 1e-20);
    };
    {
        VocalizerProcessor voc, beat;
        for (auto* q : { &voc, &beat }) { q->setPlayConfigDetails (2, 2, sr, 512); q->prepareToPlay (sr, 512); }
        beat.setLinkMode (true);
        beat.setLinkName ("Beat bus");
        int linkId = 0;
        for (auto& l : voc.availableLinks()) if (l.name == "Beat bus") linkId = l.id;
        CHECK (linkId > 0, "beat instance in Link mode shows up in the vocal's Source list");
        voc.selectLinkTarget (linkId);

        auto vocal = makeVocal (sr, 2.0, -14.0f);          // 0 .. 2 s: singing
        auto beatIn = makeBeat (2.0);
        // reference: same beat with Mix fit off
        voc.apvts.getParameter ("mf_on")->setValueNotifyingHost (0.0f);
        auto ref = runPair (voc, beat, vocal, beatIn);
        voc.apvts.getParameter ("mf_on")->setValueNotifyingHost (1.0f);
        auto ducked = runPair (voc, beat, vocal, beatIn);
        const float refMid = bandRmsDb (ref, 400, 3000, 0), duckMid = bandRmsDb (ducked, 400, 3000, 0);
        const float refLow = bandRmsDb (ref, 30, 90, 0), duckLow = bandRmsDb (ducked, 30, 90, 0);
        std::cout << "      frequency mode: beat 400-3000 Hz " << refMid << " -> " << duckMid << " dB, 30-90 Hz " << refLow << " -> " << duckLow << " dB\n";
        CHECK (duckMid < refMid - 1.0f, "Mix fit (Frequency) turns the beat down where the vocal sings");
        CHECK (std::abs (duckLow - refLow) < 0.5f, "Mix fit (Frequency) leaves the beat's low end alone");

        auto setP = [&] (const String& id, float val) { auto* q = voc.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (val)); };
        // bands split the beat with a flat sum: no singing = beat unchanged in every range
        {
            AudioBuffer<float> silent (2, vocal.getNumSamples()); silent.clear();
            runPair (voc, beat, silent, beatIn);                       // let the ducking from before release
            auto split = runPair (voc, beat, silent, beatIn);
            float worst = 0;
            for (auto [f1, f2] : { std::pair<double, double> { 30, 90 }, { 120, 400 }, { 400, 3000 }, { 3000, 9000 } })
                worst = std::max (worst, std::abs (bandRmsDb (split, f1, f2, 0) - bandRmsDb (ref, f1, f2, 0)));
            std::cout << "      4 bands, vocal silent: beat changes by max " << worst << " dB\n";
            CHECK (worst < 0.2f, "Mix fit bands add up flat (beat untouched while nobody sings)");
        }
        // 1 band = the whole beat ducks
        setP ("mf_n", 1.0f); setP ("mf_e0", 1.0f);
        auto side = runPair (voc, beat, vocal, beatIn);
        const float sideLow = bandRmsDb (side, 30, 90, 0);
        std::cout << "      1 band: beat 30-90 Hz " << refLow << " -> " << sideLow << " dB\n";
        CHECK (sideLow < refLow - 1.0f, "Mix fit with 1 band turns the whole beat down");
        setP ("mf_n", 4.0f); setP ("mf_e0", 0.0f);

        // Solo / Mute: listen to the beat band by band
        voc.toggleFitSolo (2);                                    // hear only 1 - 5 kHz
        auto solo = runPair (voc, beat, vocal, beatIn);
        voc.toggleFitSolo (2);
        voc.toggleFitMute (0);                                    // mute the bass band
        auto muted = runPair (voc, beat, vocal, beatIn);
        voc.toggleFitMute (0);
        std::cout << "      solo 1-5 kHz: beat 30-90 Hz " << refLow << " -> " << bandRmsDb (solo, 30, 90, 0) << " dB, 1.8-3.5 kHz "
                  << bandRmsDb (ref, 1800, 3500, 0) << " -> " << bandRmsDb (solo, 1800, 3500, 0) << " dB; mute bass: 30-90 Hz " << bandRmsDb (muted, 30, 90, 0) << " dB\n";
        CHECK (bandRmsDb (solo, 30, 90, 0) < refLow - 25.0f && bandRmsDb (solo, 1800, 3500, 0) > bandRmsDb (ref, 1800, 3500, 0) - 6.0f,
               "Solo plays only the soloed band of the beat");
        CHECK (bandRmsDb (muted, 30, 90, 0) < refLow - 25.0f, "Mute silences that band of the beat");

        // smoothness: syllables (on/off every ~100 ms) must not make the beat jump in level
        {
            struct R { float maxStep = 0, maxRed = 0, ripple = 0; };
            auto run = [&] (bool syllables)
            {
                auto syl = makeVocal (sr, 6.0, -14.0f);
                if (syllables)
                    for (int i = 0; i < syl.getNumSamples(); ++i)
                    {
                        const double t = i / sr;
                        const float gate = std::fmod (t, 0.21) < 0.12 ? 1.0f : 0.05f;     // 120 ms syllable, 90 ms gap
                        for (int c = 0; c < 2; ++c) syl.setSample (c, i, syl.getSample (c, i) * gate);
                    }
                auto bt = makeBeat (6.0);
                MidiBuffer midi;
                auto& sl = nv::link::Registry::get().slot (beat.getOwnSlot());
                R res; float prev = 0;
                std::vector<float> hist;
                for (int pos = 0; pos + 512 <= syl.getNumSamples(); pos += 512)
                {
                    AudioBuffer<float> vv (syl.getArrayOfWritePointers(), 2, pos, 512);
                    AudioBuffer<float> bb (bt.getArrayOfWritePointers(), 2, pos, 512);
                    voc.processBlock (vv, midi);
                    beat.processBlock (bb, midi);
                    float r = 0;
                    for (int b = 0; b < nv::link::maxFit; ++b) r = std::max (r, sl.reductionDb[(size_t) b].load());
                    if (pos > 0) res.maxStep = std::max (res.maxStep, std::abs (r - prev));
                    prev = r;
                    res.maxRed = std::max (res.maxRed, r);
                    const double t = pos / sr;
                    hist.push_back (r);
                    const size_t win = (size_t) (0.25 * sr / 512);
                    if (t > 1.0 && std::fmod (t, 3.0) > 0.8 && std::fmod (t, 3.0) < 2.3 && hist.size() > win)
                    {
                        const auto mm = std::minmax_element (hist.end() - (long) win, hist.end());
                        res.ripple = std::max (res.ripple, *mm.second - *mm.first);
                    }
                }
                return res;
            };
            const float depth = voc.apvts.getRawParameterValue ("mf_l1")->load();
            const auto sus = run (false), syl = run (true);
            std::cout << "      ducking: max step " << syl.maxStep << " dB per 10.7 ms, max " << syl.maxRed << " dB (Range " << depth
                      << "), ripple sustained " << sus.ripple << " dB vs syllables " << syl.ripple << " dB\n";
            CHECK (syl.maxStep < 0.5f, "Mix fit ducking moves smoothly (no jumps between blocks)");
            CHECK (syl.maxRed <= depth + 0.05f && sus.maxRed <= depth + 0.05f, "Mix fit never ducks more than Range");
            CHECK (syl.ripple < 1.3f, "Mix fit holds a steady level through syllables (no pumping, < 1.3 dB at the syllable rate)");

            // band switches: with only 1 kHz on, the low bands stay untouched
            for (int b = 0; b < 4; ++b) setP (nv::fitBandParamId (b), b == 2 ? 1.0f : 0.0f);
            setP (nv::fitLimitParamId (2), 1.5f);
            run (false);
            auto& sl = nv::link::Registry::get().slot (beat.getOwnSlot());
            std::cout << "      only 1-5 kHz on (Limit 1.5): GR 150-1k " << sl.reductionDb[1].load() << ", 1-5k " << sl.reductionDb[2].load() << " dB\n";
            CHECK (sl.reductionDb[1].load() < 0.05f && sl.reductionDb[2].load() > 0.5f, "switched-off bands are not ducked");
            CHECK (sl.reductionDb[2].load() <= 1.5f + 0.01f, "each band's Limit caps its GR");
            for (int b = 0; b < 4; ++b) setP (nv::fitBandParamId (b), b == 0 ? 0.0f : 1.0f);
            setP (nv::fitLimitParamId (2), 3.0f);

            // Attack is the user's: a slow attack ducks later
            auto* atk = voc.apvts.getParameter ("mf_atk");
            auto onsetTime = [&] (float ms)
            {
                atk->setValueNotifyingHost (atk->convertTo0to1 (ms));
                AudioBuffer<float> silence (2, (int) (sr * 1.5)); silence.clear();
                auto bt = makeBeat (1.5);
                MidiBuffer midi;
                for (int pos = 0; pos + 512 <= silence.getNumSamples(); pos += 512)
                {
                    AudioBuffer<float> vv (silence.getArrayOfWritePointers(), 2, pos, 512);
                    AudioBuffer<float> bb (bt.getArrayOfWritePointers(), 2, pos, 512);
                    voc.processBlock (vv, midi); beat.processBlock (bb, midi);
                }
                auto v2 = makeVocal (sr, 1.0, -14.0f); auto b2 = makeBeat (1.0);
                for (int pos = 0; pos + 512 <= v2.getNumSamples(); pos += 512)
                {
                    AudioBuffer<float> vv (v2.getArrayOfWritePointers(), 2, pos, 512);
                    AudioBuffer<float> bb (b2.getArrayOfWritePointers(), 2, pos, 512);
                    voc.processBlock (vv, midi); beat.processBlock (bb, midi);
                    float r = 0;
                    for (int b = 0; b < nv::link::maxFit; ++b) r = std::max (r, sl.reductionDb[(size_t) b].load());
                    if (r > 1.0f) return pos / sr * 1000.0;
                }
                return 1000.0;
            };
            const double fast = onsetTime (20.0f), slow = onsetTime (300.0f);
            atk->setValueNotifyingHost (atk->convertTo0to1 (80.0f));
            std::cout << "      time to 1 dB GR: attack 20 ms -> " << fast << " ms, attack 300 ms -> " << slow << " ms\n";
            CHECK (slow > fast + 100.0, "Attack sets how fast the beat ducks");
        }

        // auto-tune: listens to vocal + beat, then sets bands, Range, Ratio, Release
        {
            voc.startFitTune();
            auto v3 = makeVocal (sr, 12.0, -14.0f); auto b3 = makeBeat (12.0);
            MidiBuffer midi;
            for (int pos = 0; pos + 512 <= v3.getNumSamples(); pos += 512)
            {
                AudioBuffer<float> vv (v3.getArrayOfWritePointers(), 2, pos, 512);
                AudioBuffer<float> bb (b3.getArrayOfWritePointers(), 2, pos, 512);
                voc.processBlock (vv, midi); beat.processBlock (bb, midi);
                if ((pos / 512) % 9 == 0) MessageManager::getInstance()->runDispatchLoopUntil (1);   // tuner timer (10 Hz) ~ real time
            }
            for (int k = 0; k < 120 && voc.getFitTuneState() != VocalizerProcessor::FitTune::Done; ++k)
            {
                // keep audio flowing in real time until the tuner has its 8 s
                auto vs = makeVocal (sr, 0.1, -14.0f); auto bs = makeBeat (0.1);
                for (int pos = 0; pos + 512 <= vs.getNumSamples(); pos += 512)
                {
                    AudioBuffer<float> vv (vs.getArrayOfWritePointers(), 2, pos, 512);
                    AudioBuffer<float> bb (bs.getArrayOfWritePointers(), 2, pos, 512);
                    voc.processBlock (vv, midi); beat.processBlock (bb, midi);
                }
                MessageManager::getInstance()->runDispatchLoopUntil (100);
            }
            String bands;
            const int nb = voc.getFitBandCount();
            float maxLim = 0;
            for (int b = 0; b < nb; ++b)
            {
                const bool on = voc.apvts.getRawParameterValue (nv::fitBandParamId (b))->load() > 0.5f;
                bands << (b > 0 ? " | " : "") << (int) voc.getFitEdge (b) << "-" << (int) voc.getFitEdge (b + 1) << (on ? " on " : " off ")
                      << voc.apvts.getRawParameterValue (nv::fitLimitParamId (b))->load();
                if (on) maxLim = std::max (maxLim, voc.apvts.getRawParameterValue (nv::fitLimitParamId (b))->load());
            }
            std::cout << "      auto-tune: " << nb << " bands: " << bands
                      << ", Ratio " << voc.apvts.getRawParameterValue ("mf_ratio")->load() << ", Release " << voc.apvts.getRawParameterValue ("mf_rel")->load() << " ms\n";
            CHECK (voc.getFitTuneState() == VocalizerProcessor::FitTune::Done && voc.isFitTuned(), "Mix fit auto-tune finishes by listening");
            CHECK (voc.getFitEdge (1) >= 140.0f && voc.apvts.getRawParameterValue ("mf_e0")->load() < 0.5f,
                   "auto-tune never ducks sub and bass");
            CHECK (maxLim <= 4.0f, "auto-tune keeps the Limits gentle (max 4 dB)");

            if (voc.isModuleEdited (nv::MixFit))
                for (auto* d : nv::paramsOf (nv::MixFit)) std::cout << "        " << d->id << " = " << voc.apvts.getRawParameterValue (d->id)->load() << "\n";
            CHECK (! voc.isModuleEdited (nv::MixFit), "tuned values count as the automatic ones");

            // bands can be added and removed: 1 .. 8
            while (voc.getFitBandCount() < 8) voc.addFitBand();
            CHECK (! voc.addFitBand() && voc.getFitBandCount() == 8, "max. 8 bands");
            bool ordered = true;
            for (int b = 0; b < 8; ++b) ordered = ordered && voc.getFitEdge (b + 1) > voc.getFitEdge (b);
            CHECK (ordered, "added bands keep their edges in order");
            while (voc.getFitBandCount() > 1) voc.removeFitBand (voc.getFitBandCount() / 2);
            CHECK (! voc.removeFitBand (0) && voc.getFitBandCount() == 1 && voc.apvts.getRawParameterValue ("mf_e0")->load() > 0.5f,
                   "min. 1 band (the whole beat), switched on");
        }

        // state: link mode and target survive save/load
        MemoryBlock st;
        beat.getStateInformation (st);
        VocalizerProcessor beat2;
        beat2.setStateInformation (st.getData(), (int) st.getSize());
        CHECK (beat2.isLinkMode() && beat2.getLinkName() == "Beat bus", "Link mode and name restored");
        CHECK (allFinite (ducked) && allFinite (side), "Mix fit output finite");
    }

    // ---- extra effects: any type, any position, duplicates, state ----
    {
        VocalizerProcessor q;
        q.setPlayConfigDetails (2, 2, sr, 256);
        q.prepareToPlay (sr, 256);
        std::vector<int> made;
        for (int t = nv::FxEQ; t < nv::NumFxTypes; ++t) made.push_back (q.addEffect (t));
        CHECK (std::find (made.begin(), made.end(), -1) == made.end() && q.getOrder().size() == 9 + 7, "every effect type can be added");
        q.setSlotValue (made[0] - nv::slotItemBase, 2, 30.0f);            // extra EQ band 1: +30 dB (no limit)
        CHECK (std::abs (q.getSlotValue (made[0] - nv::slotItemBase, 2) - 30.0f) < 0.1f, "extra EQ takes a +30 dB boost");
        q.moveItem ((int) q.getOrder().size() - 2, 0);                    // reverb first (Stereo stays last)
        CHECK (q.getOrder().front() == made.back(), "an effect can be moved to the start of the chain");
        auto out = runThrough (q, makeVocal (sr, 4.0, -24.0f), 256);
        CHECK (allFinite (out) && out.getMagnitude (0, out.getNumSamples()) < 30.0f, "chain with every extra effect stays finite");

        const int dupEq = q.duplicateItem (nv::EQ);
        CHECK (dupEq >= nv::slotItemBase && std::abs (q.getSlotValue (dupEq - nv::slotItemBase, 0) - q.apvts.getRawParameterValue ("eq0_freq")->load()) < 1.0f,
               "duplicating the core EQ copies its settings");
        CHECK (q.addEffect (nv::FxGate) < 0, "slots are limited to 8 and refuse politely");
        q.removeEffect (dupEq);
        CHECK (std::find (q.getOrder().begin(), q.getOrder().end(), dupEq) == q.getOrder().end(), "an extra effect can be removed");
        const int dupComp = q.duplicateItem (made[2]);
        CHECK (dupComp >= 0 && std::abs (q.getSlotValue (dupComp - nv::slotItemBase, 0) - q.getSlotValue (made[2] - nv::slotItemBase, 0)) < 0.01f,
               "duplicating an extra effect copies its settings");

        MemoryBlock st;
        q.getStateInformation (st);
        VocalizerProcessor r;
        r.setStateInformation (st.getData(), (int) st.getSize());
        CHECK (r.getOrder() == q.getOrder(), "chain order restored from the project");
        CHECK (r.getSlotType (made[0] - nv::slotItemBase) == nv::FxEQ && std::abs (r.getSlotValue (made[0] - nv::slotItemBase, 2) - 30.0f) < 0.1f,
               "extra effect types and values restored");
        CHECK (r.apvts.getParameter (nv::slotParamId (made[0] - nv::slotItemBase, 2))->getCurrentValueAsText().contains ("30"),
               "extra effect parameters show real units to the host");

        // Q of the core EQ changes the sound; huge boosts stay finite
        VocalizerProcessor a, b;
        for (auto* x : { &a, &b }) { x->setPlayConfigDetails (2, 2, sr, 256); x->prepareToPlay (sr, 256); }
        for (auto* x : { &a, &b }) eqBell (*x, "eq", 1, 320, 24.0f, 1.0f);
        setV (b, "eq1_q", 8.0f);
        auto oa = runThrough (a, makeVocal (sr, 2.0, -30.0f), 256), ob = runThrough (b, makeVocal (sr, 2.0, -30.0f), 256);
        CHECK (allFinite (oa) && allFinite (ob) && std::abs (rmsDb (oa) - rmsDb (ob)) > 0.5f, "EQ Q changes the sound (+24 dB boost, Q 1 vs 8)");
    }

    // ---- corrective EQ: the analysis straightens the spectrum ----
    {
        auto v = makeVocal (sr, 30.0, -18.0f);
        nv::dsp::Biquad r1, r2;
        r1.peak (sr, 1200, 4.0, 9.0);                 // a nasal resonance
        r2.peak (sr, 3200, 3.0, 7.0);                 // a harsh spot
        for (int i = 0; i < v.getNumSamples(); ++i)
        {
            const float x = r2.process (r1.process (v.getSample (0, i)));
            v.setSample (0, i, x); v.setSample (1, i, x);
        }
        const auto res = nv::analyseVocal (v.getReadPointer (0), v.getNumSamples(), sr);
        auto near = [&] (float f, float maxGain)
        {
            for (int k = 0; k < res.eqCount; ++k)
                if (res.eqBand[k].type == nv::EqBell && std::abs (std::log2 (res.eqBand[k].freq / f)) < 0.4f && res.eqBand[k].gain * (res.eqBand[k].dyn ? 1.0f / 0.35f : 1.0f) < maxGain) return true;
            return false;
        };
        String desc;
        for (int k = 0; k < res.eqCount; ++k)
            desc << (k ? ", " : "") << nv::formatValue (*nv::findDef ("eq0_type"), (float) res.eqBand[k].type) << " " << (int) res.eqBand[k].freq << " Hz "
                 << String (res.eqBand[k].gain, 1) << " dB Q" << String (res.eqBand[k].q, 1) << (res.eqBand[k].dyn ? " dyn " + String (res.eqBand[k].range, 1) : String());
        std::cout << "      corrective EQ: " << desc << "\n";
        CHECK (res.eqCount >= 3 && res.eqCount <= 8, "the analysis places 1-8 EQ bands");
        // compare with the same voice without the resonances: the EQ must answer them with a cut
        auto plain = makeVocal (sr, 30.0, -18.0f);
        const auto res0 = nv::analyseVocal (plain.getReadPointer (0), plain.getNumSamples(), sr);
        auto curve = [&] (const nv::AnalysisResult& rr, double f)
        {
            double db = 0;
            for (int k = 0; k < rr.eqCount; ++k)
            {
                nv::dsp::Biquad f1, f2; bool two = false;
                const auto& e = rr.eqBand[k];
                const float g = e.gain + (e.dyn ? e.range * 0.5f : 0.0f);
                nv::dsp::EqBand eb { e.type, e.freq, g, e.q, false, 0, 0 };
                nv::dsp::ParamEq::bandFilters (sr, eb, g, f1, f2, two);
                db += nv::dsp::magDb (f1, f, sr) + (two ? nv::dsp::magDb (f2, f, sr) : 0.0);
            }
            return db;
        };
        const double d12 = curve (res, 1200) - curve (res0, 1200), d32 = curve (res, 3200) - curve (res0, 3200);
        std::cout << "      EQ answer to the resonances: 1.2 kHz " << d12 << " dB, 3.2 kHz " << d32 << " dB\n";
        ignoreUnused (near);
        CHECK (d12 < -2.0 && d32 < -2.5, "the analysis finds the nasal (1.2 kHz) and harsh (3.2 kHz) resonances and cuts them");

        // apply the found bands and analyse again: flatter
        nv::dsp::EqSettings es; es.count = res.eqCount; es.mix = 1;
        for (int k = 0; k < res.eqCount; ++k)
        {
            const auto& b = res.eqBand[k];
            es.band[k] = { b.type, b.freq, b.gain, b.q, false, 0, 0 };
            if (b.dyn) es.band[k].gain = b.gain / 0.35f;            // full static cut for the comparison
        }
        nv::dsp::ParamEq eq; eq.prepare (sr);
        auto w = v;
        for (int pos = 0; pos < w.getNumSamples(); pos += 512)
        {
            const int len = std::min (512, w.getNumSamples() - pos);
            eq.process (w.getWritePointer (0) + pos, w.getWritePointer (1) + pos, len, es, true);
        }
        const auto after = nv::analyseVocal (w.getReadPointer (0), w.getNumSamples(), sr);
        auto maxDev = [] (const nv::AnalysisResult& r) { float m = 0; for (auto d : r.spectrumDev) m = std::max (m, std::abs (d)); return m; };
        {
            String d;
            for (size_t i = 0; i < res.spectrumDev.size(); ++i)
            {
                const double f = 40.0 * std::pow (2.0, i / 12.0);
                if (f > 600 && f < 4000 && i % 2 == 0) d << (int) f << ":" << String (res.spectrumDev[i], 1) << " ";
            }
            std::cout << "      dev " << d << "\n";
        }
        std::cout << "      deviation from flat: " << maxDev (res) << " dB -> " << maxDev (after) << " dB\n";
        CHECK (maxDev (after) < maxDev (res) * 0.6f, "the corrective EQ makes the spectrum clearly flatter");
        CHECK (res.gate > res.noiseDb + res.inGain && res.gate < res.quietDb + res.inGain, "gate sits above the background noise and below the quietest singing");
    }

    // ---- dynamic EQ band: moves only when its frequency is loud, never further than Range ----
    {
        nv::dsp::EqSettings es; es.count = 1; es.mix = 1;
        es.band[0] = { nv::EqBell, 1000, 0, 2, true, -6, -40 };
        nv::dsp::ParamEq eq; eq.prepare (sr);
        auto tone = [&] (float db)
        {
            AudioBuffer<float> b (2, (int) sr);
            for (int i = 0; i < b.getNumSamples(); ++i) { const float x = std::pow (10.0f, db / 20) * (float) std::sin (2 * MathConstants<double>::pi * 1000 * i / sr); b.setSample (0, i, x); b.setSample (1, i, x); }
            for (int pos = 0; pos < b.getNumSamples(); pos += 256) eq.process (b.getWritePointer (0) + pos, b.getWritePointer (1) + pos, std::min (256, b.getNumSamples() - pos), es, true);
            return eq.dynDb[0].load();
        };
        const float loud = tone (-10.0f), quiet = tone (-70.0f);
        std::cout << "      dynamic band: loud 1 kHz -> " << loud << " dB, quiet -> " << quiet << " dB\n";
        CHECK (loud < -5.5f && loud >= -6.01f && std::abs (quiet) < 0.2f, "dynamic EQ band moves by up to Range only when the frequency is loud");
        es.band[0].range = 4;
        CHECK (tone (-10.0f) > 3.5f, "a positive Range moves the band up");
    }

    // ---- compressor: Leveler evens out the level, Ceiling holds the maximum ----
    {
        auto makeProc = [&] (float level, float ceiling)
        {
            auto q = std::make_unique<VocalizerProcessor>();
            q->setPlayConfigDetails (2, 2, sr, 512); q->prepareToPlay (sr, 512);
            for (auto* off : { "st_on", "dl_on", "rv_on", "sw_on", "te_on", "ds_on", "mf_on" }) setV (*q, off, 0.0f);
            setV (*q, "in_gate", -90.0f); setV (*q, "cp_amount", 0.0f); setV (*q, "cp_level", level); setV (*q, "cp_ceiling", ceiling);
            return q;
        };
        AudioBuffer<float> in (2, (int) (sr * 8));
        {
            auto a = makeVocal (sr, 4.0, -24.0f), b = makeVocal (sr, 4.0, -14.0f);
            for (int c = 0; c < 2; ++c) { in.copyFrom (c, 0, a, c, 0, a.getNumSamples()); in.copyFrom (c, a.getNumSamples(), b, c, 0, b.getNumSamples()); }
        }
        auto part = [&] (const AudioBuffer<float>& b, int from, int len) { AudioBuffer<float> x (2, len); for (int c = 0; c < 2; ++c) x.copyFrom (c, 0, b, c, from, len); return rmsDb (x); };
        const int half = (int) (sr * 4), seg = (int) (sr * 2);
        auto off = makeProc (0.0f, 0.0f), on = makeProc (1.0f, 0.0f);
        auto o1 = runThrough (*off, in, 512), o2 = runThrough (*on, in, 512);
        const float jumpOff = part (o1, half + seg, seg) - part (o1, seg, seg), jumpOn = part (o2, half + seg, seg) - part (o2, seg, seg);
        std::cout << "      leveler: 10 dB jump in the singing -> " << jumpOff << " dB without, " << jumpOn << " dB with Leveler\n";
        CHECK (jumpOn < jumpOff - 4.0f, "Leveler keeps the vocal level steady");
        auto lim = makeProc (0.0f, -6.0f);
        setV (*lim, "in_gain", 12.0f);
        auto o3 = runThrough (*lim, in, 512);
        const float peak = Decibels::gainToDecibels (o3.getMagnitude (0, o3.getNumSamples()));
        std::cout << "      ceiling -6 dBFS, +12 dB hot input: output peak " << peak << " dBFS\n";
        CHECK (peak <= -5.8f, "Ceiling: the vocal never goes above its maximum");
    }

    // ---- Tone EQ sits right before Delay, also in projects from older versions ----
    {
        VocalizerProcessor q;
        const auto& o = q.getOrder();
        const auto t = std::find (o.begin(), o.end(), (int) nv::Tone), d = std::find (o.begin(), o.end(), (int) nv::Delay);
        CHECK (t != o.end() && t + 1 == d, "Tone EQ is right before Delay");
        MemoryBlock st; q.getStateInformation (st);
        auto xml = AudioProcessor::getXmlFromBinary (st.getData(), (int) st.getSize());
        if (auto* ch = xml->getChildByName ("Chain")) ch->setAttribute ("order", "0,1,2,3,4,7,5,6");   // a 1.6 project
        MemoryBlock st2; AudioProcessor::copyXmlToBinary (*xml, st2);
        VocalizerProcessor r; r.setStateInformation (st2.getData(), (int) st2.getSize());
        const auto& o2 = r.getOrder();
        const auto t2 = std::find (o2.begin(), o2.end(), (int) nv::Tone), d2 = std::find (o2.begin(), o2.end(), (int) nv::Delay);
        CHECK (t2 != o2.end() && t2 + 1 == d2, "an old project gets the Tone EQ right before Delay");
        CHECK (o.back() == (int) nv::Stereo && o2.back() == (int) nv::Stereo, "Stereo is last, right before Mix fit (new and old projects)");
        VocalizerProcessor e; e.addEffect (nv::FxEQ);
        CHECK (e.getOrder().back() == (int) nv::Stereo, "a new effect goes before Stereo, Stereo stays right before Mix fit");
    }

    // ---- UI snapshots ----
    if (Desktop::getInstance().getDisplays().getPrimaryDisplay() != nullptr)
    {
        auto shot = [&] (const String& name, int w, std::function<void()> setup)
        {
            setup();
            std::unique_ptr<AudioProcessorEditor> ed (p.createEditorIfNeeded());
            ed->setSize (w, w * VocalizerEditor::baseH / VocalizerEditor::baseW);
            runThrough (p, makeVocal (sr, 1.0, -26.0f), 512);   // so meters show something
            MessageManager::getInstance()->runDispatchLoopUntil (200);
            snapshot (*ed, outDir.getChildFile (name + ".png"));
            // drag the Reverb tile to the front of the chain with the mouse
            {
                Component* tile = nullptr;
                std::function<void (Component&)> findT = [&] (Component& c) { if (c.getComponentID() == "tile_" + String ((int) nv::Reverb)) tile = &c; for (auto* ch : c.getChildren()) findT (*ch); };
                findT (*ed);
                CHECK (tile != nullptr, "Reverb tile found");
                if (tile != nullptr)
                {
                    auto src = Desktop::getInstance().getMainMouseSource();
                    const Point<float> down (55, 30);
                    auto tev = [&] (Point<float> pos)
                    {
                        return MouseEvent (src, pos, ModifierKeys (ModifierKeys::leftButtonModifier), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, tile, tile,
                                           Time::getCurrentTime(), down, Time::getCurrentTime(), 1, true);
                    };
                    tile->mouseDown (tev (down));
                    for (int k = 1; k <= 20; ++k) tile->mouseDrag (tev (down.translated (-120.0f * (float) k, 0)));
                    tile->mouseUp (tev (down.translated (-2400, 0)));
                    MessageManager::getInstance()->runDispatchLoopUntil (100);
                    CHECK (p.getOrder().front() == nv::Reverb, "dragging a tile moves the effect in the chain");
                    p.moveItem (0, (int) p.getOrder().size() - 2);   // back before Stereo
                    MessageManager::getInstance()->runDispatchLoopUntil (50);
                }
            }
            p.editorBeingDeleted (ed.get());
        };
        auto ui = [&] (int lang, bool help, bool adv, int sel, int units)
        {
            p.uiState.setProperty ("lang", lang, nullptr); p.uiState.setProperty ("help", help, nullptr);
            p.uiState.setProperty ("advanced", adv, nullptr); p.uiState.setProperty ("selected", sel, nullptr);
            p.uiState.setProperty ("units", units, nullptr);
        };
        shot ("ui_en_simple_eq", 1200, [&] { ui (0, false, false, 1, 0); });
        shot ("ui_cz_simple_eq", 1200, [&] { ui (1, false, false, 1, 0); });
        shot ("ui_cz_help_input_lufs", 1200, [&] { ui (1, true, false, 0, 1); });
        shot ("ui_en_advanced_comp", 1200, [&] { ui (0, false, true, 3, 0); });
        shot ("ui_cz_small_window", 720, [&] { ui (1, false, false, 1, 1); });
        shot ("ui_cz_sat_adv", 1200, [&] { ui (1, false, true, 4, 0); });
        shot ("ui_cz_reverb", 1200, [&] { ui (1, false, false, 6, 0); });
        shot ("ui_cz_mixfit_nolink", 1200, [&] { ui (1, false, false, 8, 0); });

        // extra effects in the chain
        const int xEq = p.addEffect (nv::FxEQ, 2);
        const int xComp = p.addEffect (nv::FxComp);
        const int xGate = p.addEffect (nv::FxGate, 0);
        p.setSlotValue (xEq - nv::slotItemBase, 2, 22.0f);
        p.setSlotValue (xEq - nv::slotItemBase, 3, 3.0f);
        p.setSlotValue (xEq - nv::slotItemBase, 0, 150.0f);
        p.setSlotValue (xEq - nv::slotItemBase, 5, -9.0f);
        shot ("ui_cz_extra_eq", 1200, [&] { ui (1, false, false, xEq, 0); });
        shot ("ui_en_extra_eq_adv", 1200, [&] { ui (0, false, true, xEq, 0); });
        shot ("ui_cz_extra_comp_adv", 1200, [&] { ui (1, false, true, xComp, 0); });
        shot ("ui_cz_extra_help", 1200, [&] { ui (1, true, false, xGate, 0); });
        shot ("ui_cz_eq_adv", 1200, [&] { ui (1, false, true, 1, 0); });

        // drive the EQ points like a mouse: plain drag = gain, Alt/Option + drag = Q, wheel = Q
        {
            setV (p, "eq_n", 1.0f);
            eqBell (p, "eq", 1, 320, -2.0f, 1.0f); eqBell (p, "eq", 2, 3200, 1.0f, 0.9f); eqBell (p, "eq", 3, 10000, 2.0f, 0.7f);
            ui (1, false, false, 1, 0);
            std::unique_ptr<AudioProcessorEditor> ed (p.createEditorIfNeeded());
            ed->setSize (1200, 760);
            MessageManager::getInstance()->runDispatchLoopUntil (120);
            Component* detail = nullptr;
            std::function<void (Component&)> find = [&] (Component& c) { if (c.getComponentID() == "detail") detail = &c; for (auto* ch : c.getChildren()) find (*ch); };
            find (*ed);
            if (detail != nullptr) detail->repaint();
            (void) detail->createComponentSnapshot (detail->getLocalBounds());   // paints -> node positions
            StringArray pts; pts.addTokens (detail->getProperties()["nodes"].toString(), ";", "");
            CHECK (detail != nullptr && pts.size() >= 4, "EQ graph exposes its 4 points");
            if (detail != nullptr && pts.size() >= 4)
            {
                StringArray xy; xy.addTokens (pts[1], " ", "");                // point 2 = Mud
                const Point<float> at (xy[0].getFloatValue(), xy[1].getFloatValue());
                auto src = Desktop::getInstance().getMainMouseSource();
                auto ev = [&] (Point<float> pos, ModifierKeys mods)
                {
                    return MouseEvent (src, pos, mods, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, detail, detail, Time::getCurrentTime(), at, Time::getCurrentTime(), 1, true);
                };
                auto get = [&] (const char* id) { return p.apvts.getRawParameterValue (id)->load(); };
                const float q0 = get ("eq1_q"), g0 = get ("eq1_gain"), f0 = get ("eq1_freq");
                const auto alt = ModifierKeys (ModifierKeys::altModifier | ModifierKeys::leftButtonModifier);
                detail->mouseDown (ev (at, alt));
                detail->mouseDrag (ev (at.translated (0, -45), alt));
                detail->mouseUp (ev (at.translated (0, -45), alt));
                const float q1 = get ("eq1_q");
                std::cout << "      alt-drag: Q " << q0 << " -> " << q1 << ", gain " << g0 << " -> " << get ("eq1_gain") << ", freq " << f0 << " -> " << get ("eq1_freq") << "\n";
                CHECK (std::abs (q1 / q0 - 2.0f) < 0.1f && std::abs (get ("eq1_gain") - g0) < 0.01f && std::abs (get ("eq1_freq") - f0) < 0.5f,
                       "Alt/Option + drag on an EQ point changes only its Q");
                detail->createComponentSnapshot (detail->getLocalBounds());
                const auto plain = ModifierKeys (ModifierKeys::leftButtonModifier);
                detail->mouseDown (ev (at, plain));
                detail->mouseDrag (ev (at.translated (0, -60), plain));
                detail->mouseUp (ev (at.translated (0, -60), plain));
                CHECK (get ("eq1_gain") > g0 + 3.0f && std::abs (get ("eq1_q") - q1) < 0.001f, "plain drag up raises the gain and keeps Q");
                // keep dragging far above the graph: no fixed limit until the parameter range
                auto nodeAt = [&] (int i)
                {
                    detail->createComponentSnapshot (detail->getLocalBounds());
                    StringArray ps; ps.addTokens (detail->getProperties()["nodes"].toString(), ";", "");
                    StringArray c; c.addTokens (ps[i], " ", "");
                    return Point<float> (c[0].getFloatValue(), c[1].getFloatValue());
                };
                for (int k = 0; k < 3; ++k)
                {
                    const auto here = nodeAt (1);
                    detail->mouseDown (ev (here, plain));
                    detail->mouseDrag (ev (here.translated (0, -400), plain));
                    detail->mouseUp (ev (here.translated (0, -400), plain));
                }
                std::cout << "      big drag: mud gain " << get ("eq1_gain") << " dB\n";
                CHECK (get ("eq1_gain") > 30.0f, "EQ points go beyond the old +-15 dB view (boost up to +36 dB)");
                detail->createComponentSnapshot (detail->getLocalBounds());
                snapshot (*ed, outDir.getChildFile ("ui_cz_eq_big_boost.png"));
                MouseWheelDetails w { 0.0f, 0.25f, false, false, false };
                const float qBefore = get ("eq1_q");
                StringArray pts2; pts2.addTokens (detail->getProperties()["nodes"].toString(), ";", "");
                StringArray xy2; xy2.addTokens (pts2[1], " ", "");
                const Point<float> at2 (xy2[0].getFloatValue(), xy2[1].getFloatValue());
                detail->mouseWheelMove (ev (at2, ModifierKeys()), w);
                CHECK (get ("eq1_q") > qBefore * 1.2f, "mouse wheel over a point changes its Q");
                for (auto* id : { "eq1_gain", "eq1_q" })
                    if (auto* prm = p.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->getDefaultValue());
            }
            p.editorBeingDeleted (ed.get());
        }

        // Mix fit with a live link
        {
            VocalizerProcessor beat;
            beat.setPlayConfigDetails (2, 2, sr, 512);
            beat.prepareToPlay (sr, 512);
            beat.setLinkMode (true);
            beat.setLinkName ("Beat bus");
            for (auto& l : p.availableLinks()) if (l.name == "Beat bus") p.selectLinkTarget (l.id);
            ui (1, false, false, 8, 0);
            std::unique_ptr<AudioProcessorEditor> ed (p.createEditorIfNeeded());
            ed->setSize (1200, 760);
            std::unique_ptr<AudioProcessorEditor> bed (beat.createEditorIfNeeded());
            bed->setSize (1200, 760);
            for (int k = 0; k < 8; ++k)
            {
                runPair (p, beat, makeVocal (sr, 0.25, -14.0f), makeBeat (0.25));
                MessageManager::getInstance()->runDispatchLoopUntil (40);
            }
            snapshot (*ed, outDir.getChildFile ("ui_cz_mixfit_linked.png"));
            // drive the Mix fit graph with the mouse: drag a crossover, drag a Limit, remove a band
            {
                Component* detail = nullptr;
                std::function<void (Component&)> find = [&] (Component& c) { if (c.getComponentID() == "detail") detail = &c; for (auto* ch : c.getChildren()) find (*ch); };
                find (*ed);
                (void) detail->createComponentSnapshot (detail->getLocalBounds());
                auto src = Desktop::getInstance().getMainMouseSource();
                auto ev = [&] (Point<float> pos, Point<float> down)
                {
                    return MouseEvent (src, pos, ModifierKeys (ModifierKeys::leftButtonModifier), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, detail, detail,
                                       Time::getCurrentTime(), down, Time::getCurrentTime(), 1, true);
                };
                auto nums = [] (const String& s) { StringArray a; a.addTokens (s, " ;", ""); a.removeEmptyStrings(); Array<float> f; for (auto& x : a) f.add (x.getFloatValue()); return f; };
                auto get = [&] (const String& id) { return p.apvts.getRawParameterValue (id)->load(); };
                const auto xo = nums (detail->getProperties()["fitXo"].toString());
                const auto cols = nums (detail->getProperties()["fitCols"].toString());
                const float x1Before = get ("mf_x2");
                const Point<float> xd (xo[1], cols[1] + cols[2] * 0.5f);   // second crossover (1 kHz)
                detail->mouseDown (ev (xd, xd)); detail->mouseDrag (ev (xd.translated (40, 0), xd)); detail->mouseUp (ev (xd.translated (40, 0), xd));
                std::cout << "      drag crossover: " << x1Before << " -> " << get ("mf_x2") << " Hz\n";
                CHECK (get ("mf_x2") > x1Before * 1.3f, "dragging a line between bands moves the crossover");
                (void) detail->createComponentSnapshot (detail->getLocalBounds());
                const auto cols2 = nums (detail->getProperties()["fitCols"].toString());
                const Point<float> ld (cols2[7], cols2[8] + cols2[9] * 0.5f);   // band 2, halfway down = 6 dB
                detail->mouseDown (ev (ld, ld)); detail->mouseUp (ev (ld, ld));
                std::cout << "      drag Limit in band 2: " << get ("mf_l1") << " dB\n";
                CHECK (std::abs (get ("mf_l1") - 6.0f) < 0.3f, "dragging inside a band sets its Limit");
                const Point<float> cd (cols2[17], cols2[18]);                     // x of band 3
                detail->mouseDown (ev (cd, cd)); detail->mouseUp (ev (cd, cd));
                CHECK (p.getFitBandCount() == 3, "x removes a band");
                (void) detail->createComponentSnapshot (detail->getLocalBounds());
                snapshot (*ed, outDir.getChildFile ("ui_cz_mixfit_edited.png"));
                p.addFitBand();
                for (auto* id : { "mf_x1", "mf_x2", "mf_x3", "mf_l1", "mf_l2", "mf_l3" })
                    if (auto* prm = p.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->getDefaultValue());
            }
            snapshot (*bed, outDir.getChildFile ("ui_cz_link_view.png"));
            p.editorBeingDeleted (ed.get());
            beat.editorBeingDeleted (bed.get());
            ed.reset(); bed.reset();
            p.selectLinkTarget (0);
        }

        {
            auto pr = p.apvts.getParameter (nv::id::preset);
            pr->setValueNotifyingHost (pr->convertTo0to1 (2.0f));                // Airy
            MessageManager::getInstance()->runDispatchLoopUntil (100);
            shot ("ui_cz_preset", 1200, [&] { ui (1, false, false, 1, 0); });
            shot ("ui_en_preset", 1200, [&] { ui (0, false, false, 1, 0); });
            pr->setValueNotifyingHost (pr->convertTo0to1 (0.0f));
            MessageManager::getInstance()->runDispatchLoopUntil (100);
        }

        VocalizerProcessor fresh;
        fresh.uiState.setProperty ("lang", 1, nullptr);
        fresh.setPlayConfigDetails (2, 2, sr, 512);
        fresh.prepareToPlay (sr, 512);
        std::unique_ptr<AudioProcessorEditor> ed (fresh.createEditorIfNeeded());
        ed->setSize (VocalizerEditor::baseW, VocalizerEditor::baseH);
        runThrough (fresh, makeVocal (sr, 12.0, -24.0f), 512);
        MessageManager::getInstance()->runDispatchLoopUntil (150);
        snapshot (*ed, outDir.getChildFile ("ui_cz_analysis.png"));
        fresh.editorBeingDeleted (ed.get());
    }

    std::cout << (failures == 0 ? "\nALL TESTS PASSED\n" : "\nSOME TESTS FAILED\n");
    return failures == 0 ? 0 : 1;
}

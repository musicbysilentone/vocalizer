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

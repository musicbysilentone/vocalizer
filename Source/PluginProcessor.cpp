#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace nv;

namespace
{
struct Binding { const char* id; float dsp::Settings::* field; };
const Binding bindings[] = {
    { "in_gain", &dsp::Settings::inGain },     { "in_gate", &dsp::Settings::gate },        { "in_gate_rel", &dsp::Settings::gateRel },
    { "rv_lowcut_q", &dsp::Settings::rvLowcutQ }, { "rv_mid_q", &dsp::Settings::rvMidQ }, { "rv_highcut_q", &dsp::Settings::rvHighcutQ },
    { "ds_amount", &dsp::Settings::dsAmount }, { "ds_freq", &dsp::Settings::dsFreq },
    { "cp_amount", &dsp::Settings::cpAmount }, { "cp_speed", &dsp::Settings::cpSpeed },   { "cp_makeup", &dsp::Settings::cpMakeup },
    { "cp_level", &dsp::Settings::cpLevel },   { "cp_maxgr", &dsp::Settings::cpMaxGr },   { "cp_ceiling", &dsp::Settings::cpCeiling },
    { "st_drive", &dsp::Settings::stDrive },   { "st_mix", &dsp::Settings::stMix },        { "st_tone", &dsp::Settings::stTone },    { "st_type", &dsp::Settings::stType },
    { "dl_mix", &dsp::Settings::dlMix },       { "dl_time", &dsp::Settings::dlTime },      { "dl_fb", &dsp::Settings::dlFb },
    { "dl_duck", &dsp::Settings::dlDuck },     { "dl_tone", &dsp::Settings::dlTone },
    { "rv_mix", &dsp::Settings::rvMix },       { "rv_size", &dsp::Settings::rvSize },      { "rv_predelay", &dsp::Settings::rvPredelay },
    { "rv_damp", &dsp::Settings::rvDamp },     { "rv_lowcut", &dsp::Settings::rvLowcut }, { "rv_highcut", &dsp::Settings::rvHighcut },
    { "rv_mid", &dsp::Settings::rvMid },       { "rv_mid_freq", &dsp::Settings::rvMidFreq },
    { "mf_thr", &dsp::Settings::mfThr },
    { "mf_ratio", &dsp::Settings::mfRatio },   { "mf_atk", &dsp::Settings::mfAtk },       { "mf_rel", &dsp::Settings::mfRel },
    { "sw_width", &dsp::Settings::swWidth },   { "sw_double", &dsp::Settings::swDouble },  { "sw_mono", &dsp::Settings::swMono },
};
constexpr int numBindings = (int) (sizeof (bindings) / sizeof (bindings[0]));
}

VocalizerProcessor::VocalizerProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Params", createLayout (&slotTypes))
{
    jassert (numBindings <= 80);
    for (int k = 0; k < numSlots; ++k)
    {
        slotOnRaw[k] = apvts.getRawParameterValue (slotOnId (k));
        for (int j = 0; j < slotParams; ++j) slotRaw[k][j] = apvts.getRawParameterValue (slotParamId (k, j));
    }
    {
        int tmp[maxOrder]; int cnt = 0;
        dsp::defaultOrder (tmp, cnt);
        order.assign (tmp, tmp + cnt);
        publishOrder();
    }
    for (int i = 0; i < numBindings; ++i)
    {
        raw.p[i] = apvts.getRawParameterValue (bindings[i].id);
        jassert (raw.p[i] != nullptr);
    }
    for (int m = 0; m < NumModules; ++m)
        onFlags[m] = apvts.getRawParameterValue (onParamId (m));
    for (int e = 0; e < 2; ++e)
    {
        const char* pre = e == 0 ? "eq" : "te";
        auto& r = eqRaw[e];
        r.mix = apvts.getRawParameterValue (eqParamId (pre, -1, "mix"));
        r.count = apvts.getRawParameterValue (eqParamId (pre, -1, "n"));
        for (int k = 0; k < maxEqBands; ++k)
        {
            int f = 0;
            for (auto* field : { "type", "freq", "gain", "q", "dyn", "range", "thr" })
                r.band[k][f++] = apvts.getRawParameterValue (eqParamId (pre, k, field));
        }
    }
    pOut = apvts.getRawParameterValue (id::outGain);

    apvts.addParameterListener (id::autoAmount, this);
    apvts.addParameterListener (id::character, this);
    apvts.addParameterListener (id::style, this);
    apvts.addParameterListener (id::preset, this);
    fitCountRaw = apvts.getRawParameterValue ("mf_n");
    for (int k = 0; k < link::maxFit; ++k)
    {
        fitBandRaw[k] = apvts.getRawParameterValue (fitBandParamId (k));
        fitLimitRaw[k] = apvts.getRawParameterValue (fitLimitParamId (k));
        if (k < link::maxFit - 1) fitXoverRaw[k] = apvts.getRawParameterValue (fitXoverParamId (k));
    }
    fitTuner.startTimerHz (10);

    uiState.setProperty ("lang", 0, nullptr);
    uiState.setProperty ("advanced", false, nullptr);
    uiState.setProperty ("help", false, nullptr);
    uiState.setProperty ("selected", (int) EQ, nullptr);
    uiState.setProperty ("skipped", false, nullptr);
    uiState.setProperty ("units", 0, nullptr);
}

VocalizerProcessor::~VocalizerProcessor()
{
    fitTuner.stopTimer();
    if (ownSlot >= 0) link::Registry::get().release (ownSlot);
    cancelPendingUpdate();
    analysisThread.stopThread (4000);
}

bool VocalizerProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo()) return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void VocalizerProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    chain.prepare (sampleRate, samplesPerBlock);
    inLoud.prepare (sampleRate);
    outLoud.prepare (sampleRate);
    fitProc.prepare (sampleRate);
    setLatencySamples (linkMode.load() ? 0 : chain.latencySamples());

    if (captureState.load() == (int) CaptureState::Idle || std::abs (captureRate - sampleRate) > 1.0)
    {
        captureRate = sampleRate;
        captureBuf.assign ((size_t) (sampleRate * captureSeconds) + 1, 0.0f);
        if (captureState.load() == (int) CaptureState::Capturing)
            capturePos.store (0);
    }
}

void VocalizerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int inChannels = getTotalNumInputChannels();
    if (inChannels == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    inPeak.store (std::max (buffer.getMagnitude (0, 0, n), buffer.getMagnitude (1, 0, n)));
    inLoud.process (buffer.getReadPointer (0), buffer.getReadPointer (1), n);

    // ---- Link mode: this instance sits on the beat and makes room for a vocal ----
    if (linkMode.load())
    {
        dsp::FitInput in;
        const int idx = ownSlot;
        if (idx >= 0)
        {
            auto& sl = link::Registry::get().slot (idx);
            const double age = juce::Time::getMillisecondCounterHiRes() - sl.vocalStamp.load();
            in.active = sl.enabled.load() != 0 && age < 400.0;
            in.count = sl.count.load();
            for (int k = 0; k < link::maxFit; ++k)
            {
                in.vocalLvlDb[k] = sl.vocalLvlDb[(size_t) k].load();
                in.vocalActDb[k] = sl.vocalActDb[(size_t) k].load();
                in.limitDb[k] = sl.limitDb[(size_t) k].load();
                if (k < link::maxFit - 1) in.xover[k] = sl.xover[(size_t) k].load();
            }
            in.thr = sl.thr.load(); in.ratio = sl.ratio.load();
            in.atk = sl.atk.load(); in.rel = sl.rel.load(); in.onMask = sl.onMask.load();
            in.muteMask = sl.muteMask.load(); in.soloMask = sl.soloMask.load();
        }
        fitProc.process (buffer, in);
        if (idx >= 0)
        {
            auto& sl = link::Registry::get().slot (idx);
            for (int k = 0; k < link::maxFit; ++k)
            {
                sl.reductionDb[(size_t) k].store (fitProc.reductionDb[k]);
                sl.beatLvlDb[(size_t) k].store (fitProc.beatLvlDb[k]);
            }
            for (int b = 0; b < link::numBands; ++b) sl.beatBandDb[(size_t) b].store (fitProc.beatBandDb[b]);
            sl.linkStamp.store (juce::Time::getMillisecondCounterHiRes());
        }
        outPeak.store (std::max (buffer.getMagnitude (0, 0, n), buffer.getMagnitude (1, 0, n)));
        outLoud.process (buffer.getReadPointer (0), buffer.getReadPointer (1), n);
        return;
    }

    // ---- capture for the analysis (raw input, only while something is playing) ----
    if (captureState.load() == (int) CaptureState::Capturing)
    {
        if (inPeak.load() > 1.0e-4f) // ~ -80 dBFS: ignore silence when the DAW is stopped
        {
            int pos = capturePos.load();
            const int room = (int) captureBuf.size() - pos;
            const int count = std::min (room, n);
            auto* l = buffer.getReadPointer (0);
            auto* r = buffer.getReadPointer (1);
            for (int i = 0; i < count; ++i)
                captureBuf[(size_t) (pos + i)] = 0.5f * (l[i] + r[i]);
            pos += count;
            capturePos.store (pos);
            if (pos >= (int) captureBuf.size())
            {
                captureState.store ((int) CaptureState::Analysing);
                analysisRequested.store (true);
                triggerAsyncUpdate();
            }
        }
    }

    // ---- settings snapshot ----
    for (int i = 0; i < numBindings; ++i)
        settings.*(bindings[i].field) = raw.p[i]->load();
    for (int m = 0; m < NumModules; ++m)
        settings.on[m] = onFlags[m]->load() > 0.5f;
    settings.outGain = pOut->load();
    for (int e = 0; e < 2; ++e)
    {
        auto& dst = e == 0 ? settings.eq : settings.tone;
        const auto& r = eqRaw[e];
        dst.mix = r.mix->load();
        dst.count = juce::jlimit (0, maxEqBands, juce::roundToInt (r.count->load()));
        for (int k = 0; k < maxEqBands; ++k)
        {
            auto& b = dst.band[k];
            b.type = juce::roundToInt (r.band[k][0]->load());
            b.freq = r.band[k][1]->load(); b.gain = r.band[k][2]->load(); b.q = r.band[k][3]->load();
            b.dyn = r.band[k][4]->load() > 0.5f; b.range = r.band[k][5]->load(); b.thr = r.band[k][6]->load();
        }
    }
    {
        const auto& ob = orderBufs[orderActive.load (std::memory_order_acquire)];
        settings.orderCount = ob.count;
        std::copy (ob.items, ob.items + ob.count, settings.order);
    }
    for (int k = 0; k < numSlots; ++k)
    {
        const int t = slotTypes[(size_t) k].load();
        settings.slotType[k] = t;
        settings.slotOn[k] = slotOnRaw[k]->load() > 0.5f;
        if (t == FxNone) continue;
        const auto& sp = fxSpec (t);
        for (int j = 0; j < (int) sp.params.size(); ++j)
            settings.slotVal[k][j] = fxToValue (sp.params[(size_t) j], slotRaw[k][j]->load());
    }
    settings.mfCount = juce::jlimit (1, link::maxFit, juce::roundToInt (fitCountRaw->load()));
    for (int k = 0; k < link::maxFit; ++k)
    {
        settings.mfEnable[k] = fitBandRaw[k]->load();
        settings.mfLimit[k] = fitLimitRaw[k]->load();
        if (k < link::maxFit - 1) settings.mfXover[k] = fitXoverRaw[k]->load();
    }
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                settings.bpm = *bpm;
    lastBpm.store (settings.bpm);

    chain.process (buffer, settings);

    // ---- Mix fit: send the vocal's band levels and the settings to the linked beat track ----
    if (const int t = targetSlot.load(); t >= 0)
    {
        auto& sl = link::Registry::get().slot (t);
        if (sl.used.load() != 0 && sl.id.load() == targetLinkId.load())
        {
            const bool on = settings.on[MixFit];
            sl.enabled.store (on ? 1 : 0);
            if (on)
            {
                int mask = 0;
                for (int k = 0; k < link::maxFit; ++k)
                {
                    sl.vocalLvlDb[(size_t) k].store (chain.fitULvlDb[(size_t) k].load());
                    sl.vocalActDb[(size_t) k].store (chain.fitUActDb[(size_t) k].load());
                    sl.limitDb[(size_t) k].store (settings.mfLimit[k]);
                    if (k < link::maxFit - 1) sl.xover[(size_t) k].store (settings.mfXover[k]);
                    if (settings.mfEnable[k] > 0.5f) mask |= 1 << k;
                }
                sl.count.store (settings.mfCount);
                sl.thr.store (settings.mfThr); sl.ratio.store (settings.mfRatio);
                sl.atk.store (settings.mfAtk); sl.rel.store (settings.mfRel); sl.onMask.store (mask);
                const int nb = settings.mfCount, all = (1 << nb) - 1;
                sl.muteMask.store (fitMuteMask.load() & all); sl.soloMask.store (fitSoloMask.load() & all);
                sl.vocalStamp.store (juce::Time::getMillisecondCounterHiRes());
            }
        }
    }

    outPeak.store (std::max (buffer.getMagnitude (0, 0, n), buffer.getMagnitude (1, 0, n)));
    outLoud.process (buffer.getReadPointer (0), buffer.getReadPointer (1), n);
}

// ------------------------------------------------------------------------------------------------
// Analysis
// ------------------------------------------------------------------------------------------------
void VocalizerProcessor::startCapture()
{
    if (captureState.load() == (int) CaptureState::Analysing) return;
    capturePos.store (0);
    captureState.store ((int) CaptureState::Capturing);
}

void VocalizerProcessor::cancelCapture()
{
    if (captureState.load() == (int) CaptureState::Capturing)
        captureState.store ((int) CaptureState::Idle);
}

void VocalizerProcessor::stopAndAnalyse()
{
    if (captureState.load() != (int) CaptureState::Capturing) return;
    captureState.store ((int) CaptureState::Analysing);
    analysisRequested.store (true);
    triggerAsyncUpdate();
}

void VocalizerProcessor::getWaveform (std::vector<float>& peaks, int numSlices) const
{
    peaks.assign ((size_t) numSlices, 0.0f);
    const int filled = capturePos.load();
    const int total = (int) captureBuf.size();
    if (total <= 1) return;
    const int per = std::max (1, total / numSlices);
    for (int s = 0; s < numSlices; ++s)
    {
        const int a = s * per, b = std::min (filled, a + per);
        float mx = 0;
        for (int i = a; i < b; i += 4) mx = std::max (mx, std::abs (captureBuf[(size_t) i]));
        peaks[(size_t) s] = mx;
    }
}

void VocalizerProcessor::AnalysisThread::run()
{
    auto& p = owner;
    p.pendingResult = analyseVocal (p.captureBuf.data(), p.capturePos.load(), p.captureRate);
    p.resultReady.store (true);
    p.triggerAsyncUpdate();
}

void VocalizerProcessor::handleAsyncUpdate()
{
    if (analysisRequested.exchange (false) && ! analysisThread.isThreadRunning())
        analysisThread.startThread();

    if (resultReady.exchange (false))
    {
        analysisThread.stopThread (1000);
        if (pendingResult.valid)
        {
            analysis = pendingResult;
            uiState.setProperty ("skipped", false, nullptr);
            applyAuto (true);
        }
        captureState.store ((int) CaptureState::Idle);
        uiState.setProperty ("analysisDone", (int) juce::Time::getMillisecondCounter(), nullptr); // pings the editor
    }

    if (presetChanged.exchange (false))
    {
        autoParamChanged.store (false);
        presetApplying = true;
        applyAuto (true);
        presetApplying = false;
    }
    if (autoParamChanged.exchange (false))
        applyAuto (false);
}

void VocalizerProcessor::parameterChanged (const juce::String& pid, float)
{
    if (ignoreAutoChanges) return;
    if (pid == id::preset) presetChanged.store (true);   // an explicit choice: overwrites edited modules
    else autoParamChanged.store (true);
    triggerAsyncUpdate();
}

// ------------------------------------------------------------------------------------------------
// Auto settings: analysis result + Auto amount + Character -> parameter values
// ------------------------------------------------------------------------------------------------
void VocalizerProcessor::setParam (const juce::String& pid, float value)
{
    if (auto* p = apvts.getParameter (pid))
    {
        const float norm = p->convertTo0to1 (value);
        p->beginChangeGesture();
        p->setValueNotifyingHost (norm);
        p->endChangeGesture();
    }
}

float VocalizerProcessor::getParam (const juce::String& pid) const
{
    return apvts.getRawParameterValue (pid)->load();
}

void VocalizerProcessor::applyAuto (bool overwriteEdited)
{
    const auto& r = analysis; // neutral defaults if not analysed (Skip)
    const float a = getParam (id::autoAmount);
    const int ch = juce::roundToInt (getParam (id::character));

    // character offsets: Natural, Warm, Bright, Airy
    struct Char { float drive, tone, pres, air, rv, dl, width; };
    static const Char chars[numCharacters] = {
        { -0.08f,  0.0f,  0.0f, -0.5f, -0.02f, -0.02f, 0.0f  },
        {  0.15f, -0.3f, -0.5f, -1.0f,  0.0f,   0.0f,  0.0f  },
        {  0.05f,  0.3f,  1.5f,  1.5f,  0.0f,   0.0f,  0.05f },
        {  0.0f,   0.1f,  0.5f,  3.0f,  0.05f,  0.02f, 0.15f },
    };
    const auto& c = chars[juce::jlimit (0, numCharacters - 1, ch)];
    auto lerp = [a] (float neutral, float target) { return neutral + a * (target - neutral); };

    // Style = the target sound of a professional mix in that genre.
    // Tonal targets are levels relative to the 500 Hz - 2 kHz band of the vocal.
    struct Style
    {
        float mudT, presT, airT, presFreq;      // tonal balance targets
        float comp, speed, deess;               // dynamics
        float satType, drive, satMix;           // saturation (0 tube, 1 overdrive)
        float dlTime, dlMix, dlFb;              // delay (index into delayBeats)
        float rvMix, rvSize, rvLow, rvHigh;     // reverb
        float width, dbl, fitDepth;             // stereo, Mix fit
    };
    static const Style styles[numStyles] = {
        // Pop: bright, dense, upfront, polished space (comp ~4:1, ~10 ms attack, ~100 ms release, <= 6 dB GR)
        { 2.0f, -3.0f, -14.0f, 3500, 0.65f, 0.70f,  0.10f, 0, 0.22f, 0.50f, 1, 0.10f, 0.25f, 0.12f, 0.45f, 300, 9000, 1.15f, 0.15f, 3.0f },
        // R&B: smooth, warm, wide, longer space
        { 2.5f, -3.5f, -14.5f, 3000, 0.60f, 0.45f,  0.05f, 0, 0.20f, 0.50f, 0, 0.12f, 0.30f, 0.16f, 0.60f, 250, 8000, 1.20f, 0.20f, 3.0f },
        // Hip-hop: dry, punchy, forward, gritty
        { 2.0f, -2.5f, -16.0f, 3500, 0.75f, 0.80f,  0.10f, 1, 0.18f, 0.35f, 2, 0.06f, 0.20f, 0.06f, 0.30f, 400, 7000, 1.05f, 0.08f, 3.5f },
        // Rock: mid-forward, driven, controlled
        { 2.5f, -2.0f, -17.0f, 2800, 0.70f, 0.65f,  0.00f, 1, 0.30f, 0.45f, 1, 0.08f, 0.25f, 0.10f, 0.50f, 300, 7500, 1.10f, 0.12f, 3.0f },
        // Acoustic: natural, open, gentle
        { 3.5f, -4.5f, -16.0f, 3200, 0.40f, 0.35f, -0.05f, 0, 0.10f, 0.40f, 0, 0.07f, 0.20f, 0.14f, 0.55f, 200, 9000, 1.05f, 0.05f, 2.5f },
    };
    const int styleIx = juce::jlimit (0, numStyles - 1, juce::roundToInt (getParam (id::style)));
    const auto& st = styles[styleIx];
    // Genre details from research (Sound On Sound, iZotope, UA, Produce Like A Pro and others):
    //  Pop      - firm but polished: <= 6 dB GR, 25 ms pre-delay plate, high-pass ~100 Hz against plosives,
    //             reverb low cut higher so it never muddies the low mids
    //  Hip-hop  - forward and dry: more compression allowed, short pre-delay, low end kept for power
    //  R&B      - gentle compression, warmth kept (low cut low), 30 ms pre-delay, darker reverb tail
    //  Rock     - most compression, mids forward, lows cut harder
    //  Acoustic - natural: least compression, lowest low cut
    struct Genre { float maxGr, preDelay, minLowCut, rvLow, rvHigh; };
    static const Genre genres[numStyles] = {
        {  6.0f, 25.0f, 100.0f, 400.0f, 9000.0f },   // Pop
        {  5.0f, 30.0f,  70.0f, 300.0f, 8500.0f },   // R&B
        {  8.0f, 15.0f,  70.0f, 450.0f, 7000.0f },   // Hip-hop
        {  9.0f, 20.0f, 110.0f, 350.0f, 7500.0f },   // Rock
        {  4.0f, 20.0f,  60.0f, 200.0f, 9500.0f },   // Acoustic
    };
    const auto& gn = genres[styleIx];

    // Presets: a goal for the sound. EQ moves are added to the analysis' corrections (so they suit
    // the voice); everything else is set to the preset's value. K = keep what the style says.
    constexpr float K = -999.0f;
    struct Preset
    {
        float mud, pres, presFreq, air, airFreq, lowCut;       // EQ (dB added, Hz)
        float comp, deess;                                      // added to the amounts
        float satType, drive, satMix, tone;                     // saturation
        float dlTime, dlMix, dlFb, dlTone;                      // delay
        float rvMix, rvSize, rvDamp, rvPre, rvLow, rvHigh;     // reverb
        float width, dbl;                                       // stereo
    };
    static const Preset presets[numPresets] = {
        { 0, 0, K, 0, K, K,              0, 0,           K, K, K, K,              K, K, K, K,              K, K, K, K, K, K,              K, K },
        // Warm: body kept, highs rounded, tube, dark short room
        { 1.5f, -1.0f, K, -2.5f, 8000, K,  0.05f, 0.05f,  0, 0.38f, 0.6f, -0.4f,  2, 0.08f, 0.25f, 2500,  0.14f, 0.5f, 0.7f, 30, 250, 5500,  1.10f, 0.10f },
        // Airy: silky top, tight bottom, sibilance controlled, light bright space
        { -1.0f, 0.5f, K, 4.5f, 11000, K,  0.0f, 0.15f,   0, 0.12f, 0.4f, 0.3f,   2, 0.06f, 0.2f, 6000,   0.16f, 0.45f, 0.3f, 35, 350, 12000, 1.20f, 0.15f },
        // Dreamy: long soft reverb, dotted echoes, wide
        { -0.5f, -1.5f, K, 2.5f, 9000, K,  0.05f, 0.1f,   0, 0.15f, 0.4f, 0.0f,   4, 0.22f, 0.5f, 3000,   0.38f, 0.9f, 0.45f, 60, 300, 8000, 1.40f, 0.35f },
        // Upfront: dense, forward, gritty, almost dry
        { -1.0f, 2.0f, K, 1.0f, 10000, K,  0.15f, 0.1f,   1, 0.25f, 0.45f, 0.2f,  2, 0.05f, 0.15f, 4000,  0.05f, 0.3f, 0.6f, 10, 450, 7000,  1.00f, 0.05f },
        // Intimate: natural, very little space
        { 0.5f, -0.5f, K, 1.5f, 10000, K,  0.0f, 0.0f,    0, 0.10f, 0.3f, 0.0f,   2, 0.0f, 0.2f, 4000,    0.07f, 0.25f, 0.6f, 15, 400, 7000,  1.00f, 0.0f },
        // Big pop: bright, wide, glued, doubler, shiny reverb
        { -1.0f, 1.5f, K, 3.0f, 10000, K,  0.1f, 0.1f,    0, 0.25f, 0.5f, 0.2f,   2, 0.12f, 0.28f, 5000,  0.18f, 0.6f, 0.4f, 25, 300, 10000, 1.25f, 0.25f },
        // Dark & moody: rolled-off highs, warm drive, long dark reverb and echoes
        { 0.5f, -2.0f, K, -3.0f, 8000, K,  0.05f, 0.0f,   0, 0.30f, 0.55f, -0.5f, 0, 0.14f, 0.4f, 2000,   0.30f, 0.8f, 0.75f, 40, 250, 4500,  1.20f, 0.15f },
        // Radio / Lo-fi: narrow band, pushed mids, overdrive
        { 0.0f, 4.0f, 1800, -12.0f, 3500, 380, 0.15f, -0.1f, 1, 0.45f, 0.7f, -0.2f, 2, 0.10f, 0.3f, 2500,  0.08f, 0.3f, 0.8f, 10, 500, 4000,  0.90f, 0.0f },
    };
    const auto& ps = presets[juce::jlimit (0, numPresets - 1, juce::roundToInt (getParam (id::preset)))];
    auto pick = [K] (float presetValue, float styleValue) { return presetValue == K ? styleValue : presetValue; };

    const float compAmt = juce::jlimit (0.2f, 0.9f, st.comp + (r.valid ? (r.dynRangeDb - 14.0f) / 30.0f : 0.0f));
    const float fx = 0.4f + 0.6f * a;          // how much of the style's effects

    std::map<juce::String, float> v = {
        { "in_gain", r.valid ? r.inGain : 0.0f }, { "in_gate", r.valid ? r.gate : -80.0f }, { "in_gate_rel", 80.0f },
        { "eq_mix", 1.0f }, { "te_mix", 1.0f },
        { "ds_amount", lerp (0.3f, r.dsAmount + st.deess) }, { "ds_freq", r.dsFreq },
        { "cp_amount", lerp (0.3f, compAmt) }, { "cp_speed", st.speed }, { "cp_makeup", 0.0f },
        { "cp_level", lerp (0.3f, r.valid ? r.cpLevel : 0.4f) }, { "cp_ceiling", -3.0f },
        { "cp_maxgr", juce::jlimit (3.0f, 12.0f, gn.maxGr + (r.valid ? (r.dynRangeDb - 14.0f) * 0.15f : 0.0f)) },
        { "st_type", st.satType }, { "st_drive", juce::jlimit (0.0f, 0.85f, 1.5f * st.drive * fx + c.drive) },
        { "st_mix", juce::jmin (1.0f, st.satMix * 1.25f) }, { "st_tone", c.tone },
        { "dl_mix", st.dlMix * fx + c.dl }, { "dl_time", st.dlTime }, { "dl_fb", st.dlFb }, { "dl_duck", 6.0f }, { "dl_tone", 4000.0f },
        { "rv_mix", st.rvMix * fx + c.rv }, { "rv_size", st.rvSize }, { "rv_predelay", gn.preDelay }, { "rv_damp", 0.5f },
        { "rv_lowcut", gn.rvLow }, { "rv_highcut", gn.rvHigh }, { "rv_mid", 0.0f }, { "rv_mid_freq", 1000.0f },
        { "sw_width", 1.0f + (st.width - 1.0f) * a + c.width }, { "sw_double", st.dbl * a }, { "sw_mono", 120.0f },
        { "mf_thr", -4.0f }, { "mf_ratio", 2.0f }, { "mf_atk", 80.0f }, { "mf_rel", 400.0f }, { "mf_n", 4.0f },
    };
    {
        const float xo[] = { 150, 1000, 5000, 8000, 10000, 12000, 14000 };
        for (int k = 0; k < link::maxFit; ++k)
        {
            v[fitBandParamId (k)] = k == 0 ? 0.0f : 1.0f;         // sub/bass band off
            v[fitLimitParamId (k)] = st.fitDepth;
            if (k < link::maxFit - 1) v[fitXoverParamId (k)] = xo[k];
        }
    }

    // preset on top
    {
        auto add = [&v] (const char* k, float d) { v[k] += d; };
        add ("cp_amount", ps.comp); add ("ds_amount", ps.deess);
        v["st_type"] = pick (ps.satType, v["st_type"]);
        if (ps.drive != K) v["st_drive"] = juce::jlimit (0.0f, 0.85f, 1.5f * ps.drive + c.drive);
        v["st_mix"] = ps.satMix != K ? juce::jmin (1.0f, ps.satMix * 1.25f) : v["st_mix"];
        if (ps.tone != K) v["st_tone"] = ps.tone + c.tone;
        v["dl_time"] = pick (ps.dlTime, v["dl_time"]);
        if (ps.dlMix != K) v["dl_mix"] = ps.dlMix + c.dl;
        v["dl_fb"] = pick (ps.dlFb, v["dl_fb"]);
        v["dl_tone"] = pick (ps.dlTone, v["dl_tone"]);
        if (ps.rvMix != K) v["rv_mix"] = ps.rvMix + c.rv;
        v["rv_size"] = pick (ps.rvSize, v["rv_size"]);
        v["rv_damp"] = pick (ps.rvDamp, v["rv_damp"]);
        v["rv_predelay"] = pick (ps.rvPre, v["rv_predelay"]);
        v["rv_lowcut"] = pick (ps.rvLow, v["rv_lowcut"]);
        v["rv_highcut"] = pick (ps.rvHigh, v["rv_highcut"]);
        if (ps.width != K) v["sw_width"] = ps.width + c.width;
        v["sw_double"] = pick (ps.dbl, v["sw_double"]);
    }
    // ---- corrective EQ (1st EQ): the bands the analysis found to make the spectrum flat ----
    {
        struct B { int type; float freq, gain, q; bool dyn; float range, thr; };
        std::vector<B> bands;
        if (r.valid && r.eqCount > 0)
            for (int k = 0; k < r.eqCount; ++k)
            {
                const auto& e = r.eqBand[k];
                // the genre's low cut (pop ~100 Hz against plosives), but never into the voice's own lowest notes
                const float lc = std::max (e.freq, std::min (gn.minLowCut, e.freq / 0.75f * 0.95f));
                bands.push_back ({ e.type, e.type == EqLowCut ? lerp (80.0f, lc) : e.freq, a * e.gain, e.q, e.dyn, a * e.range, e.thr + r.inGain });
            }
        else bands.push_back ({ EqLowCut, gn.minLowCut, 0.0f, 0.7071f, false, -6.0f, -30.0f });
        v["eq_n"] = (float) bands.size();
        for (int k = 0; k < maxEqBands; ++k)
        {
            const B b = k < (int) bands.size() ? bands[(size_t) k] : B { EqBell, 1000.0f, 0.0f, 1.0f, false, -6.0f, -30.0f };
            v[eqParamId ("eq", k, "type")] = (float) b.type;  v[eqParamId ("eq", k, "freq")] = b.freq;
            v[eqParamId ("eq", k, "gain")] = b.gain;          v[eqParamId ("eq", k, "q")] = b.q;
            v[eqParamId ("eq", k, "dyn")] = b.dyn ? 1.0f : 0.0f;
            v[eqParamId ("eq", k, "range")] = b.range;        v[eqParamId ("eq", k, "thr")] = juce::jlimit (-80.0f, 0.0f, b.thr);
        }
    }

    // ---- Tone EQ (2nd EQ, right before Delay): the character of the preset (or the style) ----
    {
        struct T { int type; float freq, gain, q; bool dyn = false; float range = -6.0f, thr = -30.0f; };
        static const std::vector<T> presetTone[numPresets] = {
            {},
            // Warm: body (200-250 Hz), a little 1 kHz, rounded harshness and highs
            { { EqLowShelf, 220, 2.5f, 0.7f }, { EqBell, 1000, 1.5f, 0.7f }, { EqBell, 3500, -1.5f, 1.0f }, { EqHighShelf, 8000, -2.0f, 0.7f } },
            // Airy: tighter low end, a touch of presence, a lot of air from 10-12 kHz
            { { EqLowCut, 110, 0, 0.7071f }, { EqBell, 300, -1.5f, 1.0f }, { EqBell, 5000, 1.0f, 0.8f }, { EqHighShelf, 10000, 4.0f, 0.7f }, { EqBell, 14000, 2.0f, 0.7f } },
            // Dreamy: clear low mids, softened presence, open but soft top
            { { EqLowCut, 140, 0, 0.7071f }, { EqBell, 350, -2.0f, 0.8f }, { EqBell, 3000, -1.5f, 1.0f }, { EqHighShelf, 9000, 3.0f, 0.7f }, { EqHighCut, 16000, 0, 0.7071f } },
            // Upfront: less mud, forward mids and presence, a little air
            { { EqBell, 250, -2.0f, 1.0f }, { EqBell, 1200, 1.5f, 1.0f }, { EqBell, 3000, 3.0f, 0.9f }, { EqHighShelf, 10000, 1.5f, 0.7f } },
            // Intimate: proximity warmth, breath detail, smooth upper mids
            { { EqLowShelf, 180, 1.5f, 0.7f }, { EqBell, 2500, -1.0f, 1.0f }, { EqBell, 5000, 1.5f, 0.7f }, { EqHighShelf, 12000, 1.0f, 0.7f } },
            // Big pop: tight lows, clarity at 4 kHz, polished air
            { { EqLowCut, 100, 0, 0.7071f }, { EqBell, 300, -1.5f, 1.0f }, { EqBell, 1500, 0.8f, 0.6f }, { EqBell, 4000, 2.0f, 0.8f }, { EqHighShelf, 10000, 3.5f, 0.7f },
              { EqBell, 7000, 0.0f, 1.2f, true, -3.0f, -42.0f } },
            // Dark & moody: warm lows and low mids, softened presence, rolled-off top
            { { EqLowShelf, 200, 2.0f, 0.7f }, { EqBell, 800, 1.0f, 0.8f }, { EqBell, 3000, -2.0f, 0.9f }, { EqHighShelf, 6000, -3.0f, 0.7f }, { EqHighCut, 12000, 0, 0.7071f } },
            // Radio / Lo-fi: telephone band 400 Hz - 3.5 kHz with a push at 1.5 kHz
            { { EqLowCut, 400, 0, 0.9f }, { EqBell, 800, -2.0f, 1.0f }, { EqBell, 1500, 5.0f, 1.2f }, { EqHighCut, 3500, 0, 0.9f } },
        };
        static const std::vector<T> styleTone[numStyles] = {
            // Pop: the "control the extremes" trick - proximity boom (<300 Hz) and the air/sibilance
            // area only come down when they jump out (dynamic), so the static boosts can stay bright:
            // a touch of 1 kHz, presence at 4.5 kHz and an air shelf, as in pop/radio vocal chains
            { { EqLowShelf, 250, 0.0f, 0.7f, true, -4.0f, -30.0f }, { EqBell, 1000, 0.8f, 0.8f }, { EqBell, 4500, 1.5f, 0.9f },
              { EqHighShelf, 9000, 2.5f, 0.7f }, { EqBell, 7000, 0.0f, 1.2f, true, -3.0f, -42.0f } },
            // R&B: warmth 150-300 Hz kept, harshness softened, silky air
            { { EqLowShelf, 200, 1.0f, 0.7f }, { EqBell, 3000, -0.8f, 1.0f }, { EqHighShelf, 11000, 2.0f, 0.7f } },
            // Hip-hop: low-end weight, less boxiness, bite, a bit of air
            { { EqLowShelf, 150, 1.0f, 0.7f }, { EqBell, 350, -1.0f, 1.0f }, { EqBell, 3500, 2.0f, 0.9f }, { EqHighShelf, 9000, 1.5f, 0.7f } },
            // Rock: mids forward (1-3 kHz) to cut through guitars, highs lifted
            { { EqBell, 1000, 1.5f, 0.8f }, { EqBell, 2500, 2.0f, 0.9f }, { EqHighShelf, 8000, 1.5f, 0.7f } },
            // Acoustic: natural body and a little openness
            { { EqBell, 200, 1.0f, 0.6f }, { EqHighShelf, 10000, 1.5f, 0.7f } },
        };
        const int pi = juce::jlimit (0, numPresets - 1, juce::roundToInt (getParam (id::preset)));
        std::vector<T> t = pi > 0 ? presetTone[pi] : styleTone[juce::jlimit (0, numStyles - 1, juce::roundToInt (getParam (id::style)))];
        for (auto& b : t) if (b.type != EqLowCut && b.type != EqHighCut) b.gain *= 1.4f;   // bolder colour
        // Character: a bit more presence / air on top
        bool hasShelf = false;
        for (auto& b : t)
        {
            if (b.type == EqHighShelf) { b.gain += c.air; hasShelf = true; }
            if (b.type == EqBell && b.freq >= 2000 && b.freq <= 6000) b.gain += c.pres;
        }
        if (! hasShelf && std::abs (c.air) > 0.3f && t.size() < (size_t) maxEqBands && pi != 8) t.push_back ({ EqHighShelf, 10000, c.air, 0.7f });
        v["te_n"] = (float) t.size();
        for (int k = 0; k < maxEqBands; ++k)
        {
            const T b = k < (int) t.size() ? t[(size_t) k] : T { EqBell, 1000.0f, 0.0f, 1.0f };
            v[eqParamId ("te", k, "type")] = (float) b.type;  v[eqParamId ("te", k, "freq")] = b.freq;
            v[eqParamId ("te", k, "gain")] = b.gain;          v[eqParamId ("te", k, "q")] = b.q;
            v[eqParamId ("te", k, "dyn")] = b.dyn ? 1.0f : 0.0f; v[eqParamId ("te", k, "range")] = b.range;
            v[eqParamId ("te", k, "thr")] = b.thr;
        }
    }

    // Mix fit tuned by listening to vocal + beat wins over the style defaults
    for (auto& [k, val] : tunedFit) v[k] = val;

    for (int m = 0; m < NumModules; ++m)
    {
        const bool edited = isModuleEdited (m);
        for (auto* d : paramsOf (m))
        {
            auto it = v.find (d->id);
            const float val = juce::jlimit (d->min, d->max, it != v.end() ? it->second : d->def);
            // a preset never touches Mix fit (that belongs to the beat, not to the vocal's sound)
            const bool force = overwriteEdited && ! (presetApplying && m == MixFit);
            if (force || ! edited)
                setParam (d->id, val);
            autoValues[d->id] = val;
        }
    }
    uiState.setProperty ("autoApplied", (int) juce::Time::getMillisecondCounter(), nullptr);
}

bool VocalizerProcessor::isModuleEdited (int module) const
{
    if (autoValues.empty()) return false;
    for (auto* d : paramsOf (module))
    {
        auto it = autoValues.find (d->id);
        if (it == autoValues.end()) continue;
        if (std::abs (getParam (d->id) - it->second) > (d->max - d->min) * 0.004f)
            return true;
    }
    return false;
}

void VocalizerProcessor::resetModuleToAuto (int module)
{
    for (auto* d : paramsOf (module))
    {
        auto it = autoValues.find (d->id);
        setParam (d->id, it != autoValues.end() ? it->second : d->def);
    }
}

// ------------------------------------------------------------------------------------------------
// Mix fit link
// ------------------------------------------------------------------------------------------------
void VocalizerProcessor::setLinkMode (bool shouldBeLink)
{
    auto& reg = link::Registry::get();
    if (shouldBeLink == linkMode.load()) return;
    if (shouldBeLink)
    {
        cancelCapture();
        if (linkName.isEmpty()) linkName = trackName.isNotEmpty() ? trackName : juce::String ("Beat ") + juce::String (instanceId);
        ownSlot = reg.claim (instanceId, linkName);
        linkMode.store (true);
        setLatencySamples (0);
    }
    else
    {
        linkMode.store (false);
        if (ownSlot >= 0) reg.release (ownSlot);
        ownSlot = -1;
        setLatencySamples (chain.latencySamples());
    }
    uiState.setProperty ("linkMode", shouldBeLink, nullptr);
}

void VocalizerProcessor::setLinkName (const juce::String& name)
{
    linkName = name.trim();
    linkNameSetByUser = linkName.isNotEmpty();
    if (linkName.isEmpty()) linkName = trackName.isNotEmpty() ? trackName : juce::String ("Beat ") + juce::String (instanceId);
    if (ownSlot >= 0) link::Registry::get().rename (ownSlot, linkName);
}

void VocalizerProcessor::updateTrackProperties (const TrackProperties& props)
{
    // may be called on any thread: hop to the message thread
    juce::MessageManager::callAsync ([safe = juce::WeakReference<VocalizerProcessor> (this), name = props.name]
    {
        if (auto* self = safe.get())
        {
            self->trackName = name;
            if (! self->linkNameSetByUser && name.isNotEmpty())
            {
                self->linkName = name;
                if (self->ownSlot >= 0) link::Registry::get().rename (self->ownSlot, name);
            }
        }
    });
}

void VocalizerProcessor::selectLinkTarget (int linkId)
{
    auto& reg = link::Registry::get();
    // tell the previous link to stop ducking
    if (const int old = targetSlot.load(); old >= 0) reg.slot (old).enabled.store (0);
    targetLinkId.store (linkId);
    targetLinkName = {};
    for (auto& info : reg.list())
        if (info.id == linkId) targetLinkName = info.name;
    targetSlot.store (reg.indexOf (linkId));
}

void VocalizerProcessor::refreshLinkTarget()
{
    auto& reg = link::Registry::get();
    int idx = reg.indexOf (targetLinkId.load());
    if (idx < 0 && targetLinkName.isNotEmpty())
    {   // e.g. after loading a project: instance ids are new, find the link by its name
        idx = reg.indexOfName (targetLinkName);
        if (idx >= 0) targetLinkId.store (reg.slot (idx).id.load());
    }
    else if (idx >= 0)
    {
        for (auto& info : reg.list())
            if (info.id == targetLinkId.load()) targetLinkName = info.name;
    }
    targetSlot.store (idx);
}

// ------------------------------------------------------------------------------------------------
// State
// ------------------------------------------------------------------------------------------------
void VocalizerProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    juce::ValueTree root ("VOCALIZER");
    root.appendChild (state, nullptr);
    root.appendChild (analysis.toTree(), nullptr);

    juce::ValueTree autoTree ("Auto");
    for (auto& [k, val] : autoValues) autoTree.setProperty (k, val, nullptr);
    root.appendChild (autoTree, nullptr);

    juce::ValueTree lk ("Link");
    lk.setProperty ("linkMode", linkMode.load(), nullptr);
    lk.setProperty ("linkName", linkName, nullptr);
    lk.setProperty ("linkNameByUser", linkNameSetByUser, nullptr);
    lk.setProperty ("target", targetLinkName, nullptr);
    root.appendChild (lk, nullptr);

    juce::ValueTree chainTree ("Chain");
    {
        juce::StringArray ord;
        for (int it : order) ord.add (juce::String (it));
        chainTree.setProperty ("order", ord.joinIntoString (","), nullptr);
        juce::StringArray types;
        for (int k = 0; k < numSlots; ++k) types.add (juce::String (slotTypes[(size_t) k].load()));
        chainTree.setProperty ("types", types.joinIntoString (","), nullptr);
    }
    root.appendChild (chainTree, nullptr);

    juce::ValueTree fitTree ("FitTune");
    for (auto& [k, val] : tunedFit) fitTree.setProperty (k, val, nullptr);
    root.appendChild (fitTree, nullptr);

    juce::ValueTree ui ("UI");
    for (auto key : { "lang", "advanced", "skipped", "selected", "units" })
        ui.setProperty (key, uiState.getProperty (key), nullptr);
    root.appendChild (ui, nullptr);

    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, dest);
}

void VocalizerProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;
    auto root = juce::ValueTree::fromXml (*xml);
    if (! root.hasType ("VOCALIZER")) return;

    // extra effects first: the parameter texts depend on the slot types
    {
        auto chainTree = root.getChildWithName ("Chain");
        juce::StringArray types, ord;
        types.addTokens (chainTree.getProperty ("types", "").toString(), ",", "");
        for (int k = 0; k < numSlots; ++k)
            slotTypes[(size_t) k].store (juce::jlimit (0, NumFxTypes - 1, k < types.size() ? types[k].getIntValue() : 0));
        ord.addTokens (chainTree.getProperty ("order", "").toString(), ",", "");
        std::vector<int> o;
        bool seen[slotItemBase + numSlots] {};
        for (auto& t : ord)
        {
            const int it = t.getIntValue();
            const bool core = (it >= Input && it <= Stereo) || it == Tone;
            const bool slot = it >= slotItemBase && it < slotItemBase + numSlots && slotTypes[(size_t) (it - slotItemBase)].load() != FxNone;
            if ((core || slot) && ! seen[it] && (int) o.size() < maxOrder) { o.push_back (it); seen[it] = true; }
        }
        // anything missing (old projects): core modules in the default order, then extra slots
        int def[maxOrder]; int cnt = 0;
        dsp::defaultOrder (def, cnt);
        // the Tone EQ (new in 1.7) goes right before the first delay / reverb
        if (! seen[Tone] && ! o.empty())
        {
            // 1.7 also moved Stereo to the end (right before Mix fit) - only if it sat where 1.6 put it
            auto st = std::find (o.begin(), o.end(), (int) Stereo);
            if (st != o.end() && st + 1 != o.end() && (*(st + 1) == Delay || *(st + 1) == Reverb)) { o.erase (st); o.push_back (Stereo); }
            auto pos = std::find_if (o.begin(), o.end(), [] (int it) { return it == Delay || it == Reverb; });
            o.insert (pos, Tone); seen[Tone] = true;
        }
        for (int i = 0; i < cnt; ++i)
            if (! seen[def[i]]) { o.push_back (def[i]); seen[def[i]] = true; }
        for (int k = 0; k < numSlots; ++k)
            if (slotTypes[(size_t) k].load() != FxNone && ! seen[slotItemBase + k]) o.push_back (slotItemBase + k);
        order = o;
        publishOrder();
    }

    tunedFit.clear();
    if (auto fitTree = root.getChildWithName ("FitTune"); fitTree.isValid())
        for (int i = 0; i < fitTree.getNumProperties(); ++i)
        {
            const auto k = fitTree.getPropertyName (i);
            if (findDef (k.toString()) != nullptr) tunedFit[k.toString()] = (float) fitTree.getProperty (k);
        }
    fitTuneAutoStarted = ! tunedFit.empty();
    fitTuneState = tunedFit.empty() ? FitTune::Idle : FitTune::Done;

    ignoreAutoChanges = true;
    if (auto params = root.getChildWithName (apvts.state.getType()); params.isValid())
        apvts.replaceState (params);
    ignoreAutoChanges = false;
    autoParamChanged.store (false);

    analysis = AnalysisResult::fromTree (root.getChildWithName ("Analysis"));
    autoValues.clear();
    auto autoTree = root.getChildWithName ("Auto");
    for (int i = 0; i < autoTree.getNumProperties(); ++i)
    {
        auto name = autoTree.getPropertyName (i);
        autoValues[name.toString()] = (float) autoTree.getProperty (name);
    }
    auto ui = root.getChildWithName ("UI");
    for (auto key : { "lang", "advanced", "skipped", "selected", "units" })
        if (ui.hasProperty (key)) uiState.setProperty (key, ui.getProperty (key), nullptr);
    if (auto lk = root.getChildWithName ("Link"); lk.isValid())
    {
        linkNameSetByUser = lk.getProperty ("linkNameByUser", false);
        linkName = lk.getProperty ("linkName", "").toString();
        targetLinkName = lk.getProperty ("target", "").toString();
        targetLinkId.store (0);
        setLinkMode ((bool) lk.getProperty ("linkMode", false));
        if (ownSlot >= 0) link::Registry::get().rename (ownSlot, linkName);
        refreshLinkTarget();
    }
    uiState.setProperty ("autoApplied", (int) juce::Time::getMillisecondCounter(), nullptr);
}

// ------------------------------------------------------------------------------------------------
// Mix fit auto-tune
// ------------------------------------------------------------------------------------------------
void VocalizerProcessor::startFitTune()
{
    tuneFrames.clear();
    fitTuneState = FitTune::Listening;
    uiState.setProperty ("fitTune", (int) juce::Time::getMillisecondCounter(), nullptr);
}

void VocalizerProcessor::fitTuneTick()
{
    if (linkMode.load()) return;
    // first time a beat is linked and nothing was tuned yet: do it by itself
    if (fitTuneState == FitTune::Idle && ! fitTuneAutoStarted && tunedFit.empty() && targetSlot.load() >= 0)
    {
        fitTuneAutoStarted = true;
        startFitTune();
    }
    if (fitTuneState != FitTune::Listening) return;
    const int t = targetSlot.load();
    if (t < 0 || getParam ("mf_on") < 0.5f) return;
    auto& sl = link::Registry::get().slot (t);
    const bool beatAlive = juce::Time::getMillisecondCounterHiRes() - sl.linkStamp.load() < 400.0;
    float beatTop = -200.0f;
    for (auto& b : sl.beatBandDb) beatTop = std::max (beatTop, b.load());
    if (! beatAlive || ! chain.fitActive.load() || beatTop < -70.0f) return;   // wait until both play

    TuneFrame f {};
    for (int b = 0; b < link::numBands; ++b)
    {
        f.vocal[b] = chain.fitBandDb[(size_t) b].load();
        f.beat[b] = sl.beatBandDb[(size_t) b].load();
    }
    tuneFrames.push_back (f);
    if ((int) tuneFrames.size() % 5 == 0) uiState.setProperty ("fitTune", (int) juce::Time::getMillisecondCounter(), nullptr);
    if ((int) tuneFrames.size() >= tuneFramesNeeded) finishFitTune();
}

void VocalizerProcessor::finishFitTune()
{
    auto median = [this] (int band, bool beat)
    {
        std::vector<float> x;
        for (auto& f : tuneFrames) x.push_back (beat ? f.beat[band] : f.vocal[band]);
        std::nth_element (x.begin(), x.begin() + (long) x.size() / 2, x.end());
        return x[x.size() / 2];
    };
    float voc[link::numBands], bt[link::numBands], vTop = -200.0f;
    for (int b = 0; b < link::numBands; ++b) { voc[b] = median (b, false); bt[b] = median (b, true); vTop = std::max (vTop, voc[b]); }

    // Analysis grid: a band clashes where the vocal really lives and the beat covers it (never
    // bass / sub). Neighbouring analysis bands with the same verdict become one Mix fit band.
    std::map<juce::String, float> r;
    bool clash[link::numBands];
    float mask[link::numBands];
    int clashCount = 0;
    for (int b = 0; b < link::numBands; ++b)
    {
        clash[b] = link::bandCentres[b] >= 150.0f && voc[b] > vTop - 22.0f && bt[b] - voc[b] > -10.0f;
        mask[b] = juce::jlimit (0.0f, 20.0f, bt[b] - voc[b]);
        clashCount += clash[b] ? 1 : 0;
    }
    if (clashCount == 0)   // nothing clashes clearly: the vocal's core range
        for (int b = 0; b < link::numBands; ++b) clash[b] = link::bandCentres[b] >= 300.0f && link::bandCentres[b] <= 5000.0f;
    // a single non-clashing analysis band between two clashing ones joins them (fewer, wider bands)
    for (int b = 1; b + 1 < link::numBands; ++b)
        if (! clash[b] && clash[b - 1] && clash[b + 1] && link::bandCentres[b] >= 150.0f) clash[b] = true;

    struct Group { int first, last; bool on; };
    std::vector<Group> groups;
    for (int b = 0; b < link::numBands; ++b)
        if (groups.empty() || groups.back().on != clash[b]) groups.push_back ({ b, b, clash[b] });
        else groups.back().last = b;
    while ((int) groups.size() > link::maxFit)   // merge the last two
    {
        groups[groups.size() - 2].last = groups.back().last;
        groups.pop_back();
    }
    float maskSum = 0; int maskN = 0;
    for (size_t g = 0; g < groups.size(); ++g)
    {
        const auto& gr = groups[g];
        float m = 0; int cnt = 0;
        for (int b = gr.first; b <= gr.last; ++b) { m += mask[b]; ++cnt; }
        m /= (float) std::max (1, cnt);
        if (gr.on) { maskSum += m; ++maskN; }
        r[fitBandParamId ((int) g)] = gr.on ? 1.0f : 0.0f;
        // more masking -> a bit more limit, but gently (never more than 4 dB by itself)
        r[fitLimitParamId ((int) g)] = gr.on ? juce::jlimit (1.5f, 4.0f, 1.5f + 0.15f * m) : 3.0f;
        if (g + 1 < groups.size())
            r[fitXoverParamId ((int) g)] = std::sqrt (link::bandCentres[gr.last] * link::bandCentres[groups[g + 1].first]);
    }
    r["mf_n"] = (float) groups.size();
    const float masking = maskN > 0 ? maskSum / (float) maskN : 6.0f;

    // more masking -> a bit more range and ratio, but gently (never more than 4 dB by itself)
    r["mf_ratio"] = juce::jlimit (1.5f, 3.0f, 1.5f + masking / 10.0f);
    r["mf_thr"] = -4.0f;
    r["mf_atk"] = 80.0f;
    // release follows the tempo: about half a beat, so the beat is back before the next hit
    const double bpm = juce::jlimit (60.0, 200.0, lastBpm.load());
    r["mf_rel"] = (float) juce::jlimit (180.0, 700.0, 0.5 * 60000.0 / bpm);

    // unused bands keep sensible values
    for (int k = (int) groups.size(); k < link::maxFit; ++k) { r[fitBandParamId (k)] = 1.0f; r[fitLimitParamId (k)] = 3.0f; }
    tunedFit = r;
    for (auto& [k, val] : r)
    {
        setParam (k, val);
        autoValues[k] = val;
    }
    tuneFrames.clear();
    fitTuneState = FitTune::Done;
    uiState.setProperty ("fitTune", (int) juce::Time::getMillisecondCounter(), nullptr);
}

// ------------------------------------------------------------------------------------------------
// Parametric EQ bands (message thread)
// ------------------------------------------------------------------------------------------------
static const char* eqFields[] = { "type", "freq", "gain", "q", "dyn", "range", "thr" };

int VocalizerProcessor::addEqBand (const char* prefix, float freq, float gain)
{
    const int n = juce::roundToInt (getParam (eqParamId (prefix, -1, "n")));
    if (n >= maxEqBands) return -1;
    const float vals[] = { (float) EqBell, freq, gain, 1.0f, 0.0f, -6.0f, -30.0f };
    for (int f = 0; f < 7; ++f) setParam (eqParamId (prefix, n, eqFields[f]), vals[f]);
    setParam (eqParamId (prefix, -1, "n"), (float) (n + 1));
    return n;
}

void VocalizerProcessor::removeEqBand (const char* prefix, int band)
{
    const int n = juce::roundToInt (getParam (eqParamId (prefix, -1, "n")));
    if (band < 0 || band >= n) return;
    for (int k = band; k < n - 1; ++k)
        for (auto* f : eqFields) setParam (eqParamId (prefix, k, f), getParam (eqParamId (prefix, k + 1, f)));
    setParam (eqParamId (prefix, -1, "n"), (float) (n - 1));
}

// ------------------------------------------------------------------------------------------------
// Mix fit bands: add / remove / move (message thread)
// ------------------------------------------------------------------------------------------------
int VocalizerProcessor::getFitBandCount() const { return juce::jlimit (1, link::maxFit, juce::roundToInt (fitCountRaw->load())); }

float VocalizerProcessor::getFitEdge (int index) const
{
    const int n = getFitBandCount();
    if (index <= 0) return 20.0f;
    if (index >= n) return 20000.0f;
    return fitXoverRaw[index - 1]->load();
}

void VocalizerProcessor::setFitBandLayout (int count, const float* xo, const float* lim, const float* on)
{
    auto set = [this] (const juce::String& pid, float val)
    {
        if (auto* prm = apvts.getParameter (pid))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (val));
            prm->endChangeGesture();
        }
    };
    set ("mf_n", (float) count);
    for (int k = 0; k < link::maxFit; ++k)
    {
        set (fitLimitParamId (k), lim[k]);
        set (fitBandParamId (k), on[k]);
        if (k < link::maxFit - 1) set (fitXoverParamId (k), xo[k]);
    }
}

bool VocalizerProcessor::addFitBand()
{
    fitMuteMask.store (0); fitSoloMask.store (0);
    const int n = getFitBandCount();
    if (n >= link::maxFit) return false;
    float xo[link::maxFit - 1], lim[link::maxFit], on[link::maxFit];
    for (int k = 0; k < link::maxFit; ++k)
    {
        lim[k] = fitLimitRaw[k]->load(); on[k] = fitBandRaw[k]->load();
        if (k < link::maxFit - 1) xo[k] = fitXoverRaw[k]->load();
    }
    // split the widest band (in octaves) at its middle; the new half copies its settings
    int widest = 0; float best = -1;
    for (int k = 0; k < n; ++k)
    {
        const float w = std::log2 (getFitEdge (k + 1) / getFitEdge (k));
        if (w > best) { best = w; widest = k; }
    }
    const float mid = std::sqrt (getFitEdge (widest) * getFitEdge (widest + 1));
    for (int k = link::maxFit - 1; k > widest; --k) { lim[k] = lim[k - 1]; on[k] = on[k - 1]; }
    for (int k = link::maxFit - 2; k > widest; --k) xo[k] = xo[k - 1];
    xo[widest] = mid;
    setFitBandLayout (n + 1, xo, lim, on);
    return true;
}

bool VocalizerProcessor::removeFitBand (int band)
{
    fitMuteMask.store (0); fitSoloMask.store (0);
    const int n = getFitBandCount();
    if (n <= 1 || band < 0 || band >= n) return false;
    float xo[link::maxFit - 1], lim[link::maxFit], on[link::maxFit];
    for (int k = 0; k < link::maxFit; ++k)
    {
        lim[k] = fitLimitRaw[k]->load(); on[k] = fitBandRaw[k]->load();
        if (k < link::maxFit - 1) xo[k] = fitXoverRaw[k]->load();
    }
    // the neighbour takes over the removed band's range
    const int edge = band < n - 1 ? band : band - 1;    // crossover that disappears
    for (int k = band; k < link::maxFit - 1; ++k) { lim[k] = lim[k + 1]; on[k] = on[k + 1]; }
    for (int k = edge; k < link::maxFit - 2; ++k) xo[k] = xo[k + 1];
    if (n == 2) { on[0] = 1.0f; }                         // one band left = the whole beat ducks
    setFitBandLayout (n - 1, xo, lim, on);
    return true;
}

// ------------------------------------------------------------------------------------------------
// Chain order and extra effects
// ------------------------------------------------------------------------------------------------
void VocalizerProcessor::publishOrder()
{
    const int next = 1 - orderActive.load();
    auto& b = orderBufs[next];
    b.count = std::min ((int) order.size(), maxOrder);
    for (int i = 0; i < b.count; ++i) b.items[i] = order[(size_t) i];
    orderActive.store (next, std::memory_order_release);
    uiState.setProperty ("orderChanged", (int) juce::Time::getMillisecondCounter() ^ (int) order.size() << 24, nullptr);
    if (onOrderChanged) onOrderChanged();
}

float VocalizerProcessor::getSlotValue (int slot, int index) const
{
    const auto& sp = fxSpec (slotTypes[(size_t) slot].load());
    if (index < 0 || index >= (int) sp.params.size()) return 0;
    return fxToValue (sp.params[(size_t) index], slotRaw[slot][index]->load());
}

void VocalizerProcessor::setSlotValue (int slot, int index, float value)
{
    const auto& sp = fxSpec (slotTypes[(size_t) slot].load());
    if (index < 0 || index >= (int) sp.params.size()) return;
    if (auto* prm = apvts.getParameter (slotParamId (slot, index)))
        prm->setValueNotifyingHost (fxToNorm (sp.params[(size_t) index], value));
}

void VocalizerProcessor::setSlotTypeInternal (int slot, int type, bool loadDefaults)
{
    slotTypes[(size_t) slot].store (type);
    if (! loadDefaults) return;
    const auto& sp = fxSpec (type);
    for (int j = 0; j < slotParams; ++j)
        if (auto* prm = apvts.getParameter (slotParamId (slot, j)))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (j < (int) sp.params.size() ? fxToNorm (sp.params[(size_t) j], sp.params[(size_t) j].def) : 0.0f);
            prm->endChangeGesture();
        }
    if (auto* on = apvts.getParameter (slotOnId (slot)))
    {
        on->beginChangeGesture(); on->setValueNotifyingHost (1.0f); on->endChangeGesture();
    }
}

int VocalizerProcessor::addEffect (int type, int insertAt)
{
    if (type <= FxNone || type >= NumFxTypes || (int) order.size() >= maxOrder) return -1;
    for (int k = 0; k < numSlots; ++k)
        if (slotTypes[(size_t) k].load() == FxNone)
        {
            setSlotTypeInternal (k, type, true);
            const int item = slotItemBase + k;
            // "at the end" = before Stereo when Stereo closes the chain (it stays right before Mix fit)
            if (insertAt < 0 || insertAt > (int) order.size())
                insertAt = (! order.empty() && order.back() == Stereo) ? (int) order.size() - 1 : (int) order.size();
            if (insertAt == (int) order.size()) order.push_back (item);
            else order.insert (order.begin() + insertAt, item);
            publishOrder();
            return item;
        }
    return -1;
}

int VocalizerProcessor::duplicateItem (int item)
{
    const auto pos = std::find (order.begin(), order.end(), item);
    if (pos == order.end()) return -1;
    const int at = (int) (pos - order.begin()) + 1;

    if (item >= slotItemBase)
    {
        const int src = item - slotItemBase;
        const int type = slotTypes[(size_t) src].load();
        const int made = addEffect (type, at);
        if (made < 0) return -1;
        const int dst = made - slotItemBase;
        for (int j = 0; j < slotParams; ++j)
            if (auto* prm = apvts.getParameter (slotParamId (dst, j)))
                prm->setValueNotifyingHost (slotRaw[src][j]->load());
        if (auto* on = apvts.getParameter (slotOnId (dst))) on->setValueNotifyingHost (slotOnRaw[src]->load());
        return made;
    }

    // core module -> an extra effect of the same kind with the same sound
    auto g = [this] (const char* pid) { return getParam (pid); };
    int type = FxNone;
    std::vector<std::pair<int, float>> vals;
    switch (item)
    {
        case EQ:
        case Tone:
        {
            // the parametric EQ -> an extra EQ: low cut, the first two bells, the high shelf, high cut
            type = FxEQ;
            const char* pre = item == EQ ? "eq" : "te";
            const int nb = juce::roundToInt (g (eqParamId (pre, -1, "n").toRawUTF8()));
            int bell = 0;
            vals = { { 0, 20.0f }, { 10, 20000.0f }, { 11, g (eqParamId (pre, -1, "mix").toRawUTF8()) } };
            for (int k = 0; k < nb; ++k)
            {
                auto f = [&] (const char* field) { return g (eqParamId (pre, k, field).toRawUTF8()); };
                const int t = juce::roundToInt (f ("type"));
                if (t == EqLowCut) vals.push_back ({ 0, f ("freq") });
                else if (t == EqHighCut) vals.push_back ({ 10, f ("freq") });
                else if (t == EqHighShelf) { vals.push_back ({ 7, f ("freq") }); vals.push_back ({ 8, f ("gain") }); vals.push_back ({ 9, f ("q") }); }
                else if (bell < 2) { const int o = bell++ * 3; vals.push_back ({ 1 + o, f ("freq") }); vals.push_back ({ 2 + o, f ("gain") }); vals.push_back ({ 3 + o, f ("q") }); }
            }
            break;
        }
        case Input:
            type = FxGate;
            vals = { { 0, g ("in_gate") }, { 1, 30.0f }, { 3, g ("in_gate_rel") }, { 4, g ("in_gain") } };
            break;
        case Comp:
        {
            type = FxComp;
            const float a = g ("cp_amount"), sp = g ("cp_speed");
            vals = { { 0, -10.0f - a * 22.0f }, { 1, 1.5f + a * 4.5f }, { 2, juce::jmap (sp, 25.0f, 2.0f) }, { 3, juce::jmap (sp, 300.0f, 50.0f) },
                     { 4, 6.0f }, { 5, 0.5f * std::max (0.0f, -10.0f + 10.0f + a * 22.0f) * (1.0f - 1.0f / (1.5f + a * 4.5f)) + g ("cp_makeup") } };
            break;
        }
        case DeEss:  type = FxDeEss;  vals = { { 0, g ("ds_amount") }, { 1, g ("ds_freq") }, { 2, 2.0f + g ("ds_amount") * 12.0f } }; break;
        case Sat:    type = FxSat;    vals = { { 0, g ("st_drive") }, { 1, g ("st_type") }, { 2, g ("st_mix") }, { 3, g ("st_tone") } }; break;
        case Delay:  type = FxDelay;  vals = { { 0, g ("dl_mix") }, { 1, g ("dl_time") }, { 2, g ("dl_fb") }, { 3, g ("dl_tone") }, { 4, g ("dl_duck") } }; break;
        case Reverb: type = FxReverb; vals = { { 0, g ("rv_mix") }, { 1, g ("rv_size") }, { 2, g ("rv_damp") }, { 3, g ("rv_predelay") },
                                               { 4, g ("rv_lowcut") }, { 5, g ("rv_highcut") } }; break;
        default: return -1;   // Stereo / Mix fit have no extra version
    }
    const int made = addEffect (type, at);
    if (made < 0) return -1;
    for (auto& [j, v] : vals) setSlotValue (made - slotItemBase, j, v);
    return made;
}

void VocalizerProcessor::removeEffect (int item)
{
    if (item < slotItemBase || item >= slotItemBase + numSlots) return;
    order.erase (std::remove (order.begin(), order.end(), item), order.end());
    publishOrder();
    slotTypes[(size_t) (item - slotItemBase)].store (FxNone);
    if ((int) uiState.getProperty ("selected", (int) EQ) == item) uiState.setProperty ("selected", (int) EQ, nullptr);
}

void VocalizerProcessor::moveItem (int fromIndex, int toIndex)
{
    const int n = (int) order.size();
    if (fromIndex < 0 || fromIndex >= n) return;
    toIndex = juce::jlimit (0, n - 1, toIndex);
    if (fromIndex == toIndex) return;
    const int it = order[(size_t) fromIndex];
    order.erase (order.begin() + fromIndex);
    order.insert (order.begin() + toIndex, it);
    publishOrder();
}

void VocalizerProcessor::resetEffect (int item)
{
    if (item >= slotItemBase && item < slotItemBase + numSlots)
        setSlotTypeInternal (item - slotItemBase, slotTypes[(size_t) (item - slotItemBase)].load(), true);
}

juce::AudioProcessorEditor* VocalizerProcessor::createEditor() { return new VocalizerEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalizerProcessor(); }

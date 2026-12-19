#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace nv;

namespace
{
struct Binding { const char* id; float dsp::Settings::* field; };
const Binding bindings[] = {
    { "in_gain", &dsp::Settings::inGain },     { "in_gate", &dsp::Settings::gate },        { "in_gate_rel", &dsp::Settings::gateRel },
    { "eq_mix", &dsp::Settings::eqMix },       { "eq_lowcut", &dsp::Settings::lowCut },   { "eq_pres", &dsp::Settings::pres },        { "eq_air", &dsp::Settings::air },
    { "eq_mud", &dsp::Settings::mud },         { "eq_mud_freq", &dsp::Settings::mudFreq }, { "eq_pres_freq", &dsp::Settings::presFreq },
    { "eq_air_freq", &dsp::Settings::airFreq }, { "eq_lowcut_q", &dsp::Settings::lowCutQ }, { "eq_mud_q", &dsp::Settings::mudQ },
    { "eq_pres_q", &dsp::Settings::presQ },    { "eq_air_q", &dsp::Settings::airQ },
    { "rv_lowcut_q", &dsp::Settings::rvLowcutQ }, { "rv_mid_q", &dsp::Settings::rvMidQ }, { "rv_highcut_q", &dsp::Settings::rvHighcutQ },
    { "ds_amount", &dsp::Settings::dsAmount }, { "ds_freq", &dsp::Settings::dsFreq },
    { "cp_amount", &dsp::Settings::cpAmount }, { "cp_speed", &dsp::Settings::cpSpeed },   { "cp_makeup", &dsp::Settings::cpMakeup },
    { "st_drive", &dsp::Settings::stDrive },   { "st_mix", &dsp::Settings::stMix },        { "st_tone", &dsp::Settings::stTone },    { "st_type", &dsp::Settings::stType },
    { "dl_mix", &dsp::Settings::dlMix },       { "dl_time", &dsp::Settings::dlTime },      { "dl_fb", &dsp::Settings::dlFb },
    { "dl_duck", &dsp::Settings::dlDuck },     { "dl_tone", &dsp::Settings::dlTone },
    { "rv_mix", &dsp::Settings::rvMix },       { "rv_size", &dsp::Settings::rvSize },      { "rv_predelay", &dsp::Settings::rvPredelay },
    { "rv_damp", &dsp::Settings::rvDamp },     { "rv_lowcut", &dsp::Settings::rvLowcut }, { "rv_highcut", &dsp::Settings::rvHighcut },
    { "rv_mid", &dsp::Settings::rvMid },       { "rv_mid_freq", &dsp::Settings::rvMidFreq },
    { "mf_depth", &dsp::Settings::mfDepth },   { "mf_speed", &dsp::Settings::mfSpeed },   { "mf_mode", &dsp::Settings::mfMode },
    { "mf_lo", &dsp::Settings::mfLo },         { "mf_hi", &dsp::Settings::mfHi },         { "mf_sens", &dsp::Settings::mfSens },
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
    pOut = apvts.getRawParameterValue (id::outGain);

    apvts.addParameterListener (id::autoAmount, this);
    apvts.addParameterListener (id::character, this);
    apvts.addParameterListener (id::style, this);

    uiState.setProperty ("lang", 0, nullptr);
    uiState.setProperty ("advanced", false, nullptr);
    uiState.setProperty ("help", false, nullptr);
    uiState.setProperty ("selected", (int) EQ, nullptr);
    uiState.setProperty ("skipped", false, nullptr);
    uiState.setProperty ("units", 0, nullptr);
}

VocalizerProcessor::~VocalizerProcessor()
{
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
            in.mode = sl.mode.load();
            for (int b = 0; b < link::numBands; ++b) in.vocalBandDb[b] = sl.vocalBandDb[(size_t) b].load();
            in.vocalLevelDb = sl.vocalLevelDb.load();
            in.depth = sl.depth.load(); in.speed = sl.speed.load();
            in.lo = sl.lo.load(); in.hi = sl.hi.load(); in.sens = sl.sens.load();
        }
        fitProc.process (buffer, in);
        if (idx >= 0)
        {
            auto& sl = link::Registry::get().slot (idx);
            for (int b = 0; b < link::numBands; ++b)
            {
                sl.reductionDb[(size_t) b].store (fitProc.reductionDb[b]);
                sl.beatBandDb[(size_t) b].store (fitProc.beatBandDb[b]);
            }
            sl.broadbandDb.store (fitProc.broadbandDb);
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
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                settings.bpm = *bpm;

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
                for (int b = 0; b < link::numBands; ++b) sl.vocalBandDb[(size_t) b].store (chain.fitBandDb[(size_t) b].load());
                sl.vocalLevelDb.store (chain.fitLevelDb.load());
                sl.mode.store (settings.mfMode > 0.5f ? 1 : 0);
                sl.depth.store (settings.mfDepth); sl.speed.store (settings.mfSpeed);
                sl.lo.store (settings.mfLo); sl.hi.store (settings.mfHi); sl.sens.store (settings.mfSens);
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

    if (autoParamChanged.exchange (false))
        applyAuto (false);
}

void VocalizerProcessor::parameterChanged (const juce::String&, float)
{
    if (ignoreAutoChanges) return;
    autoParamChanged.store (true);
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
        // Pop: bright, dense, upfront, polished space
        { 2.0f, -3.0f, -14.0f, 3500, 0.65f, 0.60f,  0.10f, 0, 0.22f, 0.50f, 1, 0.10f, 0.25f, 0.12f, 0.45f, 300, 9000, 1.15f, 0.15f, 4.0f },
        // R&B: smooth, warm, wide, longer space
        { 2.5f, -3.5f, -14.5f, 3000, 0.60f, 0.45f,  0.05f, 0, 0.20f, 0.50f, 0, 0.12f, 0.30f, 0.16f, 0.60f, 250, 8000, 1.20f, 0.20f, 4.0f },
        // Hip-hop: dry, punchy, forward, gritty
        { 2.0f, -2.5f, -16.0f, 3500, 0.75f, 0.80f,  0.10f, 1, 0.18f, 0.35f, 2, 0.06f, 0.20f, 0.06f, 0.30f, 400, 7000, 1.05f, 0.08f, 5.0f },
        // Rock: mid-forward, driven, controlled
        { 2.5f, -2.0f, -17.0f, 2800, 0.70f, 0.65f,  0.00f, 1, 0.30f, 0.45f, 1, 0.08f, 0.25f, 0.10f, 0.50f, 300, 7500, 1.10f, 0.12f, 4.0f },
        // Acoustic: natural, open, gentle
        { 3.5f, -4.5f, -16.0f, 3200, 0.40f, 0.35f, -0.05f, 0, 0.10f, 0.40f, 0, 0.07f, 0.20f, 0.14f, 0.55f, 200, 9000, 1.05f, 0.05f, 3.0f },
    };
    const auto& st = styles[juce::jlimit (0, numStyles - 1, juce::roundToInt (getParam (id::style)))];

    // EQ: correct the measured balance towards the style's target
    const float mudCut  = juce::jlimit (-6.0f, 0.0f, -0.7f * (r.relMud - st.mudT));
    const float presAdj = juce::jlimit (-2.0f, 6.0f, -0.6f * (r.relPres - st.presT));
    const float airAdj  = r.hasAir ? juce::jlimit (0.0f, 7.0f, -0.5f * (r.relAir - st.airT)) : 0.0f;
    const float compAmt = juce::jlimit (0.2f, 0.9f, st.comp + (r.valid ? (r.dynRangeDb - 14.0f) / 30.0f : 0.0f));
    const float fx = 0.4f + 0.6f * a;          // how much of the style's effects

    std::map<juce::String, float> v = {
        { "in_gain", r.valid ? r.inGain : 0.0f }, { "in_gate", r.valid ? r.gate : -80.0f }, { "in_gate_rel", 80.0f },
        { "eq_mix", 1.0f }, { "eq_lowcut", lerp (80.0f, r.lowCut) }, { "eq_mud", a * mudCut }, { "eq_mud_freq", r.mudFreq },
        { "eq_pres", a * presAdj + c.pres }, { "eq_pres_freq", st.presFreq }, { "eq_air", a * airAdj + c.air },
        { "ds_amount", lerp (0.3f, r.dsAmount + st.deess) }, { "ds_freq", r.dsFreq },
        { "cp_amount", lerp (0.3f, compAmt) }, { "cp_speed", st.speed }, { "cp_makeup", 0.0f },
        { "st_type", st.satType }, { "st_drive", st.drive * fx + c.drive }, { "st_mix", st.satMix }, { "st_tone", c.tone },
        { "dl_mix", st.dlMix * fx + c.dl }, { "dl_time", st.dlTime }, { "dl_fb", st.dlFb }, { "dl_duck", 6.0f }, { "dl_tone", 4000.0f },
        { "rv_mix", st.rvMix * fx + c.rv }, { "rv_size", st.rvSize }, { "rv_predelay", 25.0f }, { "rv_damp", 0.5f },
        { "rv_lowcut", st.rvLow }, { "rv_highcut", st.rvHigh }, { "rv_mid", 0.0f }, { "rv_mid_freq", 1000.0f },
        { "sw_width", 1.0f + (st.width - 1.0f) * a + c.width }, { "sw_double", st.dbl * a }, { "sw_mono", 120.0f },
        { "mf_depth", st.fitDepth }, { "mf_speed", 0.5f }, { "mf_mode", 1.0f }, { "mf_lo", 300.0f }, { "mf_hi", 5000.0f }, { "mf_sens", 0.5f },
    };

    for (int m = 0; m < NumModules; ++m)
    {
        const bool edited = isModuleEdited (m);
        for (auto* d : paramsOf (m))
        {
            auto it = v.find (d->id);
            const float val = juce::jlimit (d->min, d->max, it != v.end() ? it->second : d->def);
            if (overwriteEdited || ! edited)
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
            const bool core = it >= Input && it <= Stereo;
            const bool slot = it >= slotItemBase && it < slotItemBase + numSlots && slotTypes[(size_t) (it - slotItemBase)].load() != FxNone;
            if ((core || slot) && ! seen[it] && (int) o.size() < maxOrder) { o.push_back (it); seen[it] = true; }
        }
        // anything missing (old projects): core modules in the default order, then extra slots
        int def[maxOrder]; int cnt = 0;
        dsp::defaultOrder (def, cnt);
        for (int i = 0; i < cnt; ++i)
            if (! seen[def[i]]) { o.push_back (def[i]); seen[def[i]] = true; }
        for (int k = 0; k < numSlots; ++k)
            if (slotTypes[(size_t) k].load() != FxNone && ! seen[slotItemBase + k]) o.push_back (slotItemBase + k);
        order = o;
        publishOrder();
    }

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
            if (insertAt < 0 || insertAt > (int) order.size()) order.push_back (item);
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
            type = FxEQ;
            vals = { { 0, g ("eq_lowcut") }, { 1, g ("eq_mud_freq") }, { 2, g ("eq_mud") }, { 3, g ("eq_mud_q") },
                     { 4, g ("eq_pres_freq") }, { 5, g ("eq_pres") }, { 6, g ("eq_pres_q") },
                     { 7, g ("eq_air_freq") }, { 8, g ("eq_air") }, { 9, g ("eq_air_q") }, { 11, g ("eq_mix") } };
            break;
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

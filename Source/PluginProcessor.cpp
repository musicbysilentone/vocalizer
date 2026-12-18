#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace nv;

namespace
{
struct Binding { const char* id; float dsp::Settings::* field; };
const Binding bindings[] = {
    { "in_gain", &dsp::Settings::inGain },     { "in_gate", &dsp::Settings::gate },        { "in_gate_rel", &dsp::Settings::gateRel },
    { "eq_lowcut", &dsp::Settings::lowCut },   { "eq_pres", &dsp::Settings::pres },        { "eq_air", &dsp::Settings::air },
    { "eq_mud", &dsp::Settings::mud },         { "eq_mud_freq", &dsp::Settings::mudFreq }, { "eq_pres_freq", &dsp::Settings::presFreq },
    { "ds_amount", &dsp::Settings::dsAmount }, { "ds_freq", &dsp::Settings::dsFreq },
    { "cp_amount", &dsp::Settings::cpAmount }, { "cp_speed", &dsp::Settings::cpSpeed },   { "cp_makeup", &dsp::Settings::cpMakeup },
    { "st_drive", &dsp::Settings::stDrive },   { "st_mix", &dsp::Settings::stMix },        { "st_tone", &dsp::Settings::stTone },
    { "dl_mix", &dsp::Settings::dlMix },       { "dl_time", &dsp::Settings::dlTime },      { "dl_fb", &dsp::Settings::dlFb },
    { "dl_duck", &dsp::Settings::dlDuck },     { "dl_tone", &dsp::Settings::dlTone },
    { "rv_mix", &dsp::Settings::rvMix },       { "rv_size", &dsp::Settings::rvSize },      { "rv_predelay", &dsp::Settings::rvPredelay },
    { "rv_damp", &dsp::Settings::rvDamp },
    { "sw_width", &dsp::Settings::swWidth },   { "sw_double", &dsp::Settings::swDouble },  { "sw_mono", &dsp::Settings::swMono },
};
constexpr int numBindings = (int) (sizeof (bindings) / sizeof (bindings[0]));
}

VocalizerProcessor::VocalizerProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Params", createLayout())
{
    jassert (numBindings <= 64);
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

    uiState.setProperty ("lang", 0, nullptr);
    uiState.setProperty ("advanced", false, nullptr);
    uiState.setProperty ("help", false, nullptr);
    uiState.setProperty ("selected", (int) EQ, nullptr);
    uiState.setProperty ("skipped", false, nullptr);
    uiState.setProperty ("units", 0, nullptr);
}

VocalizerProcessor::~VocalizerProcessor()
{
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
    setLatencySamples (chain.latencySamples());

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
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                settings.bpm = *bpm;

    chain.process (buffer, settings);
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

    std::map<juce::String, float> v = {
        { "in_gain", r.valid ? r.inGain : 0.0f }, { "in_gate", r.valid ? r.gate : -80.0f }, { "in_gate_rel", 80.0f },
        { "eq_lowcut", lerp (80.0f, r.lowCut) }, { "eq_mud", a * r.mud }, { "eq_mud_freq", r.mudFreq },
        { "eq_pres", a * r.pres + c.pres }, { "eq_pres_freq", r.presFreq }, { "eq_air", a * r.air + c.air },
        { "ds_amount", lerp (0.3f, r.dsAmount) }, { "ds_freq", r.dsFreq },
        { "cp_amount", lerp (0.3f, r.cpAmount) }, { "cp_speed", 0.5f }, { "cp_makeup", 0.0f },
        { "st_drive", 0.08f + 0.17f * a + c.drive }, { "st_mix", 0.5f }, { "st_tone", c.tone },
        { "dl_mix", 0.04f + 0.08f * a + c.dl }, { "dl_time", 1.0f }, { "dl_fb", 0.25f }, { "dl_duck", 6.0f }, { "dl_tone", 4000.0f },
        { "rv_mix", 0.05f + 0.1f * a + c.rv }, { "rv_size", 0.45f }, { "rv_predelay", 25.0f }, { "rv_damp", 0.5f },
        { "sw_width", 1.0f + 0.15f * a + c.width }, { "sw_double", 0.15f * a }, { "sw_mono", 120.0f },
    };

    for (int m = 0; m < NumModules; ++m)
    {
        const bool edited = isModuleEdited (m);
        for (auto* d : paramsOf (m))
        {
            const float val = juce::jlimit (d->min, d->max, v[d->id]);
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
    uiState.setProperty ("autoApplied", (int) juce::Time::getMillisecondCounter(), nullptr);
}

juce::AudioProcessorEditor* VocalizerProcessor::createEditor() { return new VocalizerEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalizerProcessor(); }

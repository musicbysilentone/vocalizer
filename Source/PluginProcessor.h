#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "DSP.h"
#include "Analyzer.h"

class VocalizerProcessor : public juce::AudioProcessor,
                         private juce::AudioProcessorValueTreeState::Listener,
                         private juce::AsyncUpdater
{
public:
    VocalizerProcessor();
    ~VocalizerProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VOCALIZER"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void updateTrackProperties (const TrackProperties& properties) override;

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter (nv::id::bypass); }

    // type of every extra effect slot (declared before apvts: the parameter texts read it)
    std::array<std::atomic<int>, nv::numSlots> slotTypes {};
    juce::AudioProcessorValueTreeState apvts;

    // ---------- chain order and extra effects (message thread) ----------
    const std::vector<int>& getOrder() const { return order; }
    int getSlotType (int slot) const { return slotTypes[(size_t) slot].load(); }
    int addEffect (int type, int insertAt = -1);          // returns the item id, or -1 when all slots are used
    int duplicateItem (int item);                         // copies a core module or an extra effect, placed right after it
    void removeEffect (int item);
    void moveItem (int fromIndex, int toIndex);           // positions in getOrder()
    void resetEffect (int item);
    float getSlotValue (int slot, int index) const;       // real units
    void setSlotValue (int slot, int index, float value); // real units
    std::function<void()> onOrderChanged;                 // editor hook

    // ---------- analysis (call from the message thread) ----------
    enum class CaptureState { Idle, Capturing, Analysing };
    static constexpr double captureSeconds = 30.0;
    void startCapture();
    void stopAndAnalyse();
    void cancelCapture();
    CaptureState getCaptureState() const { return (CaptureState) captureState.load(); }
    double getCapturedSeconds() const { return capturePos.load() / juce::jmax (1.0, captureRate); }
    // Peak per slice of the captured audio, for drawing the waveform.
    void getWaveform (std::vector<float>& peaks, int numSlices) const;
    const nv::AnalysisResult& getAnalysis() const { return analysis; }

    // ---------- auto settings ----------
    bool isModuleEdited (int module) const;
    void resetModuleToAuto (int module);
    void applyAuto (bool overwriteEdited);

    // ---------- UI state (message thread) ----------
    juce::ValueTree uiState { "UI" };   // lang, advanced, help, selected, skipped
    nv::Lang getLang() const { return (int) uiState.getProperty ("lang", 0) == 1 ? nv::Lang::CZ : nv::Lang::EN; }
    bool needsAnalysisPage() const { return ! analysis.valid && ! (bool) uiState.getProperty ("skipped", false); }

    // ---------- Mix fit link (message thread) ----------
    bool isLinkMode() const { return linkMode.load(); }
    void setLinkMode (bool shouldBeLink);
    juce::String getLinkName() const { return linkName; }
    void setLinkName (const juce::String& name);       // user-chosen name of this Link (beat) instance
    std::vector<nv::link::Info> availableLinks() const { return nv::link::Registry::get().list(); }
    void selectLinkTarget (int linkId);                  // vocal side: which beat track to make room in (0 = none)
    int getLinkTargetId() const { return targetLinkId.load(); }
    juce::String getLinkTargetName() const { return targetLinkName; }
    void refreshLinkTarget();                            // re-resolve the target slot (call periodically)
    int getLinkTargetSlot() const { return targetSlot.load(); }

    // ---------- Mix fit auto-tune: listens to vocal + beat, then sets the ducking ----------
    enum class FitTune { Idle, Listening, Done };
    void startFitTune();
    FitTune getFitTuneState() const { return fitTuneState; }
    float getFitTuneProgress() const { return (float) tuneFrames.size() / (float) tuneFramesNeeded; }
    bool isFitTuned() const { return ! tunedFit.empty(); }

    // ---------- Mix fit bands (1..8, edges at the crossovers) ----------
    int getFitBandCount() const;
    float getFitEdge (int index) const;          // 0 = 20 Hz, count = 20 kHz, between: crossovers
    bool addFitBand();                           // splits the widest band
    bool removeFitBand (int band);               // the neighbour takes over its range
    // ---------- parametric EQs ("eq" corrective, "te" Tone): add / remove bands ----------
    int addEqBand (const char* prefix, float freq, float gain);   // returns the new band, -1 when 8 are in use
    void removeEqBand (const char* prefix, int band);

    // listening aids for the beat (not saved with the project)
    std::atomic<int> fitMuteMask { 0 }, fitSoloMask { 0 };
    void toggleFitMute (int band) { fitMuteMask.fetch_xor (1 << band); }
    void toggleFitSolo (int band) { fitSoloMask.fetch_xor (1 << band); }
    int getOwnSlot() const { return ownSlot; }
    juce::String getTrackName() const { return trackName; }

    // ---------- meters ----------
    void setParam (const juce::String& id, float value);   // real units, one undo gesture
    float getParam (const juce::String& id) const;
    std::atomic<float> inPeak { 0 }, outPeak { 0 };
    nv::dsp::LoudnessMeter inLoud, outLoud;   // momentary LUFS
    nv::dsp::Chain chain;
    bool unitsLufs() const { return (int) uiState.getProperty ("units", 0) == 1; }

private:
    void parameterChanged (const juce::String&, float) override;
    void handleAsyncUpdate() override;

    struct Raw { std::atomic<float>* p[80] {}; } raw;
    std::atomic<float>* slotRaw[nv::numSlots][nv::slotParams] {};
    std::atomic<float>* slotOnRaw[nv::numSlots] {};
    std::vector<int> order;
    struct OrderBuf { int count = 0; int items[nv::maxOrder] {}; };
    OrderBuf orderBufs[2];
    std::atomic<int> orderActive { 0 };
    void publishOrder();
    void setSlotTypeInternal (int slot, int type, bool loadDefaults);
    std::atomic<float>* onFlags[nv::NumModules] {};
    std::atomic<float>* pOut = nullptr;
    nv::dsp::Settings settings;

    // capture
    std::vector<float> captureBuf;
    std::atomic<int> capturePos { 0 }, captureState { 0 };
    double captureRate = 44100;
    std::atomic<bool> analysisRequested { false }, resultReady { false }, autoParamChanged { false }, presetChanged { false };
    std::atomic<float>* fitBandRaw[nv::link::maxFit] {};
    std::atomic<float>* fitLimitRaw[nv::link::maxFit] {};
    std::atomic<float>* fitXoverRaw[nv::link::maxFit - 1] {};
    std::atomic<float>* fitCountRaw = nullptr;
    struct EqRaw { std::atomic<float>* mix = nullptr; std::atomic<float>* count = nullptr; std::atomic<float>* band[nv::maxEqBands][7] {}; } eqRaw[2];
    void setFitBandLayout (int count, const float* xo, const float* lim, const float* on);
    bool presetApplying = false;
    std::atomic<double> lastBpm { 120.0 };
    struct TuneTimer : juce::Timer
    {
        explicit TuneTimer (VocalizerProcessor& o) : owner (o) {}
        void timerCallback() override { owner.fitTuneTick(); }
        VocalizerProcessor& owner;
    } fitTuner { *this };
    void fitTuneTick();
    void finishFitTune();
    FitTune fitTuneState = FitTune::Idle;
    bool fitTuneAutoStarted = false;
    struct TuneFrame { float vocal[nv::link::numBands]; float beat[nv::link::numBands]; };
    std::vector<TuneFrame> tuneFrames;
    static constexpr int tuneFramesNeeded = 80;   // 8 s of vocal + beat playing together (10 Hz)
    std::map<juce::String, float> tunedFit;
    bool ignoreAutoChanges = false;

    class AnalysisThread : public juce::Thread
    {
    public:
        explicit AnalysisThread (VocalizerProcessor& p) : Thread ("VOCALIZER analysis"), owner (p) {}
        void run() override;
        VocalizerProcessor& owner;
    } analysisThread { *this };

    nv::AnalysisResult analysis, pendingResult;

    // Mix fit / link
    const int instanceId = nv::link::Registry::get().newInstanceId();
    std::atomic<bool> linkMode { false };
    int ownSlot = -1;                       // slot claimed in Link mode
    std::atomic<int> targetLinkId { 0 }, targetSlot { -1 };
    juce::String targetLinkName, linkName, trackName;
    bool linkNameSetByUser = false;
    nv::dsp::FitProcessor fitProc;
    std::map<juce::String, float> autoValues;

    JUCE_DECLARE_WEAK_REFERENCEABLE (VocalizerProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalizerProcessor)
};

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

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter (nv::id::bypass); }

    juce::AudioProcessorValueTreeState apvts;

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

    // ---------- meters ----------
    std::atomic<float> inPeak { 0 }, outPeak { 0 };
    nv::dsp::LoudnessMeter inLoud, outLoud;   // momentary LUFS
    nv::dsp::Chain chain;
    bool unitsLufs() const { return (int) uiState.getProperty ("units", 0) == 1; }

private:
    void parameterChanged (const juce::String&, float) override;
    void handleAsyncUpdate() override;
    void setParam (const juce::String& id, float value);
    float getParam (const juce::String& id) const;

    struct Raw { std::atomic<float>* p[64] {}; } raw;
    std::atomic<float>* onFlags[nv::NumModules] {};
    std::atomic<float>* pOut = nullptr;
    nv::dsp::Settings settings;

    // capture
    std::vector<float> captureBuf;
    std::atomic<int> capturePos { 0 }, captureState { 0 };
    double captureRate = 44100;
    std::atomic<bool> analysisRequested { false }, resultReady { false }, autoParamChanged { false };
    bool ignoreAutoChanges = false;

    class AnalysisThread : public juce::Thread
    {
    public:
        explicit AnalysisThread (VocalizerProcessor& p) : Thread ("VOCALIZER analysis"), owner (p) {}
        void run() override;
        VocalizerProcessor& owner;
    } analysisThread { *this };

    nv::AnalysisResult analysis, pendingResult;
    std::map<juce::String, float> autoValues;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalizerProcessor)
};

#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_data_structures/juce_data_structures.h>

namespace nv
{
// What the 30 s analysis measured, and the chain settings it suggests.
struct AnalysisResult
{
    bool valid = false;

    // measurements (shown to the user)
    float levelDb = -100;     // RMS of the singing parts, dBFS
    float noiseDb = -100;     // noise floor between phrases, dBFS
    float levelLufs = -100;   // integrated loudness of the vocal (BS.1770, gated), LUFS
    float noiseLufs = -100;   // loudness of the quiet parts (10th percentile of 400 ms blocks), LUFS
    float dynRangeDb = 0;     // loud vs quiet singing, dB
    float mudFreq = 320;      // centre of the boomy/muddy area, Hz
    float mudExcessDb = 0;    // how much louder the mud area is than a balanced vocal
    float sibFreq = 6500;     // sibilance peak, Hz
    float lowFreq = 100;      // lowest useful frequency of the voice, Hz
    // tonal balance relative to the 500 Hz - 2 kHz band, dB (the style targets are compared with these)
    float relMud = 3.0f, relPres = -4.0f, relAir = -18.0f;
    bool hasAir = true;       // false at low sample rates

    // suggested settings (before Auto amount / Character are applied)
    float inGain = 0, gate = -80;
    float lowCut = 80, mud = 0, pres = 0, presFreq = 3200, air = 0;
    float dsAmount = 0.4f, dsFreq = 6500;
    float cpAmount = 0.5f, cpLevel = 0.4f;
    float quietDb = -100;     // quiet singing (5th percentile of the singing parts), dBFS

    // corrective EQ found by the analysis: bands that make the spectrum flat (gains as measured,
    // dynamic thresholds in dBFS of the raw recording - the input gain is added later)
    struct EqBandResult { int type = 0; float freq = 1000, gain = 0, q = 1; bool dyn = false; float range = 0, thr = -30; };
    int eqCount = 0;
    EqBandResult eqBand[8];
    std::vector<float> spectrumDev;   // deviation from flat on a 1/12-octave grid (for the analysis page)

    juce::ValueTree toTree() const;
    static AnalysisResult fromTree (const juce::ValueTree&);
};

// Analyses a mono recording. Runs on a background thread.
AnalysisResult analyseVocal (const float* samples, int numSamples, double sampleRate);
}

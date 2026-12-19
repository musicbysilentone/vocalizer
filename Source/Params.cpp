#include "Params.h"

namespace nv
{
using U = Unit;

const std::vector<ParamDef>& paramDefs()
{
    static const std::vector<ParamDef> defs = {
        // id              EN               CZ                    min     max     def     centre  unit        module  simple tile
        { "in_gain",      "Gain",          "Gain",               -24.f,  24.f,   0.f,    0.f,    U::dB,      Input,  true,  true  },
        { "in_gate",      "Gate",          "Gate",               -90.f, -20.f,  -80.f,  -55.f,   U::dB,      Input,  true,  true  },
        { "in_gate_rel",  "Gate release",  "Gate release",        10.f,  500.f,  80.f,   100.f,  U::ms,      Input,  false, false },

        { "eq_mix",       "Mix",           "Mix",                  0.f,   1.f,   1.f,    0.f,    U::Percent, EQ,     false, true  },
        { "eq_lowcut",    "Low cut",       "Low cut",             20.f,  300.f,  80.f,   100.f,  U::Hz,      EQ,     true,  false },
        { "eq_pres",      "Presence",      "Presence",           -36.f,  36.f,   0.f,    0.f,    U::dB,      EQ,     true,  false },
        { "eq_air",       "Air",           "Air",                -36.f,  36.f,   0.f,    0.f,    U::dB,      EQ,     true,  false },
        { "eq_mud",       "Mud",           "Mud",                -36.f,  36.f,   0.f,    0.f,    U::dB,      EQ,     false, false },
        { "eq_mud_freq",  "Mud freq",      "Mud freq",            60.f, 1500.f,  320.f,  350.f,  U::Hz,      EQ,     false, false },
        { "eq_pres_freq", "Presence freq", "Presence freq",     800.f, 9000.f, 3200.f, 3000.f,  U::Hz,      EQ,     false, false },
        { "eq_air_freq",  "Air freq",      "Air freq",         3000.f, 18000.f, 10000.f, 9000.f, U::Hz,     EQ,     false, false },
        { "eq_lowcut_q",  "Low cut Q",     "Low cut Q",           0.4f,   2.5f,  0.7071f, 0.9f,  U::Q,       EQ,     false, false },
        { "eq_mud_q",     "Mud Q",         "Mud Q",               0.2f,  12.f,   1.0f,   1.5f,   U::Q,       EQ,     false, false },
        { "eq_pres_q",    "Presence Q",    "Presence Q",          0.2f,  12.f,   0.9f,   1.5f,   U::Q,       EQ,     false, false },
        { "eq_air_q",     "Air Q",         "Air Q",               0.3f,   2.5f,  0.7071f, 0.9f,  U::Q,       EQ,     false, false },

        { "ds_amount",    "Amount",        "Amount",                 0.f,   1.f,   0.4f,   0.f,    U::Percent, DeEss,  true,  true  },
        { "ds_freq",      "Frequency",     "Frequency",         3000.f, 12000.f, 6500.f, 6500.f, U::Hz,      DeEss,  true,  false },

        { "cp_amount",    "Amount",        "Amount",                 0.f,   1.f,   0.5f,   0.f,    U::Percent, Comp,   true,  true  },
        { "cp_speed",     "Speed",         "Speed",             0.f,   1.f,   0.5f,   0.f,    U::Percent, Comp,   true,  false },
        { "cp_makeup",    "Makeup",        "Makeup",           -6.f,  12.f,   0.f,    0.f,    U::dB,      Comp,   false, false },

        { "st_drive",     "Warmth",        "Warmth",                0.f,   1.f,   0.2f,   0.f,    U::Percent, Sat,    true,  true  },
        { "st_type",      "Type",          "Type",                 0.f,   1.f,   0.f,    0.f,    U::SatType, Sat,    true,  false },
        { "st_mix",       "Mix",           "Mix",                  0.f,   1.f,   0.5f,   0.f,    U::Percent, Sat,    true,  false },
        { "st_tone",      "Tone",          "Tone",               -1.f,   1.f,   0.f,    0.f,    U::Plain,   Sat,    false, false },

        { "dl_mix",       "Mix",           "Mix",                  0.f,   0.6f,  0.1f,   0.f,    U::Percent, Delay,  true,  true  },
        { "dl_time",      "Time",          "Time",                  0.f,   5.f,   1.f,    0.f,    U::Note,    Delay,  true,  false },
        { "dl_fb",        "Feedback",      "Feedback",            0.f,   0.9f,  0.25f,  0.f,    U::Percent, Delay,  false, false },
        { "dl_duck",      "Ducking",       "Ducking",              0.f,  18.f,   6.f,    0.f,    U::dB,      Delay,  false, false },
        { "dl_tone",      "Tone",          "Tone",             1000.f, 12000.f, 4000.f, 4000.f, U::Hz,      Delay,  false, false },

        { "rv_mix",       "Mix",           "Mix",                  0.f,   0.6f,  0.12f,  0.f,    U::Percent, Reverb, true,  true  },
        { "rv_size",      "Size",          "Size",             0.f,   1.f,   0.5f,   0.f,    U::Percent, Reverb, true,  false },
        { "rv_predelay",  "Pre-delay",     "Pre-delay",         0.f, 100.f,  25.f,    0.f,    U::ms,      Reverb, false, false },
        { "rv_damp",      "Damping",       "Damping",              0.f,   1.f,   0.5f,   0.f,    U::Percent, Reverb, false, false },
        { "rv_lowcut",    "Low cut",       "Low cut",             20.f, 1000.f, 250.f,  200.f,   U::Hz,      Reverb, false, false },
        { "rv_highcut",   "High cut",      "High cut",          1000.f, 20000.f, 8000.f, 6000.f, U::Hz,      Reverb, false, false },
        { "rv_mid",       "Mid",           "Mid",                -36.f,  36.f,   0.f,    0.f,    U::dB,      Reverb, false, false },
        { "rv_mid_freq",  "Mid freq",      "Mid freq",           200.f, 5000.f, 1000.f, 1000.f,  U::Hz,      Reverb, false, false },
        { "rv_lowcut_q",  "Low cut Q",     "Low cut Q",           0.4f,   2.5f,  0.7071f, 0.9f,  U::Q,       Reverb, false, false },
        { "rv_mid_q",     "Mid Q",         "Mid Q",               0.2f,  12.f,   0.8f,   1.5f,   U::Q,       Reverb, false, false },
        { "rv_highcut_q", "High cut Q",    "High cut Q",          0.4f,   2.5f,  0.7071f, 0.9f,  U::Q,       Reverb, false, false },

        { "sw_width",     "Width",         "Width",                0.f,   2.f,   1.1f,   0.f,    U::Percent, Stereo, true,  true  },
        { "sw_double",    "Doubler",       "Doubler",             0.f,   1.f,   0.12f,  0.f,    U::Percent, Stereo, true,  false },
        { "sw_mono",      "Mono below",    "Mono below",            20.f,  300.f, 120.f,  100.f,   U::Hz,      Stereo, false, false },

        { "mf_depth",     "Depth",         "Depth",                0.f,  12.f,   4.f,    0.f,    U::Reduction, MixFit, true, true  },
        { "mf_speed",     "Speed",         "Speed",                0.f,   1.f,   0.5f,   0.f,    U::Percent, MixFit, true,  false },
        { "mf_mode",      "Mode",          "Mode",                 0.f,   1.f,   1.f,    0.f,    U::FitMode, MixFit, false, false },
        { "mf_lo",        "Focus low",     "Focus low",          100.f, 2000.f, 300.f,  600.f,   U::Hz,      MixFit, false, false },
        { "mf_hi",        "Focus high",    "Focus high",        1000.f, 12000.f, 5000.f, 4000.f, U::Hz,      MixFit, false, false },
        { "mf_sens",      "Sensitivity",   "Sensitivity",          0.f,   1.f,   0.5f,   0.f,    U::Percent, MixFit, false, false },
    };
    return defs;
}

std::vector<const ParamDef*> paramsOf (int module)
{
    std::vector<const ParamDef*> out;
    for (auto& d : paramDefs())
        if (d.module == module)
            out.push_back (&d);
    return out;
}

const ParamDef* findDef (const juce::String& pid)
{
    for (auto& d : paramDefs())
        if (pid == d.id)
            return &d;
    return nullptr;
}

juce::String onParamId (int module)
{
    static const char* ids[] = { "in_on", "eq_on", "ds_on", "cp_on", "st_on", "dl_on", "rv_on", "sw_on", "mf_on" };
    return ids[module];
}

static juce::String signedNum (float v, int decimals)
{
    auto s = juce::String (std::abs (v), decimals);
    if (v > 0.0001f)  return "+" + s;
    if (v < -0.0001f) return juce::String::fromUTF8 ("\xe2\x88\x92") + s; // proper minus sign
    return s;
}

juce::String formatValue (const ParamDef& d, float v)
{
    switch (d.unit)
    {
        case U::dB:
            if (juce::String (d.id) == "in_gate" && v <= -89.5f) return "Off";
            if (juce::String (d.id) == "dl_duck") return juce::String (v, 1) + " dB";   // amount of reduction, no sign
            if (juce::String (d.id) == "x_gate" && v <= -89.5f) return "Off";
            return signedNum (v, 1) + " dB";
        case U::Reduction: return juce::String (v, 1) + " dB";
        case U::SatType:   return satTypeNames[juce::jlimit (0, 1, juce::roundToInt (v))];
        case U::FitMode:   return fitModeNames[juce::jlimit (0, 1, juce::roundToInt (v))];
        case U::Hz:
            return v >= 1000.f ? juce::String (v / 1000.f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        case U::ms:      return v < 9.95f ? juce::String (v, 1) + " ms" : juce::String (juce::roundToInt (v)) + " ms";
        case U::Q:       return "Q " + juce::String (v, v < 9.95f ? 2 : 1);
        case U::Percent: return juce::String (juce::roundToInt (v * 100.f)) + " %";
        case U::Ratio:   return juce::String (v, 1) + ":1";
        case U::Note:    return delayNames[juce::jlimit (0, 5, juce::roundToInt (v))];
        case U::Plain:   return signedNum (v * 10.f, 1);
    }
    return juce::String (v);
}

juce::NormalisableRange<float> rangeOf (const ParamDef& d)
{
    juce::NormalisableRange<float> range (d.min, d.max);
    if (d.unit == Unit::Note || d.unit == Unit::SatType || d.unit == Unit::FitMode)
        range.interval = 1.0f;
    if (d.centre > d.min && d.centre < d.max && d.unit != Unit::dB)
        range.setSkewForCentre (d.centre);
    return range;
}

float fxToValue (const ParamDef& d, float norm)
{
    auto r = rangeOf (d);
    r.interval = 0;
    float v = r.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, norm));
    if (d.unit == Unit::Note || d.unit == Unit::SatType) v = (float) juce::roundToInt (v);
    return v;
}

float fxToNorm (const ParamDef& d, float value)
{
    auto r = rangeOf (d);
    r.interval = 0;
    return r.convertTo0to1 (juce::jlimit (d.min, d.max, value));
}

juce::String slotParamId (int slot, int index) { return "x" + juce::String (slot + 1) + "_p" + juce::String (index); }
juce::String slotOnId (int slot) { return "x" + juce::String (slot + 1) + "_on"; }

const FxTypeSpec& fxSpec (int type)
{
    //                                   id         EN             CZ             min      max      def      centre   unit          mod simple tile
    static const FxTypeSpec specs[NumFxTypes] = {
        { "Empty", "Prázdný", {}, -1, -1 },
        { "EQ", "EQ", {
            { "x_lc",   "Low cut",     "Low cut",       20.f,  1000.f,   20.f,   120.f,  U::Hz,      0, true,  false },
            { "x_f1",   "Band 1 freq", "Band 1 freq",   20.f, 20000.f,  300.f,  1000.f,  U::Hz,      0, false, false },
            { "x_g1",   "Band 1",      "Band 1",       -36.f,   36.f,    0.f,     0.f,   U::dB,      0, true,  false },
            { "x_q1",   "Band 1 Q",    "Band 1 Q",      0.2f,   12.f,    1.0f,    1.5f,  U::Q,       0, false, false },
            { "x_f2",   "Band 2 freq", "Band 2 freq",   20.f, 20000.f, 3000.f,  1000.f,  U::Hz,      0, false, false },
            { "x_g2",   "Band 2",      "Band 2",       -36.f,   36.f,    0.f,     0.f,   U::dB,      0, true,  false },
            { "x_q2",   "Band 2 Q",    "Band 2 Q",      0.2f,   12.f,    1.0f,    1.5f,  U::Q,       0, false, false },
            { "x_fs",   "Shelf freq",  "Shelf freq",  1000.f, 18000.f, 10000.f, 7000.f,  U::Hz,      0, false, false },
            { "x_gs",   "High shelf",  "High shelf",   -36.f,   36.f,    0.f,     0.f,   U::dB,      0, false, false },
            { "x_qs",   "Shelf Q",     "Shelf Q",       0.3f,   2.5f,  0.7071f,   0.9f,  U::Q,       0, false, false },
            { "x_hc",   "High cut",    "High cut",    1000.f, 20000.f, 20000.f, 8000.f,  U::Hz,      0, false, false },
            { "x_mix",  "Mix",         "Mix",            0.f,    1.f,    1.f,     0.f,   U::Percent, 0, false, true  },
          }, 11, EQ },
        { "Gate", "Gate", {
            { "x_gate", "Threshold",   "Threshold",    -90.f,  -10.f,  -60.f,   -50.f,   U::dB,       0, true,  true  },
            { "x_rng",  "Range",       "Range",          0.f,   80.f,   30.f,    20.f,   U::Reduction,0, true,  false },
            { "x_atk",  "Attack",      "Attack",         0.1f,  30.f,    1.f,     3.f,   U::ms,       0, false, false },
            { "x_rel",  "Release",     "Release",       10.f, 1000.f,  100.f,   120.f,   U::ms,       0, false, false },
            { "x_gain", "Gain",        "Gain",         -24.f,   24.f,    0.f,     0.f,   U::dB,       0, false, false },
          }, 0, Input },
        { "Compressor", "Compressor", {
            { "x_thr",  "Threshold",   "Threshold",    -60.f,    0.f,  -18.f,     0.f,   U::dB,       0, true,  true  },
            { "x_rat",  "Ratio",       "Ratio",          1.f,   20.f,    3.f,     4.f,   U::Ratio,    0, true,  false },
            { "x_atk",  "Attack",      "Attack",         0.1f, 100.f,   10.f,    10.f,   U::ms,       0, false, false },
            { "x_rel",  "Release",     "Release",       10.f, 1000.f,  120.f,   150.f,   U::ms,       0, false, false },
            { "x_knee", "Knee",        "Knee",           0.f,   12.f,    6.f,     0.f,   U::Reduction,0, false, false },
            { "x_mk",   "Makeup",      "Makeup",       -12.f,   24.f,    0.f,     0.f,   U::dB,       0, true,  false },
            { "x_mix",  "Mix",         "Mix",            0.f,    1.f,    1.f,     0.f,   U::Percent,  0, false, false },
          }, 0, Comp },
        { "De-esser", "De-esser", {
            { "x_amt",  "Amount",      "Amount",         0.f,    1.f,    0.4f,    0.f,   U::Percent,  0, true,  true  },
            { "x_frq",  "Frequency",   "Frequency",   3000.f, 12000.f, 6500.f, 6500.f,   U::Hz,       0, true,  false },
            { "x_rng",  "Range",       "Range",          2.f,   24.f,   12.f,     0.f,   U::Reduction,0, false, false },
          }, 0, DeEss },
        { "Saturation", "Saturation", {
            { "x_drv",  "Drive",       "Drive",          0.f,    1.f,    0.3f,    0.f,   U::Percent,  0, true,  true  },
            { "x_typ",  "Type",        "Type",           0.f,    1.f,    0.f,     0.f,   U::SatType,  0, true,  false },
            { "x_mix",  "Mix",         "Mix",            0.f,    1.f,    0.5f,    0.f,   U::Percent,  0, true,  false },
            { "x_tone", "Tone",        "Tone",          -1.f,    1.f,    0.f,     0.f,   U::Plain,    0, false, false },
            { "x_out",  "Output",      "Output",       -12.f,   12.f,    0.f,     0.f,   U::dB,       0, false, false },
          }, 0, Sat },
        { "Delay", "Delay", {
            { "x_mix",  "Mix",         "Mix",            0.f,    1.f,    0.15f,   0.f,   U::Percent,  0, true,  true  },
            { "x_time", "Time",        "Time",           0.f,    5.f,    1.f,     0.f,   U::Note,     0, true,  false },
            { "x_fb",   "Feedback",    "Feedback",       0.f,   0.95f,   0.3f,    0.f,   U::Percent,  0, false, false },
            { "x_tone", "Tone",        "Tone",        1000.f, 12000.f, 4000.f, 4000.f,   U::Hz,       0, false, false },
            { "dl_duck","Ducking",     "Ducking",        0.f,   18.f,    6.f,     0.f,   U::dB,       0, false, false },
            { "x_pp",   "Ping-pong",   "Ping-pong",      0.f,    1.f,    1.f,     0.f,   U::Percent,  0, false, false },
          }, 0, Delay },
        { "Reverb", "Reverb", {
            { "x_mix",  "Mix",         "Mix",            0.f,    1.f,    0.15f,   0.f,   U::Percent,  0, true,  true  },
            { "x_size", "Size",        "Size",           0.f,    1.f,    0.5f,    0.f,   U::Percent,  0, true,  false },
            { "x_damp", "Damping",     "Damping",        0.f,    1.f,    0.5f,    0.f,   U::Percent,  0, false, false },
            { "x_pd",   "Pre-delay",   "Pre-delay",      0.f,  100.f,   20.f,     0.f,   U::ms,       0, false, false },
            { "x_lc",   "Low cut",     "Low cut",       20.f, 1000.f,  250.f,   200.f,   U::Hz,       0, false, false },
            { "x_hc",   "High cut",    "High cut",    1000.f, 20000.f, 8000.f, 6000.f,   U::Hz,       0, false, false },
            { "x_wid",  "Width",       "Width",          0.f,    1.f,    1.f,     0.f,   U::Percent,  0, false, false },
          }, 0, Reverb },
    };
    return specs[juce::jlimit (0, NumFxTypes - 1, type)];
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout (std::array<std::atomic<int>, numSlots>* slotTypes)
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    for (int m = 0; m < NumModules; ++m)
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { onParamId (m), 1 },
                                                         String (moduleText (m, Lang::EN).name) + " On", true));

    for (auto& d : paramDefs())
    {
        const ParamDef* dp = &d;
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { d.id, 1 },
            String (moduleText (d.module, Lang::EN).name) + " " + d.en,
            rangeOf (d), d.def,
            AudioParameterFloatAttributes().withStringFromValueFunction ([dp] (float v, int) { return formatValue (*dp, v); })));
    }

    // extra effect slots: generic 0..1 parameters, shown in the unit of the slot's effect type
    for (int k = 0; k < numSlots; ++k)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { slotOnId (k), 1 }, "FX " + String (k + 1) + " On", true));
        for (int j = 0; j < slotParams; ++j)
            layout.add (std::make_unique<AudioParameterFloat> (
                ParameterID { slotParamId (k, j), 1 }, "FX " + String (k + 1) + " P" + String (j + 1),
                NormalisableRange<float> (0.0f, 1.0f), 0.0f,
                AudioParameterFloatAttributes().withStringFromValueFunction ([slotTypes, k, j] (float v, int) -> String
                {
                    const auto& sp = fxSpec (slotTypes != nullptr ? (*slotTypes)[(size_t) k].load() : 0);
                    if (j >= (int) sp.params.size()) return "-";
                    return formatValue (sp.params[(size_t) j], fxToValue (sp.params[(size_t) j], v));
                })));
    }

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id::autoAmount, 1 }, "Auto Amount",
                                                       NormalisableRange<float> (0.f, 1.f), 0.8f));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id::character, 1 }, "Character",
                                                        StringArray { "Natural", "Warm", "Bright", "Airy" }, 0));
    static const ParamDef outDef { "out_gain", "Output", "Output", -12.f, 12.f, 0.f, 0.f, Unit::dB, -1, false, false };
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id::outGain, 1 }, "Output",
                                                       NormalisableRange<float> (-12.f, 12.f), 0.f,
                                                       AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return formatValue (outDef, v); })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { id::bypass, 1 }, "Bypass", false));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id::style, 1 }, "Style",
                                                        StringArray { "Pop", "R&B", "Hip-hop", "Rock", "Acoustic" }, 0));
    return layout;
}

// ------------------------------------------------------------------------------------------------
// Texts
// ------------------------------------------------------------------------------------------------
const ModuleText& moduleText (int module, Lang lang)
{
    static const ModuleText en[] = {
        { "Input", "Right level in, noise out.",
          "Two jobs before anything else. Gain staging brings the vocal to a healthy level, so every effect after it behaves the same on quiet and loud recordings. The gate silences hiss, hum and room noise in the pauses between phrases.",
          "Gain is set by the analysis, so leave it unless the vocal feels too hot or too weak. Hear noise between phrases? Raise Gate. Words getting cut off? Lower it." },
        { "EQ", "Shapes the tone of the voice.",
          "Removes rumble and muddiness and adds clarity and air, matched to your voice. The graph shows the sound before and after the EQ: orange = reduced, blue = boosted.",
          "Drag the points in the graph: sideways = frequency, up/down = level. Hold Alt (Option on Mac) while dragging, or use the mouse wheel over a point, to change its width (Q). Mix on the tile sets how strongly the whole EQ applies. Boomy? Raise Low cut. Dull? More Air." },
        { "De-esser", "Softens harsh S sounds.",
          "Turns down only the sharp S, T and SH sounds and leaves the rest of the voice untouched.",
          "Raise it if S sounds hurt your ears. Too much and the singer starts to lisp." },
        { "Compressor", "Keeps loud and quiet even.",
          "Evens out loud and quiet parts so every word is heard and the vocal stays upfront.",
          "More Amount gives a steadier, more radio-like vocal. Sounds squashed or lifeless? Back off. Speed: slow keeps punch, fast is tighter." },
        { "Saturation", "Adds warmth and grit.",
          "Adds harmonics like analog gear. Tube is warm and smooth, Overdrive is gritty and aggressive.",
          "A little goes a long way. Tube for warmth and density, Overdrive for rap, rock and edgy vocals." },
        { "Delay", "Echoes after the words.",
          "Repeats the voice in time with the song. It steps back while you sing, so words stay clear.",
          "Raise Mix for a bigger, dreamier vocal. Keep it low for rap and fast parts." },
        { "Reverb", "Puts the voice in a room.",
          "Places the voice in a space, from a small room to a big hall. The reverb EQ decides which frequencies the space has.",
          "Dry and upfront? Lower Mix. Muddy reverb? Raise its Low cut. Harsh or splashy? Lower High cut. Drag the points in the graph, Alt/Option + drag changes Q." },
        { "Stereo", "Makes the vocal wider.",
          "Spreads the vocal wider while keeping the low end in mono, so it stays solid on any speaker.",
          "Lead vocals sound best centered with a little width. Backing vocals can go wide." },
        { "Mix fit", "Makes room in the beat.",
          "Turns the beat down only where and when it clashes with your voice, so the vocal sits in the mix without being louder. Put VOCALIZER on the beat track and switch it to Link, then pick it under Source.",
          "Frequency: only the clashing frequencies duck. Sidechain: the whole beat ducks. Vocal lost behind the instruments? Raise Depth." },
    };
    static const ModuleText cz[] = {
        { "Input", "Správná úroveň, žádný šum.",
          "Dvě věci hned na začátku. Gain staging nastaví vokál na zdravou úroveň, takže se všechny další efekty chovají stejně u tiché i hlasité nahrávky. Gate ztiší šum, hučení a zvuk místnosti v pauzách mezi frázemi.",
          "Gain nastaví analýza, takže ho měňte jen když je vokál moc hlasitý nebo slabý. Slyšíte šum mezi frázemi? Zvyšte Gate. Usekává konce slov? Snižte ho." },
        { "EQ", "Tvaruje barvu hlasu.",
          "Odstraní dunění a zahuhlání a přidá srozumitelnost a vzduch, nastavené přesně na váš hlas. Graf ukazuje zvuk před a po EQ: oranžová = ubráno, modrá = přidáno.",
          "Body v grafu tahejte myší: do stran frekvence, nahoru a dolů úroveň. S podrženým Alt (na Macu Option) při tahání, nebo kolečkem myši nad bodem, měníte šířku (Q). Mix na dlaždici určuje, jak silně se celý EQ uplatní. Duní to? Zvyšte Low cut. Zní to tupě? Víc Air." },
        { "De-esser", "Zjemní ostré sykavky.",
          "Ztlumí jen ostré S, C, Š a T a zbytek hlasu nechá být.",
          "Řežou vás sykavky do uší? Přidejte Amount. Když je toho moc, zpěvák začne šišlat." },
        { "Compressor", "Vyrovná tiché a hlasité.",
          "Srovná hlasité a tiché pasáže, aby bylo slyšet každé slovo a vokál zůstal vepředu.",
          "Víc Amount = stabilnější, rádiový zvuk. Zní to přimáčknutě nebo bez života? Uberte. Speed: pomalý nechá úder, rychlý víc drží." },
        { "Saturation", "Přidá teplo a šťávu.",
          "Přidá harmonické jako analogová technika. Tube je teplý a hladký, Overdrive špinavý a agresivní.",
          "Stačí málo. Tube pro teplo a hutnost, Overdrive pro rap, rock a ostřejší vokály." },
        { "Delay", "Ozvěny za slovy.",
          "Opakuje hlas v tempu písně. Když zpíváte, ustoupí, takže slova zůstanou čitelná.",
          "Víc Mix = větší, snovější vokál. U rapu a rychlých partů ho nechte nízko." },
        { "Reverb", "Dá hlasu prostor.",
          "Umístí hlas do prostoru, od malé místnosti po velký sál. EQ reverbu určuje, v jakých frekvencích prostor zní.",
          "Suchý vokál vepředu? Uberte Mix. Reverb duní? Zvyšte jeho Low cut. Syčí nebo šplouchá? Snižte High cut. Body v grafu jdou tahat, Alt/Option + tažení mění Q." },
        { "Stereo", "Rozšíří vokál.",
          "Roztáhne vokál do šířky a basy nechá v mono, aby zněl pevně na každém reproduktoru.",
          "Hlavní vokál zní nejlépe uprostřed s trochou šířky. Doprovodné vokály můžou jít do široka." },
        { "Mix fit", "Udělá místo v beatu.",
          "Ztlumí beat jen tam a jen tehdy, kdy se tluče s hlasem, takže vokál sedne do mixu, aniž by musel být hlasitější. Dejte VOCALIZER na stopu s beatem, přepněte ho na Link a pak ho tady vyberte v Source.",
          "Frequency: uhnou jen kolidující frekvence. Sidechain: uhne celý beat. Ztrácí se vokál za nástroji? Zvyšte Depth." },
    };
    return lang == Lang::CZ ? cz[module] : en[module];
}

juce::String tr (const char* key, Lang lang)
{
    struct Entry { const char* key; const char* en; const char* cz; };
    static const Entry table[] = {
        { "simple", "Simple", "Jednoduchý" },
        { "advanced", "Advanced", "Pokročilý" },
        { "help", "Help", "Nápověda" },
        { "bypass", "Bypass", "Bypass" },
        { "reanalyze", "Re-analyze (30 s)", "Znovu analyzovat (30 s)" },
        { "resetAuto", "Reset to auto", "Vrátit na auto" },
        { "autoMix", "AUTO MIX", "AUTO MIX" },
        { "autoAmount", "Auto amount", "Auto amount" },
        { "autoAmountDesc", "How strongly the whole chain follows the analysis.", "Jak moc se celý řetězec řídí analýzou." },
        { "character", "Character", "Character" },
        { "char0", "Natural", "Natural" },
        { "char1", "Warm", "Warm" },
        { "char2", "Bright", "Bright" },
        { "char3", "Airy", "Airy" },
        { "output", "Output", "Output" },
        { "whatItDoes", "What it does", "Co dělá" },
        { "whenToTouch", "When to touch it", "Kdy na to sáhnout" },
        { "clickModule", "Click any module above to read about it.", "Klikněte na modul nahoře a přečtěte si o něm." },
        { "step1", "STEP 1 OF 3 \xc2\xb7 LISTEN", "KROK 1 ZE 3 \xc2\xb7 POSLECH" },
        { "step2", "STEP 2 OF 3 \xc2\xb7 ANALYZE", "KROK 2 ZE 3 \xc2\xb7 ANALÝZA" },
        { "analyzeTitle", "Play 30 seconds of solo vocals", "Pusťte 30 sekund samotného vokálu" },
        { "analyzeBody", "Solo the vocal track and hit play in your DAW. VOCALIZER listens, measures the voice and builds the whole chain for you.",
                         "Dejte vokální stopu na solo a spusťte přehrávání v DAW. VOCALIZER poslouchá, změří hlas a sám nastaví celý řetězec." },
        { "listening", "Listening\xe2\x80\xa6", "Poslouchám\xe2\x80\xa6" },
        { "waiting", "Waiting for audio \xe2\x80\x94 press play in your DAW", "Čekám na zvuk \xe2\x80\x94 spusťte přehrávání v DAW" },
        { "analyzing", "Analyzing\xe2\x80\xa6", "Analyzuji\xe2\x80\xa6" },
        { "stopAnalyze", "Stop & analyze now", "Stop a analyzovat" },
        { "restart", "Restart", "Znovu" },
        { "skip", "Skip \xe2\x80\x94 use defaults", "Přeskočit \xe2\x80\x94 výchozí nastavení" },
        { "back", "Back to the chain", "Zpět na řetězec" },
        { "tip", "Tip: pick a part with both quiet and loud singing, e.g. the end of a verse into the chorus.",
                 "Tip: vyberte část s tichým i hlasitým zpěvem, třeba konec sloky a začátek refrénu." },
        { "detected", "DETECTED", "ZJIŠTĚNO" },
        { "howItWorks", "HOW IT WORKS", "JAK TO FUNGUJE" },
        { "how1", "Listen to 30 s of solo vocals", "Poslech 30 s samotného vokálu" },
        { "how2", "Analyze the voice & set the chain", "Analýza hlasu a nastavení řetězce" },
        { "how3", "Fine-tune anything you like", "Doladění čehokoli podle chuti" },
        { "level", "Vocal level", "Úroveň vokálu" },
        { "noise", "Noise floor", "Noise floor" },
        { "dynRange", "Dynamic range", "Dynamic range" },
        { "mud", "Mud zone", "Zahuhlané pásmo" },
        { "sibilance", "Sibilance peak", "Sykavky" },
        { "lowEnd", "Lowest useful freq", "Nejnižší užitečná frekv." },
        { "mainControl", "Main control \xe2\x80\x94 drag to taste", "Hlavní ovladač \xe2\x80\x94 nastavte podle ucha" },
        { "edited", "EDITED", "UPRAVENO" },
        { "auto", "AUTO", "AUTO" },
        { "notAnalyzed", "Not analyzed yet", "Zatím neanalyzováno" },
        { "before", "Gain applied", "Přidaný gain" },
        { "gateState", "Gate", "Gate" },
        { "open", "open", "otevřený" },
        { "closed", "closed", "zavřený" },
        { "inLevel", "Input level", "Vstupní úroveň" },
        { "style", "Style", "Styl" },
        { "updateTip", "A new version of VOCALIZER is available", "Je k dispozici nová verze VOCALIZERU" },
        { "updateTitle", "VOCALIZER update", "Aktualizace VOCALIZERU" },
        { "updateBody", "Version %NEW% is available (you have %OLD%).\n\nDownload it now? The zip is saved to your Downloads folder. Then close your DAW and run the installer inside it (Mac: install_mac.command, Windows: Install-VOCALIZER.bat).",
                        "Je k dispozici verze %NEW% (máte %OLD%).\n\nStáhnout ji teď? Zip se uloží do složky Stažené soubory. Pak zavřete DAW a spusťte instalátor, který je uvnitř (Mac: install_mac.command, Windows: Install-VOCALIZER.bat)." },
        { "download", "Download", "Stáhnout" },
        { "later", "Later", "Později" },
        { "downloading", "DOWNLOADING", "STAHUJI" },
        { "reverbEq", "Reverb EQ \xe2\x80\x94 drag the points", "EQ reverbu \xe2\x80\x94 body jdou tahat" },
        { "styleTip", "Target sound the automatic setup aims for", "Cílový zvuk, ke kterému míří automatické nastavení" },
        { "source", "Source", "Source" },
        { "noLink", "No beat track linked", "Žádná stopa s beatem" },
        { "fitHowTo", "Put VOCALIZER on your beat track and click \"Use as Link\" there. It will appear here.",
                      "Dejte VOCALIZER na stopu s beatem a tam klikněte na \"Použít jako Link\". Pak se objeví tady." },
        { "fitReceiving", "Making room in", "Dělá místo v" },
        { "fitNoSignal", "Linked track is not playing", "Propojená stopa nehraje" },
        { "beatDucked", "Beat turned down", "Ztlumení beatu" },
        { "vocalBands", "Vocal", "Vokál" },
        { "useAsLink", "Use as Link (beat track)", "Použít jako Link (stopa s beatem)" },
        { "linkTitle", "VOCALIZER Link", "VOCALIZER Link" },
        { "linkBody", "This track makes room for the vocal. Choose it in the vocal's VOCALIZER under Mix fit \xe2\x86\x92 Source. All settings live in the vocal's plugin.",
                      "Tahle stopa dělá místo vokálu. Vyberte ji ve VOCALIZERU na vokálu v Mix fit \xe2\x86\x92 Source. Všechna nastavení jsou v pluginu na vokálu." },
        { "linkName", "Name shown in the vocal plugin", "Název, který uvidí plugin na vokálu" },
        { "linkWaiting", "Waiting for a vocal \xe2\x80\x94 select this track in the vocal's Mix fit", "Čekám na vokál \xe2\x80\x94 vyberte tuto stopu v Mix fit na vokálu" },
        { "linkActive", "Vocal connected \xe2\x80\x94 making room", "Vokál připojený \xe2\x80\x94 dělám místo" },
        { "switchToVocal", "Switch back to vocal mode", "Přepnout zpět na vokál" },
        { "linkInProcess", "Works when both tracks run in the same DAW process (default in Ableton Live and FL Studio).",
                           "Funguje, když obě stopy běží ve stejném procesu DAW (výchozí stav v Abletonu i FL Studiu)." },
        { "specPre", "Before EQ", "Před EQ" },
        { "specPost", "After EQ", "Po EQ" },
        { "eqCurve", "EQ curve", "Křivka EQ" },
        { "hintCut", "Cut", "Ubrat" },
        { "changeCut", "Reduced", "Ubráno" },
        { "changeBoost", "Boosted", "Přidáno" },
        { "hintBoost", "Boost", "Přidat" },
        { "addFx", "Add effect", "Přidat efekt" },
        { "addFxTip", "Add another effect to the chain (EQ, Gate, Compressor, ...). Drag tiles to change the order.",
                      "Přidá do řetězce další efekt (EQ, Gate, Compressor, ...). Pořadí změníte přetažením dlaždic." },
        { "remove", "Remove", "Odebrat" },
        { "duplicate", "Duplicate", "Duplikovat" },
        { "moveLeft", "Move left (earlier)", "Posunout doleva (dřív)" },
        { "moveRight", "Move right (later)", "Posunout doprava (později)" },
        { "slotsFull", "All 8 extra slots are in use", "Všech 8 přídavných slotů je obsazených" },
        { "resetFx", "Reset", "Výchozí" },
        { "extraFx", "Extra effect \xc2\xb7 own settings", "Přidaný efekt \xc2\xb7 vlastní nastavení" },
        { "extraHelp", "This is an extra effect you added. It has its own settings, independent of the other modules, and the analysis does not change it. Drag its tile to move it in the chain; right-click it to duplicate or remove it.",
                       "Tohle je efekt, který jste přidali. Má vlastní nastavení nezávislé na ostatních modulech a analýza ho nemění. Přetažením dlaždice ho posunete v řetězci, pravým tlačítkem ho zduplikujete nebo odeberete." },
        { "tileMenuTip", "Drag to move \xc2\xb7 right-click for more", "Přetažením posunete \xc2\xb7 pravé tlačítko pro víc" },
        { "gateWhat", "Silences everything below the threshold: hiss, hum, room noise, bleed from headphones. Range sets how far it turns down (30 dB is natural, 80 dB is silence). Gain sets the level going in.",
                      "Ztiší všechno pod prahem: šum, hučení, zvuk místnosti, přeslech ze sluchátek. Range určuje, o kolik ztiší (30 dB zní přirozeně, 80 dB je ticho). Gain nastaví úroveň na vstupu." },
        { "gateTip", "Raise Threshold until the noise in the pauses disappears. Words getting cut off? Lower it or lengthen Release.",
                     "Zvyšujte Threshold, dokud šum v pauzách nezmizí. Usekává konce slov? Snižte ho nebo prodlužte Release." },
        { "qHint", "Alt/Option + drag = Q", "Alt/Option + tažení = Q" },
        { "unitsTip", "Level units: dBFS (peak) or LUFS (perceived loudness, EBU R128)", "Jednotky úrovně: dBFS (špička) nebo LUFS (vnímaná hlasitost, EBU R128)" },
    };
    for (auto& e : table)
        if (std::strcmp (e.key, key) == 0)
            return juce::String::fromUTF8 (lang == Lang::CZ ? e.cz : e.en);
    return key;
}
} // namespace nv

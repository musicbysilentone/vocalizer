#include "Params.h"
#include <deque>
#include <string>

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


        { "ds_amount",    "Amount",        "Amount",                 0.f,   1.f,   0.4f,   0.f,    U::Percent, DeEss,  true,  true  },
        { "ds_freq",      "Frequency",     "Frequency",         3000.f, 12000.f, 6500.f, 6500.f, U::Hz,      DeEss,  true,  false },

        { "cp_amount",    "Amount",        "Amount",                 0.f,   1.f,   0.5f,   0.f,    U::Percent, Comp,   true,  true  },
        { "cp_speed",     "Speed",         "Speed",             0.f,   1.f,   0.5f,   0.f,    U::Percent, Comp,   true,  false },
        { "cp_maxgr",     "GR",            "GR",                   1.f,  24.f,  12.f,    0.f,    U::Reduction,      Comp,   true,  false },
        { "cp_makeup",    "Makeup",        "Makeup",           -6.f,  12.f,   0.f,    0.f,    U::dB,      Comp,   false, false },
        { "cp_level",     "Leveler",       "Leveler",              0.f,   1.f,   0.4f,   0.f,    U::Percent, Comp,   true,  false },
        { "cp_ceiling",   "Ceiling",       "Ceiling",            -18.f,   0.f,  -3.f,    0.f,    U::dB,      Comp,   false, false },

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

        { "mf_thr",       "Threshold",     "Threshold",          -30.f,   6.f,  -4.f,    0.f,    U::dB,      MixFit, true,  true  },
        { "mf_ratio",     "Ratio",         "Ratio",                1.f,  10.f,   2.f,    3.f,    U::Ratio,   MixFit, true,  false },
        { "mf_atk",       "Attack",        "Attack",               5.f, 500.f,  80.f,   60.f,    U::ms,      MixFit, true,  false },
        { "mf_rel",       "Release",       "Release",             30.f, 3000.f, 400.f, 400.f,    U::ms,      MixFit, true,  false },
        { "mf_n",         "Bands",         "Bands",                1.f,   8.f,   4.f,    0.f,    U::Count,   MixFit, false, false },
        { "mf_x1",        "Crossover 1",   "Crossover 1",        30.f, 16000.f, 150.f, 1000.f, U::Hz,      MixFit, false, false },
        { "mf_x2",        "Crossover 2",   "Crossover 2",        30.f, 16000.f, 1000.f, 1000.f, U::Hz,      MixFit, false, false },
        { "mf_x3",        "Crossover 3",   "Crossover 3",        30.f, 16000.f, 5000.f, 1000.f, U::Hz,      MixFit, false, false },
        { "mf_x4",        "Crossover 4",   "Crossover 4",        30.f, 16000.f, 8000.f, 1000.f, U::Hz,      MixFit, false, false },
        { "mf_x5",        "Crossover 5",   "Crossover 5",        30.f, 16000.f, 10000.f, 1000.f, U::Hz,      MixFit, false, false },
        { "mf_x6",        "Crossover 6",   "Crossover 6",        30.f, 16000.f, 12000.f, 1000.f, U::Hz,      MixFit, false, false },
        { "mf_x7",        "Crossover 7",   "Crossover 7",        30.f, 16000.f, 14000.f, 1000.f, U::Hz,      MixFit, false, false },
        { "mf_l0",        "Limit 1",       "Limit 1",             0.f,  12.f,   3.f,    0.f,    U::Reduction, MixFit, false, false },
        { "mf_l1",        "Limit 2",       "Limit 2",             0.f,  12.f,   3.f,    0.f,    U::Reduction, MixFit, false, false },
        { "mf_l2",        "Limit 3",       "Limit 3",             0.f,  12.f,   3.f,    0.f,    U::Reduction, MixFit, false, false },
        { "mf_l3",        "Limit 4",       "Limit 4",             0.f,  12.f,   3.f,    0.f,    U::Reduction, MixFit, false, false },
        { "mf_l4",        "Limit 5",       "Limit 5",             0.f,  12.f,   3.f,    0.f,    U::Reduction, MixFit, false, false },
        { "mf_l5",        "Limit 6",       "Limit 6",             0.f,  12.f,   3.f,    0.f,    U::Reduction, MixFit, false, false },
        { "mf_l6",        "Limit 7",       "Limit 7",             0.f,  12.f,   3.f,    0.f,    U::Reduction, MixFit, false, false },
        { "mf_l7",        "Limit 8",       "Limit 8",             0.f,  12.f,   3.f,    0.f,    U::Reduction, MixFit, false, false },
        { "mf_e0",        "Band 1",        "Band 1",              0.f,   1.f,   0.f,    0.f,    U::OnOff,   MixFit, false, false },
        { "mf_e1",        "Band 2",        "Band 2",              0.f,   1.f,   1.f,    0.f,    U::OnOff,   MixFit, false, false },
        { "mf_e2",        "Band 3",        "Band 3",              0.f,   1.f,   1.f,    0.f,    U::OnOff,   MixFit, false, false },
        { "mf_e3",        "Band 4",        "Band 4",              0.f,   1.f,   1.f,    0.f,    U::OnOff,   MixFit, false, false },
        { "mf_e4",        "Band 5",        "Band 5",              0.f,   1.f,   1.f,    0.f,    U::OnOff,   MixFit, false, false },
        { "mf_e5",        "Band 6",        "Band 6",              0.f,   1.f,   1.f,    0.f,    U::OnOff,   MixFit, false, false },
        { "mf_e6",        "Band 7",        "Band 7",              0.f,   1.f,   1.f,    0.f,    U::OnOff,   MixFit, false, false },
        { "mf_e7",        "Band 8",        "Band 8",              0.f,   1.f,   1.f,    0.f,    U::OnOff,   MixFit, false, false },
    };
    return defs;
}

// generated parameters of the two parametric EQs (ids must live as long as the program)
static const std::vector<ParamDef>& eqDefs()
{
    static std::deque<std::string> names;
    static const std::vector<ParamDef> defs = []
    {
        std::vector<ParamDef> d;
        auto keep = [] (const std::string& t) { names.push_back (t); return names.back().c_str(); };
        const float defFreq[maxEqBands] = { 80, 250, 500, 1000, 2500, 5000, 8000, 12000 };
        for (int e = 0; e < 2; ++e)
        {
            const char* pre = e == 0 ? "eq" : "te";
            const int mod = e == 0 ? EQ : Tone;
            d.push_back ({ keep (std::string (pre) + "_mix"), "Mix", "Mix", 0.f, 1.f, 1.f, 0.f, U::Percent, mod, false, true });
            d.push_back ({ keep (std::string (pre) + "_n"), "Bands", "Bands", 0.f, (float) maxEqBands, e == 0 ? 1.f : 0.f, 0.f, U::Count, mod, false, false });
            for (int k = 0; k < maxEqBands; ++k)
            {
                const std::string b = std::string (pre) + std::to_string (k);
                const std::string nEn = "B" + std::to_string (k + 1) + " ";
                auto lbl = [&] (const char* w) { return keep (nEn + w); };
                d.push_back ({ keep (b + "_type"),  lbl ("Type"),      lbl ("Type"),      0.f, (float) (NumEqTypes - 1), e == 0 && k == 0 ? (float) EqLowCut : 0.f, 0.f, U::EqType, mod, false, false });
                d.push_back ({ keep (b + "_freq"),  lbl ("Freq"),      lbl ("Freq"),     20.f, 20000.f, defFreq[k], 1000.f, U::Hz, mod, false, false });
                d.push_back ({ keep (b + "_gain"),  lbl ("Gain"),      lbl ("Gain"),    -36.f, 36.f, 0.f, 0.f, U::dB, mod, false, false });
                d.push_back ({ keep (b + "_q"),     lbl ("Q"),         lbl ("Q"),         0.2f, 12.f, e == 0 && k == 0 ? 0.7071f : 1.0f, 1.5f, U::Q, mod, false, false });
                d.push_back ({ keep (b + "_dyn"),   lbl ("Dynamic"),   lbl ("Dynamic"),   0.f, 1.f, 0.f, 0.f, U::OnOff, mod, false, false });
                d.push_back ({ keep (b + "_range"), lbl ("Range"),     lbl ("Range"),   -24.f, 24.f, -6.f, 0.f, U::dB, mod, false, false });
                d.push_back ({ keep (b + "_thr"),   lbl ("Threshold"), lbl ("Threshold"), -80.f, 0.f, -30.f, 0.f, U::dB, mod, false, false });
            }
        }
        return d;
    }();
    return defs;
}

juce::String eqParamId (const char* prefix, int band, const char* field)
{
    if (band < 0) return juce::String (prefix) + "_" + field;
    return juce::String (prefix) + juce::String (band) + "_" + field;
}

const std::vector<ParamDef>& allParamDefs()
{
    static const std::vector<ParamDef> all = []
    {
        std::vector<ParamDef> v = paramDefs();
        for (auto& d : eqDefs()) v.push_back (d);
        return v;
    }();
    return all;
}

std::vector<const ParamDef*> paramsOf (int module)
{
    std::vector<const ParamDef*> out;
    // Makeup, Leveler and Ceiling work automatically (set by the analysis) - not shown as knobs
    for (auto& d : allParamDefs())
        if (d.module == module && juce::String (d.id) != "cp_makeup" && juce::String (d.id) != "cp_level" && juce::String (d.id) != "cp_ceiling")
            out.push_back (&d);
    return out;
}

const ParamDef* findDef (const juce::String& pid)
{
    for (auto& d : allParamDefs())
        if (pid == d.id)
            return &d;
    return nullptr;
}

juce::String onParamId (int module)
{
    static const char* ids[] = { "in_on", "eq_on", "ds_on", "cp_on", "st_on", "dl_on", "rv_on", "sw_on", "mf_on", "te_on" };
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
        case U::OnOff:   return v > 0.5f ? "On" : "Off";
        case U::Count:   return juce::String (juce::roundToInt (v));
        case U::EqType:
        {
            static const char* t[] = { "Bell", "Low shelf", "High shelf", "Low cut", "High cut" };
            return t[juce::jlimit (0, NumEqTypes - 1, juce::roundToInt (v))];
        }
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
    if (d.unit == Unit::Note || d.unit == Unit::SatType || d.unit == Unit::FitMode || d.unit == Unit::OnOff || d.unit == Unit::Count || d.unit == Unit::EqType)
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

juce::String fitBandParamId (int band) { return "mf_e" + juce::String (band); }
juce::String fitLimitParamId (int band) { return "mf_l" + juce::String (band); }
juce::String fitXoverParamId (int index) { return "mf_x" + juce::String (index + 1); }

const PresetInfo& presetInfo (int index)
{
    static const PresetInfo presets[numPresets] = {
        { "None (style only)", "\xc5\xbd\xc3\xa1" "dn\xc3\xbd (jen styl)",
          "No preset: the analysis and the Style decide.", "Bez presetu: rozhoduje anal\xc3\xbdza a Styl." },
        { "Warm vocal", "Warm vocal",
          "Goal: thick, soft and close. Body kept, highs rounded off, tube warmth, dark short room.",
          "C\xc3\xadl: hutn\xc3\xbd, m\xc4\x9bkk\xc3\xbd a bl\xc3\xadzko. T\xc4\x9blo z\xc5\xafst\xc3\xa1v\xc3\xa1, v\xc3\xbd\xc5\xa1ky zakulacen\xc3\xa9, tube teplo, tmav\xc3\xbd kr\xc3\xa1tk\xc3\xbd prostor." },
        { "Airy vocal", "Airy vocal",
          "Goal: open and breathy. Silky top end, tight low end, sibilance under control, light bright space.",
          "C\xc3\xadl: otev\xc5\x99" "en\xc3\xbd a vzdu\xc5\xa1n\xc3\xbd. Hedv\xc3\xa1" "bn\xc3\xa9 v\xc3\xbd\xc5\xa1ky, \xc4\x8dist\xc3\xbd spodek, sykavky pod kontrolou, lehk\xc3\xbd sv\xc4\x9btl\xc3\xbd prostor." },
        { "Dreamy vocal", "Dreamy vocal",
          "Goal: floating and wide. Long soft reverb, dotted echoes, wide doubler, softened edges.",
          "C\xc3\xadl: vzn\xc3\xa1\xc5\xa1" "ej\xc3\xad" "c\xc3\xad a \xc5\xa1irok\xc3\xbd. Dlouh\xc3\xbd m\xc4\x9bkk\xc3\xbd reverb, te\xc4\x8dkovan\xc3\xa9 ozv\xc4\x9bny, \xc5\xa1irok\xc3\xbd doubler, zjemn\xc4\x9bn\xc3\xa9 hrany." },
        { "Upfront vocal", "Upfront vocal",
          "Goal: in your face. Dense compression, forward presence, a bit of grit, almost dry.",
          "C\xc3\xadl: p\xc5\x99\xc3\xadmo v obli\xc4\x8d" "eji. Hust\xc3\xa1 komprese, v\xc3\xbdrazn\xc3\xa1 presence, trochu \xc5\xa1pinky, skoro such\xc3\xbd." },
        { "Intimate vocal", "Intimate vocal",
          "Goal: close and personal, like a whisper in the ear. Natural tone, very little space.",
          "C\xc3\xadl: bl\xc3\xadzk\xc3\xbd a osobn\xc3\xad, jako \xc5\xa1" "epot do ucha. P\xc5\x99irozen\xc3\xbd t\xc3\xb3n, minimum prostoru." },
        { "Big pop vocal", "Big pop vocal",
          "Goal: polished radio pop. Bright, wide, glued, with a doubler and a shiny reverb.",
          "C\xc3\xadl: vyle\xc5\xa1t\xc4\x9bn\xc3\xbd r\xc3\xa1" "diov\xc3\xbd pop. Jasn\xc3\xbd, \xc5\xa1irok\xc3\xbd, slepen\xc3\xbd, s doublerem a leskl\xc3\xbdm reverbem." },
        { "Dark & moody", "Dark & moody",
          "Goal: dark and emotional. Rolled-off highs, warm saturation, long dark reverb and echoes.",
          "C\xc3\xadl: tmav\xc3\xbd a emotivn\xc3\xad. Ztlumen\xc3\xa9 v\xc3\xbd\xc5\xa1ky, tepl\xc3\xa1 saturace, dlouh\xc3\xbd tmav\xc3\xbd reverb a ozv\xc4\x9bny." },
        { "Radio / Lo-fi", "Radio / Lo-fi",
          "Goal: old radio or phone. Narrow band, mids pushed, overdrive, small dark room.",
          "C\xc3\xadl: star\xc3\xa9 r\xc3\xa1" "dio nebo telefon. \xc3\x9azk\xc3\xa9 p\xc3\xa1smo, vyta\xc5\xbe" "en\xc3\xa9 st\xc5\x99" "edy, overdrive, mal\xc3\xbd tmav\xc3\xbd prostor." },
    };
    return presets[juce::jlimit (0, numPresets - 1, index)];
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

    for (auto& d : allParamDefs())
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
    {
        StringArray names;
        for (int i = 0; i < numPresets; ++i) names.add (presetInfo (i).en);
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id::preset, 1 }, "Preset", names, 0));
    }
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
        { "EQ", "Straightens the spectrum.",
          "The corrective EQ. The analysis finds what is wrong in the frequency spectrum of your voice (boom, mud, nasal or harsh spots, resonances) and straightens it with up to 8 bands, so the vocal is as even (flat) as possible. A band that is only a problem sometimes becomes dynamic: it only cuts when that frequency jumps out. Orange = reduced, blue = boosted.",
          "Drag a point: sideways = frequency, up/down = gain; Alt (Option) + drag or the mouse wheel = Q. Click a point to edit it below: type, Dynamic on/off, Range (how far it may go up/down) and Threshold. Double-click an empty spot to add a band, right-click a point to remove it." },
        { "De-esser", "Softens harsh S sounds.",
          "Turns down only the sharp S, T and SH sounds and leaves the rest of the voice untouched.",
          "Raise it if S sounds hurt your ears. Too much and the singer starts to lisp." },
        { "Compressor", "Keeps loud and quiet even.",
          "Evens out loud and quiet parts so every word is heard and the vocal stays upfront.",
          "More Amount gives a steadier, more radio-like vocal. Sounds squashed or lifeless? Back off. Speed: slow keeps punch, fast is tighter. GR is the most it may turn the vocal down. Level riding and a peak ceiling run automatically in the background." },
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
          "Works like a multiband compressor on the beat, driven by your voice. Threshold + Ratio = how much for how loud the singing, Attack/Release = how fast. In the graph: drag the lines between bands to move them, drag inside a band to set its Limit (the most it may duck), click ON/OFF to switch it, x removes it, + Band adds one (1 band = the whole beat, max. 8). Auto-tune listens to vocal + beat and sets it all for you. M / S mute or solo a band of the beat, so you hear what the ducking does there." },
        { "Tone EQ", "The sound your preset aims for.",
          "The second EQ, right before Delay. The corrective EQ makes the vocal flat; the Tone EQ then gives it the character of the chosen Preset: Warm lifts the body and around 1 kHz, Airy opens the top, Radio narrows the band, and so on. Without a preset it follows the Style.",
          "Change the Preset to change this curve. Drag points, Alt (Option) + drag = Q, double-click to add a band, right-click to remove. Mix sets how much of the character you want." },
    };
    static const ModuleText cz[] = {
        { "Input", "Správná úroveň, žádný šum.",
          "Dvě věci hned na začátku. Gain staging nastaví vokál na zdravou úroveň, takže se všechny další efekty chovají stejně u tiché i hlasité nahrávky. Gate ztiší šum, hučení a zvuk místnosti v pauzách mezi frázemi.",
          "Gain nastaví analýza, takže ho měňte jen když je vokál moc hlasitý nebo slabý. Slyšíte šum mezi frázemi? Zvyšte Gate. Usekává konce slov? Snižte ho." },
        { "EQ", "Narovná frekvenční spektrum.",
          "Korekční EQ. Analýza najde, co je ve frekvenčním spektru vašeho hlasu špatně (dunění, zahuhlání, nosové nebo ostré místo, rezonance), a narovná to až 8 pásmy, aby byl vokál co nejvyrovnanější (flat). Pásmo, které vadí jen někdy, je dynamické: ubírá jen ve chvíli, kdy ta frekvence vyskočí. Oranžová = ubráno, modrá = přidáno.",
          "Bod tahejte: do stran frekvence, nahoru/dolů gain; Alt (Option) + tažení nebo kolečko myši = Q. Kliknutím bod vyberete a dole upravíte: typ, Dynamic zap/vyp, Range (o kolik smí jít nahoru/dolů) a Threshold. Dvojklik do prázdna přidá pásmo, pravé tlačítko na bodu ho smaže." },
        { "De-esser", "Zjemní ostré sykavky.",
          "Ztlumí jen ostré S, C, Š a T a zbytek hlasu nechá být.",
          "Řežou vás sykavky do uší? Přidejte Amount. Když je toho moc, zpěvák začne šišlat." },
        { "Compressor", "Vyrovná tiché a hlasité.",
          "Srovná hlasité a tiché pasáže, aby bylo slyšet každé slovo a vokál zůstal vepředu.",
          "Víc Amount = stabilnější, rádiový zvuk. Zní to přimáčknutě nebo bez života? Uberte. Speed: pomalý nechá úder, rychlý víc drží. GR je nejvíc, o kolik smí vokál ztlumit. Vyrovnání hlasitosti frází a strop špiček běží automaticky na pozadí." },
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
          "Funguje jako multibandový kompresor na beatu, který řídí váš hlas. Threshold + Ratio = o kolik při jak hlasitém zpěvu, Attack/Release = jak rychle. V grafu: čáry mezi pásmy posunete tažením, tažením uvnitř pásma nastavíte jeho Limit (nejvíc, o kolik smí uhnout), ON/VYP ho zapne/vypne, x ho smaže, + Pásmo přidá další (1 pásmo = celý beat, max. 8). Auto-ladění poslechne vokál i beat a nastaví všechno samo. M / S pásmo beatu ztlumí nebo sólují, abyste slyšeli, co tam ducking dělá." },
        { "Tone EQ", "Zvuk, na který míří preset.",
          "Druhý EQ, těsně před Delayem. Korekční EQ udělá vokál flat, Tone EQ mu pak dá charakter zvoleného Presetu: Warm zvedne tělo a okolí 1 kHz, Airy otevře výšky, Radio zúží pásmo atd. Bez presetu se řídí Stylem.",
          "Křivku změníte výběrem Presetu. Body jdou tahat, Alt (Option) + tažení = Q, dvojklik přidá pásmo, pravé tlačítko ho smaže. Mix určuje, kolik charakteru chcete." },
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
        { "updateBody", "Version %NEW% is available (you have %OLD%).\n\nDownload it now? The installer is saved to your Downloads folder and opens by itself. Close your DAW, click through the installer, then open the DAW again.",
                        "Je k dispozici verze %NEW% (máte %OLD%).\n\nStáhnout ji teď? Instalátor se uloží do složky Stažené soubory a sám se otevře. Zavřete DAW, proklikejte instalátor a DAW zase otevřete." },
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
        { "preset", "Preset", "Preset" },
        { "presetTip", "A goal for the sound. Fits your voice using the analysis; overwrites the modules (not the added effects).",
                       "C\xc3\xadl zvuku. P\xc5\x99izp\xc5\xafsob\xc3\xad se va\xc5\xa1" "emu hlasu podle anal\xc3\xbdzy; p\xc5\x99" "ep\xc3\xad\xc5\xa1" "e moduly (ne p\xc5\x99idan\xc3\xa9 efekty)." },
        { "fitAuto", "Auto-tune", "Auto-lad\xc4\x9bn\xc3\xad" },
        { "fitAutoTip", "Listens to the vocal and the beat while the song plays (about 8 s) and sets bands, Range, Ratio, Threshold, Attack and Release.",
                        "Poslouch\xc3\xa1 vok\xc3\xa1l a beat, zat\xc3\xadmco hraje p\xc3\xadsni\xc4\x8dka (asi 8 s), a nastav\xc3\xad p\xc3\xa1sma, Range, Ratio, Threshold, Attack a Release." },
        { "fitListening", "Listening", "Poslouch\xc3\xa1m" },
        { "fitWaitPlay", "Play the song (vocal + beat)", "Pus\xc5\xa5te p\xc3\xadsni\xc4\x8dku (vok\xc3\xa1l + beat)" },
        { "fitTuned", "Tuned automatically", "Nalad\xc4\x9bno automaticky" },
        { "fitBandClick", "Click a band to switch it on/off", "Kliknut\xc3\xadm na p\xc3\xa1smo ho zapnete/vypnete" },
        { "bandOff", "OFF", "VYP" },
        { "addBand", "+ Band", "+ P\xc3\xa1smo" },
        { "addBandTip", "Splits the widest band in two (max. 8 bands)", "Rozd\xc4\x9bl\xc3\xad nej\xc5\xa1ir\xc5\xa1\xc3\xad p\xc3\xa1smo na dv\xc4\x9b (max. 8 p\xc3\xa1sem)" },
        { "wholeBeat", "1 band = the whole beat ducks", "1 p\xc3\xa1smo = uh\xc3\xbd" "b\xc3\xa1 cel\xc3\xbd beat" },
        { "limit", "Limit", "Limit" },
        { "fitDragHint", "Drag lines = band edges \xc2\xb7 drag in a band = Limit", "T\xc3\xa1hn\xc4\x9bte \xc4\x8d\xc3\xa1ry = hranice \xc2\xb7 t\xc3\xa1hn\xc4\x9bte v p\xc3\xa1smu = Limit" },
        { "dynamic", "Dynamic", "Dynamic" },
        { "dynTip", "Dynamic band: it only moves (by Range) when this frequency goes above Threshold",
                    "Dynamick\xc3\xa9 p\xc3\xa1smo: pohne se (o Range) jen kdy\xc5\xbe tato frekvence p\xc5\x99" "ekro\xc4\x8d\xc3\xad Threshold" },
        { "bandN", "Band", "P\xc3\xa1smo" },
        { "eqNoBand", "Click a point to edit it \xc2\xb7 double-click to add a band (max. 8)", "Klikn\xc4\x9bte na bod pro \xc3\xbapravy \xc2\xb7 dvojklik p\xc5\x99id\xc3\xa1 p\xc3\xa1smo (max. 8)" },
        { "removeBand", "Remove band", "Smazat p\xc3\xa1smo" },
        { "eqFull", "All 8 bands are in use", "V\xc5\xa1" "ech 8 p\xc3\xa1sem je obsazen\xc3\xbd" "ch" },
        { "mute", "Mute", "Mute" }, { "solo", "Solo", "Solo" },
        { "msTip", "M = mute this band of the beat, S = hear only this band (to check the ducking). Not saved with the project.",
                   "M = ztlumit toto p\xc3\xa1smo beatu, S = poslouchat jen toto p\xc3\xa1smo (kontrola duckingu). Neukl\xc3\xa1" "d\xc3\xa1 se do projektu." },
        { "bySilentone", "by silenTone.", "by silenTone." },
        { "whatsNew", "What's new", "Co je nov\xc3\xa9ho" },
        { "eqFound", "EQ bands to straighten", "EQ p\xc3\xa1sma k narovn\xc3\xa1n\xc3\xad" },
        { "qHint", "Alt/Option + drag = Q", "Alt/Option + tažení = Q" },
        { "unitsTip", "Level units: dBFS (peak) or LUFS (perceived loudness, EBU R128)", "Jednotky úrovně: dBFS (špička) nebo LUFS (vnímaná hlasitost, EBU R128)" },
    };
    for (auto& e : table)
        if (std::strcmp (e.key, key) == 0)
            return juce::String::fromUTF8 (lang == Lang::CZ ? e.cz : e.en);
    return key;
}
} // namespace nv

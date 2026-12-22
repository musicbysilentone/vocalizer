#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace nv
{
    enum class Lang { EN = 0, CZ = 1 };

    enum Module { Input = 0, EQ, DeEss, Comp, Sat, Delay, Reverb, Stereo, MixFit, Tone, NumModules };

    enum class Unit { dB, Hz, ms, Percent, Ratio, Note, Plain, SatType, FitMode, Reduction, Q, OnOff, Count, EqType };

    struct ParamDef
    {
        const char* id;
        const char* en;
        const char* cz;
        float min, max, def, centre;   // centre: value shown in the middle of the control (for skew); <= min = linear
        Unit unit;
        int module;
        bool simple;   // shown in Simple view
        bool tile;     // shown as a knob on the module tile
    };

    // Every adjustable parameter, grouped by module, in display order.
    const std::vector<ParamDef>& paramDefs();

    // Parameters of one module, in display order.
    std::vector<const ParamDef*> paramsOf (int module);
    const ParamDef* findDef (const juce::String& id);

    juce::String onParamId (int module);          // "in_on", "eq_on", ...
    juce::String formatValue (const ParamDef& d, float v);

    // Global (non-module) parameters
    namespace id
    {
        inline constexpr const char* autoAmount = "auto_amt";
        inline constexpr const char* character  = "character";
        inline constexpr const char* outGain    = "out_gain";
        inline constexpr const char* bypass     = "bypass";
        inline constexpr const char* style      = "style";
        inline constexpr const char* preset     = "preset";
    }

    inline constexpr int numCharacters = 4; // Natural, Warm, Bright, Airy
    inline constexpr int numStyles = 5;     // Pop, R&B, Hip-hop, Rock, Acoustic
    inline constexpr const char* styleNames[] = { "Pop", "R&B", "Hip-hop", "Rock", "Acoustic" };
    inline constexpr const char* satTypeNames[] = { "Tube", "Overdrive" };
    inline constexpr const char* fitModeNames[] = { "Sidechain", "Frequency" };
    // Parametric EQ (corrective EQ "eq" and the preset-driven Tone EQ "te"): up to 8 bands each
    inline constexpr int maxEqBands = 8;
    enum EqType { EqBell = 0, EqLowShelf, EqHighShelf, EqLowCut, EqHighCut, NumEqTypes };
    juce::String eqParamId (const char* prefix, int band, const char* field);   // "eq3_gain"; band < 0 -> "eq_mix"

    // Presets: a goal for the sound; applied on top of the analysis (so they fit any voice)
    struct PresetInfo { const char* en; const char* cz; const char* goalEn; const char* goalCz; };
    inline constexpr int numPresets = 9;   // 0 = none (style only)
    const PresetInfo& presetInfo (int index);
    juce::String fitBandParamId (int band);    // "mf_e0".."mf_e7"  band on/off
    juce::String fitLimitParamId (int band);   // "mf_l0".."mf_l7"  max. gain reduction
    juce::String fitXoverParamId (int index);  // "mf_x1".."mf_x7"  crossover between band index and index+1

    inline constexpr float delayBeats[] = { 1.0f, 0.75f, 0.5f, 0.25f, 1.5f, 2.0f };
    inline constexpr const char* delayNames[] = { "1/4", "1/8 D", "1/8", "1/16", "1/4 D", "1/2" };

    // ---------- extra effects (added by the user, any number of each type, any position) ----------
    inline constexpr int numSlots = 8;        // extra effect slots
    inline constexpr int slotParams = 12;     // generic 0..1 parameters per slot, meaning depends on the type
    enum FxType { FxNone = 0, FxEQ, FxGate, FxComp, FxDeEss, FxSat, FxDelay, FxReverb, NumFxTypes };
    struct FxTypeSpec
    {
        const char* en; const char* cz;
        std::vector<ParamDef> params;          // id = pseudo id (used for formatting only)
        int tileParam;                         // knob on the tile
        int helpModule;                        // core module whose help text fits
    };
    const FxTypeSpec& fxSpec (int type);
    juce::String slotParamId (int slot, int index);   // "x1_p0"
    juce::String slotOnId (int slot);                 // "x1_on"
    float fxToValue (const ParamDef& d, float norm);  // 0..1 -> real value
    float fxToNorm (const ParamDef& d, float value);
    juce::NormalisableRange<float> rangeOf (const ParamDef& d);

    // Item ids of the processing order: core modules 0..Stereo, extra slot k = slotItemBase + k
    inline constexpr int slotItemBase = 16;
    inline constexpr int maxOrder = 24;

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout (std::array<std::atomic<int>, numSlots>* slotTypes);

    // ---------- translated texts ----------
    struct ModuleText { const char* name; const char* shortText; const char* what; const char* tip; };
    const ModuleText& moduleText (int module, Lang lang);

    // Generic UI strings
    juce::String tr (const char* key, Lang lang);
}

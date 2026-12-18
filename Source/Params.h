#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace nv
{
    enum class Lang { EN = 0, CZ = 1 };

    enum Module { Input = 0, EQ, DeEss, Comp, Sat, Delay, Reverb, Stereo, MixFit, NumModules };

    enum class Unit { dB, Hz, ms, Percent, Ratio, Note, Plain, SatType, FitMode, Reduction };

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
    }

    inline constexpr int numCharacters = 4; // Natural, Warm, Bright, Airy
    inline constexpr int numStyles = 5;     // Pop, R&B, Hip-hop, Rock, Acoustic
    inline constexpr const char* styleNames[] = { "Pop", "R&B", "Hip-hop", "Rock", "Acoustic" };
    inline constexpr const char* satTypeNames[] = { "Tube", "Overdrive" };
    inline constexpr const char* fitModeNames[] = { "Sidechain", "Frequency" };
    inline constexpr float delayBeats[] = { 1.0f, 0.75f, 0.5f, 0.25f, 1.5f, 2.0f };
    inline constexpr const char* delayNames[] = { "1/4", "1/8 D", "1/8", "1/16", "1/4 D", "1/2" };

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // ---------- translated texts ----------
    struct ModuleText { const char* name; const char* shortText; const char* what; const char* tip; };
    const ModuleText& moduleText (int module, Lang lang);

    // Generic UI strings
    juce::String tr (const char* key, Lang lang);
}

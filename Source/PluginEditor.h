#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "LookAndFeel.h"

namespace nv::ui { class Content; }

class VocalizerEditor : public juce::AudioProcessorEditor
{
public:
    explicit VocalizerEditor (VocalizerProcessor&);
    ~VocalizerEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int baseW = 1200, baseH = 760;

private:
    VocalizerProcessor& proc;
    nv::ui::LookAndFeel lnf;
    std::unique_ptr<nv::ui::Content> content;
    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalizerEditor)
};

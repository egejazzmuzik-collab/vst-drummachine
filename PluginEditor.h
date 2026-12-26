#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ResonixDrumAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ResonixDrumAudioProcessorEditor(ResonixDrumAudioProcessor&);
    ~ResonixDrumAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    ResonixDrumAudioProcessor& audioProcessor;
    std::array<juce::TextButton, 16> padButtons;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonixDrumAudioProcessorEditor)
};

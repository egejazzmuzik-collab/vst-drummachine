#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ResonixDrumAudioProcessorEditor final
    : public juce::AudioProcessorEditor
{
public:
    explicit ResonixDrumAudioProcessorEditor(
        ResonixDrumAudioProcessor& processor);

    ~ResonixDrumAudioProcessorEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    ResonixDrumAudioProcessor& audioProcessor;

    juce::TextButton padButtons[16];
    juce::TextButton loadButton;

    juce::Label infoLabel;

    int selectedPad = 0;

    std::unique_ptr<juce::FileChooser> fileChooser;

    void updateInfoLabel();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ResonixDrumAudioProcessorEditor)
};

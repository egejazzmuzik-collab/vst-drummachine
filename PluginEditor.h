
#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class RESONIX_DRUMAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit RESONIX_DRUMAudioProcessorEditor(
        RESONIX_DRUMAudioProcessor& processor);

    ~RESONIX_DRUMAudioProcessorEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    RESONIX_DRUMAudioProcessor& audioProcessor;

    juce::TextButton padButtons[16];
    juce::TextButton loadButton { "LOAD WAV" };
    juce::Label statusLabel;

    std::unique_ptr<juce::FileChooser> fileChooser;

    int selectedPad = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        RESONIX_DRUMAudioProcessorEditor)
};

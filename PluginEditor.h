#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ResonixDrumAudioProcessorEditor final
    : public juce::AudioProcessorEditor,
      public juce::FileDragAndDropTarget
{
public:
    explicit ResonixDrumAudioProcessorEditor(
        ResonixDrumAudioProcessor& processor);

    ~ResonixDrumAudioProcessorEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Drag and drop
    bool isInterestedInFileDrag(
        const juce::StringArray& files) override;

    void filesDropped(
        const juce::StringArray& files,
        int x,
        int y) override;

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

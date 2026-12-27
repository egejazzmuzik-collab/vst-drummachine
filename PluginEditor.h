
#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ResonixDrumAudioProcessorEditor final
    : public juce::AudioProcessorEditor,
      public juce::FileDragAndDropTarget,
      private juce::Timer
{
public:
    explicit ResonixDrumAudioProcessorEditor(
        ResonixDrumAudioProcessor& processor);

    ~ResonixDrumAudioProcessorEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    bool isInterestedInFileDrag(
        const juce::StringArray& files) override;

    void filesDropped(
        const juce::StringArray& files,
        int x,
        int y) override;

private:
    ResonixDrumAudioProcessor& audioProcessor;

    // 16 pad buttons
    juce::TextButton padButtons[16];

    // Sample loading and information
    juce::TextButton loadButton;
    juce::Label infoLabel;

    // Transport
    juce::TextButton playButton { "PLAY" };
    juce::TextButton stopButton { "STOP" };

    // BPM
    juce::Label bpmLabel;
    juce::Slider bpmSlider;

    // Selected pad sequencer
    juce::TextButton stepButtons[16];

    // Selected pad
    int selectedPad = 0;

    // Current sequencer step
    int displayedStep = -1;

    // File chooser
    std::unique_ptr<juce::FileChooser> fileChooser;

    // Interface functions
    void selectPad(int pad);
    void updatePadDisplay();
    void updateInfoLabel();
    void updateStepDisplay();

    // Timer
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ResonixDrumAudioProcessorEditor)
};

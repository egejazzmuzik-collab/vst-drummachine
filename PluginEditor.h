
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

    // Pad controls
    juce::TextButton padButtons[16];
    juce::TextButton loadButton;
    juce::Label infoLabel;

    // Transport controls
    juce::TextButton playButton { "PLAY" };
    juce::TextButton stopButton { "STOP" };

    // BPM controls
    juce::Label bpmLabel;
    juce::Slider bpmSlider;

    // Sequencer controls
    juce::TextButton stepButtons[16][16];

    int selectedPad = 0;
    int displayedStep = -1;

    std::unique_ptr<juce::FileChooser> fileChooser;

    void updateInfoLabel();
    void timerCallback() override;
    void updateStepDisplay();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ResonixDrumAudioProcessorEditor)
};

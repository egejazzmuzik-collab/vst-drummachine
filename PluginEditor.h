#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>

class ResonixDrumAudioProcessorEditor final
    : public juce::AudioProcessorEditor,
      public juce::FileDragAndDropTarget,
      private juce::Timer
{
public:
    explicit ResonixDrumAudioProcessorEditor(ResonixDrumAudioProcessor& processor);
    ~ResonixDrumAudioProcessorEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    ResonixDrumAudioProcessor& audioProcessor;

    juce::TextButton padButtons[16];
    int selectedPad = 0;

    juce::TextButton loadButton { "LOAD SAMPLE" };
    juce::TextButton savePresetButton { "SAVE PRESET" };
    juce::TextButton loadPresetButton { "LOAD PRESET" };
    juce::Label infoLabel;
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<juce::FileChooser> presetChooser;

    juce::TextButton browseFolderButton { "BROWSE" };
    juce::TextButton previewButton { "PREVIEW" };
    juce::TextButton stopPreviewButton { "STOP" };
    juce::TextButton loadBrowserSampleButton { "LOAD TO PAD" };
    juce::ComboBox browserFileBox;
    juce::Label browserTitleLabel, browserFolderLabel, browserStatusLabel;
    juce::File browserDirectory;
    juce::Array<juce::File> browserFiles;
    std::unique_ptr<juce::FileChooser> browserFolderChooser;

    juce::TextButton playButton { "PLAY" }, stopButton { "STOP" };
    juce::Label bpmLabel;
    juce::Slider bpmSlider;
    juce::TextButton stepButtons[16];
    int displayedStep = -1;

    static constexpr int NUM_CONTROLS = 13;
    juce::Slider parameterSliders[NUM_CONTROLS];
    juce::Label parameterLabels[NUM_CONTROLS], parameterValueLabels[NUM_CONTROLS];
    std::array<ResonixDrumAudioProcessor::PadParameter, NUM_CONTROLS> parameterTypes {
        ResonixDrumAudioProcessor::PadParameter::Gain,
        ResonixDrumAudioProcessor::PadParameter::Pitch,
        ResonixDrumAudioProcessor::PadParameter::Pan,
        ResonixDrumAudioProcessor::PadParameter::Gate,
        ResonixDrumAudioProcessor::PadParameter::Attack,
        ResonixDrumAudioProcessor::PadParameter::Hold,

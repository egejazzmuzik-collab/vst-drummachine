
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

    // =================================================
    // PADS
    // =================================================

    juce::TextButton padButtons[16];

    int selectedPad = 0;

    // =================================================
    // SAMPLE
    // =================================================

    juce::TextButton loadButton;
    juce::Label infoLabel;

    std::unique_ptr<juce::FileChooser> fileChooser;

    // =================================================
    // TRANSPORT
    // =================================================

    juce::TextButton playButton { "PLAY" };
    juce::TextButton stopButton { "STOP" };

    juce::Label bpmLabel;
    juce::Slider bpmSlider;

    // =================================================
    // SEQUENCER
    // =================================================

    juce::TextButton stepButtons[16];

    int displayedStep = -1;

    // =================================================
    // PAD PARAMETERS
    // =================================================

    static constexpr int NUM_CONTROLS = 13;

    juce::Slider parameterSliders[NUM_CONTROLS];
    juce::Label parameterLabels[NUM_CONTROLS];

    juce::Label parameterValueLabels[NUM_CONTROLS];

    std::array<ResonixDrumAudioProcessor::PadParameter,
               NUM_CONTROLS> parameterTypes
    {
        ResonixDrumAudioProcessor::PadParameter::Gain,
        ResonixDrumAudioProcessor::PadParameter::Pitch,
        ResonixDrumAudioProcessor::PadParameter::Pan,
        ResonixDrumAudioProcessor::PadParameter::Gate,
        ResonixDrumAudioProcessor::PadParameter::Attack,
        ResonixDrumAudioProcessor::PadParameter::Hold,
        ResonixDrumAudioProcessor::PadParameter::Decay,
        ResonixDrumAudioProcessor::PadParameter::Sustain,
        ResonixDrumAudioProcessor::PadParameter::Release,
        ResonixDrumAudioProcessor::PadParameter::SampleStart,
        ResonixDrumAudioProcessor::PadParameter::SampleEnd,
        ResonixDrumAudioProcessor::PadParameter::FilterCutoff,
        ResonixDrumAudioProcessor::PadParameter::FilterResonance
    };

    std::array<juce::String, NUM_CONTROLS> parameterNames
    {
        "GAIN",
        "PITCH",
        "PAN",
        "GATE",
        "ATTACK",
        "HOLD",
        "DECAY",
        "SUSTAIN",
        "RELEASE",
        "SAMPLE START",
        "SAMPLE END",
        "FILTER CUTOFF",
        "RESONANCE"
    };

    // =================================================
    // INTERFACE FUNCTIONS
    // =================================================

    void selectPad(int pad);

    void updatePadDisplay();
    void updateInfoLabel();
    void updateStepDisplay();

    void setupParameterControls();
    void updateParameterDisplay();
    void updateParameterValueLabel(int controlIndex);

    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ResonixDrumAudioProcessorEditor)
};

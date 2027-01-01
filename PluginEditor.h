#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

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

    // Drag and drop
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    ResonixDrumAudioProcessor& audioProcessor;

    static constexpr int NUM_CONTROLS = 13;
    static constexpr int NUM_PAD_EFFECT_CONTROLS = 10;
    static constexpr int NUM_GLOBAL_EFFECT_CONTROLS = 9;

    int selectedPad = 0;
    int displayedStep = -2;

    // Pad buttons
    juce::TextButton padButtons[16];

    // Direct sample loading
    juce::TextButton loadButton;
    juce::Label infoLabel;
    std::unique_ptr<juce::FileChooser> fileChooser;

    // Sample browser
    juce::Label browserTitleLabel;
    juce::TextButton browseFolderButton;
    juce::Label browserFolderLabel;
    juce::ComboBox browserFileBox;
    juce::TextButton previewButton;
    juce::TextButton stopPreviewButton;
    juce::TextButton loadBrowserSampleButton;
    juce::Label browserStatusLabel;

    juce::File browserDirectory;
    juce::Array<juce::File> browserFiles;
    std::unique_ptr<juce::FileChooser> browserFolderChooser;

    // Sequencer and transport
    juce::TextButton playButton { "PLAY" };
    juce::TextButton stopButton { "STOP" };
    juce::Label bpmLabel;
    juce::Slider bpmSlider;
    juce::TextButton stepButtons[16];

    // Basic pad parameters
    juce::Slider parameterSliders[NUM_CONTROLS];
    juce::Label parameterLabels[NUM_CONTROLS];
    juce::Label parameterValueLabels[NUM_CONTROLS];

    std::array<ResonixDrumAudioProcessor::PadParameter, NUM_CONTROLS> parameterTypes {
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

    std::array<juce::String, NUM_CONTROLS> parameterNames {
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
        "FILTER RESONANCE"
    };

    // Per-pad effects
    juce::Slider padEffectSliders[NUM_PAD_EFFECT_CONTROLS];
    juce::Label padEffectLabels[NUM_PAD_EFFECT_CONTROLS];
    juce::Label padEffectValueLabels[NUM_PAD_EFFECT_CONTROLS];

    std::array<ResonixDrumAudioProcessor::PadEffectParameter, NUM_PAD_EFFECT_CONTROLS> padEffectTypes {
        ResonixDrumAudioProcessor::PadEffectParameter::EqLow,
        ResonixDrumAudioProcessor::PadEffectParameter::EqMid,
        ResonixDrumAudioProcessor::PadEffectParameter::EqHigh,
        ResonixDrumAudioProcessor::PadEffectParameter::SaturationDrive,
        ResonixDrumAudioProcessor::PadEffectParameter::SaturationTone,
        ResonixDrumAudioProcessor::PadEffectParameter::SaturationMix,
        ResonixDrumAudioProcessor::PadEffectParameter::TransientAttack,
        ResonixDrumAudioProcessor::PadEffectParameter::TransientSustain,
        ResonixDrumAudioProcessor::PadEffectParameter::ReverbSend,
        ResonixDrumAudioProcessor::PadEffectParameter::DelaySend
    };

    std::array<juce::String, NUM_PAD_EFFECT_CONTROLS> padEffectNames {
        "EQ LOW",
        "EQ MID",
        "EQ HIGH",
        "SAT DRIVE",
        "SAT TONE",
        "SAT MIX",
        "TRANSIENT ATTACK",
        "TRANSIENT SUSTAIN",
        "REVERB SEND",
        "DELAY SEND"
    };

    // Global effects
    juce::Slider globalEffectSliders[NUM_GLOBAL_EFFECT_CONTROLS];
    juce::Label globalEffectLabels[NUM_GLOBAL_EFFECT_CONTROLS];
    juce::Label globalEffectValueLabels[NUM_GLOBAL_EFFECT_CONTROLS];

    std::array<ResonixDrumAudioProcessor::GlobalEffectParameter, NUM_GLOBAL_EFFECT_CONTROLS> globalEffectTypes {
        ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbRoom,
        ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbDecay,
        ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbSize,
        ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbDamping,
        ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbMix,
        ResonixDrumAudioProcessor::GlobalEffectParameter::DelayTime,
        ResonixDrumAudioProcessor::GlobalEffectParameter::DelayFeedback,
        ResonixDrumAudioProcessor::GlobalEffectParameter::DelayPingPong,
        ResonixDrumAudioProcessor::GlobalEffectParameter::DelayMix
    };

    std::array<juce::String, NUM_GLOBAL_EFFECT_CONTROLS> globalEffectNames {
        "ROOM",
        "DECAY",
        "SIZE",
        "DAMPING",
        "REVERB MIX",
        "TIME",
        "FEEDBACK",
        "PING PONG",
        "DELAY MIX"
    };

    // Pad and display helpers
    void selectPad(int pad);
    void updatePadDisplay();
    void updateInfoLabel();
    void updateStepDisplay();

    // Sample browser helpers
    void chooseBrowserFolder();
    void scanBrowserFolder();
    void updateBrowserDisplay();
    void previewBrowserSample();
    void stopBrowserPreview();
    void loadBrowserSample();

    static bool isSupportedAudioFile(const juce::File& file);

    // Basic parameter controls
    void setupParameterControls();
    void updateParameterDisplay();
    void updateParameterValueLabel(int index);

    // Pad effect controls
    void setupPadEffectControls();
    void updatePadEffectDisplay();
    void updatePadEffectValueLabel(int index);

    // Global effect controls
    void setupGlobalEffectControls();
    void updateGlobalEffectDisplay();
    void updateGlobalEffectValueLabel(int index);

    // Timer
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ResonixDrumAudioProcessorEditor)
};

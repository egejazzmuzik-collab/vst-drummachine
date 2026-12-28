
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
    // BASIC PAD PARAMETERS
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
    // PAD EFFECT PARAMETERS
    // =================================================

    static constexpr int NUM_PAD_EFFECT_CONTROLS = 10;

    juce::Slider padEffectSliders[NUM_PAD_EFFECT_CONTROLS];
    juce::Label padEffectLabels[NUM_PAD_EFFECT_CONTROLS];
    juce::Label padEffectValueLabels[NUM_PAD_EFFECT_CONTROLS];

    std::array<ResonixDrumAudioProcessor::PadEffectParameter,
               NUM_PAD_EFFECT_CONTROLS> padEffectTypes
    {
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

    std::array<juce::String, NUM_PAD_EFFECT_CONTROLS> padEffectNames
    {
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

    // =================================================
    // GLOBAL EFFECT PARAMETERS
    // =================================================

    static constexpr int NUM_GLOBAL_EFFECT_CONTROLS = 9;

    juce::Slider globalEffectSliders[NUM_GLOBAL_EFFECT_CONTROLS];
    juce::Label globalEffectLabels[NUM_GLOBAL_EFFECT_CONTROLS];
    juce::Label globalEffectValueLabels[NUM_GLOBAL_EFFECT_CONTROLS];

    std::array<ResonixDrumAudioProcessor::GlobalEffectParameter,
               NUM_GLOBAL_EFFECT_CONTROLS> globalEffectTypes
    {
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

    std::array<juce::String, NUM_GLOBAL_EFFECT_CONTROLS> globalEffectNames
    {
        "REVERB ROOM",
        "REVERB DECAY",
        "REVERB SIZE",
        "REVERB DAMPING",
        "REVERB MIX",

        "DELAY TIME",
        "DELAY FEEDBACK",
        "PING PONG",
        "DELAY MIX"
    };

    // =================================================
    // INTERFACE FUNCTIONS
    // =================================================

    void selectPad(int pad);

    void updatePadDisplay();
    void updateInfoLabel();
    void updateStepDisplay();

    // Basic controls
    void setupParameterControls();
    void updateParameterDisplay();
    void updateParameterValueLabel(int controlIndex);

    // Pad effects
    void setupPadEffectControls();
    void updatePadEffectDisplay();
    void updatePadEffectValueLabel(int controlIndex);

    // Global effects
    void setupGlobalEffectControls();
    void updateGlobalEffectDisplay();
    void updateGlobalEffectValueLabel(int controlIndex);

    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ResonixDrumAudioProcessorEditor)
};

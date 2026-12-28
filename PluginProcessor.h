
#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>

class ResonixDrumAudioProcessor : public juce::AudioProcessor
{
public:
    ResonixDrumAudioProcessor();
    ~ResonixDrumAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(
        juce::AudioBuffer<float>& buffer,
        juce::MidiBuffer& midiMessages) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // =================================================
    // PAD CONTROLS
    // =================================================

    void triggerPad(int pad);

    bool loadSample(int pad, const juce::File& file);
    juce::String getSampleName(int pad) const;
    juce::File getSampleFile(int pad) const;

    // =================================================
    // PRESET FILES
    // =================================================

    bool savePresetToFile(const juce::File& file);
    bool loadPresetFromFile(const juce::File& file);

    // =================================================
    // SAMPLE BROWSER
    // =================================================

    bool loadSamplePreview(const juce::File& file);
    void stopSamplePreview();
    bool isSamplePreviewPlaying() const;

    // =================================================
    // BASIC PAD PARAMETERS
    // =================================================

    enum class PadParameter
    {
        Gain,
        Pitch,
        Pan,
        Gate,
        Attack,
        Hold,
        Decay,
        Sustain,
        Release,
        SampleStart,
        SampleEnd,
        FilterCutoff,
        FilterResonance
    };

    struct PadSettings
    {
        float gain = 0.8f;
        float pitch = 0.0f;
        float pan = 0.0f;

        float gate = 1000.0f;

        float attack = 0.0f;
        float hold = 0.0f;
        float decay = 100.0f;
        float sustain = 1.0f;
        float release = 100.0f;

        float sampleStart = 0.0f;
        float sampleEnd = 1.0f;

        float filterCutoff = 20000.0f;
        float filterResonance = 0.1f;
    };

    void setPadParameter(
        int pad,
        PadParameter parameter,
        float value);

    float getPadParameter(
        int pad,
        PadParameter parameter) const;

    PadSettings getPadSettings(int pad) const;

    // =================================================
    // PAD EFFECT PARAMETERS
    // =================================================

    enum class PadEffectParameter
    {
        EqLow,
        EqMid,
        EqHigh,

        SaturationDrive,
        SaturationTone,
        SaturationMix,

        TransientAttack,
        TransientSustain,

        ReverbSend,
        DelaySend
    };

    struct PadEffectSettings
    {
        float eqLow = 0.0f;
        float eqMid = 0.0f;
        float eqHigh = 0.0f;

        float saturationDrive = 0.0f;
        float saturationTone = 0.5f;
        float saturationMix = 0.0f;

        float transientAttack = 0.0f;
        float transientSustain = 0.0f;

        float reverbSend = 0.0f;
        float delaySend = 0.0f;
    };

    void setPadEffectParameter(
        int pad,
        PadEffectParameter parameter,
        float value);

    float getPadEffectParameter(
        int pad,
        PadEffectParameter parameter) const;

    PadEffectSettings getPadEffectSettings(int pad) const;

    // =================================================
    // GLOBAL REVERB AND DELAY PARAMETERS
    // =================================================

    enum class GlobalEffectParameter
    {
        ReverbRoom,
        ReverbDecay,
        ReverbSize,
        ReverbDamping,
        ReverbMix,

        DelayTime,
        DelayFeedback,
        DelayPingPong,
        DelayMix
    };

    struct GlobalEffectSettings
    {
        float reverbRoom = 0.5f;
        float reverbDecay = 2.0f;
        float reverbSize = 0.5f;
        float reverbDamping = 0.5f;
        float reverbMix = 0.0f;

        float delayTime = 350.0f;
        float delayFeedback = 0.35f;
        float delayPingPong = 0.0f;
        float delayMix = 0.0f;
    };

    void setGlobalEffectParameter(
        GlobalEffectParameter parameter,
        float value);

    float getGlobalEffectParameter(
        GlobalEffectParameter parameter) const;

    GlobalEffectSettings getGlobalEffectSettings() const;

    // =================================================
    // SEQUENCER CONTROLS
    // =================================================

    void setSequencerPlaying(bool shouldPlay);
    bool isSequencerPlaying() const;

    void setBpm(double newBpm);
    double getBpm() const;

    void setStep(int pad, int step, bool enabled);
    bool getStep(int pad, int step) const;

    int getCurrentStep() const;

private:
    static constexpr int NUM_PADS = 16;
    static constexpr int NUM_STEPS = 16;

    // =================================================
    // SAMPLE STORAGE
    // =================================================

    juce::AudioFormatManager formatManager;

    std::array<juce::AudioBuffer<float>, NUM_PADS> samples;
    std::array<double, NUM_PADS> sampleRates {};

    std::array<double, NUM_PADS> voicePositions {};
    std::array<double, NUM_PADS> phases {};

    std::array<float, NUM_PADS> voiceLevels {};
    std::array<bool, NUM_PADS> voiceActive {};

    std::array<std::atomic<bool>, NUM_PADS> pendingTriggers;

    std::array<juce::String, NUM_PADS> sampleNames;
    std::array<juce::File, NUM_PADS> sampleFiles;

    // =================================================
    // SAMPLE PREVIEW ENGINE
    // =================================================

    juce::AudioBuffer<float> previewBuffer;

    double previewSampleRate = 44100.0;
    double previewPosition = 0.0;

    std::atomic<bool> previewTriggerRequested { false };
    std::atomic<bool> previewPlaying { false };

    // =================================================
    // BASIC PAD SETTINGS
    // =================================================

    struct AtomicPadSettings
    {
        std::atomic<float> gain { 0.8f };
        std::atomic<float> pitch { 0.0f };
        std::atomic<float> pan { 0.0f };

        std::atomic<float> gate { 1000.0f };

        std::atomic<float> attack { 0.0f };
        std::atomic<float> hold { 0.0f };
        std::atomic<float> decay { 100.0f };
        std::atomic<float> sustain { 1.0f };
        std::atomic<float> release { 100.0f };

        std::atomic<float> sampleStart { 0.0f };
        std::atomic<float> sampleEnd { 1.0f };

        std::atomic<float> filterCutoff { 20000.0f };
        std::atomic<float> filterResonance { 0.1f };
    };

    std::array<AtomicPadSettings, NUM_PADS> padSettings;

    // =================================================
    // PAD EFFECT SETTINGS
    // =================================================

    struct AtomicPadEffectSettings
    {
        std::atomic<float> eqLow { 0.0f };
        std::atomic<float> eqMid { 0.0f };
        std::atomic<float> eqHigh { 0.0f };

        std::atomic<float> saturationDrive { 0.0f };
        std::atomic<float> saturationTone { 0.5f };
        std::atomic<float> saturationMix { 0.0f };

        std::atomic<float> transientAttack { 0.0f };
        std::atomic<float> transientSustain { 0.0f };

        std::atomic<float> reverbSend { 0.0f };
        std::atomic<float> delaySend { 0.0f };
    };

    std::array<AtomicPadEffectSettings, NUM_PADS> padEffectSettings;

    // =================================================
    // GLOBAL EFFECT SETTINGS
    // =================================================

    struct AtomicGlobalEffectSettings
    {
        std::atomic<float> reverbRoom { 0.5f };
        std::atomic<float> reverbDecay { 2.0f };
        std::atomic<float> reverbSize { 0.5f };
        std::atomic<float> reverbDamping { 0.5f };
        std::atomic<float> reverbMix { 0.0f };

        std::atomic<float> delayTime { 350.0f };
        std::atomic<float> delayFeedback { 0.35f };
        std::atomic<float> delayPingPong { 0.0f };
        std::atomic<float> delayMix { 0.0f };
    };

    AtomicGlobalEffectSettings globalEffectSettings;

    // =================================================
    // ENVELOPE ENGINE
    // =================================================

    std::array<float, NUM_PADS> envelopeLevels {};
    std::array<int, NUM_PADS> envelopeStages {};
    std::array<double, NUM_PADS> envelopeTimers {};

    // =================================================
    // BASIC FILTER ENGINE
    // =================================================

    std::array<float, NUM_PADS> filterLeft {};
    std::array<float, NUM_PADS> filterRight {};

    // =================================================
    // EQ FILTER STATE
    // =================================================

    struct BiquadState
    {
        float x1 = 0.0f;
        float x2 = 0.0f;
        float y1 = 0.0f;
        float y2 = 0.0f;
    };

    std::array<
        std::array<std::array<BiquadState, 2>, 3>,
        NUM_PADS
    > eqStates {};

    // =================================================
    // SATURATION STATE
    // =================================================

    std::array<float, NUM_PADS> saturationToneLeft {};
    std::array<float, NUM_PADS> saturationToneRight {};

    // =================================================
    // TRANSIENT SHAPER STATE
    // =================================================

    std::array<float, NUM_PADS> transientEnvelopeLeft {};
    std::array<float, NUM_PADS> transientEnvelopeRight {};

    std::array<float, NUM_PADS> transientPreviousLeft {};
    std::array<float, NUM_PADS> transientPreviousRight {};

    // =================================================
    // REVERB ENGINE
    // =================================================

    std::array<std::vector<float>, 4> reverbBuffersLeft;
    std::array<std::vector<float>, 4> reverbBuffersRight;

    std::array<int, 4> reverbPositions {};

    std::array<float, 4> reverbDampingLeft {};
    std::array<float, 4> reverbDampingRight {};

    // =================================================
    // DELAY ENGINE
    // =================================================

    std::vector<float> delayBufferLeft;
    std::vector<float> delayBufferRight;

    int delayWritePosition = 0;

    // =================================================
    // SEQUENCER PATTERN
    // =================================================

    std::array<
        std::array<std::atomic<bool>, NUM_STEPS>,
        NUM_PADS
    > sequencerPattern;

    std::atomic<bool> sequencerPlaying { false };
    std::atomic<double> bpm { 120.0 };

    std::atomic<int> currentSequencerStep { -1 };
    std::atomic<bool> sequencerResetRequested { false };

    // =================================================
    // AUDIO THREAD
    // =================================================

    double samplesUntilNextStep = 0.0;
    double outputSampleRate = 44100.0;

    mutable juce::CriticalSection sampleLock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ResonixDrumAudioProcessor)
};

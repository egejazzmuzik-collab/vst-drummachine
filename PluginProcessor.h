
#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>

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

    // =================================================
    // PAD PARAMETERS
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

    juce::AudioFormatManager formatManager;

    // =================================================
    // SAMPLE STORAGE
    // =================================================

    std::array<juce::AudioBuffer<float>, NUM_PADS> samples;
    std::array<double, NUM_PADS> sampleRates {};

    std::array<double, NUM_PADS> voicePositions {};
    std::array<double, NUM_PADS> phases {};

    std::array<float, NUM_PADS> voiceLevels {};
    std::array<bool, NUM_PADS> voiceActive {};

    std::array<std::atomic<bool>, NUM_PADS> pendingTriggers;

    std::array<juce::String, NUM_PADS> sampleNames;

    // =================================================
    // INDIVIDUAL PAD PARAMETERS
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
    // ENVELOPE ENGINE
    // =================================================

    std::array<float, NUM_PADS> envelopeLevels {};
    std::array<int, NUM_PADS> envelopeStages {};
    std::array<double, NUM_PADS> envelopeTimers {};

    // =================================================
    // FILTER ENGINE
    // =================================================

    std::array<float, NUM_PADS> filterLeft {};
    std::array<float, NUM_PADS> filterRight {};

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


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

    // Pad controls
    void triggerPad(int pad);
    bool loadSample(int pad, const juce::File& file);
    juce::String getSampleName(int pad) const;

    // Sequencer controls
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

    // Sample storage
    std::array<juce::AudioBuffer<float>, NUM_PADS> samples;
    std::array<double, NUM_PADS> sampleRates {};
    std::array<double, NUM_PADS> voicePositions {};
    std::array<double, NUM_PADS> phases {};
    std::array<float, NUM_PADS> voiceLevels {};
    std::array<bool, NUM_PADS> voiceActive {};

    std::array<std::atomic<bool>, NUM_PADS> pendingTriggers;
    std::array<juce::String, NUM_PADS> sampleNames;

    // Sequencer pattern: 16 pads x 16 steps
    std::array<
        std::array<std::atomic<bool>, NUM_STEPS>,
        NUM_PADS
    > sequencerPattern;

    // Sequencer transport
    std::atomic<bool> sequencerPlaying { false };
    std::atomic<double> bpm { 120.0 };

    std::atomic<int> currentSequencerStep { -1 };
    std::atomic<bool> sequencerResetRequested { false };

    // Audio-thread timing
    double samplesUntilNextStep = 0.0;

    double outputSampleRate = 44100.0;

    mutable juce::CriticalSection sampleLock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ResonixDrumAudioProcessor)
};

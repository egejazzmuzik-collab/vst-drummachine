
#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cstdint>

class ResonixDrumAudioProcessor final : public juce::AudioProcessor
{
public:
    ResonixDrumAudioProcessor();
    ~ResonixDrumAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(
        juce::AudioBuffer<float>& buffer,
        juce::MidiBuffer& midiMessages
    ) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override
    {
        return JucePlugin_Name;
    }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }

    double getTailLengthSeconds() const override
    {
        return 2.0;
    }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }

    void setCurrentProgram(int) override {}

    const juce::String getProgramName(int) override
    {
        return "Init";
    }

    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;

    void setStateInformation(
        const void* data,
        int sizeInBytes
    ) override;

    void triggerPad(int padIndex) noexcept;

private:
    struct DrumVoice
    {
        double phase = 0.0;
        float envelope = 0.0f;
        float frequency = 120.0f;
        float decay = 0.9995f;
        uint32_t noiseState = 0x12345678u;
        bool active = false;
    };

    static constexpr int numPads = 16;

    std::array<std::atomic<bool>, numPads> pendingTriggers {};
    std::array<DrumVoice, numPads> voices {};

    double currentSampleRate = 44100.0;

    float renderVoice(
        int padIndex,
        DrumVoice& voice
    ) noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        ResonixDrumAudioProcessor
    )
};

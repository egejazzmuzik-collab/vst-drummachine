
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

ResonixDrumAudioProcessor::ResonixDrumAudioProcessor()
    : juce::AudioProcessor(
        BusesProperties()
            .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    formatManager.registerBasicFormats();

    for (int i = 0; i < NUM_PADS; ++i)
    {
        const auto index = static_cast<size_t>(i);

        pendingTriggers[index].store(false);

        voicePositions[index] = 0.0;
        phases[index] = 0.0;
        voiceLevels[index] = 0.0f;
        voiceActive[index] = false;
        sampleRates[index] = 0.0;
        sampleNames[index] = "No sample";

        for (int step = 0; step < NUM_STEPS; ++step)
            sequencerPattern[index][static_cast<size_t>(step)].store(false);
    }

    sequencerPlaying.store(false);
    bpm.store(120.0);
    currentSequencerStep.store(-1);
    sequencerResetRequested.store(false);
}

void ResonixDrumAudioProcessor::prepareToPlay(
    double sampleRate,
    int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);

    outputSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

    samplesUntilNextStep = 0.0;
    currentSequencerStep.store(-1);
    sequencerResetRequested.store(true);

    for (int i = 0; i < NUM_PADS; ++i)
    {
        const auto index = static_cast<size_t>(i);

        voicePositions[index] = 0.0;
        phases[index] = 0.0;
        voiceActive[index] = false;
    }
}

void ResonixDrumAudioProcessor::releaseResources()
{
    for (int i = 0; i < NUM_PADS; ++i)
        voiceActive[static_cast<size_t>(i)] = false;
}

bool ResonixDrumAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();

    return output == juce::AudioChannelSet::mono()
        || output == juce::AudioChannelSet::stereo();
}

// =====================================================
// PAD CONTROLS
// =====================================================

void ResonixDrumAudioProcessor::triggerPad(int pad)
{
    if (pad < 0 || pad >= NUM_PADS)
        return;

    pendingTriggers[static_cast<size_t>(pad)].store(
        true, std::memory_order_release);
}

bool ResonixDrumAudioProcessor::loadSample(
    int pad,
    const juce::File& file)
{
    if (pad < 0 || pad >= NUM_PADS || !file.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(file));

    if (reader == nullptr)
        return false;

    if (reader->lengthInSamples <= 0
        || reader->lengthInSamples > 100000000
        || reader->numChannels == 0)
        return false;

    const int channelCount = static_cast<int>(
        juce::jmin(reader->numChannels, 2u));

    const int sampleCount = static_cast<int>(
        reader->lengthInSamples);

    juce::AudioBuffer<float> newSample(channelCount, sampleCount);

    if (!reader->read(
            &newSample,
            0,
            sampleCount,
            0,
            true,
            channelCount > 1))
    {
        return false;
    }

    const auto index = static_cast<size_t>(pad);

    {
        const juce::ScopedLock lock(sampleLock);

        samples[index] = std::move(newSample);
        sampleRates[index] = reader->sampleRate;
        sampleNames[index] = file.getFileName();
        voicePositions[index] = 0.0;
        voiceActive[index] = false;
    }

    return true;
}

juce::String ResonixDrumAudioProcessor::getSampleName(int pad) const
{
    if (pad < 0 || pad >= NUM_PADS)
        return {};

    const juce::ScopedLock lock(sampleLock);
    return sampleNames[static_cast<size_t>(pad)];
}

// =====================================================
// SEQUENCER CONTROLS
// =====================================================

void ResonixDrumAudioProcessor::setSequencerPlaying(bool shouldPlay)
{
    const bool wasPlaying = sequencerPlaying.exchange(
        shouldPlay, std::memory_order_acq_rel);

    if (shouldPlay && !wasPlaying)
    {
        sequencerResetRequested.store(
            true, std::memory_order_release);
    }

    if (!shouldPlay)
    {
        currentSequencerStep.store(-1, std::memory_order_release);
    }
}

bool ResonixDrumAudioProcessor::isSequencerPlaying() const
{
    return sequencerPlaying.load(std::memory_order_acquire);
}

void ResonixDrumAudioProcessor::setBpm(double newBpm)
{
    bpm.store(
        juce::jlimit(60.0, 240.0, newBpm),
        std::memory_order_release);
}

double ResonixDrumAudioProcessor::getBpm() const
{
    return bpm.load(std::memory_order_acquire);
}

void ResonixDrumAudioProcessor::setStep(
    int pad,
    int step,
    bool enabled)
{
    if (pad < 0 || pad >= NUM_PADS
        || step < 0 || step >= NUM_STEPS)
        return;

    sequencerPattern[static_cast<size_t>(pad)]
                    [static_cast<size_t>(step)]
        .store(enabled, std::memory_order_release);
}

bool ResonixDrumAudioProcessor::getStep(int pad, int step) const
{
    if (pad < 0 || pad >= NUM_PADS
        || step < 0 || step >= NUM_STEPS)
        return false;

    return sequencerPattern[static_cast<size_t>(pad)]
                           [static_cast<size_t>(step)]
        .load(std::memory_order_acquire);
}

int ResonixDrumAudioProcessor::getCurrentStep() const
{
    return currentSequencerStep.load(std::memory_order_acquire);
}

// =====================================================
// AUDIO PROCESSING
// =====================================================

void ResonixDrumAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int outputChannels = getTotalNumOutputChannels();

    for (int channel = 0; channel < outputChannels; ++channel)
        buffer.clear(channel, 0, numSamples);

    // MIDI Note 36-51 triggers Pad 1-16.
    for (const auto metadata : midiMessages)
    {
        const auto message = metadata.getMessage();

        if (message.isNoteOn())
        {
            const int pad = message.getNoteNumber() - 36;

            if (pad >= 0 && pad < NUM_PADS)
                triggerPad(pad);
        }
    }

    // Sequencer reset request.
    if (sequencerResetRequested.exchange(
            false, std::memory_order_acq_rel))
    {
        samplesUntilNextStep = 0.0;
        currentSequencerStep.store(-1, std::memory_order_release);
    }

    const juce::ScopedLock lock(sampleLock);

    const double rate = outputSampleRate > 0.0
        ? outputSampleRate : 44100.0;

    for (int sampleIndex = 0; sampleIndex < numSamples; ++sampleIndex)
    {
        // ---------------------------------------------
        // SEQUENCER CLOCK
        // ---------------------------------------------

        if (sequencerPlaying.load(std::memory_order_acquire))
        {
            if (samplesUntilNextStep <= 0.0)
            {
                int nextStep = currentSequencerStep.load(
                    std::memory_order_relaxed) + 1;

                nextStep %= NUM_STEPS;

                currentSequencerStep.store(
                    nextStep, std::memory_order_release);

                // Trigger all pads enabled on this step.
                for (int pad = 0; pad < NUM_PADS; ++pad)
                {
                    if (getStep(pad, nextStep))
                        triggerPad(pad);
                }

                // One sixteenth note = one quarter of a beat.
                const double currentBpm = bpm.load(
                    std::memory_order_acquire);

                samplesUntilNextStep =
                    rate * 60.0 / currentBpm / 4.0;
            }

            samplesUntilNextStep -= 1.0;
        }
        else
        {
            samplesUntilNextStep = 0.0;
            currentSequencerStep.store(
                -1, std::memory_order_release);
        }

        // ---------------------------------------------
        // PAD TRIGGERS
        // ---------------------------------------------

        for (int pad = 0; pad < NUM_PADS; ++pad)
        {
            const auto index = static_cast<size_t>(pad);

            if (pendingTriggers[index].exchange(
                    false, std::memory_order_acq_rel))
            {
                voicePositions[index] = 0.0;
                phases[index] = 0.0;
                voiceLevels[index] = 1.0f;
                voiceActive[index] = true;
            }
        }

        // ---------------------------------------------
        // SAMPLE PLAYBACK AND MIXING
        // ---------------------------------------------

        float mixLeft = 0.0f;
        float mixRight = 0.0f;

        for (int pad = 0; pad < NUM_PADS; ++pad)
        {
            const auto index = static_cast<size_t>(pad);

            if (!voiceActive[index])
                continue;

            auto& source = samples[index];
            const int sourceLength = source.getNumSamples();

            if (sourceLength > 1 && sampleRates[index] > 0.0)
            {
                const int position = static_cast<int>(
                    voicePositions[index]);

                if (position >= sourceLength - 1)
                {
                    voiceActive[index] = false;
                    continue;
                }

                const float fraction = static_cast<float>(
                    voicePositions[index] - position);

                const float left0 = source.getSample(0, position);
                const float left1 = source.getSample(0, position + 1);

                const float left = left0
                    + fraction * (left1 - left0);

                const int rightChannel =
                    source.getNumChannels() > 1 ? 1 : 0;

                const float right0 = source.getSample(
                    rightChannel, position);

                const float right1 = source.getSample(
                    rightChannel, position + 1);

                const float right = right0
                    + fraction * (right1 - right0);

                mixLeft += left * voiceLevels[index];
                mixRight += right * voiceLevels[index];

                voicePositions[index] +=
                    sampleRates[index] / rate;
            }
            else
            {
                // Temporary test tone when no sample is loaded.
                const double frequency = 110.0
                    + (static_cast<double>(pad) * 15.0);

                const float value =
                    static_cast<float>(std::sin(phases[index]))
                    * voiceLevels[index] * 0.25f;

                mixLeft += value;
                mixRight += value;

                phases[index] +=
                    juce::MathConstants<double>::twoPi
                    * frequency / rate;

                if (phases[index] >=
                    juce::MathConstants<double>::twoPi)
                {
                    phases[index] -=
                        juce::MathConstants<double>::twoPi;
                }

                voiceLevels[index] *= 0.9995f;

                if (voiceLevels[index] < 0.001f)
                    voiceActive[index] = false;
            }
        }

        if (outputChannels > 0)
            buffer.addSample(0, sampleIndex, mixLeft);

        if (outputChannels > 1)
            buffer.addSample(1, sampleIndex, mixRight);
    }
}

// =====================================================
// PLUGIN EDITOR
// =====================================================

juce::AudioProcessorEditor*
ResonixDrumAudioProcessor::createEditor()
{
    return new ResonixDrumAudioProcessorEditor(*this);
}

bool ResonixDrumAudioProcessor::hasEditor() const
{
    return true;
}

// =====================================================
// PLUGIN INFORMATION
// =====================================================

const juce::String ResonixDrumAudioProcessor::getName() const
{
    return "RESONIX DRUM";
}

bool ResonixDrumAudioProcessor::acceptsMidi() const
{
    return true;
}

bool ResonixDrumAudioProcessor::producesMidi() const
{
    return false;
}

bool ResonixDrumAudioProcessor::isMidiEffect() const
{
    return false;
}

double ResonixDrumAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int ResonixDrumAudioProcessor::getNumPrograms()
{
    return 1;
}

int ResonixDrumAudioProcessor::getCurrentProgram()
{
    return 0;
}

void ResonixDrumAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String ResonixDrumAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void ResonixDrumAudioProcessor::changeProgramName(
    int index,
    const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

// =====================================================
// STATE
// =====================================================

void ResonixDrumAudioProcessor::getStateInformation(
    juce::MemoryBlock& destData)
{
    juce::ignoreUnused(destData);
}

void ResonixDrumAudioProcessor::setStateInformation(
    const void* data,
    int sizeInBytes)
{
    juce::ignoreUnused(data, sizeInBytes);
}

// =====================================================
// PLUGIN FACTORY
// =====================================================

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ResonixDrumAudioProcessor();
}


#include "PluginProcessor.h"
#include "PluginEditor.h"

ResonixDrumAudioProcessor::ResonixDrumAudioProcessor()
    : AudioProcessor(
        BusesProperties()
            .withOutput(
                "Output",
                juce::AudioChannelSet::stereo(),
                true
            )
    )
{
    for (auto& trigger : pendingTriggers)
        trigger.store(false);
}

void ResonixDrumAudioProcessor::prepareToPlay(
    double sampleRate,
    int samplesPerBlock
)
{
    juce::ignoreUnused(samplesPerBlock);

    currentSampleRate = sampleRate > 0.0
        ? sampleRate
        : 44100.0;

    for (auto& voice : voices)
        voice = DrumVoice {};
}

void ResonixDrumAudioProcessor::releaseResources()
{
    for (auto& voice : voices)
        voice.active = false;
}

bool ResonixDrumAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts
) const
{
    const auto output = layouts.getMainOutputChannelSet();

    return output == juce::AudioChannelSet::mono()
        || output == juce::AudioChannelSet::stereo();
}

void ResonixDrumAudioProcessor::triggerPad(
    int padIndex
) noexcept
{
    if (padIndex >= 0 && padIndex < numPads)
    {
        pendingTriggers[
            static_cast<size_t>(padIndex)
        ].store(true);
    }
}

float ResonixDrumAudioProcessor::renderVoice(
    int padIndex,
    DrumVoice& voice
) noexcept
{
    if (!voice.active)
        return 0.0f;

    const double twoPi =
        juce::MathConstants<double>::twoPi;

    float sample = 0.0f;

    if (
        padIndex == 0 ||
        padIndex == 4 ||
        padIndex == 8 ||
        padIndex == 12
    )
    {
        const float sweep =
            1.0f + voice.envelope * 3.0f;

        const double increment =
            twoPi * (voice.frequency * sweep)
            / currentSampleRate;

        sample =
            static_cast<float>(std::sin(voice.phase))
            * voice.envelope;

        voice.phase += increment;

        if (voice.phase >= twoPi)
            voice.phase -= twoPi;
    }
    else
    {
        voice.noiseState =
            voice.noiseState * 1664525u + 1013904223u;

        const float noise =
            (
                static_cast<float>(
                    (voice.noiseState >> 8) & 0x00FFFFFFu
                ) / 8388607.5f
            ) - 1.0f;

        const float tone =
            static_cast<float>(std::sin(voice.phase))
            * 0.18f;

        const double frequency =
            padIndex < 8 ? 180.0 : 6500.0;

        voice.phase += twoPi * frequency / currentSampleRate;

        if (voice.phase >= twoPi)
            voice.phase -= twoPi;

        const float noiseAmount =
            (padIndex % 4 == 1) ? 0.72f : 0.42f;

        sample =
            (noise * noiseAmount + tone)
            * voice.envelope;
    }

    voice.envelope *= voice.decay;

    if (voice.envelope < 0.0005f)
        voice.active = false;

    return sample * 0.75f;
}

void ResonixDrumAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages
)
{
    juce::ScopedNoDenormals noDenormals;

    buffer.clear();

    // MIDI note input:
    // Notes 36-51 trigger pads 1-16.

    for (const auto metadata : midiMessages)
    {
        const auto message = metadata.getMessage();

        if (message.isNoteOn())
        {
            const int note = message.getNoteNumber();

            if (note >= 36 && note < 36 + numPads)
                triggerPad(note - 36);
        }
    }

    // Activate triggered voices.

    for (int pad = 0; pad < numPads; ++pad)
    {
        const size_t index =
            static_cast<size_t>(pad);

        if (pendingTriggers[index].exchange(false))
        {
            auto& voice = voices[index];

            voice.phase = 0.0;
            voice.envelope = 1.0f;

            voice.frequency =
                (pad == 0)
                    ? 52.0f
                    : (pad == 4)
                        ? 155.0f
                        : 110.0f + static_cast<float>(pad) * 13.0f;

            voice.decay =
                (pad == 0)
                    ? 0.99915f
                    : ((pad % 4 == 2) ? 0.9965f : 0.9982f);

            voice.noiseState =
                0x12345678u
                + static_cast<uint32_t>(pad * 7919);

            voice.active = true;
        }
    }

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    // Render all active drum voices.

    for (int sampleIndex = 0;
         sampleIndex < numSamples;
         ++sampleIndex)
    {
        float mixed = 0.0f;

        for (int pad = 0; pad < numPads; ++pad)
        {
            mixed += renderVoice(
                pad,
                voices[static_cast<size_t>(pad)]
            );
        }

        mixed = juce::jlimit(-1.0f, 1.0f, mixed);

        for (int channel = 0;
             channel < numChannels;
             ++channel)
        {
            buffer.setSample(
                channel,
                sampleIndex,
                mixed
            );
        }
    }
}

juce::AudioProcessorEditor*
ResonixDrumAudioProcessor::createEditor()
{
    return new ResonixDrumAudioProcessorEditor(*this);
}

void ResonixDrumAudioProcessor::getStateInformation(
    juce::MemoryBlock& destData
)
{
    juce::MemoryOutputStream stream(destData, true);

    stream.writeString("RESONIX_DRUM_STATE_01");
}

void ResonixDrumAudioProcessor::setStateInformation(
    const void* data,
    int sizeInBytes
)
{
    juce::ignoreUnused(data, sizeInBytes);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ResonixDrumAudioProcessor();
}

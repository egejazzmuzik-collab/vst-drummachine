
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

// =====================================================
// CONSTRUCTOR
// =====================================================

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

        envelopeLevels[index] = 0.0f;
        envelopeStages[index] = 0;
        envelopeTimers[index] = 0.0;

        filterLeft[index] = 0.0f;
        filterRight[index] = 0.0f;

        for (int step = 0; step < NUM_STEPS; ++step)
            sequencerPattern[index][static_cast<size_t>(step)].store(false);
    }

    sequencerPlaying.store(false);
    bpm.store(120.0);
    currentSequencerStep.store(-1);
    sequencerResetRequested.store(false);
}

// =====================================================
// PREPARE / RELEASE
// =====================================================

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

        envelopeLevels[index] = 0.0f;
        envelopeStages[index] = 0;
        envelopeTimers[index] = 0.0;

        filterLeft[index] = 0.0f;
        filterRight[index] = 0.0f;
    }
}

void ResonixDrumAudioProcessor::releaseResources()
{
    for (int i = 0; i < NUM_PADS; ++i)
        voiceActive[static_cast<size_t>(i)] = false;
}

// =====================================================
// BUS LAYOUT
// =====================================================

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

        envelopeLevels[index] = 0.0f;
        envelopeStages[index] = 0;
        envelopeTimers[index] = 0.0;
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
// PAD PARAMETER SETTERS / GETTERS
// =====================================================

void ResonixDrumAudioProcessor::setPadParameter(
    int pad,
    PadParameter parameter,
    float value)
{
    if (pad < 0 || pad >= NUM_PADS || !std::isfinite(value))
        return;

    auto& settings = padSettings[static_cast<size_t>(pad)];

    switch (parameter)
    {
        case PadParameter::Gain:
            settings.gain.store(juce::jlimit(0.0f, 2.0f, value));
            break;

        case PadParameter::Pitch:
            settings.pitch.store(juce::jlimit(-24.0f, 24.0f, value));
            break;

        case PadParameter::Pan:
            settings.pan.store(juce::jlimit(-1.0f, 1.0f, value));
            break;

        case PadParameter::Gate:
            settings.gate.store(juce::jlimit(0.0f, 10000.0f, value));
            break;

        case PadParameter::Attack:
            settings.attack.store(juce::jlimit(0.0f, 5000.0f, value));
            break;

        case PadParameter::Hold:
            settings.hold.store(juce::jlimit(0.0f, 5000.0f, value));
            break;

        case PadParameter::Decay:
            settings.decay.store(juce::jlimit(0.0f, 10000.0f, value));
            break;

        case PadParameter::Sustain:
            settings.sustain.store(juce::jlimit(0.0f, 1.0f, value));
            break;

        case PadParameter::Release:
            settings.release.store(juce::jlimit(0.0f, 10000.0f, value));
            break;

        case PadParameter::SampleStart:
            settings.sampleStart.store(juce::jlimit(0.0f, 0.99f, value));
            break;

        case PadParameter::SampleEnd:
            settings.sampleEnd.store(juce::jlimit(0.01f, 1.0f, value));
            break;

        case PadParameter::FilterCutoff:
            settings.filterCutoff.store(
                juce::jlimit(20.0f, 20000.0f, value));
            break;

        case PadParameter::FilterResonance:
            settings.filterResonance.store(
                juce::jlimit(0.1f, 10.0f, value));
            break;
    }
}

float ResonixDrumAudioProcessor::getPadParameter(
    int pad,
    PadParameter parameter) const
{
    if (pad < 0 || pad >= NUM_PADS)
        return 0.0f;

    const auto& settings = padSettings[static_cast<size_t>(pad)];

    switch (parameter)
    {
        case PadParameter::Gain: return settings.gain.load();
        case PadParameter::Pitch: return settings.pitch.load();
        case PadParameter::Pan: return settings.pan.load();
        case PadParameter::Gate: return settings.gate.load();
        case PadParameter::Attack: return settings.attack.load();
        case PadParameter::Hold: return settings.hold.load();
        case PadParameter::Decay: return settings.decay.load();
        case PadParameter::Sustain: return settings.sustain.load();
        case PadParameter::Release: return settings.release.load();
        case PadParameter::SampleStart: return settings.sampleStart.load();
        case PadParameter::SampleEnd: return settings.sampleEnd.load();
        case PadParameter::FilterCutoff: return settings.filterCutoff.load();
        case PadParameter::FilterResonance: return settings.filterResonance.load();
    }

    return 0.0f;
}

ResonixDrumAudioProcessor::PadSettings
ResonixDrumAudioProcessor::getPadSettings(int pad) const
{
    PadSettings result;

    if (pad < 0 || pad >= NUM_PADS)
        return result;

    result.gain = getPadParameter(pad, PadParameter::Gain);
    result.pitch = getPadParameter(pad, PadParameter::Pitch);
    result.pan = getPadParameter(pad, PadParameter::Pan);
    result.gate = getPadParameter(pad, PadParameter::Gate);
    result.attack = getPadParameter(pad, PadParameter::Attack);
    result.hold = getPadParameter(pad, PadParameter::Hold);
    result.decay = getPadParameter(pad, PadParameter::Decay);
    result.sustain = getPadParameter(pad, PadParameter::Sustain);
    result.release = getPadParameter(pad, PadParameter::Release);
    result.sampleStart = getPadParameter(pad, PadParameter::SampleStart);
    result.sampleEnd = getPadParameter(pad, PadParameter::SampleEnd);
    result.filterCutoff = getPadParameter(pad, PadParameter::FilterCutoff);
    result.filterResonance = getPadParameter(pad, PadParameter::FilterResonance);

    return result;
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
        currentSequencerStep.store(-1, std::memory_order_release);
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

    // MIDI NOTE 36-51 = PAD 1-16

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

    if (sequencerResetRequested.exchange(
            false, std::memory_order_acq_rel))
    {
        samplesUntilNextStep = 0.0;
        currentSequencerStep.store(-1, std::memory_order_release);
    }

    const juce::ScopedLock lock(sampleLock);

    const double rate = outputSampleRate > 0.0
        ? outputSampleRate : 44100.0;

    const double deltaTime = 1.0 / rate;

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

                for (int pad = 0; pad < NUM_PADS; ++pad)
                {
                    if (getStep(pad, nextStep))
                        triggerPad(pad);
                }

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
            currentSequencerStep.store(-1, std::memory_order_release);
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

                envelopeLevels[index] = 0.0f;
                envelopeTimers[index] = 0.0;

                const float attack = getPadParameter(
                    pad, PadParameter::Attack);

                const float hold = getPadParameter(
                    pad, PadParameter::Hold);

                const float decay = getPadParameter(
                    pad, PadParameter::Decay);

                if (attack > 0.0f)
                    envelopeStages[index] = 1;
                else if (hold > 0.0f)
                    envelopeStages[index] = 2;
                else if (decay > 0.0f)
                    envelopeStages[index] = 3;
                else
                    envelopeStages[index] = 4;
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

            const float gain = getPadParameter(
                pad, PadParameter::Gain);

            const float pitch = getPadParameter(
                pad, PadParameter::Pitch);

            const float pan = getPadParameter(
                pad, PadParameter::Pan);

            const float gate = getPadParameter(
                pad, PadParameter::Gate);

            const float attack = getPadParameter(
                pad, PadParameter::Attack);

            const float hold = getPadParameter(
                pad, PadParameter::Hold);

            const float decay = getPadParameter(
                pad, PadParameter::Decay);

            const float sustain = getPadParameter(
                pad, PadParameter::Sustain);

            const float release = getPadParameter(
                pad, PadParameter::Release);

            const float sampleStart = getPadParameter(
                pad, PadParameter::SampleStart);

            const float sampleEnd = getPadParameter(
                pad, PadParameter::SampleEnd);

            const float cutoff = getPadParameter(
                pad, PadParameter::FilterCutoff);

            const float resonance = getPadParameter(
                pad, PadParameter::FilterResonance);

            auto& source = samples[index];
            const int sourceLength = source.getNumSamples();

            float inputLeft = 0.0f;
            float inputRight = 0.0f;

            if (sourceLength > 1 && sampleRates[index] > 0.0)
            {
                const int startPosition = static_cast<int>(
                    sampleStart * static_cast<float>(sourceLength - 1));

                const int endPosition = static_cast<int>(
                    sampleEnd * static_cast<float>(sourceLength - 1));

                const int safeEnd = juce::jmax(
                    startPosition + 1, endPosition);

                const int position = startPosition
                    + static_cast<int>(voicePositions[index]);

                if (position >= safeEnd || position >= sourceLength - 1)
                {
                    voiceActive[index] = false;
                    envelopeStages[index] = 0;
                    continue;
                }

                const float fraction = static_cast<float>(
                    voicePositions[index]
                    - static_cast<int>(voicePositions[index]));

                const float left0 = source.getSample(0, position);
                const float left1 = source.getSample(0, position + 1);

                inputLeft = left0 + fraction * (left1 - left0);

                const int rightChannel =
                    source.getNumChannels() > 1 ? 1 : 0;

                const float right0 = source.getSample(
                    rightChannel, position);

                const float right1 = source.getSample(
                    rightChannel, position + 1);

                inputRight = right0 + fraction * (right1 - right0);

                const double pitchRatio = std::pow(
                    2.0, static_cast<double>(pitch) / 12.0);

                voicePositions[index] +=
                    sampleRates[index] / rate * pitchRatio;

                phases[index] += deltaTime;

                // GATE: maximum playback time in milliseconds.
                if (gate > 0.0f
                    && phases[index] * 1000.0 >= gate
                    && envelopeStages[index] != 5)
                {
                    envelopeStages[index] = 5;
                    envelopeTimers[index] = 0.0;
                    voiceLevels[index] = envelopeLevels[index];
                }
            }
            else
            {
                // Temporary test tone when no sample is loaded.
                const double frequency = 110.0
                    + (static_cast<double>(pad) * 15.0);

                inputLeft = static_cast<float>(
                    std::sin(phases[index])) * 0.25f;

                inputRight = inputLeft;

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
                {
                    voiceActive[index] = false;
                    continue;
                }
            }

            // -----------------------------------------
            // ADSR ENVELOPE
            // -----------------------------------------

            float envelope = envelopeLevels[index];

            switch (envelopeStages[index])
            {
                case 1: // ATTACK
                {
                    if (attack <= 0.0f)
                    {
                        envelope = 1.0f;
                        envelopeTimers[index] = 0.0;

                        if (hold > 0.0f)
                            envelopeStages[index] = 2;
                        else if (decay > 0.0f)
                            envelopeStages[index] = 3;
                        else
                            envelopeStages[index] = 4;
                    }
                    else
                    {
                        envelopeTimers[index] += deltaTime;

                        envelope = static_cast<float>(
                            juce::jlimit(
                                0.0,
                                1.0,
                                envelopeTimers[index]
                                    / (attack / 1000.0)));

                        if (envelopeTimers[index] >= attack / 1000.0)
                        {
                            envelope = 1.0f;
                            envelopeTimers[index] = 0.0;

                            if (hold > 0.0f)
                                envelopeStages[index] = 2;
                            else if (decay > 0.0f)
                                envelopeStages[index] = 3;
                            else
                                envelopeStages[index] = 4;
                        }
                    }

                    break;
                }

                case 2: // HOLD
                {
                    envelope = 1.0f;
                    envelopeTimers[index] += deltaTime;

                    if (envelopeTimers[index] >= hold / 1000.0)
                    {
                        envelopeTimers[index] = 0.0;

                        if (decay > 0.0f)
                            envelopeStages[index] = 3;
                        else
                            envelopeStages[index] = 4;
                    }

                    break;
                }

                case 3: // DECAY
                {
                    if (decay <= 0.0f)
                    {
                        envelope = sustain;
                        envelopeStages[index] = 4;
                    }
                    else
                    {
                        envelopeTimers[index] += deltaTime;

                        const float progress = static_cast<float>(
                            juce::jlimit(
                                0.0,
                                1.0,
                                envelopeTimers[index]
                                    / (decay / 1000.0)));

                        envelope = 1.0f
                            + (sustain - 1.0f) * progress;

                        if (progress >= 1.0f)
                        {
                            envelope = sustain;
                            envelopeStages[index] = 4;
                        }
                    }

                    break;
                }

                case 4: // SUSTAIN
                {
                    envelope = sustain;
                    break;
                }

                case 5: // RELEASE
                {
                    if (release <= 0.0f)
                    {
                        envelope = 0.0f;
                        envelopeStages[index] = 0;
                        voiceActive[index] = false;
                    }
                    else
                    {
                        envelopeTimers[index] += deltaTime;

                        const float progress = static_cast<float>(
                            juce::jlimit(
                                0.0,
                                1.0,
                                envelopeTimers[index]
                                    / (release / 1000.0)));

                        envelope = voiceLevels[index]
                            * (1.0f - progress);

                        if (progress >= 1.0f)
                        {
                            envelope = 0.0f;
                            envelopeStages[index] = 0;
                            voiceActive[index] = false;
                        }
                    }

                    break;
                }

                default:
                    envelope = 0.0f;
                    break;
            }

            envelopeLevels[index] = envelope;

            if (!voiceActive[index])
                continue;

            // -----------------------------------------
            // FILTER
            // -----------------------------------------

            // One-pole low-pass filter.
            // Resonance adjusts the filter response.

            const float adjustedCutoff = juce::jlimit(
                20.0f,
                20000.0f,
                cutoff / (1.0f + resonance * 0.12f));

            const float filterCoefficient = 1.0f
                - std::exp(
                    -juce::MathConstants<float>::twoPi
                    * adjustedCutoff
                    / static_cast<float>(rate));

            filterLeft[index] += filterCoefficient
                * (inputLeft - filterLeft[index]);

            filterRight[index] += filterCoefficient
                * (inputRight - filterRight[index]);

            float outputLeft = filterLeft[index];
            float outputRight = filterRight[index];

            // -----------------------------------------
            // GAIN AND PAN
            // -----------------------------------------

            const float normalizedPan = (pan + 1.0f) * 0.5f;

            const float leftPan = std::cos(
                normalizedPan * juce::MathConstants<float>::halfPi);

            const float rightPan = std::sin(
                normalizedPan * juce::MathConstants<float>::halfPi);

            const float finalGain = gain * envelope;

            mixLeft += outputLeft * finalGain * leftPan;
            mixRight += outputRight * finalGain * rightPan;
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

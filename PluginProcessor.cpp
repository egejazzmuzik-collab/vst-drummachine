#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <limits>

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
        sampleFiles[index] = juce::File();

        envelopeLevels[index] = 0.0f;
        envelopeStages[index] = 0;
        envelopeTimers[index] = 0.0;

        filterLeft[index] = 0.0f;
        filterRight[index] = 0.0f;

        saturationToneLeft[index] = 0.0f;
        saturationToneRight[index] = 0.0f;

        transientEnvelopeLeft[index] = 0.0f;
        transientEnvelopeRight[index] = 0.0f;
        transientPreviousLeft[index] = 0.0f;
        transientPreviousRight[index] = 0.0f;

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

    const double rate = outputSampleRate;

    const double combTimes[4] =
    {
        0.0297,
        0.0371,
        0.0411,
        0.0437
    };

    for (int i = 0; i < 4; ++i)
    {
        const int length = juce::jmax(
            2,
            static_cast<int>(rate * combTimes[i]));

        reverbBuffersLeft[static_cast<size_t>(i)].assign(
            static_cast<size_t>(length), 0.0f);

        reverbBuffersRight[static_cast<size_t>(i)].assign(
            static_cast<size_t>(length), 0.0f);

        reverbPositions[static_cast<size_t>(i)] = 0;
        reverbDampingLeft[static_cast<size_t>(i)] = 0.0f;
        reverbDampingRight[static_cast<size_t>(i)] = 0.0f;
    }

    const int delayLength = juce::jmax(
        2,
        static_cast<int>(rate * 2.0) + 1);

    delayBufferLeft.assign(
        static_cast<size_t>(delayLength), 0.0f);

    delayBufferRight.assign(
        static_cast<size_t>(delayLength), 0.0f);

    delayWritePosition = 0;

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

        saturationToneLeft[index] = 0.0f;
        saturationToneRight[index] = 0.0f;

        transientEnvelopeLeft[index] = 0.0f;
        transientEnvelopeRight[index] = 0.0f;

        transientPreviousLeft[index] = 0.0f;
        transientPreviousRight[index] = 0.0f;

        for (auto& band : eqStates[index])
        {
            for (auto& channel : band)
                channel = {};
        }
    }

    previewPosition = 0.0;
    previewPlaying.store(false);
    previewTriggerRequested.store(false);
}

void ResonixDrumAudioProcessor::releaseResources()
{
    for (int i = 0; i < NUM_PADS; ++i)
        voiceActive[static_cast<size_t>(i)] = false;

    for (auto& buffer : reverbBuffersLeft)
        std::fill(buffer.begin(), buffer.end(), 0.0f);

    for (auto& buffer : reverbBuffersRight)
        std::fill(buffer.begin(), buffer.end(), 0.0f);

    std::fill(delayBufferLeft.begin(), delayBufferLeft.end(), 0.0f);
    std::fill(delayBufferRight.begin(), delayBufferRight.end(), 0.0f);

    delayWritePosition = 0;

    stopSamplePreview();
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
}// =====================================================
// SAMPLE LOADING
// =====================================================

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
        sampleFiles[index] = file;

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

juce::File ResonixDrumAudioProcessor::getSampleFile(int pad) const
{
    if (pad < 0 || pad >= NUM_PADS)
        return {};

    const juce::ScopedLock lock(sampleLock);
    return sampleFiles[static_cast<size_t>(pad)];
}

// =====================================================
// SAMPLE PREVIEW
// =====================================================

bool ResonixDrumAudioProcessor::loadSamplePreview(
    const juce::File& file)
{
    if (!file.existsAsFile())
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

    juce::AudioBuffer<float> newPreview(channelCount, sampleCount);

    if (!reader->read(
            &newPreview,
            0,
            sampleCount,
            0,
            true,
            channelCount > 1))
    {
        return false;
    }

    {
        const juce::ScopedLock lock(sampleLock);

        previewBuffer = std::move(newPreview);
        previewSampleRate = reader->sampleRate;
        previewPosition = 0.0;

        previewPlaying.store(false, std::memory_order_release);
        previewTriggerRequested.store(true, std::memory_order_release);
    }

    return true;
}

void ResonixDrumAudioProcessor::stopSamplePreview()
{
    previewTriggerRequested.store(false, std::memory_order_release);
    previewPlaying.store(false, std::memory_order_release);
}

bool ResonixDrumAudioProcessor::isSamplePreviewPlaying() const
{
    return previewPlaying.load(std::memory_order_acquire)
        || previewTriggerRequested.load(std::memory_order_acquire);
}

// =====================================================
// BASIC PAD PARAMETER SETTERS / GETTERS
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
// PAD EFFECT PARAMETERS
// =====================================================

void ResonixDrumAudioProcessor::setPadEffectParameter(
    int pad,
    PadEffectParameter parameter,
    float value)
{
    if (pad < 0 || pad >= NUM_PADS || !std::isfinite(value))
        return;

    auto& settings = padEffectSettings[static_cast<size_t>(pad)];

    switch (parameter)
    {
        case PadEffectParameter::EqLow:
            settings.eqLow.store(juce::jlimit(-18.0f, 18.0f, value));
            break;

        case PadEffectParameter::EqMid:
            settings.eqMid.store(juce::jlimit(-18.0f, 18.0f, value));
            break;

        case PadEffectParameter::EqHigh:
            settings.eqHigh.store(juce::jlimit(-18.0f, 18.0f, value));
            break;

        case PadEffectParameter::SaturationDrive:
            settings.saturationDrive.store(
                juce::jlimit(0.0f, 24.0f, value));
            break;

        case PadEffectParameter::SaturationTone:
            settings.saturationTone.store(
                juce::jlimit(0.0f, 1.0f, value));
            break;

        case PadEffectParameter::SaturationMix:
            settings.saturationMix.store(
                juce::jlimit(0.0f, 1.0f, value));
            break;

        case PadEffectParameter::TransientAttack:
            settings.transientAttack.store(
                juce::jlimit(-1.0f, 1.0f, value));
            break;

        case PadEffectParameter::TransientSustain:
            settings.transientSustain.store(
                juce::jlimit(-1.0f, 1.0f, value));
            break;

        case PadEffectParameter::ReverbSend:
            settings.reverbSend.store(
                juce::jlimit(0.0f, 1.0f, value));
            break;

        case PadEffectParameter::DelaySend:
            settings.delaySend.store(
                juce::jlimit(0.0f, 1.0f, value));
            break;
    }
}

float ResonixDrumAudioProcessor::getPadEffectParameter(
    int pad,
    PadEffectParameter parameter) const
{
    if (pad < 0 || pad >= NUM_PADS)
        return 0.0f;

    const auto& settings = padEffectSettings[static_cast<size_t>(pad)];

    switch (parameter)
    {
        case PadEffectParameter::EqLow: return settings.eqLow.load();
        case PadEffectParameter::EqMid: return settings.eqMid.load();
        case PadEffectParameter::EqHigh: return settings.eqHigh.load();

        case PadEffectParameter::SaturationDrive:
            return settings.saturationDrive.load();

        case PadEffectParameter::SaturationTone:
            return settings.saturationTone.load();

        case PadEffectParameter::SaturationMix:
            return settings.saturationMix.load();

        case PadEffectParameter::TransientAttack:
            return settings.transientAttack.load();

        case PadEffectParameter::TransientSustain:
            return settings.transientSustain.load();

        case PadEffectParameter::ReverbSend:
            return settings.reverbSend.load();

        case PadEffectParameter::DelaySend:
            return settings.delaySend.load();
    }

    return 0.0f;
}

ResonixDrumAudioProcessor::PadEffectSettings
ResonixDrumAudioProcessor::getPadEffectSettings(int pad) const
{
    PadEffectSettings result;

    if (pad < 0 || pad >= NUM_PADS)
        return result;

    result.eqLow = getPadEffectParameter(pad, PadEffectParameter::EqLow);
    result.eqMid = getPadEffectParameter(pad, PadEffectParameter::EqMid);
    result.eqHigh = getPadEffectParameter(pad, PadEffectParameter::EqHigh);

    result.saturationDrive = getPadEffectParameter(
        pad, PadEffectParameter::SaturationDrive);

    result.saturationTone = getPadEffectParameter(
        pad, PadEffectParameter::SaturationTone);

    result.saturationMix = getPadEffectParameter(
        pad, PadEffectParameter::SaturationMix);

    result.transientAttack = getPadEffectParameter(
        pad, PadEffectParameter::TransientAttack);

    result.transientSustain = getPadEffectParameter(
        pad, PadEffectParameter::TransientSustain);

    result.reverbSend = getPadEffectParameter(
        pad, PadEffectParameter::ReverbSend);

    result.delaySend = getPadEffectParameter(
        pad, PadEffectParameter::DelaySend);

    return result;
}// =====================================================
// GLOBAL EFFECT PARAMETERS
// =====================================================

void ResonixDrumAudioProcessor::setGlobalEffectParameter(
    GlobalEffectParameter parameter,
    float value)
{
    if (!std::isfinite(value))
        return;

    switch (parameter)
    {
        case GlobalEffectParameter::ReverbRoom:
            globalEffectSettings.reverbRoom.store(
                juce::jlimit(0.0f, 1.0f, value));
            break;

        case GlobalEffectParameter::ReverbDecay:
            globalEffectSettings.reverbDecay.store(
                juce::jlimit(0.1f, 10.0f, value));
            break;

        case GlobalEffectParameter::ReverbSize:
            globalEffectSettings.reverbSize.store(
                juce::jlimit(0.0f, 1.0f, value));
            break;

        case GlobalEffectParameter::ReverbDamping:
            globalEffectSettings.reverbDamping.store(
                juce::jlimit(0.0f, 1.0f, value));
            break;

        case GlobalEffectParameter::ReverbMix:
            globalEffectSettings.reverbMix.store(
                juce::jlimit(0.0f, 1.0f, value));
            break;

        case GlobalEffectParameter::DelayTime:
            globalEffectSettings.delayTime.store(
                juce::jlimit(1.0f, 2000.0f, value));
            break;

        case GlobalEffectParameter::DelayFeedback:
            globalEffectSettings.delayFeedback.store(
                juce::jlimit(0.0f, 0.95f, value));
            break;

        case GlobalEffectParameter::DelayPingPong:
            globalEffectSettings.delayPingPong.store(
                juce::jlimit(0.0f, 1.0f, value));
            break;

        case GlobalEffectParameter::DelayMix:
            globalEffectSettings.delayMix.store(
                juce::jlimit(0.0f, 1.0f, value));
            break;
    }
}

float ResonixDrumAudioProcessor::getGlobalEffectParameter(
    GlobalEffectParameter parameter) const
{
    switch (parameter)
    {
        case GlobalEffectParameter::ReverbRoom:
            return globalEffectSettings.reverbRoom.load();

        case GlobalEffectParameter::ReverbDecay:
            return globalEffectSettings.reverbDecay.load();

        case GlobalEffectParameter::ReverbSize:
            return globalEffectSettings.reverbSize.load();

        case GlobalEffectParameter::ReverbDamping:
            return globalEffectSettings.reverbDamping.load();

        case GlobalEffectParameter::ReverbMix:
            return globalEffectSettings.reverbMix.load();

        case GlobalEffectParameter::DelayTime:
            return globalEffectSettings.delayTime.load();

        case GlobalEffectParameter::DelayFeedback:
            return globalEffectSettings.delayFeedback.load();

        case GlobalEffectParameter::DelayPingPong:
            return globalEffectSettings.delayPingPong.load();

        case GlobalEffectParameter::DelayMix:
            return globalEffectSettings.delayMix.load();
    }

    return 0.0f;
}

ResonixDrumAudioProcessor::GlobalEffectSettings
ResonixDrumAudioProcessor::getGlobalEffectSettings() const
{
    GlobalEffectSettings result;

    result.reverbRoom = getGlobalEffectParameter(
        GlobalEffectParameter::ReverbRoom);

    result.reverbDecay = getGlobalEffectParameter(
        GlobalEffectParameter::ReverbDecay);

    result.reverbSize = getGlobalEffectParameter(
        GlobalEffectParameter::ReverbSize);

    result.reverbDamping = getGlobalEffectParameter(
        GlobalEffectParameter::ReverbDamping);

    result.reverbMix = getGlobalEffectParameter(
        GlobalEffectParameter::ReverbMix);

    result.delayTime = getGlobalEffectParameter(
        GlobalEffectParameter::DelayTime);

    result.delayFeedback = getGlobalEffectParameter(
        GlobalEffectParameter::DelayFeedback);

    result.delayPingPong = getGlobalEffectParameter(
        GlobalEffectParameter::DelayPingPong);

    result.delayMix = getGlobalEffectParameter(
        GlobalEffectParameter::DelayMix);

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

    const float reverbMix = globalEffectSettings.reverbMix.load();
    const float reverbDecay = globalEffectSettings.reverbDecay.load();
    const float reverbRoom = globalEffectSettings.reverbRoom.load();
    const float reverbSize = globalEffectSettings.reverbSize.load();
    const float reverbDamping = globalEffectSettings.reverbDamping.load();

    const float delayMix = globalEffectSettings.delayMix.load();
    const float delayFeedback = globalEffectSettings.delayFeedback.load();
    const float delayTime = globalEffectSettings.delayTime.load();
    const float delayPingPong = globalEffectSettings.delayPingPong.load();

    const int delayLength = static_cast<int>(delayBufferLeft.size());

    const int delaySamples = juce::jlimit(
        1,
        juce::jmax(1, delayLength - 1),
        static_cast<int>(rate * delayTime / 1000.0));

    const float reverbFeedback = juce::jlimit(
        0.0f,
        0.92f,
        0.35f + reverbDecay * 0.055f + reverbRoom * 0.08f);

    const float dampingCoefficient = 0.02f
        + reverbDamping * 0.85f;

    const float transientAttackCoefficient = std::exp(
        -1.0f / static_cast<float>(rate * 0.005));

    const float transientReleaseCoefficient = std::exp(
        -1.0f / static_cast<float>(rate * 0.080));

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
        // MIX AND EFFECT SEND ACCUMULATORS
        // ---------------------------------------------

        float mixLeft = 0.0f;
        float mixRight = 0.0f;

        float reverbInputLeft = 0.0f;
        float reverbInputRight = 0.0f;

        float delayInputLeft = 0.0f;
        float delayInputRight = 0.0f;

        // ---------------------------------------------
        // PAD PLAYBACK
        // ---------------------------------------------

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
            // BASIC LOW-PASS FILTER
            // -----------------------------------------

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
            // THREE-BAND EQ
            // -----------------------------------------

            const float eqGains[3] =
            {
                padEffectSettings[index].eqLow.load(),
                padEffectSettings[index].eqMid.load(),
                padEffectSettings[index].eqHigh.load()
            };

            const float eqFrequencies[3] =
            {
                120.0f,
                1000.0f,
                8000.0f
            };

            const float eqQ[3] =
            {
                0.707f,
                1.0f,
                0.707f
            };

            for (int band = 0; band < 3; ++band)
            {
                const float db = eqGains[band];

                if (std::abs(db) < 0.001f)
                    continue;

                const float A = std::pow(10.0f, db / 40.0f);

                const float omega =
                    juce::MathConstants<float>::twoPi
                    * eqFrequencies[band]
                    / static_cast<float>(rate);

                const float alpha =
                    std::sin(omega) / (2.0f * eqQ[band]);

                const float cosOmega = std::cos(omega);

                const float a0 = 1.0f + alpha / A;
                const float b0 = (1.0f + alpha * A) / a0;
                const float b1 = (-2.0f * cosOmega) / a0;
                const float b2 = (1.0f - alpha * A) / a0;
                const float a1 = (-2.0f * cosOmega) / a0;
                const float a2 = (1.0f - alpha / A) / a0;

                auto processEQ = [&](float input, BiquadState& state)
                {
                    const float output =
                        b0 * input
                        + b1 * state.x1
                        + b2 * state.x2
                        - a1 * state.y1
                        - a2 * state.y2;

                    state.x2 = state.x1;
                    state.x1 = input;
                    state.y2 = state.y1;
                    state.y1 = output;

                    return output;
                };

                outputLeft = processEQ(
                    outputLeft,
                    eqStates[index][static_cast<size_t>(band)][0]);

                outputRight = processEQ(
                    outputRight,
                    eqStates[index][static_cast<size_t>(band)][1]);
            }            // -----------------------------------------
            // SATURATION
            // -----------------------------------------

            const float drive = padEffectSettings[index]
                .saturationDrive.load();

            const float tone = padEffectSettings[index]
                .saturationTone.load();

            const float saturationMix = padEffectSettings[index]
                .saturationMix.load();

            if (drive > 0.001f && saturationMix > 0.001f)
            {
                const float driveGain = std::pow(
                    10.0f, drive / 20.0f);

                const float toneCoefficient = 0.01f
                    + tone * 0.49f;

                const float drivenLeft = std::tanh(
                    outputLeft * driveGain);

                const float drivenRight = std::tanh(
                    outputRight * driveGain);

                saturationToneLeft[index] += toneCoefficient
                    * (drivenLeft - saturationToneLeft[index]);

                saturationToneRight[index] += toneCoefficient
                    * (drivenRight - saturationToneRight[index]);

                outputLeft +=
                    (saturationToneLeft[index] - outputLeft)
                    * saturationMix;

                outputRight +=
                    (saturationToneRight[index] - outputRight)
                    * saturationMix;
            }

            // -----------------------------------------
            // TRANSIENT SHAPER
            // -----------------------------------------

            const float transientAttack = padEffectSettings[index]
                .transientAttack.load();

            const float transientSustain = padEffectSettings[index]
                .transientSustain.load();

            if (std::abs(transientAttack) > 0.001f
                || std::abs(transientSustain) > 0.001f)
            {
                const float absoluteLeft = std::abs(outputLeft);
                const float absoluteRight = std::abs(outputRight);

                const float coefficientLeft =
                    absoluteLeft > transientEnvelopeLeft[index]
                    ? transientAttackCoefficient
                    : transientReleaseCoefficient;

                const float coefficientRight =
                    absoluteRight > transientEnvelopeRight[index]
                    ? transientAttackCoefficient
                    : transientReleaseCoefficient;

                transientEnvelopeLeft[index] =
                    coefficientLeft * transientEnvelopeLeft[index]
                    + (1.0f - coefficientLeft) * absoluteLeft;

                transientEnvelopeRight[index] =
                    coefficientRight * transientEnvelopeRight[index]
                    + (1.0f - coefficientRight) * absoluteRight;

                const float transientLeft = absoluteLeft
                    - transientEnvelopeLeft[index];

                const float transientRight = absoluteRight
                    - transientEnvelopeRight[index];

                const float attackGain = 1.0f
                    + transientAttack * 2.0f;

                const float sustainGain = 1.0f
                    + transientSustain * 2.0f;

                outputLeft = (
                    outputLeft
                    + std::copysign(
                        transientLeft * (attackGain - 1.0f),
                        outputLeft)) * sustainGain;

                outputRight = (
                    outputRight
                    + std::copysign(
                        transientRight * (attackGain - 1.0f),
                        outputRight)) * sustainGain;

                transientPreviousLeft[index] = outputLeft;
                transientPreviousRight[index] = outputRight;
            }

            // -----------------------------------------
            // GAIN AND PAN
            // -----------------------------------------

            const float normalizedPan = (pan + 1.0f) * 0.5f;

            const float leftPan = std::cos(
                normalizedPan * juce::MathConstants<float>::halfPi);

            const float rightPan = std::sin(
                normalizedPan * juce::MathConstants<float>::halfPi);

            const float finalGain = gain * envelope;

            outputLeft *= finalGain * leftPan;
            outputRight *= finalGain * rightPan;

            // -----------------------------------------
            // PER-PAD EFFECT SENDS
            // -----------------------------------------

            const float reverbSend = padEffectSettings[index]
                .reverbSend.load();

            const float delaySend = padEffectSettings[index]
                .delaySend.load();

            reverbInputLeft += outputLeft * reverbSend;
            reverbInputRight += outputRight * reverbSend;

            delayInputLeft += outputLeft * delaySend;
            delayInputRight += outputRight * delaySend;

            mixLeft += outputLeft;
            mixRight += outputRight;
        }

        // ---------------------------------------------
        // REVERB ENGINE
        // ---------------------------------------------

        float reverbOutputLeft = 0.0f;
        float reverbOutputRight = 0.0f;

        if (reverbMix > 0.001f
            && !reverbBuffersLeft[0].empty())
        {
            const float sizeMultiplier = 0.75f
                + reverbSize * 0.5f;

            for (int line = 0; line < 4; ++line)
            {
                auto& leftBuffer =
                    reverbBuffersLeft[static_cast<size_t>(line)];

                auto& rightBuffer =
                    reverbBuffersRight[static_cast<size_t>(line)];

                const int length = static_cast<int>(leftBuffer.size());

                int position = reverbPositions[static_cast<size_t>(line)];
                position %= length;

                const float delayedLeft =
                    leftBuffer[static_cast<size_t>(position)];

                const float delayedRight =
                    rightBuffer[static_cast<size_t>(position)];

                auto& dampingLeft =
                    reverbDampingLeft[static_cast<size_t>(line)];

                auto& dampingRight =
                    reverbDampingRight[static_cast<size_t>(line)];

                dampingLeft += dampingCoefficient
                    * (delayedLeft - dampingLeft);

                dampingRight += dampingCoefficient
                    * (delayedRight - dampingRight);

                const float lineInputLeft = reverbInputLeft * 0.25f;
                const float lineInputRight = reverbInputRight * 0.25f;

                leftBuffer[static_cast<size_t>(position)] =
                    lineInputLeft + dampingRight * reverbFeedback;

                rightBuffer[static_cast<size_t>(position)] =
                    lineInputRight + dampingLeft * reverbFeedback;

                reverbOutputLeft += dampingLeft * 0.25f;
                reverbOutputRight += dampingRight * 0.25f;

                reverbPositions[static_cast<size_t>(line)] =
                    (position + 1) % length;
            }

            reverbOutputLeft *= sizeMultiplier;
            reverbOutputRight *= sizeMultiplier;

            mixLeft += reverbOutputLeft * reverbMix;
            mixRight += reverbOutputRight * reverbMix;
        }

        // ---------------------------------------------
        // DELAY ENGINE
        // ---------------------------------------------

        if (delayLength > 1)
        {
            const int readPosition =
                (delayWritePosition - delaySamples + delayLength)
                % delayLength;

            const float delayedLeft =
                delayBufferLeft[static_cast<size_t>(readPosition)];

            const float delayedRight =
                delayBufferRight[static_cast<size_t>(readPosition)];

            const float pingPongLeft =
                delayedLeft * (1.0f - delayPingPong)
                + delayedRight * delayPingPong;

            const float pingPongRight =
                delayedRight * (1.0f - delayPingPong)
                + delayedLeft * delayPingPong;

            delayBufferLeft[static_cast<size_t>(delayWritePosition)] =
                delayInputLeft + pingPongLeft * delayFeedback;

            delayBufferRight[static_cast<size_t>(delayWritePosition)] =
                delayInputRight + pingPongRight * delayFeedback;

            delayWritePosition =
                (delayWritePosition + 1) % delayLength;

            mixLeft += delayedLeft * delayMix;
            mixRight += delayedRight * delayMix;
        }

        // ---------------------------------------------
        // SAMPLE PREVIEW
        // ---------------------------------------------

        if (previewTriggerRequested.exchange(
                false, std::memory_order_acq_rel))
        {
            previewPosition = 0.0;
            previewPlaying.store(
                previewBuffer.getNumSamples() > 1,
                std::memory_order_release);
        }

        if (previewPlaying.load(std::memory_order_acquire))
        {
            const int previewLength = previewBuffer.getNumSamples();

            if (previewLength > 1
                && previewSampleRate > 0.0
                && previewPosition < previewLength - 1)
            {
                const int position = static_cast<int>(previewPosition);

                const float fraction = static_cast<float>(
                    previewPosition - position);

                const int rightChannel =
                    previewBuffer.getNumChannels() > 1 ? 1 : 0;

                const float left0 = previewBuffer.getSample(0, position);
                const float left1 = previewBuffer.getSample(0, position + 1);

                const float right0 =
                    previewBuffer.getSample(rightChannel, position);

                const float right1 =
                    previewBuffer.getSample(rightChannel, position + 1);

                const float previewLeft =
                    left0 + fraction * (left1 - left0);

                const float previewRight =
                    right0 + fraction * (right1 - right0);

                mixLeft += previewLeft * 0.7f;
                mixRight += previewRight * 0.7f;

                previewPosition += previewSampleRate / rate;
            }
            else
            {
                previewPlaying.store(false, std::memory_order_release);
            }
        }

        // ---------------------------------------------
        // FINAL OUTPUT
        // ---------------------------------------------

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
    return 10.0;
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
// STATE SAVE / LOAD
// =====================================================

void ResonixDrumAudioProcessor::getStateInformation(
    juce::MemoryBlock& destData)
{
    destData.reset();

    juce::MemoryOutputStream stream(destData, false);

    stream.writeInt(1);
    stream.writeDouble(getBpm());
    stream.writeBool(isSequencerPlaying());

    for (int pad = 0; pad < NUM_PADS; ++pad)
    {
        for (int parameter = 0; parameter < 13; ++parameter)
        {
            stream.writeFloat(getPadParameter(
                pad,
                static_cast<PadParameter>(parameter)));
        }

        for (int parameter = 0; parameter < 10; ++parameter)
        {
            stream.writeFloat(getPadEffectParameter(
                pad,
                static_cast<PadEffectParameter>(parameter)));
        }

        stream.writeString(getSampleFile(pad).getFullPathName());

        for (int step = 0; step < NUM_STEPS; ++step)
            stream.writeBool(getStep(pad, step));
    }

    for (int parameter = 0; parameter < 9; ++parameter)
    {
        stream.writeFloat(getGlobalEffectParameter(
            static_cast<GlobalEffectParameter>(parameter)));
    }
}

void ResonixDrumAudioProcessor::setStateInformation(
    const void* data,
    int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);

    const int version = stream.readInt();

    if (version != 1)
        return;

    const double savedBpm = stream.readDouble();
    const bool savedSequencerPlaying = stream.readBool();

    if (!std::isfinite(savedBpm)
        || savedBpm < 60.0
        || savedBpm > 240.0)
        return;

    std::array<std::array<float, 13>, NUM_PADS> padValues {};
    std::array<std::array<float, 10>, NUM_PADS> effectValues {};
    std::array<juce::String, NUM_PADS> samplePaths {};
    std::array<std::array<bool, NUM_STEPS>, NUM_PADS> savedPattern {};

    std::array<float, 9> globalValues {};

    for (int pad = 0; pad < NUM_PADS; ++pad)
    {
        for (int parameter = 0; parameter < 13; ++parameter)
        {
            padValues[static_cast<size_t>(pad)]
                     [static_cast<size_t>(parameter)] = stream.readFloat();
        }

        for (int parameter = 0; parameter < 10; ++parameter)
        {
            effectValues[static_cast<size_t>(pad)]
                        [static_cast<size_t>(parameter)] = stream.readFloat();
        }

        samplePaths[static_cast<size_t>(pad)] = stream.readString();

        for (int step = 0; step < NUM_STEPS; ++step)
        {
            savedPattern[static_cast<size_t>(pad)]
                        [static_cast<size_t>(step)] = stream.readBool();
        }
    }

    for (int parameter = 0; parameter < 9; ++parameter)
        globalValues[static_cast<size_t>(parameter)] = stream.readFloat();

    if (stream.getPosition() > static_cast<size_t>(sizeInBytes))
        return;

    for (const auto& pad : padValues)
        for (const float value : pad)
            if (!std::isfinite(value))
                return;

    for (const auto& pad : effectValues)
        for (const float value : pad)
            if (!std::isfinite(value))
                return;

    for (const float value : globalValues)
        if (!std::isfinite(value))
            return;

    setBpm(savedBpm);

    for (int pad = 0; pad < NUM_PADS; ++pad)
    {
        for (int parameter = 0; parameter < 13; ++parameter)
        {
            setPadParameter(
                pad,
                static_cast<PadParameter>(parameter),
                padValues[static_cast<size_t>(pad)]
                         [static_cast<size_t>(parameter)]);
        }

        for (int parameter = 0; parameter < 10; ++parameter)
        {
            setPadEffectParameter(
                pad,
                static_cast<PadEffectParameter>(parameter),
                effectValues[static_cast<size_t>(pad)]
                            [static_cast<size_t>(parameter)]);
        }

        for (int step = 0; step < NUM_STEPS; ++step)
        {
            setStep(
                pad,
                step,
                savedPattern[static_cast<size_t>(pad)]
                            [static_cast<size_t>(step)]);
        }

        const juce::File sampleFile(
            samplePaths[static_cast<size_t>(pad)]);

        if (sampleFile.existsAsFile())
            loadSample(pad, sampleFile);
    }

    for (int parameter = 0; parameter < 9; ++parameter)
    {
        setGlobalEffectParameter(
            static_cast<GlobalEffectParameter>(parameter),
            globalValues[static_cast<size_t>(parameter)]);
    }

    setSequencerPlaying(savedSequencerPlaying);
}

// =====================================================
// PRESET FILES
// =====================================================

bool ResonixDrumAudioProcessor::savePresetToFile(
    const juce::File& file)
{
    if (file == juce::File())
        return false;

    juce::MemoryBlock state;
    getStateInformation(state);

    if (state.getSize() == 0)
        return false;

    return file.replaceWithData(
        state.getData(),
        state.getSize());
}

bool ResonixDrumAudioProcessor::loadPresetFromFile(
    const juce::File& file)
{
    if (!file.existsAsFile())
        return false;

    if (file.getSize() <= 0
        || file.getSize() > 50 * 1024 * 1024)
        return false;

    juce::MemoryBlock state;

    if (!file.loadFileAsData(state))
        return false;

    setStateInformation(
        state.getData(),
        static_cast<int>(state.getSize()));

    return true;
}

// =====================================================
// PLUGIN FACTORY
// =====================================================

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ResonixDrumAudioProcessor();
}

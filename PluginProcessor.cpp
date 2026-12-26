
#include "PluginProcessor.h"
#include "PluginEditor.h"

RESONIX_DRUMAudioProcessor::RESONIX_DRUMAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    formatManager.registerBasicFormats();

    for (auto& trigger : padTriggers)
        trigger.store(false);
}

void RESONIX_DRUMAudioProcessor::prepareToPlay(double, int)
{
    voicePositions.fill(0.0);
    phases.fill(0.0);
    voiceLevels.fill(0.0f);
    voiceActive.fill(false);
}

void RESONIX_DRUMAudioProcessor::releaseResources()
{
}

bool RESONIX_DRUMAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void RESONIX_DRUMAudioProcessor::triggerPad(int pad)
{
    if (pad >= 0 && pad < NUM_PADS)
        padTriggers[pad].store(true);
}

bool RESONIX_DRUMAudioProcessor::loadSample(
    int pad, const juce::File& file)
{
    if (pad < 0 || pad >= NUM_PADS || !file.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(file));

    if (reader == nullptr)
        return false;

    const int numSamples = static_cast<int>(reader->lengthInSamples);
    const int numChannels = static_cast<int>(reader->numChannels);

    if (numSamples <= 0 || numChannels <= 0)
        return false;

    juce::AudioBuffer<float> newBuffer(numChannels, numSamples);

    if (!reader->read(&newBuffer, 0, numSamples, 0, true, true))
        return false;

    const double loadedSampleRate = reader->sampleRate;

    {
        const juce::ScopedLock lock(sampleLock);

        samples[pad] = std::move(newBuffer);
        sampleRates[pad] = loadedSampleRate;
        sampleNames[pad] = file.getFileNameWithoutExtension();

        voiceActive[pad] = false;
        voicePositions[pad] = 0.0;
    }

    return true;
}

juce::String RESONIX_DRUMAudioProcessor::getSampleName(int pad) const
{
    if (pad < 0 || pad >= NUM_PADS)
        return {};

    const juce::ScopedLock lock(sampleLock);
    return sampleNames[pad];
}

void RESONIX_DRUMAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    buffer.clear();

    juce::MidiBuffer::Iterator iterator(midiMessages);
    juce::MidiMessage message;
    int samplePosition = 0;

    while (iterator.getNextEvent(message, samplePosition))
    {
        if (message.isNoteOn())
        {
            const int pad = message.getNoteNumber() - 36;

            if (pad >= 0 && pad < NUM_PADS)
                padTriggers[pad].store(true);
        }
    }

    for (int pad = 0; pad < NUM_PADS; ++pad)
    {
        if (padTriggers[pad].exchange(false))
        {
            voicePositions[pad] = 0.0;
            phases[pad] = 0.0;
            voiceLevels[pad] = 1.0f;
            voiceActive[pad] = true;
        }
    }

    const juce::ScopedLock lock(sampleLock);

    const int outputChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    const double outputRate = getSampleRate();

    for (int pad = 0; pad < NUM_PADS; ++pad)
    {
        if (!voiceActive[pad])
            continue;

        auto& source = samples[pad];

        if (source.getNumSamples() > 0 && sampleRates[pad] > 0.0)
        {
            const double rateRatio =
                sampleRates[pad] / juce::jmax(1.0, outputRate);

            for (int i = 0; i < numSamples; ++i)
            {
                const int position =
                    static_cast<int>(voicePositions[pad]);

                if (position >= source.getNumSamples())
                {
                    voiceActive[pad] = false;
                    break;
                }

                const int nextPosition = juce::jmin(
                    position + 1, source.getNumSamples() - 1);

                const float fraction = static_cast<float>(
                    voicePositions[pad] - position);

                for (int channel = 0; channel < outputChannels; ++channel)
                {
                    const int sourceChannel =
                        juce::jmin(channel, source.getNumChannels() - 1);

                    const float a = source.getSample(sourceChannel, position);
                    const float b = source.getSample(sourceChannel, nextPosition);

                    const float value = a + (b - a) * fraction;

                    buffer.addSample(channel, i, value);
                }

                voicePositions[pad] += rateRatio;
            }
        }
        else
        {
            const double frequency = 50.0 + pad * 35.0;
            const double phaseIncrement =
                juce::MathConstants<double>::twoPi
                * frequency / juce::jmax(1.0, outputRate);

            for (int i = 0; i < numSamples; ++i)
            {
                const float envelope = voiceLevels[pad];

                const float value = static_cast<float>(
                    std::sin(phases[pad]) * envelope * 0.25);

                for (int channel = 0; channel < outputChannels; ++channel)
                    buffer.addSample(channel, i, value);

                phases[pad] += phaseIncrement;
                voiceLevels[pad] *= 0.997f;

                if (voiceLevels[pad] < 0.001f)
                {
                    voiceActive[pad] = false;
                    break;
                }
            }
        }
    }
}

const juce::String RESONIX_DRUMAudioProcessor::getName() const
{
    return "RESONIX DRUM";
}

bool RESONIX_DRUMAudioProcessor::acceptsMidi() const { return true; }
bool RESONIX_DRUMAudioProcessor::producesMidi() const { return false; }
bool RESONIX_DRUMAudioProcessor::isMidiEffect() const { return false; }

double RESONIX_DRUMAudioProcessor::getTailLengthSeconds() const
{
    return 2.0;
}

int RESONIX_DRUMAudioProcessor::getNumPrograms() { return 1; }
int RESONIX_DRUMAudioProcessor::getCurrentProgram() { return 0; }

void RESONIX_DRUMAudioProcessor::setCurrentProgram(int) {}

const juce::String RESONIX_DRUMAudioProcessor::getProgramName(int)
{
    return "Default";
}

void RESONIX_DRUMAudioProcessor::changeProgramName(
    int, const juce::String&)
{
}

void RESONIX_DRUMAudioProcessor::getStateInformation(
    juce::MemoryBlock& destData)
{
    destData.reset();
}

void RESONIX_DRUMAudioProcessor::setStateInformation(
    const void*, int)
{
}

bool RESONIX_DRUMAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor*
RESONIX_DRUMAudioProcessor::createEditor()
{
    return new RESONIX_DRUMAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RESONIX_DRUMAudioProcessor();
}

void ResonixDrumAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    setRateAndBufferSizeDetails(currentSampleRate, samplesPerBlock);
}

void ResonixDrumAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                             juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples             = buffer.getNumSamples();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, numSamples);

    // Modern JUCE MIDI iterasyonu (deprecated Iterator yerine)
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            const int note = msg.getNoteNumber();
            const size_t pad = static_cast<size_t>(note % static_cast<int>(numPads));
            if (pad < numPads)
                pendingTriggers[pad].store(true, std::memory_order_release);
        }
    }

    for (size_t pad = 0; pad < numPads; ++pad)
    {
        if (pendingTriggers[pad].exchange(false, std::memory_order_acq_rel))
        {
            voicePositions[pad] = 0.0;
            phases[pad]         = 0.0;
            voiceLevels[pad]    = 1.0f;
            voiceActive[pad]    = true;
        }
    }

    const double outputRate = currentSampleRate > 0.0 ? currentSampleRate : 44100.0;

    for (int sampleIdx = 0; sampleIdx < numSamples; ++sampleIdx)
    {
        float mixL = 0.0f;
        float mixR = 0.0f;

        for (size_t pad = 0; pad < numPads; ++pad)
        {
            if (!voiceActive[pad])
                continue;

            auto& source = samples[pad];
            const int sourceLen = source.getNumSamples();

            if (sourceLen > 0 && sampleRates[pad] > 0.0)
            {
                const double rateRatio = sampleRates[pad] / outputRate;
                const int pos = static_cast<int>(voicePositions[pad]);

                if (pos >= sourceLen - 1)
                {
                    voiceActive[pad] = false;
                }
                else
                {
                    const float frac = static_cast<float>(voicePositions[pad] - static_cast<double>(pos));
                    const float s0L = source.getSample(0, pos);
                    const float s1L = source.getSample(0, pos + 1);
                    const float interpL = s0L + frac * (s1L - s0L);

                    const int chR = source.getNumChannels() > 1 ? 1 : 0;
                    const float s0R = source.getSample(chR, pos);
                    const float s1R = source.getSample(chR, pos + 1);
                    const float interpR = s0R + frac * (s1R - s0R);

                    mixL += interpL * voiceLevels[pad];
                    mixR += interpR * voiceLevels[pad];

                    voicePositions[pad] += rateRatio;
                }
            }
            else
            {
                // Fallback synth (ornek dolu degilse)
                const double freq = 110.0;
                const float s = static_cast<float>(std::sin(phases[pad])) * voiceLevels[pad] * 0.25f;
                mixL += s;
                mixR += s;

                phases[pad] += (juce::MathConstants<double>::twoPi * freq) / outputRate;
                if (phases[pad] >= juce::MathConstants<double>::twoPi)
                    phases[pad] -= juce::MathConstants<double>::twoPi;

                voiceLevels[pad] *= 0.9995f;
                if (voiceLevels[pad] < 0.001f)
                    voiceActive[pad] = false;
            }
        }

        if (totalNumOutputChannels > 0)
            buffer.addSample(0, sampleIdx, mixL);
        if (totalNumOutputChannels > 1)
            buffer.addSample(1, sampleIdx, mixR);
    }
}

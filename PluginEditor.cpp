
#include "PluginEditor.h"

ResonixDrumAudioProcessorEditor::
ResonixDrumAudioProcessorEditor(
    ResonixDrumAudioProcessor& processor)
    : AudioProcessorEditor(processor),
      audioProcessor(processor)
{
    setSize(620, 460);

    for (int i = 0; i < 16; ++i)
    {
        padButtons[i].setButtonText(
            "PAD " + juce::String(i + 1));

        padButtons[i].setClickingTogglesState(false);

        padButtons[i].onClick = [this, i]()
        {
            selectedPad = i;

            audioProcessor.triggerPad(i);

            statusLabel.setText(
                "Selected PAD " + juce::String(i + 1),
                juce::dontSendNotification);
        };

        addAndMakeVisible(padButtons[i]);
    }

    loadButton.onClick = [this]()
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Select a WAV sample",
            juce::File{},
            "*.wav");

        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode
                | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& chooser)
            {
                const auto file = chooser.getResult();

                if (file.existsAsFile())
                {
                    if (audioProcessor.loadSample(
                        selectedPad,
                        file))
                    {
                        const auto sampleName =
                            audioProcessor.getSampleName(selectedPad);

                        padButtons[selectedPad].setButtonText(
                            "PAD "
                            + juce::String(selectedPad + 1)
                            + "\n"
                            + sampleName);

                        statusLabel.setText(
                            "Loaded: " + sampleName,
                            juce::dontSendNotification);
                    }
                    else
                    {
                        statusLabel.setText(
                            "Could not load sample.",
                            juce::dontSendNotification);
                    }
                }

                fileChooser.reset();
            });
    };

    addAndMakeVisible(loadButton);

    statusLabel.setText(
        "Select a pad, then load a WAV file.",
        juce::dontSendNotification);

    statusLabel.setJustificationType(
        juce::Justification::centredLeft);

    addAndMakeVisible(statusLabel);
}

void ResonixDrumAudioProcessorEditor::paint(
    juce::Graphics& g)
{
    g.fillAll(juce::Colour(24, 25, 29));

    g.setColour(juce::Colours::white);
    g.setFont(26.0f);

    g.drawText(
        "RESONIX DRUM",
        20, 15, 580, 40,
        juce::Justification::centredLeft);

    g.setColour(juce::Colour(180, 180, 180));
    g.setFont(13.0f);

    g.drawText(
        "16 PAD SAMPLE PLAYER",
        20, 55, 580, 20,
        juce::Justification::centredLeft);
}

void ResonixDrumAudioProcessorEditor::resized()
{
    const int margin = 20;
    const int gap = 10;

    const int buttonWidth =
        (getWidth() - margin * 2 - gap * 3) / 4;

    const int buttonHeight = 65;

    for (int i = 0; i < 16; ++i)
    {
        const int row = i / 4;
        const int column = i % 4;

        padButtons[i].setBounds(
            margin + column * (buttonWidth + gap),
            95 + row * (buttonHeight + gap),
            buttonWidth,
            buttonHeight);
    }

    loadButton.setBounds(
        margin,
        395,
        140,
        38);

    statusLabel.setBounds(
        175,
        395,
        getWidth() - 195,
        38);
}

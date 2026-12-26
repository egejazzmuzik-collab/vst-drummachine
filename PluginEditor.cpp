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
            updateInfoLabel();
        };

        addAndMakeVisible(padButtons[i]);
    }

    loadButton.setButtonText("LOAD WAV");
    loadButton.onClick = [this]()
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Select an audio sample",
            juce::File{},
            "*.wav;*.aif;*.aiff;*.flac;*.ogg");

        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode
                | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& chooser)
            {
                const juce::File file = chooser.getResult();

                if (file.existsAsFile())
                {
                    const bool loaded =
                        audioProcessor.loadSample(selectedPad, file);

                    if (loaded)
                    {
                        updateInfoLabel();
                    }
                    else
                    {
                        infoLabel.setText(
                            "Could not load: " + file.getFileName(),
                            juce::dontSendNotification);
                    }
                }

                fileChooser.reset();
            });
    };

    addAndMakeVisible(loadButton);

    infoLabel.setJustificationType(
        juce::Justification::centredLeft);

    infoLabel.setFont(juce::Font(14.0f));
    infoLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::white);

    addAndMakeVisible(infoLabel);

    updateInfoLabel();
}

void ResonixDrumAudioProcessorEditor::paint(
    juce::Graphics& g)
{
    g.fillAll(juce::Colour(24, 25, 29));

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(26.0f, juce::Font::bold));

    g.drawText(
        "RESONIX DRUM",
        20,
        12,
        getWidth() - 40,
        38,
        juce::Justification::centredLeft);

    g.setColour(juce::Colour(90, 92, 100));
    g.drawLine(
        20.0f,
        57.0f,
        static_cast<float>(getWidth() - 20),
        57.0f,
        1.0f);
}

void ResonixDrumAudioProcessorEditor::resized()
{
    const int margin = 20;
    const int gap = 10;

    infoLabel.setBounds(
        margin,
        65,
        getWidth() - (margin * 2),
        30);

    const int gridTop = 105;
    const int gridHeight = 260;
    const int buttonWidth =
        (getWidth() - (margin * 2) - (gap * 3)) / 4;
    const int buttonHeight = 57;

    for (int i = 0; i < 16; ++i)
    {
        const int column = i % 4;
        const int row = i / 4;

        const int x = margin + column * (buttonWidth + gap);
        const int y = gridTop + row * (buttonHeight + gap);

        padButtons[i].setBounds(
            x,
            y,
            buttonWidth,
            buttonHeight);
    }

    loadButton.setBounds(
        margin,
        getHeight() - 58,
        getWidth() - (margin * 2),
        40);
}

void ResonixDrumAudioProcessorEditor::updateInfoLabel()
{
    const juce::String sampleName =
        audioProcessor.getSampleName(selectedPad);

    infoLabel.setText(
        "Selected: PAD "
            + juce::String(selectedPad + 1)
            + "  |  "
            + sampleName,
        juce::dontSendNotification);
}

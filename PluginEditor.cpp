
#include "PluginEditor.h"

//==============================================================
ResonixDrumAudioProcessorEditor::ResonixDrumAudioProcessorEditor(
    ResonixDrumAudioProcessor& processor)
    : AudioProcessorEditor(processor),
      audioProcessor(processor)
{
    setSize(1100, 650);

    // PAD BUTTONS
    for (int pad = 0; pad < 16; ++pad)
    {
        padButtons[pad].setButtonText("PAD " + juce::String(pad + 1));
        padButtons[pad].setColour(
            juce::TextButton::buttonColourId,
            juce::Colour(55, 57, 65));

        padButtons[pad].setColour(
            juce::TextButton::textColourOffId,
            juce::Colours::white);

        padButtons[pad].onClick = [this, pad]()
        {
            selectedPad = pad;
            audioProcessor.triggerPad(pad);
            updateInfoLabel();
        };

        addAndMakeVisible(padButtons[pad]);
    }

    // LOAD BUTTON
    loadButton.setButtonText("LOAD SAMPLE");
    loadButton.onClick = [this]()
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Select an audio sample",
            juce::File{},
            "*.wav;*.aif;*.aiff;*.flac;*.ogg");

        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode |
            juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& chooser)
            {
                const juce::File file = chooser.getResult();

                if (file.existsAsFile())
                {
                    if (audioProcessor.loadSample(selectedPad, file))
                        updateInfoLabel();
                }

                fileChooser.reset();
            });
    };

    addAndMakeVisible(loadButton);

    // INFO LABEL
    infoLabel.setText("Select a pad and load a sample.", juce::dontSendNotification);
    infoLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::white);
    infoLabel.setJustificationType(juce::Justification::centredLeft);

    addAndMakeVisible(infoLabel);

    // PLAY BUTTON
    playButton.setButtonText("PLAY");
    playButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(236, 100, 38));

    playButton.onClick = [this]()
    {
        audioProcessor.setSequencerPlaying(true);
        updateStepDisplay();
    };

    addAndMakeVisible(playButton);

    // STOP BUTTON
    stopButton.setButtonText("STOP");
    stopButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(75, 75, 80));

    stopButton.onClick = [this]()
    {
        audioProcessor.setSequencerPlaying(false);
        updateStepDisplay();
    };

    addAndMakeVisible(stopButton);

    // BPM LABEL
    bpmLabel.setText("BPM", juce::dontSendNotification);
    bpmLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::white);
    bpmLabel.setJustificationType(juce::Justification::centred);

    addAndMakeVisible(bpmLabel);

    // BPM SLIDER
    bpmSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle(
        juce::Slider::TextBoxRight,
        false,
        60,
        25);

    bpmSlider.setRange(60.0, 240.0, 1.0);
    bpmSlider.setValue(audioProcessor.getBpm());

    bpmSlider.onValueChange = [this]()
    {
        audioProcessor.setBpm(bpmSlider.getValue());
    };

    addAndMakeVisible(bpmSlider);

    // 16 x 16 STEP SEQUENCER
    for (int pad = 0; pad < 16; ++pad)
    {
        for (int step = 0; step < 16; ++step)
        {
            auto& button = stepButtons[pad][step];

            button.setButtonText(juce::String(step + 1));
            button.setClickingTogglesState(true);

            button.setColour(
                juce::TextButton::buttonColourId,
                juce::Colour(55, 57, 65));

            button.setColour(
                juce::TextButton::buttonOnColourId,
                juce::Colour(236, 100, 38));

            button.setColour(
                juce::TextButton::textColourOffId,
                juce::Colours::white);

            button.setColour(
                juce::TextButton::textColourOnId,
                juce::Colours::white);

            button.onClick = [this, pad, step]()
            {
                const bool enabled =
                    stepButtons[pad][step].getToggleState();

                audioProcessor.setStep(pad, step, enabled);
                updateStepDisplay();
            };

            addAndMakeVisible(button);
        }
    }

    updateInfoLabel();
    startTimerHz(30);
}

//==============================================================
void ResonixDrumAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(28, 29, 34));

    g.setColour(juce::Colours::white);
    g.setFont(24.0f);
    g.drawText(
        "RESONIX DRUM",
        20,
        15,
        260,
        35,
        juce::Justification::centredLeft);

    g.setColour(juce::Colour(236, 100, 38));
    g.fillRect(20, 55, 1060, 2);

    g.setColour(juce::Colours::white);
    g.setFont(16.0f);
    g.drawText(
        "PADS",
        20,
        75,
        250,
        25,
        juce::Justification::centredLeft);

    g.drawText(
        "STEP SEQUENCER",
        300,
        75,
        400,
        25,
        juce::Justification::centredLeft);

    g.setColour(juce::Colour(90, 90, 95));
    g.drawText(
        "1 - 16",
        300,
        115,
        620,
        20,
        juce::Justification::centredLeft);
}

//==============================================================
void ResonixDrumAudioProcessorEditor::resized()
{
    // PAD GRID
    const int padWidth = 125;
    const int padHeight = 55;
    const int padGap = 8;

    for (int pad = 0; pad < 16; ++pad)
    {
        const int column = pad % 4;
        const int row = pad / 4;

        padButtons[pad].setBounds(
            20 + column * (padWidth + padGap),
            145 + row * (padHeight + padGap),
            padWidth,
            padHeight);
    }

    loadButton.setBounds(20, 405, 524, 40);
    infoLabel.setBounds(20, 455, 524, 45);

    // TRANSPORT CONTROLS
    playButton.setBounds(300, 105, 90, 32);
    stopButton.setBounds(400, 105, 90, 32);

    bpmLabel.setBounds(510, 105, 50, 32);
    bpmSlider.setBounds(565, 105, 300, 32);

    // STEP GRID
    const int stepWidth = 36;
    const int stepHeight = 25;
    const int stepGap = 3;

    for (int pad = 0; pad < 16; ++pad)
    {
        for (int step = 0; step < 16; ++step)
        {
            stepButtons[pad][step].setBounds(
                300 + step * (stepWidth + stepGap),
                145 + pad * (stepHeight + stepGap),
                stepWidth,
                stepHeight);
        }
    }
}

//==============================================================
bool ResonixDrumAudioProcessorEditor::isInterestedInFileDrag(
    const juce::StringArray& files)
{
    for (const auto& path : files)
    {
        const juce::File file(path);
        const juce::String extension = file.getFileExtension().toLowerCase();

        if (extension == ".wav" ||
            extension == ".aif" ||
            extension == ".aiff" ||
            extension == ".flac" ||
            extension == ".ogg")
        {
            return true;
        }
    }

    return false;
}

//==============================================================
void ResonixDrumAudioProcessorEditor::filesDropped(
    const juce::StringArray& files,
    int x,
    int y)
{
    if (files.isEmpty())
        return;

    for (int pad = 0; pad < 16; ++pad)
    {
        if (padButtons[pad].getBounds().contains(x, y))
        {
            const juce::File file(files[0]);

            if (file.existsAsFile())
            {
                if (audioProcessor.loadSample(pad, file))
                {
                    selectedPad = pad;
                    updateInfoLabel();
                }
            }

            return;
        }
    }
}

//==============================================================
void ResonixDrumAudioProcessorEditor::updateInfoLabel()
{
    const juce::String sampleName =
        audioProcessor.getSampleName(selectedPad);

    if (sampleName.isEmpty())
    {
        infoLabel.setText(
            "PAD " + juce::String(selectedPad + 1) + " - No sample loaded",
            juce::dontSendNotification);
    }
    else
    {
        infoLabel.setText(
            "PAD " + juce::String(selectedPad + 1) + " - " + sampleName,
            juce::dontSendNotification);
    }
}

//==============================================================
void ResonixDrumAudioProcessorEditor::timerCallback()
{
    updateStepDisplay();
}

//==============================================================
void ResonixDrumAudioProcessorEditor::updateStepDisplay()
{
    const int currentStep = audioProcessor.getCurrentStep();
    const bool playing = audioProcessor.isSequencerPlaying();

    if (currentStep == displayedStep && playing)
        return;

    displayedStep = currentStep;

    for (int pad = 0; pad < 16; ++pad)
    {
        for (int step = 0; step < 16; ++step)
        {
            auto& button = stepButtons[pad][step];

            const bool enabled = audioProcessor.getStep(pad, step);
            const bool isCurrentStep = playing && step == currentStep;

            if (isCurrentStep)
            {
                button.setColour(
                    juce::TextButton::buttonColourId,
                    juce::Colour(245, 190, 55));

                button.setColour(
                    juce::TextButton::buttonOnColourId,
                    juce::Colour(245, 190, 55));
            }
            else if (enabled)
            {
                button.setColour(
                    juce::TextButton::buttonColourId,
                    juce::Colour(236, 100, 38));

                button.setColour(
                    juce::TextButton::buttonOnColourId,
                    juce::Colour(236, 100, 38));
            }
            else
            {
                button.setColour(
                    juce::TextButton::buttonColourId,
                    juce::Colour(55, 57, 65));

                button.setColour(
                    juce::TextButton::buttonOnColourId,
                    juce::Colour(55, 57, 65));
            }

            button.setToggleState(
                enabled,
                juce::dontSendNotification);
        }
    }
}

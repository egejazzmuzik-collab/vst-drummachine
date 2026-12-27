
#include "PluginEditor.h"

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
        padButtons[pad].setClickingTogglesState(false);

        padButtons[pad].onClick = [this, pad]()
        {
            selectPad(pad);
            audioProcessor.triggerPad(pad);
        };

        padButtons[pad].setColour(
            juce::TextButton::buttonColourId,
            juce::Colour(0xff292d32));

        padButtons[pad].setColour(
            juce::TextButton::textColourOffId,
            juce::Colours::white);

        addAndMakeVisible(padButtons[pad]);
    }

    // LOAD SAMPLE BUTTON
    loadButton.setButtonText("LOAD SAMPLE");

    loadButton.onClick = [this]()
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Select a sample",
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
                    if (audioProcessor.loadSample(selectedPad, file))
                    {
                        updateInfoLabel();
                    }
                }
            });
    };

    addAndMakeVisible(loadButton);

    // SAMPLE INFORMATION
    infoLabel.setText("No sample loaded", juce::dontSendNotification);
    infoLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::white);
    infoLabel.setJustificationType(juce::Justification::centredLeft);

    addAndMakeVisible(infoLabel);

    // PLAY BUTTON
    playButton.onClick = [this]()
    {
        audioProcessor.setSequencerPlaying(true);
    };

    addAndMakeVisible(playButton);

    // STOP BUTTON
    stopButton.onClick = [this]()
    {
        audioProcessor.setSequencerPlaying(false);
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
        55,
        25);

    bpmSlider.setRange(60.0, 240.0, 1.0);
    bpmSlider.setValue(
        audioProcessor.getBpm(),
        juce::dontSendNotification);

    bpmSlider.onValueChange = [this]()
    {
        audioProcessor.setBpm(bpmSlider.getValue());
    };

    addAndMakeVisible(bpmSlider);

    // SINGLE SELECTED PAD SEQUENCER
    for (int step = 0; step < 16; ++step)
    {
        stepButtons[step].setButtonText(
            juce::String(step + 1));

        stepButtons[step].setClickingTogglesState(true);

        stepButtons[step].setColour(
            juce::TextButton::buttonColourId,
            juce::Colour(0xff292d32));

        stepButtons[step].setColour(
            juce::TextButton::buttonOnColourId,
            juce::Colour(0xff00bfa5));

        stepButtons[step].setColour(
            juce::TextButton::textColourOffId,
            juce::Colours::white);

        stepButtons[step].setColour(
            juce::TextButton::textColourOnId,
            juce::Colours::black);

        stepButtons[step].onClick = [this, step]()
        {
            audioProcessor.setStep(
                selectedPad,
                step,
                stepButtons[step].getToggleState());

            updateStepDisplay();
        };

        addAndMakeVisible(stepButtons[step]);
    }

    selectPad(0);

    startTimerHz(30);
}


// PAD SELECTION
void ResonixDrumAudioProcessorEditor::selectPad(int pad)
{
    if (pad < 0 || pad >= 16)
        return;

    selectedPad = pad;

    updatePadDisplay();
    updateInfoLabel();
    updateStepDisplay();

    repaint();
}


// UPDATE PAD DISPLAY
void ResonixDrumAudioProcessorEditor::updatePadDisplay()
{
    for (int pad = 0; pad < 16; ++pad)
    {
        if (pad == selectedPad)
        {
            padButtons[pad].setColour(
                juce::TextButton::buttonColourId,
                juce::Colour(0xff00a995));

            padButtons[pad].setColour(
                juce::TextButton::textColourOffId,
                juce::Colours::black);
        }
        else
        {
            padButtons[pad].setColour(
                juce::TextButton::buttonColourId,
                juce::Colour(0xff292d32));

            padButtons[pad].setColour(
                juce::TextButton::textColourOffId,
                juce::Colours::white);
        }
    }
}


// UPDATE SAMPLE INFORMATION
void ResonixDrumAudioProcessorEditor::updateInfoLabel()
{
    const juce::String sampleName =
        audioProcessor.getSampleName(selectedPad);

    if (sampleName.isEmpty())
    {
        infoLabel.setText(
            "PAD " + juce::String(selectedPad + 1)
                + " - No sample loaded",
            juce::dontSendNotification);
    }
    else
    {
        infoLabel.setText(
            "PAD " + juce::String(selectedPad + 1)
                + " - " + sampleName,
            juce::dontSendNotification);
    }
}


// UPDATE SEQUENCER DISPLAY
void ResonixDrumAudioProcessorEditor::updateStepDisplay()
{
    const int currentStep = audioProcessor.getCurrentStep();

    for (int step = 0; step < 16; ++step)
    {
        const bool active =
            audioProcessor.getStep(selectedPad, step);

        stepButtons[step].setToggleState(
            active,
            juce::dontSendNotification);

        if (currentStep == step
            && audioProcessor.isSequencerPlaying())
        {
            stepButtons[step].setColour(
                juce::TextButton::buttonColourId,
                juce::Colour(0xffffa726));
        }
        else
        {
            stepButtons[step].setColour(
                juce::TextButton::buttonColourId,
                juce::Colour(0xff292d32));
        }
    }

    updatePadDisplay();
}


// TIMER
void ResonixDrumAudioProcessorEditor::timerCallback()
{
    updateStepDisplay();
}


// PAINT
void ResonixDrumAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171a1e));

    g.setColour(juce::Colours::white);
    g.setFont(25.0f);
    g.drawText(
        "RESONIX DRUM",
        30,
        20,
        400,
        40,
        juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff00bfa5));
    g.fillRect(30, 68, 1040, 2);

    g.setColour(juce::Colours::white);
    g.setFont(16.0f);

    g.drawText(
        "PADS",
        30,
        85,
        250,
        25,
        juce::Justification::centredLeft);

    g.drawText(
        "SAMPLE",
        30,
        390,
        250,
        25,
        juce::Justification::centredLeft);

    g.drawText(
        "SEQUENCER",
        30,
        485,
        300,
        25,
        juce::Justification::centredLeft);
}


// RESIZE
void ResonixDrumAudioProcessorEditor::resized()
{
    // PAD GRID
    const int padWidth = 115;
    const int padHeight = 55;
    const int padGap = 8;

    const int padStartX = 30;
    const int padStartY = 120;

    for (int pad = 0; pad < 16; ++pad)
    {
        const int column = pad % 4;
        const int row = pad / 4;

        padButtons[pad].setBounds(
            padStartX + column * (padWidth + padGap),
            padStartY + row * (padHeight + 7),
            padWidth,
            padHeight);
    }

    // SAMPLE AREA
    infoLabel.setBounds(30, 420, 480, 28);
    loadButton.setBounds(30, 455, 180, 30);

    // TRANSPORT
    playButton.setBounds(30, 515, 90, 32);
    stopButton.setBounds(130, 515, 90, 32);

    // SEQUENCER
    const int stepWidth = 43;
    const int stepHeight = 38;
    const int stepGap = 5;

    const int stepStartX = 30;
    const int stepStartY = 555;

    for (int step = 0; step < 16; ++step)
    {
        stepButtons[step].setBounds(
            stepStartX + step * (stepWidth + stepGap),
            stepStartY,
            stepWidth,
            stepHeight);
    }

    // BPM - RIGHT SIDE OF SEQUENCER
    bpmLabel.setBounds(820, 555, 45, 30);
    bpmSlider.setBounds(870, 555, 200, 30);
}


// DRAG AND DROP CHECK
bool ResonixDrumAudioProcessorEditor::isInterestedInFileDrag(
    const juce::StringArray& files)
{
    if (files.isEmpty())
        return false;

    const juce::File file(files[0]);

    const juce::String extension =
        file.getFileExtension().toLowerCase();

    return extension == ".wav"
        || extension == ".aif"
        || extension == ".aiff"
        || extension == ".flac"
        || extension == ".ogg";
}


// FILE DROP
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

            if (audioProcessor.loadSample(pad, file))
            {
                selectPad(pad);
                updateInfoLabel();
            }

            return;
        }
    }
}

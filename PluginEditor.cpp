
#include "PluginEditor.h"

// =====================================================
// CONSTRUCTOR
// =====================================================

ResonixDrumAudioProcessorEditor::ResonixDrumAudioProcessorEditor(
    ResonixDrumAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    setSize(1100, 650);

    // -------------------------------------------------
    // PAD BUTTONS
    // -------------------------------------------------

    for (int i = 0; i < 16; ++i)
    {
        padButtons[i].setButtonText("PAD " + juce::String(i + 1));

        padButtons[i].setColour(
            juce::TextButton::buttonColourId,
            juce::Colour(0xff252b35));

        padButtons[i].setColour(
            juce::TextButton::buttonOnColourId,
            juce::Colour(0xffec6426));

        padButtons[i].setColour(
            juce::TextButton::textColourOffId,
            juce::Colours::white);

        padButtons[i].setColour(
            juce::TextButton::textColourOnId,
            juce::Colours::white);

        padButtons[i].onClick = [this, i]()
        {
            selectPad(i);
            audioProcessor.triggerPad(i);
        };

        addAndMakeVisible(padButtons[i]);
    }

    // -------------------------------------------------
    // SAMPLE
    // -------------------------------------------------

    loadButton.setButtonText("LOAD SAMPLE");

    loadButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(0xffec6426));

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
                const auto file = chooser.getResult();

                if (file.existsAsFile())
                {
                    audioProcessor.loadSample(selectedPad, file);
                    updateInfoLabel();
                }
            });
    };

    addAndMakeVisible(loadButton);

    infoLabel.setText("No sample loaded", juce::dontSendNotification);
    infoLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::lightgrey);

    infoLabel.setFont(14.0f);
    addAndMakeVisible(infoLabel);

    // -------------------------------------------------
    // TRANSPORT
    // -------------------------------------------------

    playButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(0xff2d8b65));

    stopButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(0xffa33d3d));

    playButton.onClick = [this]()
    {
        audioProcessor.setSequencerPlaying(true);
    };

    stopButton.onClick = [this]()
    {
        audioProcessor.setSequencerPlaying(false);
    };

    addAndMakeVisible(playButton);
    addAndMakeVisible(stopButton);

    bpmLabel.setText("BPM", juce::dontSendNotification);
    bpmLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::white);

    addAndMakeVisible(bpmLabel);

    bpmSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle(
        juce::Slider::TextBoxRight,
        false,
        60,
        22);

    bpmSlider.setRange(60.0, 240.0, 1.0);
    bpmSlider.setValue(
        audioProcessor.getBpm(),
        juce::dontSendNotification);

    bpmSlider.onValueChange = [this]()
    {
        audioProcessor.setBpm(bpmSlider.getValue());
    };

    addAndMakeVisible(bpmSlider);

    // -------------------------------------------------
    // SEQUENCER
    // -------------------------------------------------

    for (int i = 0; i < 16; ++i)
    {
        stepButtons[i].setButtonText(juce::String(i + 1));
        stepButtons[i].setClickingTogglesState(true);

        stepButtons[i].setColour(
            juce::TextButton::buttonColourId,
            juce::Colour(0xff252b35));

        stepButtons[i].setColour(
            juce::TextButton::buttonOnColourId,
            juce::Colour(0xffec6426));

        stepButtons[i].setColour(
            juce::TextButton::textColourOffId,
            juce::Colours::white);

        stepButtons[i].setColour(
            juce::TextButton::textColourOnId,
            juce::Colours::white);

        stepButtons[i].onClick = [this, i]()
        {
            audioProcessor.setStep(
                selectedPad,
                i,
                stepButtons[i].getToggleState());
        };

        addAndMakeVisible(stepButtons[i]);
    }

    // -------------------------------------------------
    // PAD PARAMETERS
    // -------------------------------------------------

    setupParameterControls();

    selectPad(0);

    startTimerHz(30);
}

// =====================================================
// PAINT
// =====================================================

void ResonixDrumAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171b22));

    g.setColour(juce::Colours::white);
    g.setFont(24.0f);

    g.drawText(
        "RESONIX DRUM",
        30,
        20,
        400,
        35,
        juce::Justification::left);

    g.setColour(juce::Colour(0xffec6426));
    g.fillRect(30, 65, 1040, 2);

    g.setColour(juce::Colours::white);
    g.setFont(16.0f);

    g.drawText(
        "PADS",
        30,
        85,
        450,
        25,
        juce::Justification::left);

    g.drawText(
        "PAD PARAMETERS",
        520,
        65,
        550,
        25,
        juce::Justification::left);

    g.setColour(juce::Colour(0xff454b55));
    g.drawHorizontalLine(525, 90.0f, 1070.0f);

    g.setColour(juce::Colour(0xff454b55));
    g.drawHorizontalLine(30, 535.0f, 1070.0f);
}

// =====================================================
// RESIZED
// =====================================================

void ResonixDrumAudioProcessorEditor::resized()
{
    // -------------------------------------------------
    // PADS
    // -------------------------------------------------

    const int padWidth = 105;
    const int padHeight = 55;
    const int padGapX = 8;
    const int padGapY = 9;

    for (int i = 0; i < 16; ++i)
    {
        const int row = i / 4;
        const int column = i % 4;

        padButtons[i].setBounds(
            30 + column * (padWidth + padGapX),
            120 + row * (padHeight + padGapY),
            padWidth,
            padHeight);
    }

    // -------------------------------------------------
    // SAMPLE
    // -------------------------------------------------

    infoLabel.setBounds(30, 385, 440, 25);
    loadButton.setBounds(30, 420, 180, 38);

    // -------------------------------------------------
    // TRANSPORT
    // -------------------------------------------------

    playButton.setBounds(30, 475, 100, 38);
    stopButton.setBounds(140, 475, 100, 38);

    bpmLabel.setBounds(270, 475, 45, 38);
    bpmSlider.setBounds(315, 475, 170, 38);

    // -------------------------------------------------
    // SEQUENCER
    // -------------------------------------------------

    for (int i = 0; i < 16; ++i)
    {
        stepButtons[i].setBounds(
            30 + i * 34,
            565,
            29,
            35);
    }

    // -------------------------------------------------
    // PARAMETERS
    // -------------------------------------------------

    const int columnWidth = 265;
    const int rowHeight = 58;

    for (int i = 0; i < NUM_CONTROLS; ++i)
    {
        const int column = i / 7;
        const int row = i % 7;

        const int x = 520 + column * 275;
        const int y = 100 + row * rowHeight;

        parameterLabels[i].setBounds(
            x,
            y,
            190,
            20);

        parameterValueLabels[i].setBounds(
            x + 190,
            y,
            75,
            20);

        parameterSliders[i].setBounds(
            x,
            y + 21,
            columnWidth,
            28);
    }
}

// =====================================================
// DRAG AND DROP
// =====================================================

bool ResonixDrumAudioProcessorEditor::isInterestedInFileDrag(
    const juce::StringArray& files)
{
    if (files.isEmpty())
        return false;

    const juce::File file(files[0]);

    const auto extension = file.getFileExtension().toLowerCase();

    return extension == ".wav"
        || extension == ".aif"
        || extension == ".aiff"
        || extension == ".flac"
        || extension == ".ogg";
}

void ResonixDrumAudioProcessorEditor::filesDropped(
    const juce::StringArray& files,
    int x,
    int y)
{
    if (files.isEmpty())
        return;

    for (int i = 0; i < 16; ++i)
    {
        if (padButtons[i].getBounds().contains(x, y))
        {
            const juce::File file(files[0]);

            if (audioProcessor.loadSample(i, file))
            {
                selectPad(i);
                updateInfoLabel();
            }

            return;
        }
    }
}

// =====================================================
// SELECT PAD
// =====================================================

void ResonixDrumAudioProcessorEditor::selectPad(int pad)
{
    if (pad < 0 || pad >= 16)
        return;

    selectedPad = pad;

    updatePadDisplay();
    updateInfoLabel();
    updateParameterDisplay();
    updateStepDisplay();
}

// =====================================================
// PAD DISPLAY
// =====================================================

void ResonixDrumAudioProcessorEditor::updatePadDisplay()
{
    for (int i = 0; i < 16; ++i)
    {
        padButtons[i].setColour(
            juce::TextButton::buttonColourId,
            i == selectedPad
                ? juce::Colour(0xffec6426)
                : juce::Colour(0xff252b35));
    }
}

void ResonixDrumAudioProcessorEditor::updateInfoLabel()
{
    const auto sampleName =
        audioProcessor.getSampleName(selectedPad);

    infoLabel.setText(
        "PAD " + juce::String(selectedPad + 1)
            + "  |  " + sampleName,
        juce::dontSendNotification);
}

// =====================================================
// SEQUENCER DISPLAY
// =====================================================

void ResonixDrumAudioProcessorEditor::updateStepDisplay()
{
    const int currentStep = audioProcessor.getCurrentStep();

    for (int i = 0; i < 16; ++i)
    {
        const bool enabled =
            audioProcessor.getStep(selectedPad, i);

        stepButtons[i].setToggleState(
            enabled,
            juce::dontSendNotification);

        if (i == currentStep)
        {
            stepButtons[i].setColour(
                juce::TextButton::buttonColourId,
                juce::Colour(0xffe6a323));
        }
        else
        {
            stepButtons[i].setColour(
                juce::TextButton::buttonColourId,
                juce::Colour(0xff252b35));
        }
    }

    displayedStep = currentStep;
}

// =====================================================
// PARAMETER CONTROLS
// =====================================================

void ResonixDrumAudioProcessorEditor::setupParameterControls()
{
    for (int i = 0; i < NUM_CONTROLS; ++i)
    {
        parameterLabels[i].setText(
            parameterNames[i],
            juce::dontSendNotification);

        parameterLabels[i].setColour(
            juce::Label::textColourId,
            juce::Colours::white);

        parameterLabels[i].setFont(12.0f);

        parameterValueLabels[i].setColour(
            juce::Label::textColourId,
            juce::Colour(0xffffb45c));

        parameterValueLabels[i].setFont(12.0f);
        parameterValueLabels[i].setJustificationType(
            juce::Justification::right);

        addAndMakeVisible(parameterLabels[i]);
        addAndMakeVisible(parameterValueLabels[i]);

        auto& slider = parameterSliders[i];

        slider.setSliderStyle(
            juce::Slider::LinearHorizontal);

        slider.setTextBoxStyle(
            juce::Slider::NoTextBox,
            false,
            0,
            0);

        slider.setColour(
            juce::Slider::trackColourId,
            juce::Colour(0xffec6426));

        slider.setColour(
            juce::Slider::thumbColourId,
            juce::Colours::white);

        slider.setColour(
            juce::Slider::backgroundColourId,
            juce::Colour(0xff353b45));

        switch (parameterTypes[i])
        {
            case ResonixDrumAudioProcessor::PadParameter::Gain:
                slider.setRange(0.0, 2.0, 0.01);
                break;

            case ResonixDrumAudioProcessor::PadParameter::Pitch:
                slider.setRange(-24.0, 24.0, 0.1);
                break;

            case ResonixDrumAudioProcessor::PadParameter::Pan:
                slider.setRange(-1.0, 1.0, 0.01);
                break;

            case ResonixDrumAudioProcessor::PadParameter::Gate:
                slider.setRange(0.0, 10000.0, 1.0);
                break;

            case ResonixDrumAudioProcessor::PadParameter::Attack:
                slider.setRange(0.0, 5000.0, 1.0);
                break;

            case ResonixDrumAudioProcessor::PadParameter::Hold:
                slider.setRange(0.0, 5000.0, 1.0);
                break;

            case ResonixDrumAudioProcessor::PadParameter::Decay:
                slider.setRange(0.0, 10000.0, 1.0);
                break;

            case ResonixDrumAudioProcessor::PadParameter::Sustain:
                slider.setRange(0.0, 1.0, 0.01);
                break;

            case ResonixDrumAudioProcessor::PadParameter::Release:
                slider.setRange(0.0, 10000.0, 1.0);
                break;

            case ResonixDrumAudioProcessor::PadParameter::SampleStart:
                slider.setRange(0.0, 0.99, 0.001);
                break;

            case ResonixDrumAudioProcessor::PadParameter::SampleEnd:
                slider.setRange(0.01, 1.0, 0.001);
                break;

            case ResonixDrumAudioProcessor::PadParameter::FilterCutoff:
                slider.setRange(20.0, 20000.0, 1.0);
                slider.setSkewFactorFromMidPoint(1000.0);
                break;

            case ResonixDrumAudioProcessor::PadParameter::FilterResonance:
                slider.setRange(0.1, 10.0, 0.01);
                break;
        }

        slider.onValueChange = [this, i]()
        {
            audioProcessor.setPadParameter(
                selectedPad,
                parameterTypes[i],
                static_cast<float>(
                    parameterSliders[i].getValue()));

            updateParameterValueLabel(i);
        };

        addAndMakeVisible(slider);
    }
}

// =====================================================
// UPDATE PARAMETER DISPLAY
// =====================================================

void ResonixDrumAudioProcessorEditor::updateParameterDisplay()
{
    for (int i = 0; i < NUM_CONTROLS; ++i)
    {
        const float value =
            audioProcessor.getPadParameter(
                selectedPad,
                parameterTypes[i]);

        parameterSliders[i].setValue(
            value,
            juce::dontSendNotification);

        updateParameterValueLabel(i);
    }
}

// =====================================================
// PARAMETER VALUE LABELS
// =====================================================

void ResonixDrumAudioProcessorEditor::updateParameterValueLabel(
    int controlIndex)
{
    if (controlIndex < 0 || controlIndex >= NUM_CONTROLS)
        return;

    const double value =
        parameterSliders[controlIndex].getValue();

    juce::String display;

    switch (parameterTypes[controlIndex])
    {
        case ResonixDrumAudioProcessor::PadParameter::Gain:
            display = juce::String(value, 2);
            break;

        case ResonixDrumAudioProcessor::PadParameter::Pitch:
            display = juce::String(value, 1) + " st";
            break;

        case ResonixDrumAudioProcessor::PadParameter::Pan:
            if (value < -0.01)
                display = "L " + juce::String(std::abs(value) * 100.0, 0) + "%";
            else if (value > 0.01)
                display = "R " + juce::String(value * 100.0, 0) + "%";
            else
                display = "CENTER";
            break;

        case ResonixDrumAudioProcessor::PadParameter::Gate:
        case ResonixDrumAudioProcessor::PadParameter::Attack:
        case ResonixDrumAudioProcessor::PadParameter::Hold:
        case ResonixDrumAudioProcessor::PadParameter::Decay:
        case ResonixDrumAudioProcessor::PadParameter::Release:
            display = juce::String(value, 0) + " ms";
            break;

        case ResonixDrumAudioProcessor::PadParameter::Sustain:
            display = juce::String(value * 100.0, 0) + "%";
            break;

        case ResonixDrumAudioProcessor::PadParameter::SampleStart:
        case ResonixDrumAudioProcessor::PadParameter::SampleEnd:
            display = juce::String(value * 100.0, 1) + "%";
            break;

        case ResonixDrumAudioProcessor::PadParameter::FilterCutoff:
            if (value >= 1000.0)
                display = juce::String(value / 1000.0, 2) + " kHz";
            else
                display = juce::String(value, 0) + " Hz";
            break;

        case ResonixDrumAudioProcessor::PadParameter::FilterResonance:
            display = juce::String(value, 2);
            break;
    }

    parameterValueLabels[controlIndex].setText(
        display,
        juce::dontSendNotification);
}

// =====================================================
// TIMER
// =====================================================

void ResonixDrumAudioProcessorEditor::timerCallback()
{
    const int currentStep = audioProcessor.getCurrentStep();

    if (currentStep != displayedStep)
        updateStepDisplay();

    bpmSlider.setValue(
        audioProcessor.getBpm(),
        juce::dontSendNotification);
}

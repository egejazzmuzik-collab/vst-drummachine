
#include "PluginEditor.h"
#include <cmath>

// =====================================================
// CONSTRUCTOR
// =====================================================

ResonixDrumAudioProcessorEditor::ResonixDrumAudioProcessorEditor(
    ResonixDrumAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    setSize(1500, 900);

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
    // SAMPLE LOADING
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
                    if (audioProcessor.loadSample(selectedPad, file))
                        updateInfoLabel();
                }
            });
    };

    addAndMakeVisible(loadButton);

    infoLabel.setText(
        "No sample loaded",
        juce::dontSendNotification);

    infoLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::lightgrey);

    infoLabel.setFont(14.0f);
    addAndMakeVisible(infoLabel);

    // -------------------------------------------------
    // SAMPLE BROWSER
    // -------------------------------------------------

    browserTitleLabel.setText(
        "SAMPLE BROWSER",
        juce::dontSendNotification);

    browserTitleLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffec6426));

    browserTitleLabel.setFont(15.0f);
    addAndMakeVisible(browserTitleLabel);

    browseFolderButton.setButtonText("BROWSE FOLDER");
    browseFolderButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(0xff353b45));

    browseFolderButton.onClick = [this]()
    {
        chooseBrowserFolder();
    };

    addAndMakeVisible(browseFolderButton);

    browserFolderLabel.setText(
        "No folder selected",
        juce::dontSendNotification);

    browserFolderLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::lightgrey);

    browserFolderLabel.setFont(11.0f);
    browserFolderLabel.setJustificationType(
        juce::Justification::centredLeft);

    addAndMakeVisible(browserFolderLabel);

    browserFileBox.setTextWhenNothingSelected(
        "Select an audio file");

    browserFileBox.setColour(
        juce::ComboBox::backgroundColourId,
        juce::Colour(0xff252b35));

    browserFileBox.setColour(
        juce::ComboBox::textColourId,
        juce::Colours::white);

    browserFileBox.setColour(
        juce::ComboBox::outlineColourId,
        juce::Colour(0xff454b55));

    browserFileBox.onChange = [this]()
    {
        updateBrowserDisplay();
    };

    addAndMakeVisible(browserFileBox);

    previewButton.setButtonText("PREVIEW");
    previewButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(0xff2d8b65));

    previewButton.onClick = [this]()
    {
        previewBrowserSample();
    };

    addAndMakeVisible(previewButton);

    stopPreviewButton.setButtonText("STOP");
    stopPreviewButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(0xffa33d3d));

    stopPreviewButton.onClick = [this]()
    {
        stopBrowserPreview();
    };

    addAndMakeVisible(stopPreviewButton);

    loadBrowserSampleButton.setButtonText("LOAD TO PAD");
    loadBrowserSampleButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(0xffec6426));

    loadBrowserSampleButton.onClick = [this]()
    {
        loadBrowserSample();
    };

    addAndMakeVisible(loadBrowserSampleButton);

    browserStatusLabel.setText(
        "Choose a folder to browse samples",
        juce::dontSendNotification);

    browserStatusLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::lightgrey);

    browserStatusLabel.setFont(11.0f);
    addAndMakeVisible(browserStatusLabel);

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

    bpmSlider.setSliderStyle(
        juce::Slider::LinearHorizontal);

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
    // BASIC PAD PARAMETERS
    // -------------------------------------------------

    setupParameterControls();

    // -------------------------------------------------
    // PAD EFFECT PARAMETERS
    // -------------------------------------------------

    setupPadEffectControls();

    // -------------------------------------------------
    // GLOBAL EFFECT PARAMETERS
    // -------------------------------------------------

    setupGlobalEffectControls();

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
    g.setFont(25.0f);

    g.drawText(
        "RESONIX DRUM",
        30, 20, 400, 35,
        juce::Justification::left);

    g.setColour(juce::Colour(0xffec6426));
    g.fillRect(30, 65, 1440, 2);

    g.setColour(juce::Colours::white);
    g.setFont(16.0f);

    g.drawText(
        "PADS",
        30, 85, 400, 25,
        juce::Justification::left);

    g.drawText(
        "PAD PARAMETERS",
        500, 85, 300, 25,
        juce::Justification::left);

    g.drawText(
        "PAD EFFECTS",
        820, 85, 300, 25,
        juce::Justification::left);

    g.drawText(
        "GLOBAL EFFECTS",
        1140, 85, 300, 25,
        juce::Justification::left);

    g.setColour(juce::Colour(0xff454b55));

    g.drawHorizontalLine(115, 500.0f, 1470.0f);
    g.drawHorizontalLine(680, 30.0f, 460.0f);

    g.drawVerticalLine(480, 90.0f, 870.0f);
    g.drawVerticalLine(805, 90.0f, 870.0f);
    g.drawVerticalLine(1125, 90.0f, 870.0f);

    g.setColour(juce::Colour(0xffec6426));
    g.setFont(12.0f);

    g.drawText(
        "BASIC SOUND",
        500, 115, 300, 20,
        juce::Justification::left);

    g.drawText(
        "EQ / SATURATION / TRANSIENT",
        820, 115, 300, 20,
        juce::Justification::left);

    g.drawText(
        "REVERB / DELAY",
        1140, 115, 300, 20,
        juce::Justification::left);
}

// =====================================================
// RESIZED
// =====================================================

void ResonixDrumAudioProcessorEditor::resized()
{
    // -------------------------------------------------
    // PADS
    // -------------------------------------------------

    const int padWidth = 100;
    const int padHeight = 52;
    const int padGapX = 8;
    const int padGapY = 9;

    for (int i = 0; i < 16; ++i)
    {
        const int row = i / 4;
        const int column = i % 4;

        padButtons[i].setBounds(
            30 + column * (padWidth + padGapX),
            125 + row * (padHeight + padGapY),
            padWidth,
            padHeight);
    }

    // -------------------------------------------------
    // SAMPLE LOADING
    // -------------------------------------------------

    infoLabel.setBounds(30, 385, 430, 25);
    loadButton.setBounds(30, 415, 180, 35);

    // -------------------------------------------------
    // SAMPLE BROWSER
    // -------------------------------------------------

    browserTitleLabel.setBounds(30, 465, 430, 22);
    browseFolderButton.setBounds(30, 492, 150, 32);
    browserFolderLabel.setBounds(190, 492, 270, 32);
    browserFileBox.setBounds(30, 532, 430, 32);

    previewButton.setBounds(30, 572, 105, 32);
    stopPreviewButton.setBounds(145, 572, 85, 32);
    loadBrowserSampleButton.setBounds(240, 572, 220, 32);

    browserStatusLabel.setBounds(30, 610, 430, 25);

    // -------------------------------------------------
    // TRANSPORT
    // -------------------------------------------------

    playButton.setBounds(30, 700, 95, 38);
    stopButton.setBounds(135, 700, 95, 38);

    bpmLabel.setBounds(250, 700, 45, 38);
    bpmSlider.setBounds(295, 700, 165, 38);

    // -------------------------------------------------
    // SEQUENCER
    // -------------------------------------------------

    for (int i = 0; i < 16; ++i)
    {
        stepButtons[i].setBounds(
            30 + i * 27,
            765,
            24,
            35);
    }

    // -------------------------------------------------
    // BASIC PARAMETERS
    // Two columns
    // -------------------------------------------------

    const int basicColumnWidth = 145;
    const int basicRowHeight = 78;

    for (int i = 0; i < NUM_CONTROLS; ++i)
    {
        const int column = i / 7;
        const int row = i % 7;

        const int x = 500 + column * 150;
        const int y = 145 + row * basicRowHeight;

        parameterLabels[i].setBounds(
            x, y, 105, 19);

        parameterValueLabels[i].setBounds(
            x + 105, y, 40, 19);

        parameterSliders[i].setBounds(
            x, y + 22, basicColumnWidth, 27);
    }

    // -------------------------------------------------
    // PAD EFFECT PARAMETERS
    // Two columns
    // -------------------------------------------------

    const int padFxColumnWidth = 145;
    const int padFxRowHeight = 92;

    for (int i = 0; i < NUM_PAD_EFFECT_CONTROLS; ++i)
    {
        const int column = i / 5;
        const int row = i % 5;

        const int x = 820 + column * 150;
        const int y = 145 + row * padFxRowHeight;

        padEffectLabels[i].setBounds(
            x, y, 105, 19);

        padEffectValueLabels[i].setBounds(
            x + 105, y, 40, 19);

        padEffectSliders[i].setBounds(
            x, y + 23, padFxColumnWidth, 27);
    }

    // -------------------------------------------------
    // GLOBAL EFFECT PARAMETERS
    // Two columns
    // -------------------------------------------------

    const int globalColumnWidth = 145;
    const int globalRowHeight = 92;

    for (int i = 0; i < NUM_GLOBAL_EFFECT_CONTROLS; ++i)
    {
        const int column = i / 5;
        const int row = i % 5;

        const int x = 1140 + column * 150;
        const int y = 145 + row * globalRowHeight;

        globalEffectLabels[i].setBounds(
            x, y, 105, 19);

        globalEffectValueLabels[i].setBounds(
            x + 105, y, 40, 19);

        globalEffectSliders[i].setBounds(
            x, y + 23, globalColumnWidth, 27);
    }
}

// =====================================================
// SAMPLE BROWSER FUNCTIONS
// =====================================================

bool ResonixDrumAudioProcessorEditor::isSupportedAudioFile(
    const juce::File& file)
{
    const auto extension = file.getFileExtension().toLowerCase();

    return extension == ".wav"
        || extension == ".aif"
        || extension == ".aiff"
        || extension == ".flac"
        || extension == ".ogg";
}

void ResonixDrumAudioProcessorEditor::chooseBrowserFolder()
{
    browserFolderChooser = std::make_unique<juce::FileChooser>(
        "Select a folder containing audio samples",
        browserDirectory.exists()
            ? browserDirectory
            : juce::File::getSpecialLocation(
                juce::File::userHomeDirectory));

    browserFolderChooser->launchAsync(
        juce::FileBrowserComponent::openMode
            | juce::FileBrowserComponent::canSelectDirectories,
        [this](const juce::FileChooser& chooser)
        {
            const auto folder = chooser.getResult();

            if (folder.isDirectory())
            {
                browserDirectory = folder;
                scanBrowserFolder();
            }
        });
}

void ResonixDrumAudioProcessorEditor::scanBrowserFolder()
{
    browserFiles.clear();
    browserFileBox.clear();

    if (!browserDirectory.isDirectory())
    {
        browserFolderLabel.setText(
            "No folder selected",
            juce::dontSendNotification);

        browserStatusLabel.setText(
            "Choose a valid folder",
            juce::dontSendNotification);

        return;
    }

    juce::Array<juce::File> foundFiles;

    browserDirectory.findChildFiles(
        foundFiles,
        juce::File::findFiles,
        false);

    for (const auto& file : foundFiles)
    {
        if (isSupportedAudioFile(file))
            browserFiles.add(file);
    }

    browserFolderLabel.setText(
        browserDirectory.getFullPathName(),
        juce::dontSendNotification);

    for (int i = 0; i < browserFiles.size(); ++i)
    {
        browserFileBox.addItem(
            browserFiles.getReference(i).getFileName(),
            i + 1);
    }

    if (browserFiles.isEmpty())
    {
        browserStatusLabel.setText(
            "No supported audio files found",
            juce::dontSendNotification);
    }
    else
    {
        browserStatusLabel.setText(
            juce::String(browserFiles.size())
                + " audio file(s) found",
            juce::dontSendNotification);

        browserFileBox.setSelectedId(
            1,
            juce::dontSendNotification);
    }

    updateBrowserDisplay();
}

void ResonixDrumAudioProcessorEditor::updateBrowserDisplay()
{
    const int selectedId = browserFileBox.getSelectedId();

    if (selectedId <= 0 || selectedId > browserFiles.size())
        return;

    const auto file = browserFiles.getReference(selectedId - 1);

    browserStatusLabel.setText(
        file.getFileName(),
        juce::dontSendNotification);
}

void ResonixDrumAudioProcessorEditor::previewBrowserSample()
{
    const int selectedId = browserFileBox.getSelectedId();

    if (selectedId <= 0 || selectedId > browserFiles.size())
    {
        browserStatusLabel.setText(
            "Select an audio file first",
            juce::dontSendNotification);

        return;
    }

    const auto file = browserFiles.getReference(selectedId - 1);

    if (audioProcessor.loadSamplePreview(file))
    {
        browserStatusLabel.setText(
            "Preview: " + file.getFileName(),
            juce::dontSendNotification);
    }
    else
    {
        browserStatusLabel.setText(
            "Could not preview this file",
            juce::dontSendNotification);
    }
}

void ResonixDrumAudioProcessorEditor::stopBrowserPreview()
{
    audioProcessor.stopSamplePreview();

    browserStatusLabel.setText(
        "Preview stopped",
        juce::dontSendNotification);
}

void ResonixDrumAudioProcessorEditor::loadBrowserSample()
{
    const int selectedId = browserFileBox.getSelectedId();

    if (selectedId <= 0 || selectedId > browserFiles.size())
    {
        browserStatusLabel.setText(
            "Select an audio file first",
            juce::dontSendNotification);

        return;
    }

    const auto file = browserFiles.getReference(selectedId - 1);

    if (audioProcessor.loadSample(selectedPad, file))
    {
        updateInfoLabel();

        browserStatusLabel.setText(
            file.getFileName()
                + " loaded to PAD "
                + juce::String(selectedPad + 1),
            juce::dontSendNotification);
    }
    else
    {
        browserStatusLabel.setText(
            "Could not load this sample",
            juce::dontSendNotification);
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

    return isSupportedAudioFile(file);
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
    updatePadEffectDisplay();
    updateGlobalEffectDisplay();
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
// SHARED SLIDER STYLE
// =====================================================

static void styleResonixSlider(juce::Slider& slider)
{
    slider.setSliderStyle(juce::Slider::LinearHorizontal);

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
}

static void styleResonixLabel(
    juce::Label& label,
    bool valueLabel = false)
{
    label.setColour(
        juce::Label::textColourId,
        valueLabel
            ? juce::Colour(0xffffb45c)
            : juce::Colours::white);

    label.setFont(11.0f);

    if (valueLabel)
        label.setJustificationType(juce::Justification::right);
}

// =====================================================
// BASIC PARAMETER CONTROLS
// =====================================================

void ResonixDrumAudioProcessorEditor::setupParameterControls()
{
    for (int i = 0; i < NUM_CONTROLS; ++i)
    {
        parameterLabels[i].setText(
            parameterNames[i],
            juce::dontSendNotification);

        styleResonixLabel(parameterLabels[i]);
        styleResonixLabel(parameterValueLabels[i], true);

        addAndMakeVisible(parameterLabels[i]);
        addAndMakeVisible(parameterValueLabels[i]);

        auto& slider = parameterSliders[i];

        styleResonixSlider(slider);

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
                static_cast<float>(parameterSliders[i].getValue()));

            updateParameterValueLabel(i);
        };

        addAndMakeVisible(slider);
    }
}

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
// PAD EFFECT CONTROLS
// =====================================================

void ResonixDrumAudioProcessorEditor::setupPadEffectControls()
{
    for (int i = 0; i < NUM_PAD_EFFECT_CONTROLS; ++i)
    {
        padEffectLabels[i].setText(
            padEffectNames[i],
            juce::dontSendNotification);

        styleResonixLabel(padEffectLabels[i]);
        styleResonixLabel(padEffectValueLabels[i], true);

        addAndMakeVisible(padEffectLabels[i]);
        addAndMakeVisible(padEffectValueLabels[i]);

        auto& slider = padEffectSliders[i];

        styleResonixSlider(slider);

        switch (padEffectTypes[i])
        {
            case ResonixDrumAudioProcessor::PadEffectParameter::EqLow:
            case ResonixDrumAudioProcessor::PadEffectParameter::EqMid:
            case ResonixDrumAudioProcessor::PadEffectParameter::EqHigh:
                slider.setRange(-18.0, 18.0, 0.1);
                break;

            case ResonixDrumAudioProcessor::PadEffectParameter::SaturationDrive:
                slider.setRange(0.0, 24.0, 0.1);
                break;

            case ResonixDrumAudioProcessor::PadEffectParameter::SaturationTone:
                slider.setRange(0.0, 1.0, 0.01);
                break;

            case ResonixDrumAudioProcessor::PadEffectParameter::SaturationMix:
                slider.setRange(0.0, 1.0, 0.01);
                break;

            case ResonixDrumAudioProcessor::PadEffectParameter::TransientAttack:
            case ResonixDrumAudioProcessor::PadEffectParameter::TransientSustain:
                slider.setRange(-1.0, 1.0, 0.01);
                break;

            case ResonixDrumAudioProcessor::PadEffectParameter::ReverbSend:
            case ResonixDrumAudioProcessor::PadEffectParameter::DelaySend:
                slider.setRange(0.0, 1.0, 0.01);
                break;
        }

        slider.onValueChange = [this, i]()
        {
            audioProcessor.setPadEffectParameter(
                selectedPad,
                padEffectTypes[i],
                static_cast<float>(padEffectSliders[i].getValue()));

            updatePadEffectValueLabel(i);
        };

        addAndMakeVisible(slider);
    }
}

void ResonixDrumAudioProcessorEditor::updatePadEffectDisplay()
{
    for (int i = 0; i < NUM_PAD_EFFECT_CONTROLS; ++i)
    {
        const float value =
            audioProcessor.getPadEffectParameter(
                selectedPad,
                padEffectTypes[i]);

        padEffectSliders[i].setValue(
            value,
            juce::dontSendNotification);

        updatePadEffectValueLabel(i);
    }
}

void ResonixDrumAudioProcessorEditor::updatePadEffectValueLabel(
    int controlIndex)
{
    if (controlIndex < 0 || controlIndex >= NUM_PAD_EFFECT_CONTROLS)
        return;

    const double value =
        padEffectSliders[controlIndex].getValue();

    juce::String display;

    switch (padEffectTypes[controlIndex])
    {
        case ResonixDrumAudioProcessor::PadEffectParameter::EqLow:
        case ResonixDrumAudioProcessor::PadEffectParameter::EqMid:
        case ResonixDrumAudioProcessor::PadEffectParameter::EqHigh:
            display = juce::String(value, 1) + " dB";
            break;

        case ResonixDrumAudioProcessor::PadEffectParameter::SaturationDrive:
            display = juce::String(value, 1) + " dB";
            break;

        case ResonixDrumAudioProcessor::PadEffectParameter::SaturationTone:
        case ResonixDrumAudioProcessor::PadEffectParameter::SaturationMix:
        case ResonixDrumAudioProcessor::PadEffectParameter::ReverbSend:
        case ResonixDrumAudioProcessor::PadEffectParameter::DelaySend:
            display = juce::String(value * 100.0, 0) + "%";
            break;

        case ResonixDrumAudioProcessor::PadEffectParameter::TransientAttack:
        case ResonixDrumAudioProcessor::PadEffectParameter::TransientSustain:
            display = juce::String(value, 2);
            break;
    }

    padEffectValueLabels[controlIndex].setText(
        display,
        juce::dontSendNotification);
}

// =====================================================
// GLOBAL EFFECT CONTROLS
// =====================================================

void ResonixDrumAudioProcessorEditor::setupGlobalEffectControls()
{
    for (int i = 0; i < NUM_GLOBAL_EFFECT_CONTROLS; ++i)
    {
        globalEffectLabels[i].setText(
            globalEffectNames[i],
            juce::dontSendNotification);

        styleResonixLabel(globalEffectLabels[i]);
        styleResonixLabel(globalEffectValueLabels[i], true);

        addAndMakeVisible(globalEffectLabels[i]);
        addAndMakeVisible(globalEffectValueLabels[i]);

        auto& slider = globalEffectSliders[i];

        styleResonixSlider(slider);

        switch (globalEffectTypes[i])
        {
            case ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbRoom:
            case ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbSize:
            case ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbDamping:
            case ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbMix:
            case ResonixDrumAudioProcessor::GlobalEffectParameter::DelayPingPong:
            case ResonixDrumAudioProcessor::GlobalEffectParameter::DelayMix:
                slider.setRange(0.0, 1.0, 0.01);
                break;

            case ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbDecay:
                slider.setRange(0.1, 10.0, 0.1);
                break;

            case ResonixDrumAudioProcessor::GlobalEffectParameter::DelayTime:
                slider.setRange(1.0, 2000.0, 1.0);
                break;

            case ResonixDrumAudioProcessor::GlobalEffectParameter::DelayFeedback:
                slider.setRange(0.0, 0.95, 0.01);
                break;
        }

        slider.onValueChange = [this, i]()
        {
            audioProcessor.setGlobalEffectParameter(
                globalEffectTypes[i],
                static_cast<float>(globalEffectSliders[i].getValue()));

            updateGlobalEffectValueLabel(i);
        };

        addAndMakeVisible(slider);
    }

    updateGlobalEffectDisplay();
}

void ResonixDrumAudioProcessorEditor::updateGlobalEffectDisplay()
{
    for (int i = 0; i < NUM_GLOBAL_EFFECT_CONTROLS; ++i)
    {
        const float value =
            audioProcessor.getGlobalEffectParameter(
                globalEffectTypes[i]);

        globalEffectSliders[i].setValue(
            value,
            juce::dontSendNotification);

        updateGlobalEffectValueLabel(i);
    }
}

void ResonixDrumAudioProcessorEditor::updateGlobalEffectValueLabel(
    int controlIndex)
{
    if (controlIndex < 0 || controlIndex >= NUM_GLOBAL_EFFECT_CONTROLS)
        return;

    const double value =
        globalEffectSliders[controlIndex].getValue();

    juce::String display;

    switch (globalEffectTypes[controlIndex])
    {
        case ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbRoom:
        case ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbSize:
        case ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbDamping:
        case ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbMix:
        case ResonixDrumAudioProcessor::GlobalEffectParameter::DelayPingPong:
        case ResonixDrumAudioProcessor::GlobalEffectParameter::DelayMix:
            display = juce::String(value * 100.0, 0) + "%";
            break;

        case ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbDecay:
            display = juce::String(value, 1) + " s";
            break;

        case ResonixDrumAudioProcessor::GlobalEffectParameter::DelayTime:
            display = juce::String(value, 0) + " ms";
            break;

        case ResonixDrumAudioProcessor::GlobalEffectParameter::DelayFeedback:
            display = juce::String(value * 100.0, 0) + "%";
            break;
    }

    globalEffectValueLabels[controlIndex].setText(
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

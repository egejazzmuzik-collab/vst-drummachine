#include "PluginEditor.h"

ResonixDrumAudioProcessorEditor::ResonixDrumAudioProcessorEditor(
    ResonixDrumAudioProcessor& processor)
    : AudioProcessorEditor(&processor), audioProcessor(processor)
{
    setSize(720, 500);

    for (int i = 0; i < static_cast<int>(padButtons.size()); ++i)
    {
        auto& button = padButtons[static_cast<size_t>(i)];
        button.setButtonText("PAD " + juce::String(i + 1));
        button.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff292b2e));
        button.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffec6426));
        button.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff3eee6));
        button.onClick = [this, i]
        {
            audioProcessor.triggerPad(i);
        };
        addAndMakeVisible(button);
    }
}

void ResonixDrumAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff17191b));

    g.setColour(juce::Colour(0xfff3eee6));
    g.setFont(juce::Font(26.0f, juce::Font::bold));
    g.drawText("RESONIX DRUM", 28, 20, 400, 38, juce::Justification::left);

    g.setColour(juce::Colour(0xffec6426));
    g.fillRect(28, 68, 110, 3);

    g.setColour(juce::Colour(0xff929292));
    g.setFont(12.0f);
    g.drawText("HYBRID DRUM ENGINE  /  PROTOTYPE 0.1", 28, 80, 400, 20,
               juce::Justification::left);

    g.setColour(juce::Colour(0xff66696d));
    g.drawText("Click a pad to audition its synthesized voice. MIDI notes 36–51 are mapped to pads 1–16.",
               28, getHeight() - 30, getWidth() - 56, 18, juce::Justification::left);
}

void ResonixDrumAudioProcessorEditor::resized()
{
    const int margin = 28;
    const int top = 125;
    const int gap = 12;
    const int padWidth = (getWidth() - margin * 2 - gap * 3) / 4;
    const int padHeight = (getHeight() - top - 62 - gap * 3) / 4;

    for (int i = 0; i < static_cast<int>(padButtons.size()); ++i)
    {
        const int column = i % 4;
        const int row = i / 4;
        padButtons[static_cast<size_t>(i)].setBounds(
            margin + column * (padWidth + gap),
            top + row * (padHeight + gap),
            padWidth, padHeight);
    }
}

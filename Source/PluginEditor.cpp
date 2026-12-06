#include "PluginEditor.h"

ReverseVerbAudioProcessorEditor::ReverseVerbAudioProcessorEditor (ReverseVerbAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setSize (520, 340);

    // Botones
    addAndMakeVisible (captureButton);
    addAndMakeVisible (previewButton);
    addAndMakeVisible (exportButton);
    addAndMakeVisible (dragZone);

    captureButton.onClick = [this]
    {
        statusMessage.clear();
        if (proc.isCapturing()) proc.stopCapture();
        else                    proc.startCapture();
    };

    previewButton.onClick = [this]
    {
        statusMessage.clear();
        if (proc.isPreviewing())
            proc.stopPreview();
        else
        {
            proc.startPreview();
            if (! proc.isPreviewing())
                statusMessage = "Nothing to preview. Capture some audio first.";
        }
    };

    exportButton.onClick = [this]
    {
        auto file = proc.exportWav (false);
        statusMessage = file.existsAsFile() ? "Saved: " + file.getFullPathName()
                                            : "Nothing to export. Capture some audio first.";
    };

    dragZone.getFile = [this] { return proc.exportWav (true); };

    // Estado
    addAndMakeVisible (statusLabel);
    statusLabel.setJustificationType (juce::Justification::centredLeft);
    statusLabel.setColour (juce::Label::textColourId, juce::Colours::white);

    // Knobs
    setupKnob (sizeSlider,   sizeLabel,   "Size");
    setupKnob (toneSlider,   toneLabel,   "Tone");
    setupKnob (widthSlider,  widthLabel,  "Width");
    setupKnob (depthSlider,  depthLabel,  "Depth");
    setupKnob (outputSlider, outputLabel, "Output (dB)");

    sizeAtt   = std::make_unique<SliderAtt> (proc.apvts, "size",   sizeSlider);
    toneAtt   = std::make_unique<SliderAtt> (proc.apvts, "tone",   toneSlider);
    widthAtt  = std::make_unique<SliderAtt> (proc.apvts, "width",  widthSlider);
    depthAtt  = std::make_unique<SliderAtt> (proc.apvts, "depth",  depthSlider);
    outputAtt = std::make_unique<SliderAtt> (proc.apvts, "output", outputSlider);

    // Combos
    addAndMakeVisible (lengthBox);
    addAndMakeVisible (tremBox);
    addAndMakeVisible (lengthLabel);
    addAndMakeVisible (tremLabel);

    lengthLabel.setText ("Length", juce::dontSendNotification);
    tremLabel.setText ("Tremolo", juce::dontSendNotification);
    lengthLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    tremLabel.setColour (juce::Label::textColourId, juce::Colours::white);

    if (auto* lengthParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("length")))
        lengthBox.addItemList (lengthParam->choices, 1);
    if (auto* tremParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("tremolo")))
        tremBox.addItemList (tremParam->choices, 1);

    lengthAtt = std::make_unique<ComboAtt> (proc.apvts, "length",  lengthBox);
    tremAtt   = std::make_unique<ComboAtt> (proc.apvts, "tremolo", tremBox);

    addAndMakeVisible (dryToggle);
    dryAtt = std::make_unique<ButtonAtt> (proc.apvts, "dry", dryToggle);

    startTimerHz (10);
}

void ReverseVerbAudioProcessorEditor::setupKnob (juce::Slider& s, juce::Label& l, const juce::String& text)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
    addAndMakeVisible (s);

    l.setText (text, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setColour (juce::Label::textColourId, juce::Colours::white);
    l.attachToComponent (&s, false);
    addAndMakeVisible (l);
}

void ReverseVerbAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e1e24));
}

void ReverseVerbAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (12);

    statusLabel.setBounds (area.removeFromTop (24));
    area.removeFromTop (6);

    auto buttons = area.removeFromTop (36);
    captureButton.setBounds (buttons.removeFromLeft (110));
    buttons.removeFromLeft (8);
    previewButton.setBounds (buttons.removeFromLeft (110));
    buttons.removeFromLeft (8);
    exportButton.setBounds (buttons.removeFromLeft (110));
    buttons.removeFromLeft (8);
    dragZone.setBounds (buttons);

    area.removeFromTop (12);

    auto row = area.removeFromTop (28);
    lengthLabel.setBounds (row.removeFromLeft (50));
    lengthBox.setBounds (row.removeFromLeft (90));
    row.removeFromLeft (16);
    tremLabel.setBounds (row.removeFromLeft (60));
    tremBox.setBounds (row.removeFromLeft (80));
    row.removeFromLeft (16);
    dryToggle.setBounds (row);

    area.removeFromTop (30); // espacio para las etiquetas de los knobs

    const int knobW = area.getWidth() / 5;
    sizeSlider.setBounds   (area.removeFromLeft (knobW).reduced (6));
    toneSlider.setBounds   (area.removeFromLeft (knobW).reduced (6));
    widthSlider.setBounds  (area.removeFromLeft (knobW).reduced (6));
    depthSlider.setBounds  (area.removeFromLeft (knobW).reduced (6));
    outputSlider.setBounds (area.removeFromLeft (knobW).reduced (6));
}

void ReverseVerbAudioProcessorEditor::timerCallback()
{
    captureButton.setButtonText (proc.isCapturing() ? "Stop capture" : "Capture");
    previewButton.setButtonText (proc.isPreviewing() ? "Stop" : "Preview");

    juce::String text;

    if (statusMessage.isNotEmpty())
        text = statusMessage;
    else if (proc.isCapturing())
        text = "Recording... " + juce::String (proc.getCapturedSeconds(), 1) + " s (play audio in your DAW)";
    else if (proc.hasCapture())
        text = "Captured: " + juce::String (proc.getCapturedSeconds(), 1) + " s";
    else
        text = "Press Capture, then play your audio in the DAW.";

    statusLabel.setText (text, juce::dontSendNotification);
}

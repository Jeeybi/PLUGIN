#pragma once

#include "PluginProcessor.h"

// Zona para arrastrar el WAV resultante hacia el DAW
class DragZone : public juce::Component
{
public:
    std::function<juce::File()> getFile;

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff2d4a4a));
        g.setColour (juce::Colours::white);
        g.setFont (15.0f);
        g.drawText ("Drag to DAW", getLocalBounds(), juce::Justification::centred);
        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.drawRect (getLocalBounds(), 1);
    }

    void mouseDown (const juce::MouseEvent&) override { dragStarted = false; }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragStarted || e.getDistanceFromDragStart() < 6 || ! getFile)
            return;

        dragStarted = true;
        auto file = getFile();

        if (file.existsAsFile())
        {
            juce::StringArray files;
            files.add (file.getFullPathName());
            juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this);
        }
    }

private:
    bool dragStarted = false;
};

class ReverseVerbAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit ReverseVerbAudioProcessorEditor (ReverseVerbAudioProcessor&);
    ~ReverseVerbAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider&, juce::Label&, const juce::String& text);

    ReverseVerbAudioProcessor& proc;

    juce::TextButton captureButton { "Capture" };
    juce::TextButton previewButton { "Preview" };
    juce::TextButton exportButton  { "Export WAV" };
    DragZone dragZone;

    juce::Label statusLabel;

    juce::Slider sizeSlider, toneSlider, widthSlider, depthSlider, outputSlider;
    juce::Label  sizeLabel, toneLabel, widthLabel, depthLabel, outputLabel;

    juce::ComboBox lengthBox, tremBox;
    juce::Label lengthLabel, tremLabel;
    juce::ToggleButton dryToggle { "Include dry sound" };

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAtt> sizeAtt, toneAtt, widthAtt, depthAtt, outputAtt;
    std::unique_ptr<ComboAtt>  lengthAtt, tremAtt;
    std::unique_ptr<ButtonAtt> dryAtt;

    juce::String statusMessage;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverseVerbAudioProcessorEditor)
};

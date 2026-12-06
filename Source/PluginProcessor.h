#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>

class ReverseVerbAudioProcessor : public juce::AudioProcessor
{
public:
    ReverseVerbAudioProcessor();
    ~ReverseVerbAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ReverseVerb"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- API usada por la interfaz ----
    void startCapture();
    void stopCapture();
    bool isCapturing() const { return capturing.load(); }
    bool hasCapture() const { return capturedLength.load() > 0; }
    double getCapturedSeconds() const;

    void startPreview();
    void stopPreview();
    bool isPreviewing() const { return previewing.load(); }

    // Renderiza y guarda un WAV. Si forDrag es true, usa un archivo temporal fijo.
    juce::File exportWav (bool forDrag);

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    bool renderResult();

    static constexpr double maxCaptureSeconds = 30.0;

    juce::SpinLock bufferLock;
    juce::AudioBuffer<float> captured;
    juce::AudioBuffer<float> rendered;

    std::atomic<int> capturedLength { 0 };
    std::atomic<bool> capturing { false };
    std::atomic<bool> previewing { false };
    std::atomic<int> previewPos { 0 };
    std::atomic<double> currentBpm { 120.0 };
    std::atomic<double> captureSampleRate { 0.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverseVerbAudioProcessor)
};

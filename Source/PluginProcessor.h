#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include <vector>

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

    const juce::String getName() const override { return "RIFT"; }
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
    void clearCapture();
    float getCapturePeak() const { return capturePeak.load(); }
    bool wasLastCaptureSilent() const { return lastCaptureSilent.load(); }
    bool isCapturing() const { return capturing.load(); }
    bool isArmed() const { return armed.load(); }
    bool hasCapture() const { return capturedLength.load() > 0; }
    bool hasResult() const { return renderedLength.load() > 0; }
    double getCapturedSeconds() const;
    double getResultSeconds() const;
    double getEffectiveBpm() const;
    float getInLevel() const { return inLevel.load(); }
    int getUiTheme() const { return uiTheme.load(); }
    void setUiTheme (int i) { uiTheme = i; apvts.state.setProperty ("uiTheme", i, nullptr); }
    float getOutLevel() const { return outLevel.load(); }

    // Seleccion de la parte capturada (fracciones 0..1 de lo capturado)
    void setSelection (float start, float end);
    float getSelectionStart() const { return selStart.load(); }
    float getSelectionEnd() const { return selEnd.load(); }
    void getCapturedPeaks (std::vector<float>& peaks, int numPoints) const;
    float getSourceFraction() const;

    // Carga un archivo de audio (arrastrado al plugin) como si fuera una captura
    bool loadAudioFile (const juce::File& file, juce::String& errorMessage);

    int getUiWidth() const { return uiWidth.load(); }
    bool hasSavedUiWidth() const { return uiWidthSaved.load(); }
    bool hasSavedUiTheme() const { return uiThemeSaved.load(); }
    void setUiWidth (int w) { uiWidth = w; apvts.state.setProperty ("uiWidth", w, nullptr); }

    void setLoopPreview (bool b) { loopPreview = b; }
    void setSourceName (const juce::String& n) { sourceName = n; }

    void startPlaySource();
    void stopPlaySource();
    bool isPlayingSource() const { return playingSource.load(); }
    bool isHostPlaying() const { return hostPlaying.load(); }

    void startPreview();
    void stopPreview();
    bool isPreviewing() const { return previewing.load(); }
    float getPreviewFraction() const;

    // Vuelve a calcular el resultado con los parametros actuales
    bool renderNow() { return renderResult(); }

    // Datos para dibujar la forma de onda del resultado
    void getResultPeaks (std::vector<float>& peaks, int numPoints, float& dryStartFraction) const;

    // Valores actuales de los parametros (para detectar cambios)
    std::vector<float> getParamSignature() const;

    // Presets
    static juce::StringArray getFactoryPresetNames();
    static juce::StringArray getFactoryPresetCategories();
    void applyFactoryPreset (int index);
    bool savePreset (const juce::File& file);
    bool loadPreset (const juce::File& file);

    // Renderiza y guarda un WAV. Si forDrag es true, usa un archivo temporal fijo.
    juce::File exportWav (bool forDrag);

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    bool renderResult();
    bool ensureRendered();                 // reusa el ultimo resultado si nada cambio
    std::vector<float> renderKey() const;
    std::vector<float> lastRenderKey;
    int renderedExportLength = 0;

    // ---- Cuadre a tempo del archivo que se arrastra ----
    // capturePpq: posicion (en negras) del DAW donde empezo la captura.
    //  -1 = desconocida (sin transporte), -2 = archivo cargado (su inicio se toma como inicio de compas)
    std::atomic<double> capturePpq { -1.0 };
    double blockPpq = -1.0;                // posicion al inicio del bloque actual (hilo de audio)
    // Cuadricula del DAW al empezar la captura (si el DAW la informa)
    double blockBeatsPerBar = 0.0, blockBarStartPpq = -1.0e9; int64_t blockBarCount = -1;
    std::atomic<double> captureBeatsPerBar { 0.0 };    // 0 = el DAW no lo dijo: se usa el selector de RIFT
    std::atomic<double> captureBarStartPpq { -1.0e9 }; // inicio del compas donde empezo la captura
    std::atomic<int64_t> captureBarCount { -1 };       // numero de ese compas (desde 0), si el DAW lo da
    std::atomic<double> captureBpm { 0.0 };            // BPM al capturar (para avisar si cambia)
    int exportPad = 0;                     // silencio al inicio para que el archivo empiece en un compas
public:
    // mode 0 = sin cuadre, 1 = compas del DAW, 2 = compases respecto a tu clip,
    // 3 = sin posicion del DAW: el INICIO del archivo va 'beats' tiempos antes de donde entra tu sonido
    struct DropInfo { int mode = 0; int bar = 0; double beats = 0.0; double beatsPerBar = 4.0; bool sigFromHost = false; bool bpmChanged = false; };
    DropInfo getDropInfo() const
    {
        auto d = dropInfo;
        const double cb = captureBpm.load();
        d.bpmChanged = d.mode != 0 && cb > 20.0 && std::abs (currentBpm.load() - cb) > 0.5;   // el DAW cambio de tempo despues de capturar
        return d;
    }
    struct AiReport
    {
        bool used = false; float noiseDb = 0, deEssDb = 0, gateDb = 0, duckDb = 0, mudHz = 0;
        juce::StringArray detectKeys, detectVals, actionKeys, actionVals;   // lo que escucho / lo que ajusto
    };
    AiReport getAiReport() const { return aiReport; }
private:
    DropInfo dropInfo;
    AiReport aiReport;
    void computeDropAlignment (int onsetInCapture, int dryStartInOutput);
    void rememberCaptureGrid (bool withPosition);
    std::atomic<int> sourceVersion { 0 };

    static constexpr double maxCaptureSeconds = 30.0;

    mutable juce::SpinLock bufferLock;
    juce::AudioBuffer<float> captured;
    juce::AudioBuffer<float> rendered;

    std::atomic<int> capturedLength { 0 };
    std::atomic<int> renderedLength { 0 };
    std::atomic<int> renderedDryStart { 0 };
    std::atomic<bool> capturing { false };
    std::atomic<bool> armed { false };
    std::atomic<int> silentBlocks { 0 };
    std::atomic<int> stopBlocks { 0 };
    std::atomic<float> capturePeak { 0.0f };
    std::atomic<bool> lastCaptureSilent { false };
    bool startedByTransport = false;
    std::atomic<bool> previewing { false };
    std::atomic<bool> hostPlaying { false };
    std::atomic<int> previewPos { 0 };
    std::atomic<bool> playingSource { false };
    std::atomic<float> inLevel { 0.0f };
    std::atomic<int> uiTheme { 0 };
    std::atomic<int> uiWidth { 900 };
    std::atomic<bool> uiWidthSaved { false };
    std::atomic<bool> uiThemeSaved { false };
    std::atomic<bool> loopPreview { false };
    juce::String sourceName { "Capture" };
    std::atomic<float> outLevel { 0.0f };
    std::atomic<int> sourcePos { 0 };
    std::atomic<float> selStart { 0.0f };
    std::atomic<float> selEnd { 1.0f };
    std::atomic<double> currentBpm { 120.0 };
    std::atomic<double> captureSampleRate { 0.0 };

    std::atomic<float>* autoParam = nullptr;
    bool wasPlaying = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverseVerbAudioProcessor)
};

#pragma once
#include <array>
#include "FontData.h"
#include <juce_gui_basics/juce_gui_basics.h>
namespace rvfont
{
    // Tipografia Inter incluida dentro del plugin (se ve igual en todos los equipos)
    inline juce::Typeface::Ptr face (bool bold, bool heavy)
    {
        static juce::Typeface::Ptr reg  = juce::Typeface::createSystemTypefaceFor (FontData::interRegular,  (size_t) FontData::interRegularSize);
        static juce::Typeface::Ptr semi = juce::Typeface::createSystemTypefaceFor (FontData::interSemiBold, (size_t) FontData::interSemiBoldSize);
        static juce::Typeface::Ptr bld  = juce::Typeface::createSystemTypefaceFor (FontData::interBold,     (size_t) FontData::interBoldSize);
        return bold ? (heavy ? bld : semi) : reg;
    }
    inline juce::Font make (float size, bool bold)
    {
        const float s = juce::jmax (size, bold ? 11.0f : 11.5f);
        return juce::Font (face (bold, s >= 16.0f)).withHeight (s);
    }
}


#include "PluginProcessor.h"
#include <vector>
#include <functional>

// Idioma de la interfaz: 0 = English (por defecto), 1 = Espanol
namespace i18n
{
    int  getLang();
    void setLang (int lang);
    juce::String translate (const juce::String& english);
}
inline juce::String tr (const juce::String& english) { return i18n::translate (english); }

// ------------------------------------------------------------------
// Temas visuales: solo cambian la estetica, nunca el sonido
// ------------------------------------------------------------------
struct Theme
{
    juce::String name, title, subtitle;
    bool light = false, italicTitle = false, spikes = false;

    juce::Colour bgTop, bgBottom, glowA, glowB;
    juce::Colour accent, accent2, accent3, good, rec;
    juce::Colour knob[9];
    juce::Colour text, textDim, knobText, track;
    juce::Colour btnTop, btnBot, popupBg;
    juce::Colour panelTint;
    float panelAlphaTop = 0.05f, panelAlphaBot = 0.015f;
    juce::Colour edgeA, edgeB;
    juce::Colour wfTop, wfBottom, grid;
    juce::Colour waveA1, waveA2, waveB1, waveB2, flare;

    float cut = 14.0f;        // tamaño de las esquinas cortadas (0 = redondeado)
    float radius = 16.0f;     // radio si no hay esquinas cortadas
    float pillRound = 1.0f;   // 1 = pastilla completa
    int fx = 0;               // decoracion de fondo
    int waveStyle = 0;        // 0 relleno brillante, 1 barras, 2 alambre
    int logoStyle = 0;        // 0 destello, 1 barras, 2 chevron
    int style = 0;            // personalidad animada (particulas y luces de perillas): = indice del theme
};

int getNumThemes();
Theme getTheme (int index);

// Forma de panel: esquinas cortadas (estilo RIFT) o redondeada
juce::Path makePanelPath (juce::Rectangle<float> r, float cut, float radius);

// ------------------------------------------------------------------
class ReverseLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ReverseLookAndFeel();

    void setTheme (const Theme& t);
    Theme theme;
    int animLevel = 1;         // 0 apagadas, 1 ligeras, 2 completas
    float animTime = 0.0f;     // reloj de animacion (segundos) para luces y parpadeos

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;

    juce::Font getComboBoxFont (juce::ComboBox&) override;

    juce::Label* createSliderTextBox (juce::Slider&) override;

    // Vineta de ayuda (aparece al dejar el mouse quieto sobre un control)
    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                           juce::Rectangle<int> parentArea) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;

private:
    juce::TextLayout makeTipLayout (const juce::String& text) const;
};

// ------------------------------------------------------------------
// Zona para arrastrar el WAV resultante hacia el DAW
// ------------------------------------------------------------------
class DragZone : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<juce::File()> getFile;
    const Theme* theme = nullptr;

    void setReady (bool r)
    {
        if (r != ready)
        {
            ready = r;
            repaint();
        }
    }

    // Resalta la zona unos segundos cuando hay un resultado nuevo listo para arrastrar
    void flash() { flashUntil = juce::Time::getMillisecondCounter() + 3500; repaint(); }

    void paint (juce::Graphics& g) override;

    void mouseEnter (const juce::MouseEvent&) override { over = true;  repaint(); }
    void mouseExit  (const juce::MouseEvent&) override { over = false; repaint(); }
    void mouseDown  (const juce::MouseEvent&) override { dragStarted = false; }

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
    bool ready = false;
    bool over = false;
    juce::uint32 flashUntil = 0;
};

// ------------------------------------------------------------------
// Forma de onda del resultado
// ------------------------------------------------------------------
class WaveformView : public juce::Component, public juce::SettableTooltipClient
{
public:
    const Theme* theme = nullptr;

    void setData (const std::vector<float>& newPeaks, float newDryStart)
    {
        if (peaks.empty() && animated)
            reveal = 0.0f;            // primer resultado: aparece con animacion
        peaks = newPeaks;
        dryStart = newDryStart;
        repaint();
    }

    void setAiText (const juce::String& heard, const juce::String& did)
    {
        if (heard != aiHeard || did != aiText) { aiHeard = heard; aiText = did; repaint(); }
    }

    // Estado de la captura para la pantalla grande: 0 = nada, 1 = esperando (armado), 2 = grabando
    void setCaptureState (int state, float seconds, float level)
    {
        if (state != capState || state != 0)
        {
            capState = state; capSeconds = seconds; capLevel = juce::jlimit (0.0f, 1.0f, level);
            repaint();
        }
    }

    void clearData (const juce::String& newMessage)
    {
        if (! peaks.empty() || newMessage != message)
        {
            peaks.clear();
            message = newMessage;
            repaint();
        }
    }

    void setExportsOriginal (bool e) { if (e != exportsOriginal) { exportsOriginal = e; repaint(); } }
    bool exportsOriginal = false;
    void setMode (int m)
    {
        if (m != mode) { mode = m; repaint(); }
    }

    void setPlayhead (float newPlayhead)
    {
        if (std::abs (newPlayhead - playhead) > 0.0005f)
        {
            playhead = newPlayhead;
            repaint();
        }
    }

    void setAnimated (bool b) { animated = b; if (! b) { reveal = 1.0f; repaint(); } }

    // Avanza la animacion de aparicion (se llama desde el temporizador)
    void tickReveal (float dt = 0.033f)
    {
        if (reveal < 1.0f)
        {
            reveal = juce::jmin (1.0f, reveal + 1.5f * dt);
            repaint();
        }
    }

    void paint (juce::Graphics& g) override;
    void drawFx (juce::Graphics& g);

private:
    std::vector<float> peaks;
    float dryStart = 0.0f;
    float reveal = 1.0f;
    int capState = 0;
    juce::String aiText, aiHeard;
    float capSeconds = 0.0f, capLevel = 0.0f;
    bool animated = true;
public:
    float animTime = 0.0f;
    int animLevel = 0;
private:
    int mode = 0;
    float playhead = -1.0f;
    juce::String message { "Capture audio to see the waveform." };
};

// ------------------------------------------------------------------
// Vista de lo capturado, con recuadro para elegir la parte a usar
// ------------------------------------------------------------------
class CaptureView : public juce::Component, public juce::SettableTooltipClient
{
public:
    const Theme* theme = nullptr;
    std::function<void (float, float)> onSelectionChanged;

    void setPeaks (const std::vector<float>& p) { peaks = p; repaint(); }
    void setSelection (float s, float e)
    {
        if (std::abs (s - selStart) > 0.0001f || std::abs (e - selEnd) > 0.0001f)
        {
            selStart = s;
            selEnd = e;
            repaint();
        }
    }
    void setPlayhead (float p)
    {
        if (std::abs (p - playhead) > 0.0005f) { playhead = p; repaint(); }
    }
    void setRecording (bool r) { if (r != recording) { recording = r; repaint(); } }

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    enum class Drag { none, create, left, right, move };

    float toFraction (float x) const;
    Drag hitTest (float x) const;
    void changed() { if (onSelectionChanged) onSelectionChanged (selStart, selEnd); }

    std::vector<float> peaks;
    float selStart = 0.0f, selEnd = 1.0f, playhead = -1.0f;
    bool recording = false;
    Drag drag = Drag::none;
    float anchor = 0.0f, moveOffset = 0.0f;
};

// ------------------------------------------------------------------
// Medidor de nivel vertical por segmentos
// ------------------------------------------------------------------
class LevelMeter : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit LevelMeter (const juce::String& labelText) : label (labelText) {}

    const Theme* theme = nullptr;

    void setLevel (float l)
    {
        const float newDisplay = juce::jmax (l, display * 0.82f);
        const float newPeak = juce::jmax (l, peakHold * 0.975f);

        if (std::abs (newDisplay - display) > 0.002f || std::abs (newPeak - peakHold) > 0.002f)
        {
            display = newDisplay;
            peakHold = newPeak;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override;

private:
    juce::String label;
    float display = 0.0f;
    float peakHold = 0.0f;
};

// ------------------------------------------------------------------
// Lienzo de tamaño fijo (900 x 744) que se escala al cambiar el tamaño de la ventana
// ------------------------------------------------------------------
class Canvas : public juce::Component
{
public:
    std::function<void (juce::Graphics&)> onPaint;
    void paint (juce::Graphics& g) override { if (onPaint) onPaint (g); }
};

// Aviso que aparece al arrastrar un archivo de audio sobre el plugin
class DropOverlay : public juce::Component
{
public:
    const Theme* theme = nullptr;

    DropOverlay() { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override;
};

// ------------------------------------------------------------------
// Intro + mini tutorial (se puede omitir)
// ------------------------------------------------------------------
// Estrella para elegir el theme favorito (se dibuja con un trazo, no depende de la tipografia)
class StarButton : public juce::Button
{
public:
    juce::Colour colour { juce::Colours::white };
    bool filled = false;
    StarButton() : juce::Button ("star") {}
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat().reduced (3.0f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        juce::Path p;
        p.addStar (b.getCentre(), 5, r * 0.46f, r, -1.5708f);
        const auto c = colour.withAlpha (down ? 1.0f : (over ? 0.95f : (filled ? 0.9f : 0.65f)));
        if (filled) { g.setColour (c.withAlpha (0.25f)); g.fillEllipse (b.expanded (2.0f)); g.setColour (c); g.fillPath (p); }
        else        { g.setColour (c); g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved)); }
    }
};

class TutorialOverlay : public juce::Component, private juce::Timer
{
public:
    struct Step
    {
        const char* title;
        const char* body;
        std::function<juce::Rectangle<int>()> target;   // vacio = tarjeta al centro
    };

    const Theme* theme = nullptr;
    std::vector<Step> steps;
    std::function<void (juce::Graphics&, float, float, float)> drawLogo;
    std::function<void (int)> onLanguage;
    std::function<void()> onClose;
    bool showLanguage = true;
    const char* lastLabel = "LET'S GO";

    TutorialOverlay();

    void start();
    void refreshTexts();
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void go (int newIndex);
    void finish();
    void timerCallback() override;
    juce::Rectangle<int> getTarget() const;

    int index = 0;
    float anim = 0.0f;
    int tick = 0;
    juce::Rectangle<int> card;
    juce::TextButton nextBtn, backBtn, skipBtn, enBtn, esBtn;
};

// ------------------------------------------------------------------
// Capa transparente con los efectos animados de la onda
class WaveFx : public juce::Component
{
public:
    WaveformView* wf = nullptr;
    WaveFx() { setInterceptsMouseClicks (false, false); setOpaque (false); }
    void paint (juce::Graphics& g) override { if (wf != nullptr) wf->drawFx (g); }
};

class ReverseVerbAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        public juce::FileDragAndDropTarget,
                                        private juce::Timer
{
public:
    juce::String dropHintText (bool shortForm) const { return dropHint (shortForm); }   // para pruebas
    explicit ReverseVerbAudioProcessorEditor (ReverseVerbAudioProcessor&);
    ~ReverseVerbAudioProcessorEditor() override;

    void resized() override;

    // Arrastrar audio dentro del plugin
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray& files, int x, int y) override;
    void fileDragExit (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

    static constexpr int kW = 900;
    static constexpr int kHAdvanced = 792;
    static constexpr int kHSimple = 650;
    int kH = kHSimple;
    bool simpleMode = true;
    juce::TextButton simpleBtn { "SIMPLE" }, advancedBtn { "ADVANCED" };
    void setSimpleMode (bool simple, bool resizeWindow);
    void layoutSimplePage();
    void applyModeVisibility();

private:
    void paintCanvas (juce::Graphics&);
    void layoutContent();
    void timerCallback() override;
    void setupKnob (juce::Slider&, juce::Label&, const juce::String& text, int index);
    void refreshWaveform();
    void applyTheme (int index);
    void drawPanel (juce::Graphics&, juce::Rectangle<int>);
    void drawBackdrop (juce::Graphics&);
    void drawLogo (juce::Graphics&, float x, float y, float size);
    void setPage (int page);
    void layoutPage();
    void updateModeDimming();
    void applyLanguage();
    void startTutorial();

    ReverseVerbAudioProcessor& proc;
    ReverseLookAndFeel lookAndFeel;
    int themeIndex = 0;

    Canvas canvas;
    DropOverlay dropOverlay;

    juce::TextButton captureButton { "CAPTURE" };
    juce::TextButton clearButton   { "CLEAR" };
    juce::TextButton playButton    { "PLAY" };
    juce::TextButton previewButton { "PREVIEW" };
    juce::TextButton exportButton  { "EXPORT WAV" };
    DragZone dragZone;
    WaveformView waveform;
    WaveFx waveFx;
    CaptureView captureView;
    LevelMeter inMeter { "IN" }, outMeter { "OUT" };

    juce::Label statusLabel;

    juce::ComboBox presetBox, themeBox;
    StarButton themeStar;
    void updateThemeStar();
    void fillPresetBox();
    juce::TextButton prevPreset { "<" }, nextPreset { ">" };
    juce::TextButton abA { "A" }, abB { "B" };
    juce::TextButton loopButton { "LOOP" };
    juce::TooltipWindow tooltipWindow { this, 550 };
    std::vector<float> abValues[2];
    bool abStored[2] = { true, false };
    int abCurrent = 0;
    juce::TextButton saveButton { "SAVE" };
    juce::TextButton loadButton { "LOAD" };
    juce::ToggleButton autoToggle { "Auto capture" };
    juce::ToggleButton aiToggle { "AI ENHANCE" };
    juce::ToggleButton fxOn[7];                       // SPACE/RISER (reverb), PITCH, DIST, MOD, FILTER, TIME, DELAY
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> fxOnAtt[7];

    juce::Slider sizeSlider, toneSlider, widthSlider, curveSlider, fadeSlider, gapSlider, lowcutSlider, depthSlider, outputSlider;
    juce::Label  sizeLabel, toneLabel, widthLabel, curveLabel, fadeLabel, gapLabel, lowcutLabel, depthLabel, outputLabel;
    juce::Slider* knobs[9] = { &sizeSlider, &toneSlider, &widthSlider, &curveSlider, &fadeSlider, &gapSlider, &lowcutSlider, &depthSlider, &outputSlider };
    juce::Label*  knobLabels[9] = { &sizeLabel, &toneLabel, &widthLabel, &curveLabel, &fadeLabel, &gapLabel, &lowcutLabel, &depthLabel, &outputLabel };

    juce::ComboBox lengthBox, tremBox;
    juce::ToggleButton dryToggle { "Include original" };

    juce::Slider bpmSlider;
    juce::Label timeLabel;
    juce::ToggleButton bpmAutoToggle { "Tempo sync" };
    juce::ComboBox sigBox;

    juce::ComboBox sourceBox;          // parametro (no visible); los botones lo controlan
    juce::TextButton vocalPill { "VOCAL" }, instrPill { "INSTRUMENT" };

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAtt> sizeAtt, toneAtt, widthAtt, curveAtt, fadeAtt, gapAtt, lowcutAtt, depthAtt, outputAtt;
    std::unique_ptr<ComboAtt>  lengthAtt, tremAtt, sigAtt, sourceAtt;
    std::unique_ptr<ButtonAtt> dryAtt, autoAtt, bpmAutoAtt, aiAtt;
    std::unique_ptr<SliderAtt> bpmAtt;

    // ---- Laboratorio de efectos (pestañas) ----
    struct FxKnob  { juce::Slider s; juce::Label l; std::unique_ptr<SliderAtt> att; int page = 0; juce::String id, en; };
    struct FxCombo { juce::ComboBox c; std::unique_ptr<ComboAtt> att; int page = 0; juce::String caption; };
    std::vector<std::unique_ptr<FxKnob>>  fxKnobs;
    std::vector<std::unique_ptr<FxCombo>> fxCombos;
    std::vector<std::pair<juce::ComboBox*, juce::StringArray>> choiceBoxes;   // opciones en ingles para traducir
    juce::ComboBox languageBox;
    juce::TextButton tutorialButton { "?" };
    juce::TextButton aboutButton { "i" };
    juce::String aboutTitle, aboutBody;
    void showAbout();
    TutorialOverlay tutorial;
    juce::ComboBox modeBox;                       // parametro "mode" (los botones lo controlan)
    std::unique_ptr<ComboAtt> modeAtt;
    juce::TextButton modePills[3] { juce::TextButton ("RISER"), juce::TextButton ("THROW"), juce::TextButton ("PROCESSED") };
    juce::TextButton tabButtons[8];
    int currentPage = 0;
    int tabActiveMask = -1;
    int lastMode = -1;
    juce::Rectangle<int> modeCaptionRect, modeDescRect, comboCaptionRect, contentArea, outputDivider;
    juce::String comboCaptionText;

    std::unique_ptr<juce::FileChooser> chooser;

    juce::Rectangle<int> headerPanel, knobPanel, stripPanel;
    juce::Rectangle<int> timingRect, sourceRect, motionRect, optionsRect;
    juce::Rectangle<int> presetCaption, themeCaption;
    juce::String statusMessage;
    void resultReady();                  // captura o archivo listo: escuchar una vez y marcar "arrastra al DAW"
    juce::String dropHint (bool shortForm) const;

    bool wasCapturing = false;
    bool paramsDirty = false;
    int lastCapturedPeaksLen = -1;
    int animTick = 0;

    // ---- Animaciones suaves ----
    struct Mote { float x = 0, y = 0, vx = 0, vy = 0, size = 1, phase = 0, alpha = 0.3f, a = 0, rad = 0, spd = 0, ecc = 1; };
    void respawnMote (Mote& m, bool anywhere);
    bool pendingMoteReseed = true;
    int animFrame = 0;
    double lastTickMs = 0.0, dtEma = 33.0;
    int overload = 0;
    int animLevel = 1;                 // 0 = apagadas, 1 = ligeras, 2 = completas
    int animFps = 60;                  // 0 = infinito (sigue al monitor), 60, 30
    std::unique_ptr<juce::VBlankAttachment> vblank;
    int animBoxId() const;
    void applyTiming();
    int activeMotes = 10;
    juce::ComboBox animBox;
    juce::TextButton sizeButton, fpsButton;
    void showSizeMenu();
    void startAdvancedTutorial();
    std::vector<TutorialOverlay::Step> mainSteps, advSteps;
    void applyScalePercent (int pct);
    juce::Image bgCache;
    int bgCacheTheme = -1, bgCacheW = 0;
    void setAnimLevel (int level, bool save);
    void drawBackground (juce::Graphics& g);
    void drawAmbient (juce::Graphics& g);
    juce::Rectangle<int> ambientRect() const;
    juce::Rectangle<int> lastAmbientRect;
    std::array<Mote, 32> motes;
    float logoGlow = 0.0f;
    std::vector<juce::Button*> animButtons;
    std::vector<juce::Slider*> animKnobs;
    void collectAnimTargets();
    void tickAnimations (float dt, bool lightsDue, bool travelDue);
    void tickMotes (float level, float dt);
    void runAnimations();
    double lastAnimMs = 0.0;
    float accMotes = 0.0f, accAmbient = 0.0f, accKnobs = 0.0f, accFx = 0.0f;
    int fastPhase = 0;
    bool showFps = false;
    double fpsT0 = 0.0; int fpsCount = 0; float fpsValue = 0.0f;
    void drawMotes (juce::Graphics& g);
    juce::Rectangle<int> logoRect() const;
    int settleTicks = 0;
    std::vector<float> lastSignature;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverseVerbAudioProcessorEditor)
};

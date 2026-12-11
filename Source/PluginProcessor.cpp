#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "FdnReverb.h"
#include "FxEngine.h"
#include "AiEnhance.h"
#include "RenderCore.h"
#include <cmath>

namespace
{
    struct PV { const char* id; float v; };

    struct FactoryPreset
    {
        const char* name;
        const char* category;
        std::vector<PV> values;
    };

    // Modos: 0 Riser, 1 Throw, 2 Processed
    const std::vector<FactoryPreset>& getPresets()
    {
        static const std::vector<FactoryPreset> presets =
        {
            // ---------------- Risers ----------------
            { "Default", "Risers",        { { "length",2 }, { "size",.7f }, { "tone",.5f } } },
            { "Vocal Rise", "Risers",     { { "length",1 }, { "size",.6f }, { "tone",.6f }, { "width",.9f }, { "lowcut",150 } } },
            { "Big Wash", "Risers",       { { "length",3 }, { "size",1 }, { "tone",.35f }, { "curve",.45f }, { "rvbmix",.7f }, { "lowcut",100 } } },
            { "Tight Chop", "Risers",     { { "length",0 }, { "size",.4f }, { "tone",.7f }, { "width",.8f }, { "curve",.3f }, { "lowcut",200 }, { "tremolo",2 }, { "depth",.8f } } },
            { "Dark Swell", "Risers",     { { "length",2 }, { "size",.85f }, { "tone",.2f }, { "curve",.75f }, { "lowcut",60 } } },
            { "With Original", "Risers",  { { "length",1 }, { "size",.7f }, { "dry",1 } } },
            { "Reverse Echo Riser", "Risers", { { "length",2 }, { "size",.6f }, { "deltype",1 }, { "delfb",.45f }, { "delmix",.7f }, { "deltone",.45f }, { "dry",1 } } },
            { "Pitch Riser", "Risers",    { { "length",2 }, { "size",.7f }, { "pitch",7 }, { "formant",3 }, { "lowcut",200 }, { "dry",1 } } },

            // ---------------- Throws & Delays ----------------
            { "Vocal Throw", "Throws & Delays",    { { "mode",1 }, { "length",0 }, { "size",.55f }, { "rvbmix",.55f }, { "deltype",1 }, { "delfb",.4f }, { "delmix",.7f }, { "deltone",.5f } } },
            { "Ping-Pong Throw", "Throws & Delays",{ { "mode",1 }, { "length",1 }, { "size",.6f }, { "rvbmix",.4f }, { "deltype",4 }, { "delfb",.55f }, { "delmix",.7f }, { "deltone",.55f } } },
            { "Dotted Echo", "Throws & Delays",    { { "mode",1 }, { "length",1 }, { "rvbmix",.35f }, { "deltype",3 }, { "delfb",.5f }, { "delmix",.65f }, { "deltone",.4f } } },
            { "Ad-lib Emphasis", "Throws & Delays",{ { "mode",1 }, { "length",0 }, { "rvbmix",.45f }, { "deltype",2 }, { "delfb",.3f }, { "delmix",.5f }, { "harm",1 }, { "harmmix",.35f } } },
            { "Big Space", "Throws & Delays",      { { "mode",1 }, { "length",3 }, { "size",1 }, { "tone",.4f }, { "rvbmix",.65f }, { "lowcut",120 } } },
            { "Reverse Vocal", "Throws & Delays",  { { "mode",1 }, { "length",1 }, { "timefx",1 }, { "timeamt",1 }, { "rvbmix",.5f } } },

            // ---------------- Vocal FX ----------------
            { "Formant -4 + Dist", "Vocal FX", { { "mode",2 }, { "formant",-4 }, { "disttype",1 }, { "drive",.55f }, { "disttone",.55f }, { "distmix",.9f } } },
            { "Formant Up", "Vocal FX",     { { "mode",2 }, { "formant",5 } } },
            { "Octave Down", "Vocal FX",    { { "mode",2 }, { "pitch",-12 }, { "ftype",1 }, { "cutoff",5000 } } },
            { "Helium", "Vocal FX",         { { "mode",2 }, { "pitch",9 }, { "formant",3 } } },
            { "Harmony Stack", "Vocal FX",  { { "mode",1 }, { "length",0 }, { "rvbmix",.35f }, { "harm",7 }, { "harmmix",.6f } } },
            { "Octave Doubler", "Vocal FX", { { "mode",2 }, { "harm",3 }, { "harmmix",.5f }, { "modtype",2 }, { "modamt",.5f }, { "modrate",.8f } } },
            { "Fifth Layer", "Vocal FX",    { { "mode",2 }, { "harm",4 }, { "harmmix",.55f } } },

            // ---------------- Creative FX ----------------
            { "Trap Distortion", "Creative FX",{ { "mode",2 }, { "disttype",2 }, { "drive",.7f }, { "disttone",.6f }, { "distmix",1 }, { "ftype",2 }, { "cutoff",250 } } },
            { "Robot Voice", "Creative FX",    { { "mode",2 }, { "modtype",3 }, { "modamt",.85f }, { "modrate",4 } } },
            { "Telephone", "Creative FX",      { { "mode",2 }, { "ftype",3 }, { "cutoff",1300 }, { "disttype",1 }, { "drive",.2f }, { "distmix",.45f } } },
            { "Radio Crush", "Creative FX",    { { "mode",2 }, { "ftype",1 }, { "cutoff",3500 }, { "reso",.3f }, { "disttype",4 }, { "drive",.7f }, { "distmix",.8f } } },
            { "Flanger Sweep", "Creative FX",  { { "mode",1 }, { "length",0 }, { "rvbmix",.3f }, { "modtype",1 }, { "modamt",.7f }, { "modrate",.4f } } },
            { "Wide Chorus", "Creative FX",    { { "mode",1 }, { "length",2 }, { "rvbmix",.5f }, { "modtype",2 }, { "modamt",.7f }, { "modrate",.6f } } },
            { "Auto-Pan Space", "Creative FX", { { "mode",1 }, { "length",1 }, { "rvbmix",.5f }, { "modtype",4 }, { "modamt",.9f }, { "modrate",1.5f } } },

            // ---------------- Transitions ----------------
            { "Stutter Build", "Transitions",  { { "mode",2 }, { "timefx",5 }, { "timeamt",.8f } } },
            { "Filter Sweep Up", "Transitions",{ { "mode",2 }, { "ftype",4 }, { "reso",.45f } } },
            { "Tape Stop", "Transitions",      { { "mode",2 }, { "timefx",2 }, { "timeamt",.5f } } },
            { "Tape Start", "Transitions",     { { "mode",2 }, { "timefx",3 }, { "timeamt",.5f } } },
            { "Stutter Out", "Transitions",    { { "mode",2 }, { "timefx",4 }, { "timeamt",.5f } } }
        };
        return presets;
    }

    void setParamValue (juce::AudioProcessorValueTreeState& state, const juce::String& id, float plainValue)
    {
        if (auto* p = state.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
    }
}

ReverseVerbAudioProcessor::ReverseVerbAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    autoParam = apvts.getRawParameterValue ("auto");
}

juce::AudioProcessorValueTreeState::ParameterLayout ReverseVerbAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "length", 1 }, "Length",
        juce::StringArray { "1/4 Bar", "1/2 Bar", "1 Bar", "2 Bars", "4 Bars" }, 2));   // 1 compas por defecto: subida larga y pareja

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "size", 1 }, "Size",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tone", 1 }, "Tone",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "width", 1 }, "Width",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "curve", 1 }, "Curve",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lowcut", 1 }, "Low cut",
        juce::NormalisableRange<float> (20.0f, 800.0f, 0.1f, 0.35f), 20.0f));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "tremolo", 1 }, "Tremolo",
        juce::StringArray { "Off", "1/8", "1/16", "1/32" }, 0));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "depth", 1 }, "Depth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "dry", 1 }, "Include original", false));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output",
        juce::NormalisableRange<float> (-24.0f, 6.0f, 0.1f), 0.0f));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "auto", 1 }, "Auto capture", false));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "spaceon", 1 }, "Reverb on", true));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "harmon", 1 }, "Pitch on", true));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "distn", 1 }, "Dist on", true));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "modn", 1 }, "Mod on", true));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "filtn", 1 }, "Filter on", true));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "timen", 1 }, "Time on", true));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "deln", 1 }, "Delay on", true));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "ai", 1 }, "AI Enhance", false));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "source", 1 }, "Source",
        juce::StringArray { "Vocal", "Instrument" }, 0));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "bpmauto", 1 }, "BPM from host", true));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "bpm", 1 }, "BPM",
        juce::NormalisableRange<float> (40.0f, 240.0f, 1.0f), 120.0f));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "timesig", 1 }, "Time signature",
        juce::StringArray { "4/4", "3/4", "6/8", "2/4" }, 0));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fadein", 1 }, "Fade in",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gap", 1 }, "Gap",
        juce::NormalisableRange<float> (0.0f, 250.0f, 1.0f), 0.0f));

    auto addF = [&layout] (const char* id, const char* name, float lo, float hi, float step, float def, float skew = 1.0f)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (lo, hi, step, skew), def));
    };
    auto addC = [&layout] (const char* id, const char* name, juce::StringArray items, int def = 0)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def));
    };

    addC ("mode", "Mode", { "Riser", "Throw", "Processed" }, 0);
    addF ("rvbmix", "Reverb mix", 0.0f, 1.0f, 0.001f, 0.6f);

    addF ("pitch",   "Pitch",   -24.0f, 24.0f, 0.1f, 0.0f);
    addF ("formant", "Formant", -12.0f, 12.0f, 0.1f, 0.0f);
    addC ("harm", "Harmony", { "Off", "Octave Up", "Octave Down", "Octaves", "Fifth", "Minor 3rd", "Major 3rd", "Power Stack" }, 0);
    addF ("harmmix", "Harmony mix", 0.0f, 1.0f, 0.001f, 0.65f);

    addC ("disttype", "Dist type", { "Off", "Soft", "Trap", "Fold", "Crush" }, 0);
    addF ("drive",    "Drive",     0.0f, 1.0f, 0.001f, 0.5f);
    addF ("disttone", "Dist tone", 0.0f, 1.0f, 0.001f, 0.7f);
    addF ("distmix",  "Dist mix",  0.0f, 1.0f, 0.001f, 1.0f);

    addC ("modtype", "Mod type", { "Off", "Flanger", "Chorus", "Robot", "Auto-Pan" }, 0);
    addF ("modamt",  "Mod amount", 0.0f, 1.0f, 0.001f, 0.65f);
    addF ("modrate", "Mod rate",   0.05f, 10.0f, 0.01f, 0.8f, 0.5f);

    addC ("ftype", "Filter type", { "Off", "Low Pass", "High Pass", "Telephone", "Sweep Up", "Sweep Down" }, 0);
    addF ("cutoff", "Cutoff", 20.0f, 18000.0f, 1.0f, 2000.0f, 0.3f);
    addF ("reso",   "Resonance", 0.0f, 1.0f, 0.001f, 0.2f);

    addC ("timefx", "Time FX", { "Off", "Reverse", "Tape Stop", "Tape Start", "Stutter", "Stutter Rise" }, 0);
    addF ("timeamt", "Time amount", 0.0f, 1.0f, 0.001f, 0.5f);

    addC ("deltype", "Delay type", { "Off", "Throw 1/4", "Throw 1/8", "Throw 1/8 dotted", "Ping-Pong 1/8", "Ping-Pong 1/4" }, 0);
    addF ("delfb",   "Delay feedback", 0.0f, 0.85f, 0.001f, 0.4f);
    addF ("delmix",  "Delay mix",      0.0f, 1.0f, 0.001f, 0.6f);
    addF ("deltone", "Delay tone",     0.0f, 1.0f, 0.001f, 0.6f);

    return layout;
}

void ReverseVerbAudioProcessor::prepareToPlay (double sampleRate, int)
{

    const juce::SpinLock::ScopedLockType lock (bufferLock);

    if (std::abs (captureSampleRate.load() - sampleRate) > 0.5 || captured.getNumSamples() == 0)
    {
        captureSampleRate = sampleRate;
        captured.setSize (2, (int) (sampleRate * maxCaptureSeconds));
        captured.clear();
        rendered.setSize (2, 0);
        renderedLength = 0;
        renderedDryStart = 0;
        capturedLength = 0;
        previewing = false;
        capturing = false;
    }

    wasPlaying = false;
}

bool ReverseVerbAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
}

void ReverseVerbAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (numCh <= 0 || numSamples <= 0)
        return;

    inLevel = buffer.getMagnitude (0, numSamples);

    // Tempo y estado de reproduccion del host
    bool playing = false;

    if (auto* ph = getPlayHead())
    {
        auto pos = ph->getPosition();
        if (pos.hasValue())
        {
            auto bpm = pos->getBpm();
            if (bpm.hasValue() && *bpm > 20.0)
                currentBpm = *bpm;

            playing = pos->getIsPlaying();
            hostPlaying = playing;
            const auto ppq = pos->getPpqPosition();
            blockPpq = (playing && ppq.hasValue()) ? *ppq : -1.0;

            // compas del DAW (si lo informa): asi se respeta 3/4, 6/8, cambios de compas, etc.
            blockBeatsPerBar = 0.0; blockBarStartPpq = -1.0e9; blockBarCount = -1;
            if (const auto ts = pos->getTimeSignature(); ts.hasValue() && ts->numerator > 0 && ts->denominator > 0)
                blockBeatsPerBar = (double) ts->numerator * 4.0 / (double) ts->denominator;
            if (const auto lb = pos->getPpqPositionOfLastBarStart(); lb.hasValue())
                blockBarStartPpq = *lb;
            if (const auto bc = pos->getBarCount(); bc.hasValue())
                blockBarCount = *bc;
        }
    }

    // Captura automatica: empieza al dar Play y termina al parar
    if (autoParam != nullptr && autoParam->load() > 0.5f)
    {
        if (playing && ! wasPlaying && ! previewing.load())
        {
            const juce::SpinLock::ScopedTryLockType lock (bufferLock);
            if (lock.isLocked())
            {
                capturedLength = 0;
                stopBlocks = 0;
                capturePeak = 0.0f;
                startedByTransport = true;
                capturePpq = blockPpq;
                rememberCaptureGrid (true);
                capturing = true;
            }
        }
        else if (! playing && wasPlaying && capturing.load())
        {
            capturing = false;
        }
    }

    // Captura "armada": CAPTURE queda esperando. La grabacion empieza sola cuando
    // el host da Play o cuando llega sonido, y termina al parar el host.
    if (armed.load() && ! previewing.load())
    {
        const bool transportStart = playing && ! wasPlaying;
        const bool hasSound = inLevel.load() > 0.003f;

        if (transportStart || (hasSound && playing) || (hasSound && ! wasPlaying))
        {
            const juce::SpinLock::ScopedTryLockType lock (bufferLock);
            if (lock.isLocked())
            {
                capturedLength = 0;
                silentBlocks = 0;
                stopBlocks = 0;
                capturePeak = 0.0f;
                startedByTransport = playing;
                capturePpq = playing ? blockPpq : -1.0;
                rememberCaptureGrid (playing);
                armed = false;
                capturing = true;
            }
        }
    }

    // Si grabando y el host para, terminar la captura
    if (capturing.load() && startedByTransport)
    {
        if (playing)
            stopBlocks = 0;
        else if (stopBlocks.fetch_add (1) >= juce::jmax (2, (int) (0.15 * captureSampleRate.load() / juce::jmax (1, numSamples))))
            capturing = false;
    }

    // Si el host no informa del transporte, terminar tras un silencio largo
    if (capturing.load() && ! startedByTransport && capturedLength.load() > 0)
    {
        if (inLevel.load() < 0.003f)
        {
            const int limit = (int) (3.0 * captureSampleRate.load() / juce::jmax (1, numSamples));
            if (silentBlocks.fetch_add (1) > limit)
                capturing = false;
        }
        else
            silentBlocks = 0;
    }

    wasPlaying = playing;

    // Grabacion del audio que entra
    if (capturing.load())
    {
        if (inLevel.load() > capturePeak.load())
            capturePeak = inLevel.load();

        const juce::SpinLock::ScopedTryLockType lock (bufferLock);
        if (lock.isLocked())
        {
            const int pos = capturedLength.load();
            const int space = captured.getNumSamples() - pos;
            const int n = juce::jmin (numSamples, space);

            if (n > 0)
            {
                for (int ch = 0; ch < 2; ++ch)
                    captured.copyFrom (ch, pos, buffer, juce::jmin (ch, numCh - 1), 0, n);

                capturedLength = pos + n;
            }

            if (n < numSamples)
                capturing = false; // buffer lleno
        }
    }

    // Reproduccion de la vista previa
    if (previewing.load())
    {
        const juce::SpinLock::ScopedTryLockType lock (bufferLock);
        if (lock.isLocked())
        {
            buffer.clear();

            int pos = previewPos.load();
            const int total = rendered.getNumSamples();
            const int n = juce::jmax (0, juce::jmin (numSamples, total - pos));

            if (n > 0)
            {
                for (int ch = 0; ch < numCh; ++ch)
                    buffer.copyFrom (ch, 0, rendered, juce::jmin (ch, 1), pos, n);
            }

            pos += n;
            previewPos = pos;

            if (pos >= total)
            {
                if (loopPreview.load() && total > 0)
                    pos = 0;
                else
                    previewing = false;
            }

            previewPos = pos;
        }
    }

    // Reproduccion de la fuente capturada (boton Play)
    if (playingSource.load())
    {
        const juce::SpinLock::ScopedTryLockType lock (bufferLock);
        if (lock.isLocked())
        {
            buffer.clear();

            int pos = sourcePos.load();
            const int total = juce::jlimit (0, capturedLength.load(),
                                            (int) (selEnd.load() * (float) capturedLength.load()));
            const int n = juce::jmax (0, juce::jmin (numSamples, total - pos));

            if (n > 0)
            {
                for (int ch = 0; ch < numCh; ++ch)
                    buffer.copyFrom (ch, 0, captured, juce::jmin (ch, 1), pos, n);
            }

            pos += n;
            sourcePos = pos;

            if (pos >= total)
                playingSource = false;
        }
    }

    outLevel = buffer.getMagnitude (0, numSamples);
}

juce::AudioProcessorEditor* ReverseVerbAudioProcessor::createEditor()
{
    return new ReverseVerbAudioProcessorEditor (*this);
}

void ReverseVerbAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("uiTheme", uiTheme.load(), nullptr);
    state.setProperty ("uiWidth", uiWidth.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void ReverseVerbAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));

            if (apvts.state.hasProperty ("uiTheme"))
            {
                uiTheme = (int) apvts.state.getProperty ("uiTheme");
                uiThemeSaved = true;
            }

            if (apvts.state.hasProperty ("uiWidth"))
            {
                uiWidth = juce::jlimit (600, 2000, (int) apvts.state.getProperty ("uiWidth"));
                uiWidthSaved = true;
            }
        }
}

// ------------------------------------------------------------------
// Presets
// ------------------------------------------------------------------

juce::StringArray ReverseVerbAudioProcessor::getFactoryPresetNames()
{
    juce::StringArray names;
    for (auto& p : getPresets())
        names.add (p.name);
    return names;
}

juce::StringArray ReverseVerbAudioProcessor::getFactoryPresetCategories()
{
    juce::StringArray cats;
    for (auto& p : getPresets())
        cats.add (p.category);
    return cats;
}

void ReverseVerbAudioProcessor::applyFactoryPreset (int index)
{
    const auto& presets = getPresets();
    if (index < 0 || index >= (int) presets.size())
        return;

    // Todo vuelve a su valor por defecto salvo los ajustes de sesion
    static const char* keep[] = { "auto", "bpm", "bpmauto", "timesig", "source", "output", "ai" };

    for (auto* param : getParameters())
    {
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (param))
        {
            bool skip = false;
            for (auto* k : keep)
                if (withId->paramID == k) skip = true;

            if (! skip)
                param->setValueNotifyingHost (param->getDefaultValue());
        }
    }

    for (auto& pv : presets[(size_t) index].values)
        setParamValue (apvts, pv.id, pv.v);
}

bool ReverseVerbAudioProcessor::savePreset (const juce::File& file)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        return xml->writeTo (file);

    return false;
}

bool ReverseVerbAudioProcessor::loadPreset (const juce::File& file)
{
    if (auto xml = juce::parseXML (file))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            apvts.state.setProperty ("uiTheme", uiTheme.load(), nullptr);   // el tema no cambia al cargar un preset
            apvts.state.setProperty ("uiWidth", uiWidth.load(), nullptr);
            return true;
        }
    }

    return false;
}

std::vector<float> ReverseVerbAudioProcessor::getParamSignature() const
{
    static const char* ids[] = { "length", "size", "tone", "width", "curve",
                                 "lowcut", "tremolo", "depth", "dry", "output",
                                 "bpm", "bpmauto", "timesig", "source", "ai", "fadein", "gap",
                                 "spaceon", "harmon", "distn", "modn", "filtn", "timen", "deln",
                                 "mode", "rvbmix", "pitch", "formant", "harm", "harmmix",
                                 "disttype", "drive", "disttone", "distmix",
                                 "modtype", "modamt", "modrate", "ftype", "cutoff", "reso",
                                 "timefx", "timeamt", "deltype", "delfb", "delmix", "deltone" };

    std::vector<float> values;
    for (auto* id : ids)
        values.push_back (apvts.getRawParameterValue (id)->load());

    values.push_back (selStart.load());
    values.push_back (selEnd.load());

    return values;
}

// ------------------------------------------------------------------
// Captura, vista previa y exportacion
// ------------------------------------------------------------------

void ReverseVerbAudioProcessor::startCapture()
{
    previewing = false;
    playingSource = false;
    {
        const juce::SpinLock::ScopedLockType lock (bufferLock);
        capturedLength = 0;
    }
    selStart = 0.0f;
    selEnd = 1.0f;
    sourceName = "Capture";
    lastCaptureSilent = false;
    capturing = false;
    armed = true;
}

void ReverseVerbAudioProcessor::stopCapture()
{
    armed = false;
    capturing = false;
}

void ReverseVerbAudioProcessor::clearCapture()
{
    armed = false;
    capturing = false;
    previewing = false;
    playingSource = false;
    lastCaptureSilent = false;
    capturePeak = 0.0f;

    const juce::SpinLock::ScopedLockType lock (bufferLock);
    capturedLength = 0;
    renderedLength = 0;
    renderedDryStart = 0;
    renderedExportLength = 0;
    ++sourceVersion;
    capturePpq = -1.0;
    captureBeatsPerBar = 0.0; captureBarStartPpq = -1.0e9; captureBarCount = (int64_t) -1; captureBpm = 0.0;
    dropInfo = {};
    exportPad = 0;
    rendered.setSize (2, 0);
    selStart = 0.0f;
    selEnd = 1.0f;
    sourceName = "Capture";
}

double ReverseVerbAudioProcessor::getEffectiveBpm() const
{
    const bool fromHost = apvts.getRawParameterValue ("bpmauto")->load() > 0.5f;
    const double bpm = fromHost ? currentBpm.load()
                                : (double) apvts.getRawParameterValue ("bpm")->load();
    return juce::jmax (20.0, bpm);
}

double ReverseVerbAudioProcessor::getResultSeconds() const
{
    const double sr = captureSampleRate.load();
    return sr > 0.0 ? (double) renderedLength.load() / sr : 0.0;
}

double ReverseVerbAudioProcessor::getCapturedSeconds() const
{
    const double sr = captureSampleRate.load();
    return sr > 0.0 ? (double) capturedLength.load() / sr : 0.0;
}

void ReverseVerbAudioProcessor::startPlaySource()
{
    if (! hasCapture())
        return;

    capturing = false;
    previewing = false;
    sourcePos = (int) (selStart.load() * (float) capturedLength.load());
    playingSource = true;
}

void ReverseVerbAudioProcessor::stopPlaySource()
{
    playingSource = false;
}

void ReverseVerbAudioProcessor::startPreview()
{
    capturing = false;
    playingSource = false;
    if (ensureRendered())
    {
        previewPos = 0;
        previewing = true;
    }
}

void ReverseVerbAudioProcessor::stopPreview()
{
    previewing = false;
}

float ReverseVerbAudioProcessor::getPreviewFraction() const
{
    const int total = renderedLength.load();
    if (total <= 0)
        return 0.0f;

    return juce::jlimit (0.0f, 1.0f, (float) previewPos.load() / (float) total);
}

bool ReverseVerbAudioProcessor::loadAudioFile (const juce::File& file, juce::String& errorMessage)
{
    const double sr = captureSampleRate.load();
    if (sr <= 0.0)
    {
        errorMessage = "The plugin is not ready yet. Press play in your DAW once and try again.";
        return false;
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr)
    {
        errorMessage = "Unsupported audio file (use WAV, AIFF, FLAC, OGG or MP3).";
        return false;
    }

    const double fileSr = reader->sampleRate;
    const juce::int64 maxFileSamples = (juce::int64) (maxCaptureSeconds * fileSr);
    const int numFile = (int) juce::jmin (reader->lengthInSamples, maxFileSamples);

    if (numFile < 16 || fileSr < 1000.0)
    {
        errorMessage = "That audio file is empty.";
        return false;
    }

    juce::AudioBuffer<float> raw (2, numFile);
    raw.clear();
    reader->read (&raw, 0, numFile, 0, true, true);

    if (reader->numChannels < 2)
        raw.copyFrom (1, 0, raw, 0, 0, numFile);

    // Ajustar a la frecuencia de muestreo del proyecto
    juce::AudioBuffer<float> conv;
    int outLen = numFile;

    if (std::abs (fileSr - sr) > 0.5)
    {
        outLen = juce::jmax (16, (int) ((double) numFile * sr / fileSr));
        conv.setSize (2, outLen);
        conv.clear();

        for (int ch = 0; ch < 2; ++ch)
        {
            juce::LagrangeInterpolator interp;
            interp.process (fileSr / sr, raw.getReadPointer (ch), conv.getWritePointer (ch), outLen);
        }
    }
    else
    {
        conv.makeCopyOf (raw);
    }

    capturing = false;
    previewing = false;
    playingSource = false;

    {
        const juce::SpinLock::ScopedLockType lock (bufferLock);
        outLen = juce::jmin (outLen, captured.getNumSamples());

        for (int ch = 0; ch < 2; ++ch)
            captured.copyFrom (ch, 0, conv, ch, 0, outLen);

        capturedLength = outLen;
        ++sourceVersion;
        capturePpq = -2.0;              // archivo: su inicio cuenta como inicio de compas
        captureBeatsPerBar = 0.0; captureBarStartPpq = -1.0e9; captureBarCount = (int64_t) -1; captureBpm = 0.0;
    }

    sourceName = file.getFileNameWithoutExtension();
    selStart = 0.0f;
    selEnd = 1.0f;
    return true;
}

void ReverseVerbAudioProcessor::setSelection (float start, float end)
{
    start = juce::jlimit (0.0f, 1.0f, start);
    end   = juce::jlimit (0.0f, 1.0f, end);

    if (end - start < 0.01f)
        end = juce::jmin (1.0f, start + 0.01f), start = juce::jmax (0.0f, end - 0.01f);

    selStart = start;
    selEnd = end;
}

float ReverseVerbAudioProcessor::getSourceFraction() const
{
    const int len = capturedLength.load();
    return len > 0 ? juce::jlimit (0.0f, 1.0f, (float) sourcePos.load() / (float) len) : 0.0f;
}

void ReverseVerbAudioProcessor::getCapturedPeaks (std::vector<float>& peaks, int numPoints) const
{
    peaks.clear();

    const juce::SpinLock::ScopedLockType lock (bufferLock);

    const int total = capturedLength.load();
    if (total <= 0 || numPoints <= 0 || captured.getNumChannels() < 2)
        return;

    peaks.assign ((size_t) numPoints, 0.0f);
    const float* l = captured.getReadPointer (0);
    const float* r = captured.getReadPointer (1);

    for (int b = 0; b < numPoints; ++b)
    {
        const int start = (int) ((juce::int64) b * total / numPoints);
        const int end = juce::jmax (start + 1, (int) ((juce::int64) (b + 1) * total / numPoints));

        float m = 0.0f;
        for (int i = start; i < end && i < total; ++i)
            m = juce::jmax (m, std::abs (l[i]), std::abs (r[i]));

        peaks[(size_t) b] = juce::jmin (1.0f, m);
    }
}

void ReverseVerbAudioProcessor::getResultPeaks (std::vector<float>& peaks, int numPoints,
                                                float& dryStartFraction) const
{
    peaks.clear();
    dryStartFraction = 0.0f;

    const juce::SpinLock::ScopedLockType lock (bufferLock);

    const int total = rendered.getNumSamples();
    if (total <= 0 || numPoints <= 0 || rendered.getNumChannels() < 2)
        return;

    peaks.assign ((size_t) numPoints, 0.0f);

    const float* l = rendered.getReadPointer (0);
    const float* r = rendered.getReadPointer (1);

    for (int b = 0; b < numPoints; ++b)
    {
        const int start = (int) ((juce::int64) b * total / numPoints);
        const int end = juce::jmax (start + 1, (int) ((juce::int64) (b + 1) * total / numPoints));

        float m = 0.0f;
        for (int i = start; i < end && i < total; ++i)
            m = juce::jmax (m, std::abs (l[i]), std::abs (r[i]));

        peaks[(size_t) b] = juce::jmin (1.0f, m);
    }

    // Solo para dibujar: el resultado ahora queda al volumen del sonido original
    // (puede ser bajo), asi que la forma de onda se escala para que siempre se vea bien
    float mx = 0.0f;
    for (auto p : peaks) mx = juce::jmax (mx, p);
    if (mx > 1.0e-6f && mx < 0.9f)
        for (auto& p : peaks) p = juce::jmin (1.0f, p * (0.9f / mx));

    dryStartFraction = (float) renderedDryStart.load() / (float) total;
}

// Tecnica: se invierte el audio, se le aplica reverb, y se vuelve a invertir.
// El resultado es una "subida" de reverb que desemboca en el sonido original.
// El proceso completo vive en RenderCore.h (rift::renderCore).
// ------------------------------------------------------------------
// Cuadre a tempo: el archivo que se arrastra empieza EXACTAMENTE en un inicio de compas.
// Si la subida no cae justo en compas (la voz entra un poco antes o despues del tiempo),
// se agrega el silencio necesario al principio. Asi, al soltarlo en el DAW con la
// cuadricula activa, la subida termina justo donde entra el sonido, sin moverlo a mano.
// ------------------------------------------------------------------
void ReverseVerbAudioProcessor::rememberCaptureGrid (bool withPosition)
{
    const bool ok = withPosition && blockPpq >= 0.0;
    captureBeatsPerBar = ok ? blockBeatsPerBar : 0.0;
    captureBarStartPpq = ok ? blockBarStartPpq : -1.0e9;
    captureBarCount    = ok ? blockBarCount : (int64_t) -1;
    captureBpm         = currentBpm.load();
}

void ReverseVerbAudioProcessor::computeDropAlignment (int onsetInCapture, int dryStartInOutput)
{
    exportPad = 0;
    dropInfo = {};
    const double sr = captureSampleRate.load();
    if (sr <= 0.0)
        return;

    const double ppq0 = capturePpq.load();
    const double secPerBeat = 60.0 / getEffectiveBpm();

    // Duracion del compas: la del DAW si la informo al capturar; si no, el selector de RIFT
    const int sigIdx = (int) apvts.getRawParameterValue ("timesig")->load();
    double beatsPerBar = (sigIdx == 1 || sigIdx == 2) ? 3.0 : (sigIdx == 3 ? 2.0 : 4.0);
    const double hostBpb = captureBeatsPerBar.load();
    const bool sigFromHost = ppq0 >= 0.0 && hostBpb > 0.5;
    if (sigFromHost)
        beatsPerBar = hostBpb;
    dropInfo.beatsPerBar = beatsPerBar;
    dropInfo.sigFromHost = sigFromHost;

    // Sin posicion del DAW (capturaste con el DAW parado): no se sabe en que compas cae,
    // pero si cuanto hay desde el inicio del archivo hasta donde entra tu sonido. Se redondea
    // a tiempos enteros con silencio al inicio: con la cuadricula activa, pones el INICIO del
    // archivo esos tiempos antes de donde entra tu voz y queda exacto.
    if (ppq0 <= -0.5 && ppq0 > -1.5)
    {
        const double leadBeats = (double) dryStartInOutput / sr / secPerBeat;
        double whole = std::ceil (leadBeats - 0.004);
        if (whole < 0.0) whole = 0.0;
        exportPad = (int) std::round ((whole - leadBeats) * secPerBeat * sr);
        if (exportPad < 0) exportPad = 0;
        dropInfo.mode = 3;
        dropInfo.beats = whole;
        return;
    }

    // donde empieza el archivo (en tiempos del DAW)
    const double startSec = (double) (onsetInCapture - dryStartInOutput) / sr;
    const double startBeats = (ppq0 >= 0.0 ? ppq0 : 0.0) + startSec / secPerBeat;

    // referencia de la cuadricula: el inicio de compas que dio el DAW (o el 0 de la cancion / del archivo)
    double anchor = 0.0;
    const double barStart = captureBarStartPpq.load();
    if (ppq0 >= 0.0 && barStart > -1.0e8 && barStart <= ppq0 + 0.001)
        anchor = barStart;

    double barsFromAnchor = std::floor ((startBeats - anchor) / beatsPerBar + 1.0e-6);
    double padBeats = (startBeats - anchor) - barsFromAnchor * beatsPerBar;
    if (padBeats > beatsPerBar - 0.004)                   // practicamente en el siguiente compas
    {
        barsFromAnchor += 1.0;
        padBeats = 0.0;
    }
    if (padBeats < 0.004)                                 // ya cae en el compas
        padBeats = 0.0;

    exportPad = (int) std::round (padBeats * secPerBeat * sr);

    if (ppq0 >= 0.0)
    {
        // numero de compas como lo muestra el DAW (desde 1)
        const int64_t bc = captureBarCount.load();
        double anchorBar = bc >= 0 ? (double) bc
                                   : std::round (anchor / beatsPerBar);   // sin numero del DAW: compas fijo desde el inicio
        dropInfo.mode = 1;
        dropInfo.bar = (int) (anchorBar + barsFromAnchor) + 1;
    }
    else
    {
        dropInfo.mode = 2;                                // archivo cargado: relativo a tu clip
        dropInfo.bar = (int) barsFromAnchor;
    }
}

std::vector<float> ReverseVerbAudioProcessor::renderKey() const
{
    auto k = getParamSignature();
    k.push_back ((float) capturedLength.load());
    k.push_back ((float) sourceVersion.load());
    k.push_back ((float) getEffectiveBpm());
    k.push_back ((float) captureSampleRate.load());
    return k;
}

// Si el resultado ya corresponde a la captura y a los ajustes actuales, no se vuelve a calcular:
// arrastrar al DAW o escuchar es instantaneo.
bool ReverseVerbAudioProcessor::ensureRendered()
{
    if (renderedLength.load() > 0 && ! lastRenderKey.empty() && renderKey() == lastRenderKey)
        return true;

    return renderResult();
}

bool ReverseVerbAudioProcessor::renderResult()
{
    const double sr = captureSampleRate.load();
    if (sr <= 0.0)
        return false;

    // 1) Copiar lo capturado (solo la parte seleccionada)
    juce::AudioBuffer<float> dry;
    int selStartSample = 0;
    {
        const juce::SpinLock::ScopedLockType lock (bufferLock);
        const int len = capturedLength.load();
        if (len <= 0)
            return false;

        int s0 = juce::jlimit (0, len, (int) (selStart.load() * (float) len));
        int s1 = juce::jlimit (0, len, (int) (selEnd.load() * (float) len));
        if (s1 - s0 < 64) { s0 = 0; s1 = len; }
        selStartSample = s0;

        dry.setSize (2, s1 - s0);
        for (int ch = 0; ch < 2; ++ch)
            dry.copyFrom (ch, 0, captured, ch, s0, s1 - s0);
    }

    // 2) Valores actuales de los parametros
    static const char* ids[] = { "length", "size", "tone", "width", "curve",
                                 "lowcut", "tremolo", "depth", "dry", "output",
                                 "bpm", "bpmauto", "timesig", "source", "ai", "fadein", "gap",
                                 "spaceon", "harmon", "distn", "modn", "filtn", "timen", "deln",
                                 "mode", "rvbmix", "pitch", "formant", "harm", "harmmix",
                                 "disttype", "drive", "disttone", "distmix",
                                 "modtype", "modamt", "modrate", "ftype", "cutoff", "reso",
                                 "timefx", "timeamt", "deltype", "delfb", "delmix", "deltone" };
    std::map<std::string, float> params;
    for (auto* id : ids)
        params[id] = apvts.getRawParameterValue (id)->load();

    // 3) Render
    rift::RenderOut out;
    const bool ok = rift::renderCore (std::move (dry), params, sr, getEffectiveBpm(), out);
    lastCaptureSilent = out.silent;

    if (! ok)
    {
        const juce::SpinLock::ScopedLockType lk (bufferLock);
        renderedLength = 0;
        renderedDryStart = 0;
        rendered.setSize (2, 0);
        lastRenderKey.clear();
        return false;
    }

    // 4) Guardar resultado
    {
        const juce::SpinLock::ScopedLockType lock (bufferLock);
        rendered = std::move (out.buf);
        rendered.setSize (2, out.length, true, true, true);
        renderedLength = out.length;
        renderedDryStart = out.marker;
        renderedExportLength = out.exportLength;
    }

    computeDropAlignment (selStartSample + out.sourceOnset, out.dryOffset);
    aiReport = {};
    aiReport.used = out.aiUsed; aiReport.noiseDb = out.aiNoiseDb; aiReport.deEssDb = out.aiDeEssDb;
    aiReport.gateDb = out.aiGateDb; aiReport.duckDb = out.aiDuckDb; aiReport.mudHz = out.aiMudCutHz;
    for (auto& n : out.aiDetected) { aiReport.detectKeys.add (n.key); aiReport.detectVals.add (n.value); }
    for (auto& n : out.aiActions)  { aiReport.actionKeys.add (n.key); aiReport.actionVals.add (n.value); }

    lastRenderKey = renderKey();
    return true;
}

juce::File ReverseVerbAudioProcessor::exportWav (bool forDrag)
{
    if (! ensureRendered())
        return {};

    juce::File file;

    static const char* lenNames[] = { "quarterbar", "halfbar", "1bar", "2bar", "4bar" };
    const int lenIdx = juce::jlimit (0, 4, (int) std::round (apvts.getRawParameterValue ("length")->load()));
    const bool riserOnly = renderedExportLength > 0 && renderedExportLength < renderedLength.load();
    const auto baseName = juce::File::createLegalFileName (sourceName.substring (0, 40))
                        + (riserOnly ? "_RiftRiser_" + juce::String (lenNames[lenIdx]) + "_" : juce::String ("_Rift_"))
                        + juce::String ((int) std::round (getEffectiveBpm())) + "bpm";

    if (forDrag)
    {
        auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("RIFT_drag");
        dir.createDirectory();
        file = dir.getNonexistentChildFile (baseName, ".wav", false);
    }
    else
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("RIFT");
        dir.createDirectory();
        file = dir.getNonexistentChildFile (baseName, ".wav", false);
    }

    juce::AudioBuffer<float> copy;
    {
        const juce::SpinLock::ScopedLockType lock (bufferLock);
        const int n = juce::jlimit (1, rendered.getNumSamples(), renderedExportLength > 0 ? renderedExportLength : renderedLength.load());
        const int pad = juce::jmax (0, exportPad);
        copy.setSize (2, pad + n);
        copy.clear();
        for (int ch = 0; ch < 2; ++ch)
            copy.copyFrom (ch, pad, rendered, juce::jmin (ch, rendered.getNumChannels() - 1), 0, n);

        // Solo la subida: termina justo en el arranque del sonido, sin clic
        if (n < renderedLength.load())
        {
            const int fo = juce::jmax (2, juce::jmin (n / 8, (int) (0.003 * captureSampleRate.load())));
            copy.applyGainRamp (pad + n - fo, fo, 1.0f, 0.0f);
        }
    }

    std::unique_ptr<juce::FileOutputStream> stream (file.createOutputStream());
    if (stream == nullptr)
        return {};

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer (
        wav.createWriterFor (stream.get(), captureSampleRate.load(), 2, 24, {}, 0));

    if (writer == nullptr)
        return {};

    stream.release(); // el writer se encarga de cerrar el archivo

    writer->writeFromAudioSampleBuffer (copy, 0, copy.getNumSamples());
    writer.reset();

    return file;
}

// Esto crea el plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ReverseVerbAudioProcessor();
}

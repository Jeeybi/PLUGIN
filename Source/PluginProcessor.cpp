#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

ReverseVerbAudioProcessor::ReverseVerbAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ReverseVerbAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "length", 1 }, "Length",
        juce::StringArray { "1/4 Bar", "1/2 Bar", "1 Bar" }, 1));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "size", 1 }, "Size",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tone", 1 }, "Tone",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "width", 1 }, "Width",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "tremolo", 1 }, "Tremolo",
        juce::StringArray { "Off", "1/8", "1/16", "1/32" }, 0));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "depth", 1 }, "Depth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "dry", 1 }, "Include dry", true));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output",
        juce::NormalisableRange<float> (-24.0f, 6.0f, 0.1f), 0.0f));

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
        capturedLength = 0;
        previewing = false;
        capturing = false;
    }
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

    // Tempo del host
    if (auto* ph = getPlayHead())
    {
        auto pos = ph->getPosition();
        if (pos.hasValue())
        {
            auto bpm = pos->getBpm();
            if (bpm.hasValue() && *bpm > 20.0)
                currentBpm = *bpm;
        }
    }

    // Grabación del audio que entra
    if (capturing.load())
    {
        const juce::SpinLock::ScopedTryLockType lock (bufferLock);
        if (lock.isLocked())
        {
            int pos = capturedLength.load();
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

    // Reproducción de la vista previa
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
                previewing = false;
        }
    }
}

juce::AudioProcessorEditor* ReverseVerbAudioProcessor::createEditor()
{
    return new ReverseVerbAudioProcessorEditor (*this);
}

void ReverseVerbAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void ReverseVerbAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// ------------------------------------------------------------------

void ReverseVerbAudioProcessor::startCapture()
{
    previewing = false;
    {
        const juce::SpinLock::ScopedLockType lock (bufferLock);
        capturedLength = 0;
    }
    capturing = true;
}

void ReverseVerbAudioProcessor::stopCapture()
{
    capturing = false;
}

double ReverseVerbAudioProcessor::getCapturedSeconds() const
{
    const double sr = captureSampleRate.load();
    return sr > 0.0 ? (double) capturedLength.load() / sr : 0.0;
}

void ReverseVerbAudioProcessor::startPreview()
{
    capturing = false;
    if (renderResult())
    {
        previewPos = 0;
        previewing = true;
    }
}

void ReverseVerbAudioProcessor::stopPreview()
{
    previewing = false;
}

// Técnica: se invierte el audio, se le aplica reverb, y se vuelve a invertir.
// El resultado es una "subida" de reverb que desemboca en el sonido original.
bool ReverseVerbAudioProcessor::renderResult()
{
    const double sr = captureSampleRate.load();
    if (sr <= 0.0)
        return false;

    // 1) Copiar lo capturado
    juce::AudioBuffer<float> dry;
    {
        const juce::SpinLock::ScopedLockType lock (bufferLock);
        const int len = capturedLength.load();
        if (len <= 0)
            return false;

        dry.setSize (2, len);
        for (int ch = 0; ch < 2; ++ch)
            dry.copyFrom (ch, 0, captured, ch, 0, len);
    }

    // 2) Recortar silencio al inicio y al final
    const float threshold = 0.001f;
    auto isLoud = [&] (int i)
    {
        return std::abs (dry.getSample (0, i)) > threshold
            || std::abs (dry.getSample (1, i)) > threshold;
    };

    int first = 0;
    int last = dry.getNumSamples() - 1;
    while (first < last && ! isLoud (first)) ++first;
    while (last > first && ! isLoud (last))  --last;

    const int dryLen = last - first + 1;
    if (dryLen < 64)
        return false;

    // 3) Leer parámetros
    const double bpm = juce::jmax (20.0, currentBpm.load());
    const int lengthIdx = (int) apvts.getRawParameterValue ("length")->load();
    const float size    = apvts.getRawParameterValue ("size")->load();
    const float tone    = apvts.getRawParameterValue ("tone")->load();
    const float width   = apvts.getRawParameterValue ("width")->load();
    const int tremIdx   = (int) apvts.getRawParameterValue ("tremolo")->load();
    const float depth   = apvts.getRawParameterValue ("depth")->load();
    const bool incDry   = apvts.getRawParameterValue ("dry")->load() > 0.5f;
    const float outDb   = apvts.getRawParameterValue ("output")->load();

    const double beats = (lengthIdx == 0) ? 1.0 : (lengthIdx == 1 ? 2.0 : 4.0); // compás de 4/4
    const int tailLen = juce::jmax (1, (int) std::round (beats * 60.0 / bpm * sr));
    const int total = dryLen + tailLen;

    // 4) Audio invertido + espacio para la cola
    juce::AudioBuffer<float> work (2, total);
    work.clear();

    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < dryLen; ++i)
            work.setSample (ch, i, dry.getSample (ch, first + dryLen - 1 - i));

    // 5) Reverb (solo señal procesada)
    juce::Reverb reverb;
    reverb.setSampleRate (sr);

    juce::Reverb::Parameters p;
    p.roomSize   = size;
    p.damping    = 1.0f - tone;
    p.wetLevel   = 1.0f;
    p.dryLevel   = 0.0f;
    p.width      = width;
    p.freezeMode = 0.0f;
    reverb.setParameters (p);

    reverb.processStereo (work.getWritePointer (0), work.getWritePointer (1), total);

    // 6) Volver a invertir
    work.reverse (0, total);

    // 7) Entrada suave al inicio para evitar clics
    {
        const int fadeLen = juce::jmax (1, tailLen / 4);
        auto* l = work.getWritePointer (0);
        auto* r = work.getWritePointer (1);

        for (int i = 0; i < fadeLen && i < total; ++i)
        {
            const float g = 0.5f * (1.0f - (float) std::cos (juce::MathConstants<double>::pi * (double) i / (double) fadeLen));
            l[i] *= g;
            r[i] *= g;
        }
    }

    // 8) Tremolo sincronizado al tempo (solo sobre la reverb)
    if (tremIdx > 0)
    {
        const double divisionsPerBeat[] = { 0.0, 2.0, 4.0, 8.0 };
        const double f = (bpm / 60.0) * divisionsPerBeat[tremIdx];

        auto* l = work.getWritePointer (0);
        auto* r = work.getWritePointer (1);

        for (int i = 0; i < total; ++i)
        {
            const double t = (double) i / sr;
            const float g = 1.0f - depth * 0.5f * (1.0f - (float) std::cos (juce::MathConstants<double>::twoPi * f * t));
            l[i] *= g;
            r[i] *= g;
        }
    }

    // 9) Sonido original al final (justo donde termina la subida)
    if (incDry)
    {
        for (int ch = 0; ch < 2; ++ch)
            work.addFrom (ch, tailLen, dry, ch, first, dryLen);
    }

    // 10) Normalizar y aplicar volumen de salida
    const float peak = work.getMagnitude (0, total);
    if (peak > 0.0f)
        work.applyGain (0.891f / peak);

    work.applyGain (juce::Decibels::decibelsToGain (outDb));

    // 11) Guardar resultado
    {
        const juce::SpinLock::ScopedLockType lock (bufferLock);
        rendered.makeCopyOf (work);
    }

    return true;
}

juce::File ReverseVerbAudioProcessor::exportWav (bool forDrag)
{
    if (! renderResult())
        return {};

    juce::File file;

    if (forDrag)
    {
        file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ReverseVerb_drag.wav");
        file.deleteFile();
    }
    else
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("ReverseVerb");
        dir.createDirectory();
        file = dir.getNonexistentChildFile ("ReverseVerb", ".wav", false);
    }

    juce::AudioBuffer<float> copy;
    {
        const juce::SpinLock::ScopedLockType lock (bufferLock);
        copy.makeCopyOf (rendered);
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

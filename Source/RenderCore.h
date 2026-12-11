#pragma once

// =====================================================================
// Motor de render de RIFT (offline). Recibe lo capturado y devuelve el efecto.
// V24: el efecto se construye y se ajusta a partir del propio sonido
// (color, imagen estereo, volumen, curva y union) para que encaje con el original.
// =====================================================================

#include <juce_audio_basics/juce_audio_basics.h>
#include <map>
#include <string>
#include "FdnReverb.h"
#include "FxEngine.h"
#include "AiEnhance.h"
#include "SmoothFit.h"
#include "AiAssist.h"

namespace rift
{
    struct RenderOut
    {
        juce::AudioBuffer<float> buf;
        int length = 0;
        int marker = 0;
        int exportLength = 0;      // muestras que se arrastran al DAW (solo la subida si no se incluye el original)
        int sourceOnset = 0;       // muestra (en el audio de entrada) donde arranca el sonido
        int dryOffset = 0;         // donde arranca el sonido dentro del resultado (la subida va antes)
        // Lo que hizo la IA (para mostrarlo al usuario)
        bool aiUsed = false;
        float aiNoiseDb = 0.0f, aiDeEssDb = 0.0f, aiGateDb = 0.0f, aiDuckDb = 0.0f, aiMudCutHz = 0.0f;
        std::vector<aiAssist::Note> aiDetected, aiActions;   // lo que la IA escucho y lo que ajusto
        bool silent = false;
    };

    // Inclinacion tonal del TONE (se oye aunque la cola sea corta): oscuro = graves arriba / agudos abajo
    inline void applyTilt (float* l, float* r, int n, float tone, double sr)
    {
        const float t = juce::jlimit (-1.0f, 1.0f, (tone - 0.5f) * 2.0f);
        if (std::abs (t) < 0.02f)
            return;

        const float lowG  = std::pow (10.0f, -t * 9.0f / 20.0f);
        const float highG = std::pow (10.0f,  t * 9.0f / 20.0f);
        const float a = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 1000.0f / (float) sr);
        float zl = 0.0f, zr = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            zl += a * (l[i] - zl);
            zr += a * (r[i] - zr);
            l[i] = lowG * zl + highG * (l[i] - zl);
            r[i] = lowG * zr + highG * (r[i] - zr);
        }
    }

    // Paso alto de un polo
    inline void lowCutFilter (juce::AudioBuffer<float>& b, int len, float lowCut, double sr)
    {
        if (lowCut <= 25.0f)
            return;

        const float a = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * (double) lowCut / sr);
        for (int ch = 0; ch < 2; ++ch)
        {
            float* d = b.getWritePointer (ch);
            float xPrev = 0.0f, yPrev = 0.0f;
            for (int i = 0; i < len; ++i)
            {
                const float x = d[i];
                const float y = a * (yPrev + x - xPrev);
                xPrev = x; yPrev = y; d[i] = y;
            }
        }
    }

    // Nivel de la reverb segun REVERB MIX (60 % = referencia)
    inline float mixLevel (float m) { return 0.12f + 1.15f * std::pow (m, 1.2f); }
    constexpr float kThrowWet = 2.0f;   // calibracion del nivel de la cola en Throw

    // dry: copia de la parte seleccionada de lo capturado (estereo)
    inline bool renderCore (juce::AudioBuffer<float> dry, const std::map<std::string, float>& P,
                            double sr, double bpm, RenderOut& out)
    {
        std::map<std::string, float> PA (P);           // copia: la IA puede ajustar valores
        auto prm = [&PA] (const char* id) { auto it = PA.find (id); return it != PA.end() ? it->second : 0.0f; };
        auto prmOr = [&PA] (const char* id, float def) { auto it = PA.find (id); return it != PA.end() ? it->second : def; };

        // ---------------------------------------------------------
        // 1) Recortar silencio al inicio y al final
        // ---------------------------------------------------------
        const bool vocalSource = prm ("source") < 0.5f;
        const float threshold = vocalSource ? 0.003f : 0.0005f;
        auto isLoud = [&] (int i)
        {
            return std::abs (dry.getSample (0, i)) > threshold
                || std::abs (dry.getSample (1, i)) > threshold;
        };

        int first = 0;
        int last = dry.getNumSamples() - 1;
        while (first < last && ! isLoud (first)) ++first;
        while (last > first && ! isLoud (last))  --last;

        // Arranque real del sonido (por energia): un ruido, un clic o una respiracion suave antes
        // de la voz no cuentan como inicio. Asi la subida termina EXACTAMENTE donde entra el sonido.
        {
            const int hop = juce::jmax (1, (int) (0.005 * sr));
            const int n = (last - first + 1) / hop;
            if (n > 8)
            {
                std::vector<float> e ((size_t) n);
                float peakDb = -200.0f;
                for (int k = 0; k < n; ++k)
                {
                    double acc = 0.0;
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        const float* d = dry.getReadPointer (ch) + first + k * hop;
                        for (int i = 0; i < hop; ++i) acc += (double) d[i] * d[i];
                    }
                    e[(size_t) k] = (float) (10.0 * std::log10 (acc / (double) (2 * hop) + 1.0e-14));
                    peakDb = juce::jmax (peakDb, e[(size_t) k]);
                }
                const float thr = juce::jmax (peakDb - 28.0f, -52.0f);
                int k = 0;
                while (k < n && e[(size_t) k] < thr) ++k;
                int j = k;                                   // incluir el ataque de la consonante
                while (j > 0 && e[(size_t) j - 1] > e[(size_t) k] - 12.0f) --j;
                const int energyOnset = first + j * hop;
                if (energyOnset - first > (int) (0.03 * sr))
                    first = juce::jmax (first, energyOnset - (int) (0.004 * sr));
            }
        }

        out.sourceOnset = first;
        int dryLen = last - first + 1;
        if (dryLen < 64)
        {
            out.silent = true;
            return false;
        }

        {
            float pk = 0.0f;
            for (int ch = 0; ch < 2; ++ch)
                pk = juce::jmax (pk, dry.getMagnitude (ch, first, dryLen));
            out.silent = pk < 0.002f;
            if (out.silent)
                return false;
        }

        // ---------------------------------------------------------
        // 1b) IA: escuchar el sonido y entender lo que se quiere hacer
        // ---------------------------------------------------------
        aiAssist::Profile aiProfile;
        if (prm ("ai") > 0.5f)
        {
            aiProfile = aiAssist::analyze (dry, first, dryLen, sr);
            aiAssist::plan (PA, aiProfile, bpm, vocalSource, out.aiDetected, out.aiActions);
        }

        // ---------------------------------------------------------
        // 2) Parametros
        // ---------------------------------------------------------
        const int lengthIdx = (int) prm ("length");
        const float size    = prm ("size");
        const float tone    = prm ("tone");
        const float width   = prm ("width");
        const float curve   = prm ("curve");
        const float lowCut  = juce::jmax (prm ("lowcut"), vocalSource ? 80.0f : 0.0f);
        const int tremIdx   = (int) prm ("tremolo");
        const float depth   = prm ("depth");
        const bool incDry   = prm ("dry") > 0.5f;
        const float outDb   = prm ("output");
        const float fadeInP = prm ("fadein");
        const float gapMs   = prm ("gap");
        const bool spaceOn  = prm ("spaceon") > 0.5f;
        // Throw sin reverb = solo el sonido procesado
        const int mode      = (prm ("mode") > 0.5f && prm ("mode") < 1.5f && ! spaceOn) ? 2 : (int) prm ("mode");
        const float rvbMix  = prm ("rvbmix");
        // En la subida, los efectos de tiempo (salvo Reverse) se aplican a la subida misma:
        // asi el stutter / tape start se oyen justo antes del sonido (no al inicio, casi en silencio)
        const int timeType  = prm ("timen") > 0.5f ? (int) prm ("timefx") : 0;
        const bool riserTimeFx = mode == 0 && timeType >= 2;

        // Copia del sonido ORIGINAL tal cual (antes de la IA y de los efectos): en modo Riser es
        // lo que suena despues de la subida, y debe ser exactamente tu sonido.
        const int origLen = dryLen;
        juce::AudioBuffer<float> origDry (2, origLen);
        for (int ch = 0; ch < 2; ++ch)
            origDry.copyFrom (ch, 0, dry, ch, first, origLen);

        // 2a) IA (opcional): limpieza neuronal de ruido en voz, antes de los efectos
        const bool aiOn = prm ("ai") > 0.5f;
        if (aiOn && vocalSource)
        {
            juce::AudioBuffer<float> clean (2, dryLen);
            for (int ch = 0; ch < 2; ++ch)
                clean.copyFrom (ch, 0, dry, ch, first, dryLen);
            float f0, v0, f1, v1;
            aiEnhance::levelStats (clean, 0, dryLen, sr, f0, v0);
            // Solo se limpia si de verdad hay ruido de fondo: en una voz limpia de estudio la red
            // neuronal solo apagaria el brillo (y la subida dejaria de sonar como tu voz).
            const float hiss = aiEnhance::quietHiss (dry, 0, dry.getNumSamples(), sr);   // incluye los silencios de los bordes
            const bool noisy = hiss > 0.3f && (f0 - v0) > -45.0f;
            const float before = smooth::loudness (clean, 0, dryLen);
            juce::AudioBuffer<float> backup; backup.makeCopyOf (clean);
            if (noisy)
            {
                aiEnhance::denoise (clean, sr);
                out.aiDetected.push_back ({ "background hiss", {} });
            }
            // Si la limpieza se "come" la voz (pistas con musica/ambiente de fondo), se suaviza:
            // la IA nunca debe cambiar el sonido original de forma notable.
            float after = smooth::loudness (clean, 0, dryLen);
            if (noisy && before > 1.0e-9f && after < before * 0.7f)         // bajo mas de 3 dB
            {
                clean.makeCopyOf (backup);
                aiEnhance::denoise (clean, sr, 0.4f);
                after = smooth::loudness (clean, 0, dryLen);
            }
            if (after > 1.0e-9f && before > 1.0e-9f)
                clean.applyGain (juce::jlimit (0.5f, 2.0f, before / after));  // mismo volumen que antes
            juce::ignoreUnused (f1, v1);
            if (noisy)
            {
                // cuanto bajo el ruido: energia de los fragmentos mas bajos, antes y despues
                const int hop = juce::jmax (8, (int) (0.02 * sr));
                std::vector<std::pair<double, int>> fr;
                for (int p = 0; p + hop <= dryLen; p += hop)
                {
                    double a = 0.0;
                    for (int ch = 0; ch < 2; ++ch) { const float* d = backup.getReadPointer (ch) + p; for (int i = 0; i < hop; ++i) a += (double) d[i] * d[i]; }
                    fr.push_back ({ a, p });
                }
                std::sort (fr.begin(), fr.end());
                double eb = 0.0, ea = 0.0;
                for (size_t k = 0; k < juce::jmax ((size_t) 1, fr.size() / 5) && k < fr.size(); ++k)
                {
                    eb += fr[k].first;
                    for (int ch = 0; ch < 2; ++ch) { const float* d = clean.getReadPointer (ch) + fr[k].second; for (int i = 0; i < hop; ++i) ea += (double) d[i] * d[i]; }
                }
                out.aiNoiseDb = eb > 1.0e-12 && ea > 1.0e-15 ? juce::jmax (0.0f, (float) (10.0 * std::log10 (eb / ea))) : 0.0f;
                if (out.aiNoiseDb < 1.0f)
                    out.aiActions.push_back ({ "hiss cleaned", {} });
            }
            for (int ch = 0; ch < 2; ++ch)
                dry.copyFrom (ch, first, clean, ch, 0, dryLen);
        }

        // Volumen del sonido original tal como esta en el proyecto (referencia para todo el resultado)
        const float origLoud = smooth::loudness (dry, first, dryLen);

        // Copia del sonido original (sin efectos). En modo Riser los efectos (pitch, delay,
        // distorsion...) solo colorean la SUBIDA; el original que sigue queda intacto.
        const float origOnset = smooth::loudness (origDry, 0, juce::jmin (origLen, (int) (0.35 * sr)));

        // ---------------------------------------------------------
        // 3) Cadena de efectos creativos sobre el audio de origen
        // ---------------------------------------------------------
        int srcLen = dryLen;   // largo del sonido sin la cola del delay
        {
            juce::AudioBuffer<float> src (2, dryLen);
            for (int ch = 0; ch < 2; ++ch)
                src.copyFrom (ch, 0, dry, ch, first, dryLen);

            const float origRms = fx::rms (src);
            srcLen = dryLen;
            auto on = [&] (const char* id) { return prm (id) > 0.5f; };

            if (on ("harmon"))
                fx::harmonize (src, (int) prm ("harm"), (double) prm ("pitch"), (double) prm ("formant"),
                               prm ("harmmix"), sr, vocalSource);
            if (on ("distn"))
                fx::distort (src, (int) prm ("disttype"), prm ("drive"), prm ("disttone"), prm ("distmix"), sr);
            if (on ("modn"))
                fx::modulate (src, (int) prm ("modtype"), prm ("modamt"), prm ("modrate"), sr);
            if (on ("filtn"))
                fx::filter (src, (int) prm ("ftype"), prm ("cutoff"), prm ("reso"), sr);
            if (on ("timen") && ! riserTimeFx)
                fx::timeFx (src, (int) prm ("timefx"), prm ("timeamt"), bpm, sr);

            // Mantener el volumen de origen antes del delay
            const float nowRms = fx::rms (src);
            if (nowRms > 1.0e-9f && origRms > 1.0e-9f)
            {
                const float g = juce::jlimit (0.1f, 8.0f, origRms / nowRms);
                if (std::abs (g - 1.0f) > 0.02f)
                    src.applyGain (g);
            }

            // En la subida el delay se aplica aparte (repeticiones ANTES del sonido, mas abajo)
            if (on ("deln") && mode != 0)
                dry = fx::delayFx (src, (int) prm ("deltype"), prm ("delfb"), prm ("delmix"), prm ("deltone"), bpm, sr);
            else
                dry = std::move (src);
            first = 0;
            dryLen = dry.getNumSamples();
        }

        // Huella del sonido (ya procesado) de la que sale el efecto:
        // color del arranque, ancho estereo y volumen del inicio
        const int refLen     = juce::jmin (dryLen, (int) (0.8 * sr));
        const float dryWidth = smooth::stereoWidth (dry, first, refLen);
        const float dryAll   = smooth::loudness (dry, first, dryLen);

        // ---------------------------------------------------------
        // 4) Duracion de la subida / cola (sincronizada al tempo)
        // ---------------------------------------------------------
        const int sigIdx = (int) prm ("timesig");
        const double beatsPerBar = (sigIdx == 1 || sigIdx == 2) ? 3.0 : (sigIdx == 3 ? 2.0 : 4.0);
        static const double barFractions[] = { 0.25, 0.5, 1.0, 2.0, 4.0 };
        const double barFraction = barFractions[juce::jlimit (0, 4, lengthIdx)];
        const double beats = beatsPerBar * barFraction;
        const double tailSeconds = beats * 60.0 / bpm;
        const int tailLen = juce::jmax (1, (int) std::round (tailSeconds * sr));
        const int total = dryLen + tailLen;

        juce::AudioBuffer<float> work;
        int outLen = total;
        int markerPos = tailLen;
        const float riserRatio = juce::jlimit (0.05f, 1.8f, 0.9f * mixLevel (rvbMix) / mixLevel (0.6f));

        if (mode == 2)
        {
            // ---------------- Processed: solo la cadena de efectos ----------------
            work.makeCopyOf (dry);
            outLen = dryLen;
            markerPos = outLen;
            smooth::fadeIn  (work, 0, juce::jmin (outLen / 4, (int) (0.003 * sr)));
            smooth::fadeOut (work, outLen - juce::jmin (outLen / 4, (int) (0.006 * sr)), juce::jmin (outLen / 4, (int) (0.006 * sr)));
        }
        else if (mode == 1)
        {
            // ---------------- Throw: el sonido seguido de su cola ----------------
            juce::AudioBuffer<float> wet (2, total);
            wet.clear();
            for (int ch = 0; ch < 2; ++ch)
                wet.copyFrom (ch, 0, dry, ch, 0, dryLen);

            if (aiOn)
            {
                juce::AudioBuffer<float> send (wet.getArrayOfWritePointers(), 2, dryLen);
                out.aiDeEssDb = aiEnhance::deEssSend (send, sr);
                out.aiGateDb  = aiEnhance::gateSend (send, sr);
            }

            FdnReverb reverb;
            reverb.setEarlyLevel (0.45f);
            if (prm ("_aiPredelayMs") > 0.0f) reverb.setPreDelayMs (prm ("_aiPredelayMs"));
            reverb.prepare (sr, juce::jmap (size, 0.6f, 1.8f),
                            (float) tailSeconds * juce::jmap (size, 0.55f, 1.25f),
                            juce::jlimit (0.0f, 1.0f, 0.62f + 0.38f * tone));   // cola que no se apaga de golpe en agudos
            reverb.process (wet.getWritePointer (0), wet.getWritePointer (1), total, width);

            // La cola continua el FINAL del sonido (la ultima palabra es la que se queda sonando):
            // toma su color, con menos graves (sin barro). Luego TONE la oscurece o aclara.
            {
                const int endLen = juce::jmin (srcLen, (int) (0.6 * sr));
                auto ref = smooth::bandLevels (dry, juce::jmax (0, srcLen - endLen), endLen, sr);
                static const float offs[smooth::numBands] = { -9.0f, -5.0f, -1.0f, 0.0f, 0.0f, -1.0f, -4.0f, -10.0f, -16.0f };
                for (int k = 0; k < smooth::numBands; ++k) ref[(size_t) k] += offs[k];
                const int tailStart = juce::jmax (0, srcLen - (int) (0.1 * sr));
                const auto cur = smooth::bandLevels (wet, tailStart, juce::jmin (total - tailStart, (int) (0.8 * sr)), sr);
                smooth::matchColour (wet, 0, total, ref, cur, sr, 0.8f, 10.0f);
            }
            applyTilt (wet.getWritePointer (0), wet.getWritePointer (1), total, tone, sr);
            if (aiOn)
            {
                aiEnhance::cleanWet (wet, total, sr, vocalSource);
                out.aiMudCutHz = vocalSource ? 190.0f : 90.0f;
            }

            // La cola nace con el ancho del sonido y se abre hacia el ancho elegido
            {
                const float ww = smooth::stereoWidth (wet, 0, total);
                const float k0 = juce::jlimit (0.2f, 1.0f, (dryWidth + 0.15f) / juce::jmax (0.05f, ww));
                smooth::rampWidth (wet, 0, juce::jmin (total, dryLen + tailLen / 2), k0, 1.0f, 0.7f);
            }

            // Fundido final suave de la cola
            {
                const int fadeLen = juce::jmax (16, (int) (0.4 * (double) tailLen));
                smooth::fadeOut (wet, total - juce::jmin (total, fadeLen), juce::jmin (total, fadeLen));
            }

            lowCutFilter (wet, total, lowCut, sr);

            // La reverb se mezcla por NIVEL respecto al sonido
            // Se mide la reverb en todo el sonido + el inicio de la cola (no solo un instante):
            // con colas cortas, medir en un punto daba ganancias enormes (+10 dB de mas).
            float wetLoud = 0.0f;
            {
                const int len = juce::jmin (total, srcLen + tailLen / 2);
                wetLoud = smooth::loudness (wet, 0, juce::jmax (1, len));
            }
            const float target  = mixLevel (rvbMix) * kThrowWet;
            const float wetGain = wetLoud > 1.0e-9f ? target * dryAll / wetLoud : 0.0f;

            // IA: la cola se hace a un lado mientras canta la voz y florece en los huecos
            if (aiOn)
                out.aiDuckDb = aiEnhance::duckUnder (wet, dry, dryLen, sr, prmOr ("_aiDuckDb", 7.0f));

            work.setSize (2, total);
            work.clear();
            for (int ch = 0; ch < 2; ++ch)
            {
                work.addFrom (ch, 0, dry, ch, 0, dryLen);
                work.addFrom (ch, 0, wet, ch, 0, total, wetGain);
            }

            outLen = total;
            markerPos = outLen;
        }
        else
        {
            // ---------------- Riser: reverb invertida que desemboca en el sonido ----------------
            work.setSize (2, total);
            work.clear();
            outLen = total;

            // Audio invertido + espacio para la cola
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < dryLen; ++i)
                    work.setSample (ch, i, dry.getSample (ch, first + dryLen - 1 - i));

            // La subida nace de la PRIMERA SILABA (la que suena justo despues): lo que viene
            // despues entra mucho mas bajo a la reverb. Asi la subida tiene las mismas notas y
            // el mismo color que el arranque del sonido y se oye como parte de el.
            if (spaceOn)
            {
                const int sylEnd = smooth::firstSyllableEnd (origDry, 0, origLen, sr);
                const int fadeLen = (int) (0.30 * sr);
                const float floorG = juce::Decibels::decibelsToGain (-15.0f);
                for (int ch = 0; ch < 2; ++ch)
                {
                    float* d = work.getWritePointer (ch);
                    for (int i = 0; i < dryLen; ++i)
                    {
                        const int u = dryLen - 1 - i;          // tiempo en el sonido original
                        float g = 1.0f;
                        if (u > sylEnd && u < origLen)
                        {
                            const float x = juce::jmin (1.0f, (float) (u - sylEnd) / (float) fadeLen);
                            g = floorG + (1.0f - floorG) * (0.5f + 0.5f * std::cos ((float) smooth::kPi * x));
                        }
                        d[i] *= g;
                    }
                }
            }

            if (spaceOn)
            {
                // IA: lo que entra a la reverb va limpio (sin "s" que sisean ni respiraciones que se agrandan)
                if (aiOn)
                {
                    juce::AudioBuffer<float> send (work.getArrayOfWritePointers(), 2, dryLen);
                    out.aiDeEssDb = aiEnhance::deEssSend (send, sr);
                    out.aiGateDb  = aiEnhance::gateSend (send, sr);
                }

                // a) Entrada: la primera silaba (ya realzada arriba) entra casi completa a la reverb,
                //    solo sin el "aire" extremo, para que la subida tenga la voz, sus notas y su brillo.
                {
                    // Solo se suaviza el "aire" extremo (14 kHz): la subida conserva el brillo de la
                    // voz para que al final suene igual que el arranque. TONE en escala exponencial.
                    const double lpHz = juce::jmin (0.45 * sr, 14000.0 * std::pow (2.0, ((double) tone - 0.5) * 2.0));
                    const float aLp = (float) (1.0 - std::exp (-2.0 * smooth::kPi * lpHz / sr));
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        float* d = work.getWritePointer (ch);
                        float z1 = 0.0f, z2 = 0.0f;
                        for (int i = 0; i < dryLen; ++i)
                        {
                            z1 += aLp * (d[i] - z1);
                            z2 += aLp * (z1 - z2);
                            d[i] = z2;
                        }
                    }
                }

                // b) Reverb larga: la cola dura mas que la subida, asi la subida ya se oye desde
                //    el principio y crece de forma pareja (no aparece de golpe al final)
                FdnReverb reverb;
                reverb.setEarlyLevel (0.3f);
                // amortiguacion interna mas suave: la cola larga no se "apaga" en agudos,
                // el color final lo deciden los filtros de abajo y TONE
                reverb.prepare (sr, juce::jmap (size, 0.6f, 1.8f),
                                (float) tailSeconds * juce::jmap (size, 0.7f, 1.6f),
                                juce::jlimit (0.0f, 1.0f, 0.62f + 0.38f * tone));
                reverb.process (work.getWritePointer (0), work.getWritePointer (1), total, width);
                work.reverse (0, total);

                // c) Color calido que se va abriendo: empieza oscura y se aclara al acercarse
                //    a la voz (filtro que barre de grave a agudo a lo largo de la subida)
                {
                    // filtro suave (1 polo): lejos = mas oscuro, cerca de la voz = abierto
                    // subidas cortas: casi sin oscurecer (una cola corta no tiene tiempo de apagarse)
                    const double shortK = juce::jlimit (1.0, 2.5, 2.0 / juce::jmax (0.1, tailSeconds));
                    const double f0 = 7000.0 * shortK * std::pow (2.0, ((double) tone - 0.5) * 2.4);
                    const double f1 = 20000.0 * std::pow (2.0, ((double) tone - 0.5) * 2.0);
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        float* d = work.getWritePointer (ch);
                        float z1 = 0.0f;
                        for (int i = 0; i < total; ++i)
                        {
                            const double t = juce::jlimit (0.0, 1.0, (double) i / (double) juce::jmax (1, tailLen));
                            const double fc = f0 * std::pow (f1 / f0, t * t);
                            const float a = (float) (1.0 - std::exp (-2.0 * smooth::kPi * juce::jmin (fc, 0.45 * sr) / sr));
                            z1 += a * (d[i] - z1);
                            d[i] = z1;
                        }
                    }
                }
                // c2) El final de la subida toma el COLOR del arranque del sonido (misma
                //     proporcion de graves, medios y agudos). Asi no hay salto de timbre al
                //     entrar la voz: la subida "se convierte" en el sonido.
                {
                    const int endWin = juce::jmin (tailLen, (int) (0.35 * sr));
                    auto cur = smooth::bandLevels (work, tailLen - endWin, endWin, sr);
                    // (se mide el sonido YA procesado: si hay efectos activos, la subida conserva su color)
                    auto ref = smooth::bandLevels (dry, first, juce::jmin (dryLen, (int) (0.35 * sr)), sr);
                    // como las referencias: un poco menos de graves (sin barro) y agudos algo suaves
                    static const float offs[smooth::numBands] = { -10.0f, -6.0f, -1.0f, 0.0f, 0.0f, -1.0f, -5.0f, -13.0f, -20.0f };
                    static const float hfW[smooth::numBands]  = { 0, 0, 0, 0, 0, 0.3f, 0.6f, 1.0f, 1.0f };
                    for (int k = 0; k < smooth::numBands; ++k) ref[(size_t) k] += offs[k] + hfW[k] * prm ("_aiHf");
                    smooth::matchColour (work, 0, total, ref, cur, sr, 0.9f, 12.0f);
                }

                applyTilt (work.getWritePointer (0), work.getWritePointer (1), total, tone, sr);
                if (aiOn)
                {
                    // en la subida solo se quita el barro: el brillo se queda igual al del sonido
                    aiEnhance::cleanWet (work, total, sr, vocalSource, false);
                    out.aiMudCutHz = vocalSource ? 190.0f : 90.0f;
                }

                // d) Envolvente: subida continua en dB a lo largo de toda la duracion, forma segun CURVE
                // SIZE tambien decide la forma: sala grande = la subida se llena antes y dura mas;
                // sala chica = queda casi en silencio y sube corta y apretada al final.
                const float sizeCurve = juce::jlimit (0.0f, 1.0f, curve + (0.5f - size) * 0.45f);
                // subidas cortas: crecen antes y se sostienen en la silaba (como una reverb al reves real)
                const float shortCurve = (float) (std::log2 (juce::jlimit (1.0, 2.2, 1.4 / juce::jmax (0.1, tailSeconds))) / 2.4);
                smooth::shapeRise (work, tailLen, sr, juce::jmax (0.0f, sizeCurve - shortCurve), juce::jmap (size, 54.0f, 36.0f), prmOr ("_aiRiseAmt", 0.85f));

                // e) Imagen estereo: abierta y se cierra un poco al llegar a la voz
                {
                    const int q = juce::jmax (1, tailLen / 4);
                    const float rw = smooth::stereoWidth (work, tailLen - q, q);
                    const float want = rw + (dryWidth - rw) * prmOr ("_aiEndWidth", 0.35f);
                    const float endK = juce::jlimit (0.3f, 1.0f, want / juce::jmax (0.05f, rw));
                    smooth::rampWidth (work, 0, tailLen, 1.0f, endK, 2.0f);
                    smooth::rampWidth (work, tailLen, total - tailLen, endK, endK, 1.0f);
                }
            }
            else
            {
                // Reverb apagada: la subida es el propio sonido al reves, terminando donde empieza el original
                work.clear();
                const int m = juce::jmin (dryLen, tailLen);
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < m; ++i)
                        work.setSample (ch, tailLen - 1 - i, dry.getSample (ch, first + i));

                const double exponent = std::pow (2.0, ((double) curve - 0.5) * 4.0);
                for (int ch = 0; ch < 2; ++ch)
                {
                    float* d = work.getWritePointer (ch);
                    for (int i = 0; i < tailLen; ++i)
                        d[i] *= (float) std::pow ((double) i / (double) tailLen, exponent);
                }
            }

            // La subida NACE del silencio: entrada natural en el primer cuarto (sin "pared" al empezar)
            {
                const int fl = juce::jmax (2, tailLen / 4);
                for (int ch = 0; ch < 2; ++ch)
                {
                    float* d = work.getWritePointer (ch);
                    for (int i = 0; i < fl; ++i)
                    {
                        const float x = (float) i / (float) fl;
                        const float sm = x * x * (3.0f - 2.0f * x);
                        d[i] *= sm * std::sqrt (sm);
                    }
                }
            }

            lowCutFilter (work, total, lowCut, sr);

            // Tremolo sincronizado al tempo (solo sobre la subida)
            if (tremIdx > 0)
            {
                const double divisionsPerBeat[] = { 0.0, 2.0, 4.0, 8.0 };
                const double f = (bpm / 60.0) * divisionsPerBeat[juce::jlimit (0, 3, tremIdx)];
                // Profundidad en dB (se oye desde valores bajos) y forma de compuerta suave:
                // corte ritmico claro, sin clics. Con DEPTH al maximo los huecos quedan en silencio.
                const float dipDb = 40.0f * std::pow (juce::jlimit (0.0f, 1.0f, depth), 0.8f);
                for (int ch = 0; ch < 2; ++ch)
                {
                    float* d = work.getWritePointer (ch);
                    for (int i = 0; i < tailLen; ++i)
                    {
                        const double t = (double) i / sr;
                        const float c = 0.5f - 0.5f * (float) std::cos (juce::MathConstants<double>::twoPi * f * t);
                        float sh = juce::jlimit (0.0f, 1.0f, c * 1.8f - 0.4f);
                        sh = sh * sh * (3.0f - 2.0f * sh);
                        d[i] *= juce::Decibels::decibelsToGain (-dipDb * sh, -100.0f);
                    }
                }
            }

            // Entrada suave (FADE IN)
            if (fadeInP > 0.001f)
            {
                const int fl = juce::jmax (2, (int) ((double) fadeInP * (double) tailLen * 0.9));
                for (int ch = 0; ch < 2; ++ch)
                {
                    float* d = work.getWritePointer (ch);
                    for (int i = 0; i < fl && i < total; ++i)
                    {
                        const float s = (float) i / (float) fl;
                        d[i] *= s * s * (3.0f - 2.0f * s);
                    }
                }
            }

            // Hueco antes de la voz (GAP)
            {
                const int gapSamples = juce::jlimit (0, tailLen / 2, (int) (gapMs * 0.001 * sr));
                if (gapSamples > 0)
                {
                    const int start = tailLen - gapSamples;
                    const int ramp = juce::jmax (1, juce::jmin (gapSamples, (int) (0.015 * sr)));
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        float* d = work.getWritePointer (ch);
                        for (int i = start; i < tailLen; ++i)
                        {
                            const int k = i - start;
                            d[i] *= k < ramp ? 0.5f + 0.5f * std::cos ((float) smooth::kPi * (float) k / (float) ramp) : 0.0f;
                        }
                    }
                }
            }

            // Efecto de tiempo sobre la subida (stutter, tape start, tape stop)
            if (riserTimeFx)
            {
                juce::AudioBuffer<float> r (2, tailLen);
                for (int ch = 0; ch < 2; ++ch)
                    r.copyFrom (ch, 0, work, ch, 0, tailLen);
                if (timeType == 4 || timeType == 5)
                    fx::stutterRiser (r, bpm, sr, prm ("timeamt"), timeType == 5);
                else
                    fx::timeFx (r, timeType, prm ("timeamt"), bpm, sr);
                for (int ch = 0; ch < 2; ++ch)
                    work.copyFrom (ch, 0, r, ch, 0, tailLen);
            }

            // d) Volumen: el final de la subida queda en proporcion al arranque del sonido
            //    (REVERB MIX decide la proporcion). Asi encaja al ponerla junto al original.
            {
                const int endWin = juce::jmin (tailLen, (int) (0.3 * sr));
                const int gapSamples = juce::jlimit (0, tailLen / 2, (int) (gapMs * 0.001 * sr));
                const float riserLoud = smooth::loudness (work, juce::jmax (0, tailLen - gapSamples - endWin), endWin);
                if (riserLoud > 1.0e-9f && origOnset > 1.0e-9f)
                    work.applyGain (juce::jlimit (0.0f, 30.0f, riserRatio * origOnset / riserLoud * juce::Decibels::decibelsToGain (prm ("_aiEndDb"))));
            }

            // DELAY en la subida: repeticiones de la primera silaba que llegan ANTES del sonido
            // y van creciendo hasta el (eco invertido). Se calcula al reves: el sonido invertido
            // pasa por el delay y al voltearlo las repeticiones quedan por delante.
            if (prm ("deln") > 0.5f && (int) prm ("deltype") > 0)
            {
                const int sylEnd = smooth::firstSyllableEnd (origDry, 0, origLen, sr);
                const int srcN = juce::jmin (dryLen, sylEnd + (int) (0.35 * sr));
                juce::AudioBuffer<float> rev (2, srcN);
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < srcN; ++i)
                    {
                        // primera silaba completa y un cierre suave
                        const float g = i <= sylEnd ? 1.0f : 0.5f + 0.5f * std::cos ((float) smooth::kPi * (float) (i - sylEnd) / (float) juce::jmax (1, srcN - sylEnd));
                        rev.setSample (ch, srcN - 1 - i, dry.getSample (ch, first + i) * g);
                    }
                auto echo = fx::delayFx (rev, (int) prm ("deltype"), prm ("delfb"), prm ("delmix"), prm ("deltone"), bpm, sr);
                // solo las repeticiones (sin el sonido directo)
                for (int ch = 0; ch < 2; ++ch)
                    echo.addFrom (ch, 0, rev, ch, 0, srcN, -1.0f);
                const int eLen = echo.getNumSamples();
                const int pre = eLen - srcN;                 // repeticiones que caen antes del arranque
                const int m = juce::jmin (pre, tailLen);
                for (int ch = 0; ch < 2; ++ch)
                {
                    const float* e = echo.getReadPointer (ch);
                    float* d = work.getWritePointer (ch);
                    // al voltear: el indice eLen-1-k del eco cae k muestras despues del inicio del eco
                    for (int k = 0; k < m; ++k)
                    {
                        const int outIdx = tailLen - 1 - k;            // k muestras antes del arranque
                        const float x = e[srcN + k];                   // en tiempo invertido: despues del sonido
                        const float fadeIn = k > m - (int) (0.02 * sr) ? (float) (m - k) / (float) (0.02 * sr) : 1.0f;
                        d[outIdx] += x * fadeIn;
                    }
                }
            }

            // Sonido original al final (justo donde termina la subida). Siempre se pone para
            // ESCUCHAR la subida desembocando en el sonido; si "Include original" esta apagado,
            // al DAW solo se arrastra la subida (dura exactamente la longitud elegida en compases).
            {
                // Despues del arranque solo suena el original: la subida se apaga en ~80 ms
                // por debajo de la voz (sin reverb al reves encima de toda la frase)
                const int dec = juce::jmin (total - tailLen, (int) (prmOr ("_aiJunctionMs", 80.0f) * 0.001 * sr));
                smooth::fadeOut (work, tailLen, dec);
                for (int ch = 0; ch < 2; ++ch)
                    juce::FloatVectorOperations::clear (work.getWritePointer (ch) + tailLen + dec, total - tailLen - dec);

                const int addLen = juce::jmin (origLen, total - tailLen);
                for (int ch = 0; ch < 2; ++ch)
                    work.addFrom (ch, tailLen, origDry, ch, 0, addLen);
                outLen = tailLen + addLen;
            }
        }

        // ---------------------------------------------------------
        // 5) IA (opcional): pulido inteligente del resultado final
        // ---------------------------------------------------------
        // (en Riser no: la subida ya se limpio arriba y el original que sigue no se toca)
        if (aiOn && outLen > 64 && mode != 0)
        {
            juce::AudioBuffer<float> pol (2, outLen);
            for (int ch = 0; ch < 2; ++ch)
                pol.copyFrom (ch, 0, work, ch, 0, outLen);
            const bool keepTone = prm ("_aiKeepTone") > 0.5f;
            aiEnhance::polish (pol, sr, vocalSource, ! keepTone);
            out.aiActions.push_back ({ keepTone ? "your sound colour kept" : "tone balanced", {} });
            for (int ch = 0; ch < 2; ++ch)
                work.copyFrom (ch, 0, pol, ch, 0, outLen);

            // el pulido cambia el volumen: se vuelve a dejar al nivel del sonido original
            float now = 0.0f, want = 0.0f;
            if (mode == 2)               { now = smooth::loudness (work, 0, outLen);       want = origLoud; }
            else if (mode == 1)          { now = smooth::loudness (work, 0, dryLen);       want = dryAll; }
            else                         { now = smooth::loudness (work, tailLen, outLen - tailLen); want = origLoud; }
            if (now > 1.0e-9f && want > 1.0e-9f)
                work.applyGain (juce::jlimit (0.05f, 20.0f, want / now));
        }

        // ---------------------------------------------------------
        // 6) Volumen final: el resultado queda al nivel del sonido original
        //    (no se normaliza a 0 dB). Solo se baja si fuera a saturar.
        // ---------------------------------------------------------
        // IA: revisar lo que sale (estereo, asperezas, clics) y corregir solo si hace falta
        if (aiOn && aiProfile.valid)
            aiAssist::checkOutput (work, outLen, sr, aiProfile, out.aiActions,
                                   0, mode == 0 ? markerPos : outLen);

        work.applyGain (juce::Decibels::decibelsToGain (outDb));

        const int exportLen = (mode == 0 && ! incDry) ? tailLen : outLen;
        // Solo se tocan los picos: el nivel de lo que se ajusta (mezcla, drive...) se respeta
        smooth::limiter (work, outLen, sr);

        out.buf = std::move (work);
        out.length = outLen;
        out.marker = markerPos;
        out.dryOffset = mode == 0 ? markerPos : 0;
        out.aiUsed = aiOn;
        out.exportLength = exportLen;
        return true;
    }
}

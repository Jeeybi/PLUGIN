#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <cmath>
#include <algorithm>

// Reverb de calidad "sala/placa de estudio" para procesar audio ya grabado (offline).
//
// Familia de algoritmos: la misma de las reverbs digitales modernas mas usadas
// (Valhalla VintageVerb, Lexicon, Eventide): predelay -> primeras reflexiones ->
// difusion de entrada con allpass modulados -> red de retardos realimentados (FDN)
// de 8 lineas con retardos MODULADOS (cola "coral", sin metalico) y mezcla
// Hadamard -> amortiguacion de agudos y graves dentro del lazo -> salida estereo
// decorrelada.
class FdnReverb
{
public:
    // sizeScale: escala de las longitudes de retardo (0.6 .. 1.8)
    // decaySeconds: tiempo que tarda la cola en caer 60 dB
    // tone: 0 = oscura, 1 = brillante
    void prepare (double sampleRate, float sizeScale, float decaySeconds, float tone)
    {
        sr = sampleRate;
        scale = (double) sizeScale;

        // --- Lineas del FDN: longitudes ~ primas (evita resonancias metalicas) ---
        static const double baseMs[numLines] = { 31.7, 38.3, 44.9, 53.3, 61.1, 71.9, 83.3, 97.1 };
        static const double lfoHz[numLines]  = { 0.11, 0.17, 0.23, 0.31, 0.37, 0.43, 0.53, 0.61 };

        const double rt = juce::jmax (0.05, (double) decaySeconds) * 1.18;   // compensa el oscurecimiento del lazo

        for (int i = 0; i < numLines; ++i)
        {
            const int len = nearestPrime ((int) std::round (baseMs[i] * 0.001 * sr * scale));
            lineLen[i] = len;

            const int cap = len + (int) (0.004 * sr) + 8;     // margen para la modulacion
            lines[i].assign ((size_t) cap, 0.0f);
            wpos[i] = 0;

            gain[i] = (float) std::pow (10.0, -3.0 * ((double) len / sr) / rt);
            lfoPhase[i] = (double) i / (double) numLines;
            lfoInc[i] = lfoHz[i] / sr;
            lp[i] = 0.0f;
            hpState[i] = 0.0f;
            hpIn[i] = 0.0f;
        }

        // Profundidad de la modulacion (en muestras): suave, sin desafinacion audible
        modDepth = (float) (0.00045 * sr * (0.6 + 0.4 * juce::jmin (1.5, scale)) * modScale);

        // Amortiguacion de agudos: la cola oscurece con el tiempo (como una sala real)
        const double cutoff = 500.0 * std::pow (40.0, (double) juce::jlimit (0.0f, 1.0f, tone));   // 0.5k .. 20k
        lpCoeff = (float) (1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi * juce::jmin (cutoff, 0.45 * sr) / sr));

        // Corte de graves dentro del lazo (evita acumulacion de barro)
        hpCoeff = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * loopLowCutHz / sr);

        // --- Difusion de entrada (allpass, 2 de ellos modulados) ---
        static const double apMsL[numAp] = { 4.9, 8.1, 12.7, 19.3 };
        static const double apMsR[numAp] = { 5.5, 9.3, 14.1, 21.7 };
        for (int k = 0; k < numAp; ++k)
        {
            apL[k].init (nearestPrime ((int) std::round (apMsL[k] * 0.001 * sr * (0.7 + 0.3 * scale))), (k & 1) ? 0.35f * (float) (0.00025 * sr) : 0.0f, 0.6 + 0.13 * k, 0.0);
            apR[k].init (nearestPrime ((int) std::round (apMsR[k] * 0.001 * sr * (0.7 + 0.3 * scale))), (k & 1) ? 0.35f * (float) (0.00025 * sr) : 0.0f, 0.7 + 0.11 * k, 0.37);
            apL[k].g = apR[k].g = 0.62f;
        }

        // --- Pre-delay ---
        const int pdLen = juce::jmax (1, (int) std::round (preDelayMs * 0.001 * sr)) + 1;
        pdL.assign ((size_t) pdLen, 0.0f);
        pdR.assign ((size_t) pdLen, 0.0f);
        pdPos = 0;

        // --- Primeras reflexiones (estereo) ---
        static const double erL[numEr] = { 6.7, 11.9, 17.3, 24.1, 31.9, 41.3, 52.7 };
        static const double erR[numEr] = { 8.3, 14.3, 20.9, 28.7, 36.7, 47.3, 58.1 };
        const int erCap = (int) (0.12 * sr * juce::jmax (1.0, scale)) + 4;
        erBufL.assign ((size_t) erCap, 0.0f);
        erBufR.assign ((size_t) erCap, 0.0f);
        erPos = 0;
        for (int k = 0; k < numEr; ++k)
        {
            erTapL[k] = juce::jmin (erCap - 1, (int) std::round (erL[k] * 0.001 * sr * scale));
            erTapR[k] = juce::jmin (erCap - 1, (int) std::round (erR[k] * 0.001 * sr * scale));
            const float g = std::pow (0.78f, (float) k) * ((k & 1) ? -1.0f : 1.0f);
            erGain[k] = g;
        }
        erLp[0] = erLp[1] = 0.0f;
        erCoeff = (float) (1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi * juce::jmin (0.45 * sr, 2500.0 + 7000.0 * (double) tone) / sr));

        dcL = dcR = dcInL = dcInR = 0.0f;
    }

    void setEarlyLevel (float level)      { earlyLevel = level; }
    void setPreDelayMs (double ms)        { preDelayMs = ms; }      // llamar antes de prepare()
    // Modulacion de la cola (1 = normal). Menos = notas mas definidas (la subida conserva
    // la afinacion del sonido); mas = cola mas "coral". Llamar antes de prepare().
    void setModulation (float scaleFactor) { modScale = juce::jlimit (0.0f, 2.0f, scaleFactor); }
    // Corte de graves dentro del lazo (Hz): los graves se apagan antes que el resto, sin barro.
    // Llamar antes de prepare().
    void setLoopLowCut (double hz)          { loopLowCutHz = juce::jlimit (20.0, 400.0, hz); }

    // Procesa en el sitio. Devuelve solo la senal "mojada".
    void process (float* left, float* right, int numSamples, float width)
    {
        const float norm = 0.35355339f;          // 1/sqrt(8): mezcla Hadamard ortonormal
        const int pdLen = (int) pdL.size();
        const int erCap = (int) erBufL.size();

        for (int n = 0; n < numSamples; ++n)
        {
            // pre-delay
            float xl = left[n], xr = right[n];
            if (pdLen > 1)
            {
                const float ol = pdL[(size_t) pdPos], orr = pdR[(size_t) pdPos];
                pdL[(size_t) pdPos] = xl; pdR[(size_t) pdPos] = xr;
                if (++pdPos >= pdLen) pdPos = 0;
                xl = ol; xr = orr;
            }

            // primeras reflexiones
            erBufL[(size_t) erPos] = xl;
            erBufR[(size_t) erPos] = xr;
            float eL = 0.0f, eR = 0.0f;
            for (int k = 0; k < numEr; ++k)
            {
                int pl = erPos - erTapL[k]; if (pl < 0) pl += erCap;
                int pr = erPos - erTapR[k]; if (pr < 0) pr += erCap;
                eL += erBufL[(size_t) pl] * erGain[k];
                eR += erBufR[(size_t) pr] * erGain[k];
            }
            if (++erPos >= erCap) erPos = 0;
            erLp[0] += erCoeff * (eL - erLp[0]);
            erLp[1] += erCoeff * (eR - erLp[1]);

            // difusion de entrada
            float dl = xl, dr = xr;
            for (int k = 0; k < numAp; ++k)
            {
                dl = apL[k].process (dl);
                dr = apR[k].process (dr);
            }

            // lectura de las 8 lineas (con modulacion)
            float outs[numLines];
            for (int i = 0; i < numLines; ++i)
            {
                lfoPhase[i] += lfoInc[i];
                if (lfoPhase[i] >= 1.0) lfoPhase[i] -= 1.0;
                const float m = (float) std::sin (juce::MathConstants<double>::twoPi * lfoPhase[i]);
                const float delay = (float) lineLen[i] + modDepth * m;
                outs[i] = readCubic (lines[i], wpos[i], delay);
            }

            // Mezcla de Hadamard 8x8 (transformada rapida, ortonormal)
            float h[numLines];
            for (int i = 0; i < numLines; ++i) h[i] = outs[i];
            for (int len = 1; len < numLines; len <<= 1)
                for (int i = 0; i < numLines; i += len << 1)
                    for (int j = i; j < i + len; ++j)
                    {
                        const float a = h[j], b = h[j + len];
                        h[j] = a + b;
                        h[j + len] = a - b;
                    }

            // realimentacion: ganancia de caida + amortiguacion + corte de graves
            for (int i = 0; i < numLines; ++i)
            {
                float fb = h[i] * norm * gain[i];
                lp[i] += lpCoeff * (fb - lp[i]);
                const float hpOut = lp[i] - hpIn[i] + hpCoeff * hpState[i];   // paso alto de un polo
                hpIn[i] = lp[i];
                hpState[i] = hpOut;

                const float in = ((i & 1) == 0) ? dl : dr;
                lines[i][(size_t) wpos[i]] = hpOut + in * 0.5f;

                if (++wpos[i] >= (int) lines[i].size())
                    wpos[i] = 0;
            }

            // salida estereo decorrelada
            float oL = outs[0] - outs[2] + outs[4] - outs[6];
            float oR = outs[1] - outs[3] + outs[5] - outs[7];
            oL *= 0.5f;
            oR *= 0.5f;

            oL += earlyLevel * erLp[0];
            oR += earlyLevel * erLp[1];

            // bloqueo de continua
            const float yl = oL - dcInL + 0.9995f * dcL; dcInL = oL; dcL = yl;
            const float yr = oR - dcInR + 0.9995f * dcR; dcInR = oR; dcR = yr;

            // Ancho estereo (mid/side)
            const float mid  = 0.5f * (yl + yr);
            const float side = 0.5f * (yl - yr) * width;

            left[n]  = (mid + side) * 0.7f;
            right[n] = (mid - side) * 0.7f;
        }
    }

private:
    static constexpr int numLines = 8;
    static constexpr int numAp = 4;
    static constexpr int numEr = 7;

    static bool isPrime (int n)
    {
        if (n < 2) return false;
        for (int i = 2; i * i <= n; ++i)
            if (n % i == 0) return false;
        return true;
    }

    static int nearestPrime (int n)
    {
        n = juce::jmax (5, n);
        for (int d = 0; d < 400; ++d)
        {
            if (isPrime (n + d)) return n + d;
            if (n - d > 4 && isPrime (n - d)) return n - d;
        }
        return n;
    }

    // Lectura con interpolacion cubica (Hermite) de una linea circular
    static float readCubic (const std::vector<float>& buf, int w, float delay)
    {
        const int size = (int) buf.size();
        float rp = (float) w - delay;
        while (rp < 0.0f) rp += (float) size;
        const int i1 = (int) rp;
        const float f = rp - (float) i1;
        const float y0 = buf[(size_t) ((i1 - 1 + size) % size)];
        const float y1 = buf[(size_t) (i1 % size)];
        const float y2 = buf[(size_t) ((i1 + 1) % size)];
        const float y3 = buf[(size_t) ((i1 + 2) % size)];
        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + c0;
    }

    struct Allpass
    {
        std::vector<float> buf;
        int pos = 0;
        int len = 1;
        float g = 0.6f;
        float depth = 0.0f;
        double phase = 0.0, inc = 0.0;

        void init (int length, float modDepthSamples, double lfoHz, double startPhase)
        {
            len = juce::jmax (2, length);
            buf.assign ((size_t) (len + (int) std::ceil (modDepthSamples) + 8), 0.0f);
            pos = 0;
            depth = modDepthSamples;
            phase = startPhase;
            inc = lfoHz / 44100.0;
        }

        float process (float x)
        {
            float d;
            if (depth > 0.0f)
            {
                phase += inc;
                if (phase >= 1.0) phase -= 1.0;
                const float m = (float) std::sin (juce::MathConstants<double>::twoPi * phase);
                d = readCubic (buf, pos, (float) len + depth * m);
            }
            else
                d = buf[(size_t) ((pos - len + (int) buf.size() * 2) % (int) buf.size())];

            const float w = x - g * d;
            buf[(size_t) pos] = w;
            if (++pos >= (int) buf.size()) pos = 0;
            return g * w + d;
        }
    };

    double sr = 44100.0;
    double scale = 1.0;
    double preDelayMs = 0.0;
    float modScale = 1.0f;
    double loopLowCutHz = 45.0;
    float earlyLevel = 0.35f;
    float modDepth = 10.0f;

    std::vector<float> lines[numLines];
    int lineLen[numLines] {};
    int wpos[numLines] {};
    float lp[numLines] {};
    float hpState[numLines] {};
    float hpIn[numLines] {};
    float gain[numLines] {};
    double lfoPhase[numLines] {};
    double lfoInc[numLines] {};
    float lpCoeff = 0.5f, hpCoeff = 0.99f;

    Allpass apL[numAp], apR[numAp];

    std::vector<float> pdL, pdR;
    int pdPos = 0;

    std::vector<float> erBufL, erBufR;
    int erPos = 0, erTapL[numEr] {}, erTapR[numEr] {};
    float erGain[numEr] {};
    float erLp[2] {};
    float erCoeff = 0.5f;

    float dcL = 0.0f, dcR = 0.0f, dcInL = 0.0f, dcInR = 0.0f;
};

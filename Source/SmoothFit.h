#pragma once
#include <deque>

// =====================================================================
// SmoothFit: herramientas para que el efecto "salga" del sonido original
// y encaje con el al mezclarlos (color, imagen estereo, volumen y curva).
// Todo es proceso offline sobre audio ya grabado.
// =====================================================================

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>

namespace smooth
{
    constexpr double kPi = 3.14159265358979323846;
    constexpr int numBands = 9;
    static const double bandHz[numBands] = { 63.0, 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0, 16000.0 };

    // ---------------------------------------------------------------
    // Biquad (RBJ) simple, procesado en el sitio
    // ---------------------------------------------------------------
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        double z1 = 0, z2 = 0;

        void reset() { z1 = z2 = 0; }

        inline float run (float x)
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return (float) y;
        }

        static Biquad bandPass (double f, double q, double sr)
        {
            Biquad b;
            const double w = 2.0 * kPi * juce::jmin (f, 0.45 * sr) / sr;
            const double alpha = std::sin (w) / (2.0 * q);
            const double a0 = 1.0 + alpha;
            b.b0 = alpha / a0; b.b1 = 0.0; b.b2 = -alpha / a0;
            b.a1 = -2.0 * std::cos (w) / a0; b.a2 = (1.0 - alpha) / a0;
            return b;
        }

        static Biquad peaking (double f, double q, double gainDb, double sr)
        {
            Biquad b;
            const double A = std::pow (10.0, gainDb / 40.0);
            const double w = 2.0 * kPi * juce::jmin (f, 0.45 * sr) / sr;
            const double alpha = std::sin (w) / (2.0 * q);
            const double a0 = 1.0 + alpha / A;
            b.b0 = (1.0 + alpha * A) / a0;
            b.b1 = -2.0 * std::cos (w) / a0;
            b.b2 = (1.0 - alpha * A) / a0;
            b.a1 = -2.0 * std::cos (w) / a0;
            b.a2 = (1.0 - alpha / A) / a0;
            return b;
        }
    };

    inline int clampRange (const juce::AudioBuffer<float>& b, int& start, int& len)
    {
        start = juce::jlimit (0, juce::jmax (0, b.getNumSamples() - 1), start);
        len = juce::jlimit (0, b.getNumSamples() - start, len);
        return len;
    }

    // ---------------------------------------------------------------
    // Volumen "percibido": percentil 90 del RMS por tramos de ~46 ms
    // (ignora silencios y no se deja llevar por un solo pico)
    // ---------------------------------------------------------------
    inline float loudness (const juce::AudioBuffer<float>& b, int start, int len)
    {
        if (clampRange (b, start, len) <= 0)
            return 0.0f;

        const int chans = juce::jmin (2, b.getNumChannels());
        const int win = juce::jmin (2048, len);
        std::vector<float> levels;

        for (int s = start; s + win <= start + len; s += juce::jmax (1, win / 2))
        {
            double acc = 0.0;
            for (int ch = 0; ch < chans; ++ch)
            {
                const float* d = b.getReadPointer (ch);
                for (int i = 0; i < win; ++i)
                    acc += (double) d[s + i] * d[s + i];
            }
            levels.push_back ((float) std::sqrt (acc / (double) juce::jmax (1, chans * win)));
        }

        if (levels.empty())
            return 0.0f;

        std::sort (levels.begin(), levels.end());
        return levels[(size_t) ((double) (levels.size() - 1) * 0.9)];
    }

    // ---------------------------------------------------------------
    // Energia por bandas de octava (dB) de un tramo (suma mono)
    // ---------------------------------------------------------------
    inline std::array<float, numBands> bandLevels (const juce::AudioBuffer<float>& b, int start, int len, double sr)
    {
        std::array<float, numBands> out {};
        out.fill (-120.0f);
        if (clampRange (b, start, len) < 256)
            return out;

        const float* l = b.getReadPointer (0);
        const float* r = b.getReadPointer (juce::jmin (1, b.getNumChannels() - 1));

        for (int k = 0; k < numBands; ++k)
        {
            if (bandHz[k] > 0.42 * sr)
                continue;

            auto bp1 = Biquad::bandPass (bandHz[k], 1.41, sr);
            auto bp2 = Biquad::bandPass (bandHz[k], 1.41, sr);
            double acc = 0.0;
            for (int i = 0; i < len; ++i)
            {
                const float x = 0.5f * (l[start + i] + r[start + i]);
                const float y = bp2.run (bp1.run (x));
                acc += (double) y * y;
            }
            out[(size_t) k] = (float) (10.0 * std::log10 (acc / (double) len + 1.0e-14));
        }
        return out;
    }

    // ---------------------------------------------------------------
    // Igualar el color: el tramo [start, start+len) toma (en parte) la
    // ecualizacion del sonido de referencia. Solo cambia la FORMA del
    // espectro; el volumen se ajusta aparte.
    // ---------------------------------------------------------------
    inline void matchColour (juce::AudioBuffer<float>& b, int start, int len,
                             const std::array<float, numBands>& reference,
                             const std::array<float, numBands>& current,
                             double sr, float strength, float maxDb)
    {
        if (clampRange (b, start, len) < 256 || strength <= 0.0f)
            return;

        std::array<float, numBands> diff {};
        double wsum = 0.0, dsum = 0.0;
        for (int k = 0; k < numBands; ++k)
        {
            const bool valid = bandHz[k] <= 0.42 * sr && reference[(size_t) k] > -100.0f && current[(size_t) k] > -100.0f;
            diff[(size_t) k] = valid ? reference[(size_t) k] - current[(size_t) k] : 0.0f;
            if (valid)
            {
                // las bandas medias pesan mas al calcular el nivel medio
                const double w = (k >= 2 && k <= 6) ? 1.0 : 0.5;
                wsum += w; dsum += w * diff[(size_t) k];
            }
        }
        if (wsum <= 0.0)
            return;

        const float mean = (float) (dsum / wsum);
        std::array<float, numBands> g {};
        for (int k = 0; k < numBands; ++k)
            g[(size_t) k] = juce::jlimit (-maxDb, maxDb, (diff[(size_t) k] - (diff[(size_t) k] != 0.0f ? mean : 0.0f)) * strength);

        // suavizar entre bandas vecinas (sin escalones)
        std::array<float, numBands> gs {};
        for (int k = 0; k < numBands; ++k)
        {
            const float a = g[(size_t) juce::jmax (0, k - 1)];
            const float c = g[(size_t) juce::jmin (numBands - 1, k + 1)];
            gs[(size_t) k] = 0.25f * a + 0.5f * g[(size_t) k] + 0.25f * c;
        }

        for (int ch = 0; ch < juce::jmin (2, b.getNumChannels()); ++ch)
        {
            float* d = b.getWritePointer (ch);
            for (int k = 0; k < numBands; ++k)
            {
                if (std::abs (gs[(size_t) k]) < 0.25f || bandHz[k] > 0.42 * sr)
                    continue;
                auto pk = Biquad::peaking (bandHz[k], 1.0, gs[(size_t) k], sr);
                for (int i = 0; i < len; ++i)
                    d[start + i] = pk.run (d[start + i]);
            }
        }
    }

    // ---------------------------------------------------------------
    // Ancho estereo (lado / centro) de un tramo. 0 = mono, ~1 = muy abierto
    // ---------------------------------------------------------------
    inline float stereoWidth (const juce::AudioBuffer<float>& b, int start, int len)
    {
        if (clampRange (b, start, len) <= 0 || b.getNumChannels() < 2)
            return 0.0f;

        const float* l = b.getReadPointer (0);
        const float* r = b.getReadPointer (1);
        double m = 0.0, s = 0.0;
        for (int i = start; i < start + len; ++i)
        {
            const double mi = 0.5 * (l[i] + r[i]);
            const double si = 0.5 * (l[i] - r[i]);
            m += mi * mi; s += si * si;
        }
        return m > 1.0e-14 ? (float) std::sqrt (s / m) : 0.0f;
    }

    // Cambia el ancho a lo largo del tramo: factor del "lado" que va de fromK a toK
    // con una curva suave (shape > 1 = el cambio pasa sobre todo al final).
    inline void rampWidth (juce::AudioBuffer<float>& b, int start, int len, float fromK, float toK, float shape)
    {
        if (clampRange (b, start, len) <= 1 || b.getNumChannels() < 2)
            return;

        float* l = b.getWritePointer (0);
        float* r = b.getWritePointer (1);
        for (int i = 0; i < len; ++i)
        {
            const float t = std::pow ((float) i / (float) (len - 1), shape);
            const float k = fromK + (toK - fromK) * t;
            const float m = 0.5f * (l[start + i] + r[start + i]);
            const float s = 0.5f * (l[start + i] - r[start + i]) * k;
            l[start + i] = m + s;
            r[start + i] = m - s;
        }
    }

    // ---------------------------------------------------------------
    // Envolvente suave de la subida.
    // La reverb invertida tiene una envolvente "a saltos" (sigue a las
    // silabas). Aqui se mide y se corrige hacia una subida continua en dB
    // cuya forma la decide CURVE. amount = cuanto se corrige (0..1).
    // ---------------------------------------------------------------
    inline void shapeRise (juce::AudioBuffer<float>& b, int len, double sr, float curve, float rangeDb, float amount)
    {
        if (len < 512)
            return;

        const int chans = juce::jmin (2, b.getNumChannels());
        const int hop = juce::jmax (32, (int) (0.005 * sr));        // 5 ms
        const int win = hop * 4;                                     // 20 ms
        const int frames = len / hop + 1;

        std::vector<float> envDb ((size_t) frames, -120.0f);
        for (int f = 0; f < frames; ++f)
        {
            const int c = f * hop;
            const int a = juce::jmax (0, c - win / 2);
            const int e = juce::jmin (len, c + win / 2);
            double acc = 0.0;
            for (int ch = 0; ch < chans; ++ch)
            {
                const float* d = b.getReadPointer (ch);
                for (int i = a; i < e; ++i) acc += (double) d[i] * d[i];
            }
            const double ms = acc / (double) juce::jmax (1, (e - a) * chans);
            envDb[(size_t) f] = (float) (10.0 * std::log10 (ms + 1.0e-14));
        }

        // nivel de referencia: el final de la subida (ultimos ~60 ms)
        float endDb = -120.0f;
        {
            const int n = juce::jmax (1, (int) (0.06 * sr) / hop);
            double acc = 0.0;
            int cnt = 0;
            for (int f = juce::jmax (0, frames - n); f < frames; ++f)
            {
                acc += std::pow (10.0, envDb[(size_t) f] / 10.0); ++cnt;
            }
            endDb = (float) (10.0 * std::log10 (acc / juce::jmax (1, cnt) + 1.0e-14));
        }
        if (endDb < -100.0f)
            return;

        // curva objetivo en dB:  -range * (1 - t)^q
        //   CURVE 0.5 -> subida pareja en dB; mas alto -> arranca bajo y explota al final
        const double q = std::pow (2.0, (0.5 - (double) curve) * 2.4);

        std::vector<float> gDb ((size_t) frames, 0.0f);
        for (int f = 0; f < frames; ++f)
        {
            const double t = juce::jlimit (0.0, 1.0, (double) (f * hop) / (double) juce::jmax (1, len - 1));
            const float target = (float) (-(double) rangeDb * std::pow (1.0 - t, q));
            const float actual = juce::jmax (envDb[(size_t) f] - endDb, -60.0f);
            gDb[(size_t) f] = juce::jlimit (-24.0f, 15.0f, (target - actual) * amount);
        }

        // suavizado de la ganancia (ida y vuelta, ~35 ms): sin bombeo ni clics
        const float a = (float) std::exp (-(double) hop / (0.035 * sr));
        for (int f = 1; f < frames; ++f) gDb[(size_t) f] = a * gDb[(size_t) f - 1] + (1.0f - a) * gDb[(size_t) f];
        for (int f = frames - 2; f >= 0; --f) gDb[(size_t) f] = a * gDb[(size_t) f + 1] + (1.0f - a) * gDb[(size_t) f];

        for (int ch = 0; ch < chans; ++ch)
        {
            float* d = b.getWritePointer (ch);
            for (int i = 0; i < len; ++i)
            {
                const float pos = (float) i / (float) hop;
                const int f0 = juce::jmin (frames - 1, (int) pos);
                const int f1 = juce::jmin (frames - 1, f0 + 1);
                const float fr = pos - (float) f0;
                const float g = gDb[(size_t) f0] + (gDb[(size_t) f1] - gDb[(size_t) f0]) * fr;
                d[i] *= juce::Decibels::decibelsToGain (g);
            }
        }
    }

    // Fundidos de coseno elevado (sin clics)
    inline void fadeIn (juce::AudioBuffer<float>& b, int start, int len)
    {
        if (clampRange (b, start, len) <= 1) return;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            float* d = b.getWritePointer (ch);
            for (int i = 0; i < len; ++i)
                d[start + i] *= 0.5f - 0.5f * std::cos ((float) kPi * (float) i / (float) len);
        }
    }

    inline void fadeOut (juce::AudioBuffer<float>& b, int start, int len)
    {
        if (clampRange (b, start, len) <= 1) return;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            float* d = b.getWritePointer (ch);
            for (int i = 0; i < len; ++i)
                d[start + i] *= 0.5f + 0.5f * std::cos ((float) kPi * (float) (i + 1) / (float) len);
        }
    }

    // Proteccion final: si algo pasa de -0.3 dBFS se baja todo lo justo (sin cambiar el sonido)
    inline void safetyCeiling (juce::AudioBuffer<float>& b, int len, float ceiling = 0.966f)
    {
        float pk = 0.0f;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            pk = juce::jmax (pk, b.getMagnitude (ch, 0, juce::jmin (len, b.getNumSamples())));
        if (pk > ceiling)
            b.applyGain (ceiling / pk);
    }

    // Limitador transparente de picos (con anticipacion): solo baja los picos que pasarian
    // del techo, sin bajar todo el resultado. Asi subir REVERB MIX, DRIVE, etc. se sigue oyendo.
    inline void limiter (juce::AudioBuffer<float>& b, int len, double sr, float ceiling = 0.966f)
    {
        len = juce::jmin (len, b.getNumSamples());
        if (len <= 0) return;
        const int chans = b.getNumChannels();
        const int L = juce::jmax (1, (int) (0.0015 * sr));          // 1.5 ms de anticipacion
        std::vector<float> g ((size_t) len, 1.0f);
        bool any = false;
        for (int i = 0; i < len; ++i)
        {
            float pk = 0.0f;
            for (int ch = 0; ch < chans; ++ch)
                pk = juce::jmax (pk, std::abs (b.getSample (ch, i)));
            if (pk > ceiling) { g[(size_t) i] = ceiling / pk; any = true; }
        }
        if (! any) return;

        // minimo en una ventana de +-L (deque monotona)
        std::vector<float> gm ((size_t) len);
        std::deque<int> dq;
        int next = 0;
        for (int i = 0; i < len; ++i)
        {
            const int hiIdx = juce::jmin (len - 1, i + L);
            while (next <= hiIdx)
            {
                while (! dq.empty() && g[(size_t) dq.back()] >= g[(size_t) next]) dq.pop_back();
                dq.push_back (next++);
            }
            while (dq.front() < i - L) dq.pop_front();
            gm[(size_t) i] = g[(size_t) dq.front()];
        }

        // liberacion suave (~80 ms)
        const float rel = 1.0f - (float) std::exp (-1.0 / (0.08 * sr));
        float e = 1.0f;
        for (int i = 0; i < len; ++i)
        {
            e = juce::jmin (gm[(size_t) i], e + rel * (1.0f - e));
            gm[(size_t) i] = e;
        }

        // promedio de largo L (queda siempre por debajo de lo necesario gracias a la ventana +-L)
        std::vector<double> pre ((size_t) len + 1, 0.0);
        for (int i = 0; i < len; ++i) pre[(size_t) i + 1] = pre[(size_t) i] + gm[(size_t) i];
        const int h = L / 2;
        for (int ch = 0; ch < chans; ++ch)
        {
            float* d = b.getWritePointer (ch);
            for (int i = 0; i < len; ++i)
            {
                const int a = juce::jmax (0, i - h), z = juce::jmin (len, i + h + 1);
                const float gg = (float) ((pre[(size_t) z] - pre[(size_t) a]) / (double) (z - a));
                d[i] = juce::jlimit (-ceiling, ceiling, d[i] * gg);
            }
        }
    }

    // ---------------------------------------------------------------
    // Fin de la primera silaba: primer hueco claro de energia despues del arranque.
    // Devuelve muestras desde 'start'. Se usa para que la subida nazca de la silaba
    // que viene justo despues (asi suena a ese mismo sonido, con sus notas y su color).
    // ---------------------------------------------------------------
    inline int firstSyllableEnd (const juce::AudioBuffer<float>& b, int start, int len, double sr,
                                 double minSec = 0.18, double maxSec = 0.7)
    {
        if (clampRange (b, start, len) < 256)
            return len;
        const int hop = juce::jmax (1, (int) (0.01 * sr));
        const int n = len / hop;
        if (n < 4)
            return len;
        std::vector<float> e ((size_t) n);
        for (int k = 0; k < n; ++k)
        {
            double acc = 0.0;
            for (int ch = 0; ch < juce::jmin (2, b.getNumChannels()); ++ch)
            {
                const float* d = b.getReadPointer (ch) + start + k * hop;
                for (int i = 0; i < hop; ++i) acc += (double) d[i] * d[i];
            }
            e[(size_t) k] = (float) (10.0 * std::log10 (acc / (double) (hop * 2) + 1.0e-14));
        }
        const int kMin = (int) (minSec / 0.01), kMax = juce::jmin (n - 1, (int) (maxSec / 0.01));
        float runMax = -200.0f;
        for (int k = 0; k <= kMax; ++k)
        {
            // suavizado de 3 cuadros
            const float v = (e[(size_t) juce::jmax (0, k - 1)] + e[(size_t) k] + e[(size_t) juce::jmin (n - 1, k + 1)]) / 3.0f;
            runMax = juce::jmax (runMax, v);
            if (k >= kMin && v < runMax - 9.0f)
                return k * hop;
        }
        return juce::jmin (len, kMax * hop);
    }
}

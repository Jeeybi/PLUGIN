#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <cmath>
#include <algorithm>

// ==================================================================
// Motor de efectos creativos (proceso offline sobre el audio capturado)
// ==================================================================
namespace fx
{
    constexpr double kPi = 3.14159265358979323846;

    // -------------------------------------------------------------
    // Utilidades
    // -------------------------------------------------------------
    inline float rms (const juce::AudioBuffer<float>& b)
    {
        double sum = 0.0;
        const int n = b.getNumSamples();
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            const float* d = b.getReadPointer (ch);
            for (int i = 0; i < n; ++i)
                sum += (double) d[i] * d[i];
        }
        const double cnt = (double) juce::jmax (1, n * b.getNumChannels());
        return (float) std::sqrt (sum / cnt);
    }

    inline void matchRms (juce::AudioBuffer<float>& wet, float targetRms)
    {
        const float r = rms (wet);
        if (r > 1.0e-9f && targetRms > 1.0e-9f)
            wet.applyGain (targetRms / r);
    }

    // -------------------------------------------------------------
    // FFT radix-2 sencilla
    // -------------------------------------------------------------
    struct Fft
    {
        int n = 0;
        std::vector<float> cosT, sinT;
        std::vector<int> rev;

        void init (int size)
        {
            n = size;
            cosT.resize ((size_t) n / 2);
            sinT.resize ((size_t) n / 2);
            rev.resize ((size_t) n);

            for (int i = 0; i < n / 2; ++i)
            {
                cosT[(size_t) i] = (float) std::cos (2.0 * kPi * i / n);
                sinT[(size_t) i] = (float) std::sin (2.0 * kPi * i / n);
            }

            int bits = 0;
            while ((1 << bits) < n) ++bits;

            for (int i = 0; i < n; ++i)
            {
                int r = 0;
                for (int b = 0; b < bits; ++b)
                    if (i & (1 << b))
                        r |= 1 << (bits - 1 - b);
                rev[(size_t) i] = r;
            }
        }

        void transform (float* re, float* im, bool inverse) const
        {
            for (int i = 0; i < n; ++i)
            {
                const int j = rev[(size_t) i];
                if (j > i)
                {
                    std::swap (re[i], re[j]);
                    std::swap (im[i], im[j]);
                }
            }

            for (int len = 2; len <= n; len <<= 1)
            {
                const int half = len / 2;
                const int step = n / len;

                for (int i = 0; i < n; i += len)
                {
                    for (int k = 0; k < half; ++k)
                    {
                        const float c = cosT[(size_t) (k * step)];
                        const float s = inverse ? sinT[(size_t) (k * step)] : -sinT[(size_t) (k * step)];
                        const int a = i + k, b = i + k + half;
                        const float tr = re[b] * c - im[b] * s;
                        const float ti = re[b] * s + im[b] * c;
                        re[b] = re[a] - tr;
                        im[b] = im[a] - ti;
                        re[a] += tr;
                        im[a] += ti;
                    }
                }
            }

            if (inverse)
            {
                const float inv = 1.0f / (float) n;
                for (int i = 0; i < n; ++i)
                {
                    re[i] *= inv;
                    im[i] *= inv;
                }
            }
        }
    };

    // -------------------------------------------------------------
    // Cambio de tono + formante (vocoder de fase). Un canal, en el sitio.
    // -------------------------------------------------------------
    inline void pitchFormantShift (std::vector<float>& x, double pitchSemis, double formantSemis, bool preserveFormants)
    {
        if (std::abs (pitchSemis) < 0.001 && std::abs (formantSemis) < 0.001)
            return;

        const int N = 2048, osamp = 4, hop = N / osamp, half = N / 2;
        const double pitchRatio = std::pow (2.0, pitchSemis / 12.0);
        const double formRatio  = std::pow (2.0, formantSemis / 12.0) * (preserveFormants ? 1.0 : pitchRatio);
        const int len = (int) x.size();
        if (len < 16)
            return;

        Fft fft;
        fft.init (N);

        std::vector<float> window ((size_t) N);
        for (int i = 0; i < N; ++i)
            window[(size_t) i] = 0.5f - 0.5f * (float) std::cos (2.0 * kPi * i / N);

        const int pad = N;
        const int total = len + 2 * pad;
        std::vector<float> in ((size_t) total, 0.0f), out ((size_t) total, 0.0f);
        std::copy (x.begin(), x.end(), in.begin() + pad);

        std::vector<float> re ((size_t) N), im ((size_t) N);
        std::vector<double> lastPh ((size_t) half + 1, 0.0), sumPh ((size_t) half + 1, 0.0);
        std::vector<double> mag ((size_t) half + 1), trueBin ((size_t) half + 1), env ((size_t) half + 1), flat ((size_t) half + 1);
        std::vector<double> synFlat ((size_t) half + 1), synBin ((size_t) half + 1), prefix ((size_t) half + 2);

        const double expct = 2.0 * kPi * hop / N;
        const int envW = 6;

        for (int pos = 0; pos + N <= total; pos += hop)
        {
            for (int i = 0; i < N; ++i)
            {
                re[(size_t) i] = in[(size_t) (pos + i)] * window[(size_t) i];
                im[(size_t) i] = 0.0f;
            }

            fft.transform (re.data(), im.data(), false);

            for (int k = 0; k <= half; ++k)
            {
                const double r = re[(size_t) k], m = im[(size_t) k];
                mag[(size_t) k] = std::sqrt (r * r + m * m);
                const double ph = std::atan2 (m, r);
                double d = ph - lastPh[(size_t) k];
                lastPh[(size_t) k] = ph;
                d -= (double) k * expct;
                d = std::remainder (d, 2.0 * kPi);
                trueBin[(size_t) k] = (double) k + d * osamp / (2.0 * kPi);
            }

            // Envolvente espectral (media movil) y parte "plana"
            prefix[0] = 0.0;
            for (int k = 0; k <= half; ++k)
                prefix[(size_t) k + 1] = prefix[(size_t) k] + mag[(size_t) k];

            for (int k = 0; k <= half; ++k)
            {
                const int a = juce::jmax (0, k - envW), b = juce::jmin (half, k + envW);
                env[(size_t) k] = (prefix[(size_t) b + 1] - prefix[(size_t) a]) / (double) (b - a + 1);
                flat[(size_t) k] = mag[(size_t) k] / (env[(size_t) k] + 1.0e-9);
            }

            std::fill (synFlat.begin(), synFlat.end(), 0.0);
            for (int k = 0; k <= half; ++k) synBin[(size_t) k] = (double) k;

            for (int k = 0; k <= half; ++k)
            {
                const int idx = (int) std::floor ((double) k * pitchRatio + 0.5);
                if (idx >= 0 && idx <= half)
                {
                    synFlat[(size_t) idx] += flat[(size_t) k];
                    synBin[(size_t) idx] = trueBin[(size_t) k] * pitchRatio;
                }
            }

            for (int j = 0; j <= half; ++j)
            {
                // envolvente desplazada por el formante
                const double src = (double) j / formRatio;
                double e = 0.0;
                if (src <= (double) half)
                {
                    const int i0 = (int) std::floor (src);
                    const int i1 = juce::jmin (half, i0 + 1);
                    const double fr = src - (double) i0;
                    e = env[(size_t) i0] * (1.0 - fr) + env[(size_t) i1] * fr;
                }

                const double m = synFlat[(size_t) j] * e;
                const double dev = synBin[(size_t) j] - (double) j;
                sumPh[(size_t) j] += 2.0 * kPi * dev / osamp + (double) j * expct;
                sumPh[(size_t) j] = std::remainder (sumPh[(size_t) j], 2.0 * kPi);

                re[(size_t) j] = (float) (m * std::cos (sumPh[(size_t) j]));
                im[(size_t) j] = (float) (m * std::sin (sumPh[(size_t) j]));
            }

            for (int j = 1; j < half; ++j)
            {
                re[(size_t) (N - j)] = re[(size_t) j];
                im[(size_t) (N - j)] = -im[(size_t) j];
            }
            im[0] = 0.0f;
            im[(size_t) half] = 0.0f;

            fft.transform (re.data(), im.data(), true);

            for (int i = 0; i < N; ++i)
                out[(size_t) (pos + i)] += re[(size_t) i] * window[(size_t) i];
        }

        double eIn = 0.0, eOut = 0.0;
        for (int i = 0; i < len; ++i)
        {
            eIn  += (double) x[(size_t) i] * x[(size_t) i];
            const double o = out[(size_t) (pad + i)];
            eOut += o * o;
        }

        const float gain = eOut > 1.0e-12 ? (float) std::sqrt (eIn / eOut) : 1.0f;
        for (int i = 0; i < len; ++i)
            x[(size_t) i] = out[(size_t) (pad + i)] * gain;
    }

    // Estereo: se procesa en medio/lados. Procesar L y R por separado desfasaba los canales
    // (sonido "faseado", demasiado ancho y que se cancelaba en mono).
    inline void pitchFormantShift (juce::AudioBuffer<float>& b, double pitchSemis, double formantSemis, bool preserveFormants)
    {
        const int n = b.getNumSamples();
        if (b.getNumChannels() < 2)
        {
            std::vector<float> v (b.getReadPointer (0), b.getReadPointer (0) + n);
            pitchFormantShift (v, pitchSemis, formantSemis, preserveFormants);
            std::copy (v.begin(), v.end(), b.getWritePointer (0));
            return;
        }

        float* L = b.getWritePointer (0);
        float* R = b.getWritePointer (1);
        std::vector<float> mid ((size_t) n), side ((size_t) n);
        double eM = 0.0, eS = 0.0;
        for (int i = 0; i < n; ++i)
        {
            mid[(size_t) i]  = 0.5f * (L[i] + R[i]);
            side[(size_t) i] = 0.5f * (L[i] - R[i]);
            eM += (double) mid[(size_t) i] * mid[(size_t) i];
            eS += (double) side[(size_t) i] * side[(size_t) i];
        }

        pitchFormantShift (mid, pitchSemis, formantSemis, preserveFormants);
        const bool hasSide = eS > eM * 0.003;
        if (hasSide)
            pitchFormantShift (side, pitchSemis, formantSemis, preserveFormants);

        for (int i = 0; i < n; ++i)
        {
            const float sd = hasSide ? side[(size_t) i] : 0.0f;
            L[i] = mid[(size_t) i] + sd;
            R[i] = mid[(size_t) i] - sd;
        }
    }

    #include "FxQuality.h"

    // Armonias: voces extra a intervalos fijos
    inline void harmonize (juce::AudioBuffer<float>& b, int type, double pitchSemis, double formantSemis,
                           float mix, double sr, bool preserveFormants)
    {
        static const std::vector<std::vector<double>> sets = {
            {},                       // Off
            { 12.0 },                 // Octave up
            { -12.0 },                // Octave down
            { 12.0, -12.0 },          // Octaves
            { 7.0 },                  // Fifth
            { 3.0 },                  // Minor third
            { 4.0 },                  // Major third
            { -12.0, 7.0, 12.0 }      // Power stack
        };

        const int n = b.getNumSamples();
        const auto& voices = sets[(size_t) juce::jlimit (0, (int) sets.size() - 1, type)];

        juce::AudioBuffer<float> original;
        original.makeCopyOf (b);

        pitchFormantShift (b, pitchSemis, formantSemis, preserveFormants);   // voz principal

        if (voices.empty() || mix <= 0.001f)
            return;

        // curva de raiz: con MIX bajo la armonia ya se oye; en 1.0 queda al nivel de la voz
        const float voiceGain = 1.25f * std::sqrt (juce::jlimit (0.0f, 1.0f, mix)) / std::pow ((float) voices.size(), 0.45f);

        // Bus de voces: se engrosa con un chorus suave y se reparte en el estereo
        juce::AudioBuffer<float> bus (2, n);
        bus.clear();

        for (size_t v = 0; v < voices.size(); ++v)
        {
            juce::AudioBuffer<float> vb;
            vb.makeCopyOf (original);
            pitchFormantShift (vb, pitchSemis + voices[v], formantSemis + (voices[v] > 0 ? 0.6 : -0.6), preserveFormants);

            const int delay = (int) ((0.007 + 0.005 * (double) v) * sr);
            const float panL = (v % 2 == 0) ? 1.0f : 0.45f;
            const float panR = (v % 2 == 0) ? 0.45f : 1.0f;

            for (int ch = 0; ch < 2; ++ch)
            {
                float* dst = bus.getWritePointer (ch);
                const float* src = vb.getReadPointer (juce::jmin (ch, vb.getNumChannels() - 1));
                const float g = ch == 0 ? panL : panR;

                for (int i = delay; i < n; ++i)
                    dst[i] += src[i - delay] * g;
            }
        }

        modulate (bus, 2, 0.35f, 0.5f, sr);

        for (int ch = 0; ch < 2 && ch < b.getNumChannels(); ++ch)
            b.addFrom (ch, 0, bus, ch, 0, n, voiceGain);
    }

    // -------------------------------------------------------------
    // Efectos de tiempo: 1 reverse, 2 tape stop, 3 tape start, 4 stutter, 5 stutter rise
    // -------------------------------------------------------------
    inline float readInterp (const float* d, int n, double pos)
    {
        if (pos <= 0.0) return d[0];
        if (pos >= (double) (n - 1)) return d[n - 1];
        const int i = (int) pos;
        const float fr = (float) (pos - (double) i);
        return d[i] * (1.0f - fr) + d[i + 1] * fr;
    }

    inline void tapeStop (juce::AudioBuffer<float>& b, float amount)
    {
        const int n = b.getNumSamples();
        const int stopLen = juce::jlimit (16, n, (int) ((double) n * (0.15 + 0.85 * (double) amount)));
        const int startStop = n - stopLen;

        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            std::vector<float> src (b.getReadPointer (ch), b.getReadPointer (ch) + n);
            float* d = b.getWritePointer (ch);
            double pos = 0.0;

            for (int i = 0; i < n; ++i)
            {
                float gain = 1.0f;
                double rate = 1.0;

                if (i >= startStop)
                {
                    const double u = (double) (i - startStop) / (double) stopLen;
                    rate = std::pow (juce::jmax (0.0, 1.0 - u), 1.6);
                    gain = (float) (1.0 - u * u * u);
                }

                d[i] = readInterp (src.data(), n, pos) * gain;
                pos += rate;
            }
        }
    }

    inline void stutter (juce::AudioBuffer<float>& b, double bpm, double sr, float amount, bool accelerate)
    {
        const int n = b.getNumSamples();
        const int regionLen = juce::jlimit (64, n, (int) ((double) n * (0.15 + 0.85 * (double) amount)));
        const int startReg = n - regionLen;
        const int minSlice = (int) (0.012 * sr);
        int slice = juce::jmax (minSlice, (int) (60.0 / bpm / 4.0 * sr));
        if (accelerate)
            slice = juce::jmax (minSlice, (int) (60.0 / bpm / 2.0 * sr));

        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            std::vector<float> src (b.getReadPointer (ch), b.getReadPointer (ch) + n);
            float* d = b.getWritePointer (ch);

            int out = startReg;
            int cur = slice;

            while (out < n)
            {
                const int len = juce::jmin (cur, n - out);
                const int fade = juce::jmax (1, juce::jmin (len / 4, (int) (0.003 * sr)));

                for (int i = 0; i < len; ++i)
                {
                    float g = 1.0f;
                    if (i < fade) g = (float) i / (float) fade;
                    if (i > len - fade) g = juce::jmin (g, (float) (len - i) / (float) fade);
                    d[out + i] = src[(size_t) juce::jmin (n - 1, startReg + i)] * g;
                }

                out += len;
                if (accelerate)
                    cur = juce::jmax (minSlice, (int) ((double) cur * 0.82));
            }
        }
    }

    // Reverse con AMOUNT: 1.0 invierte todo el sonido; valores menores invierten solo el final
    // (la ultima parte se oye al reves, con un cruce suave para que no haya clic)
    inline void reversePart (juce::AudioBuffer<float>& b, float amount, double sr)
    {
        const int n = b.getNumSamples();
        const int region = juce::jlimit (64, n, (int) ((double) n * (0.15 + 0.85 * (double) amount)));
        if (region >= n - 32) { b.reverse (0, n); return; }
        const int start = n - region;
        juce::AudioBuffer<float> orig; orig.makeCopyOf (b);
        b.reverse (start, region);
        const int xf = juce::jmin (region / 4, (int) (0.012 * sr));
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            float* d = b.getWritePointer (ch);
            const float* o = orig.getReadPointer (ch);
            for (int i = 0; i < xf; ++i)
            {
                const float g = (float) i / (float) juce::jmax (1, xf);
                d[start + i] = o[start + i] * (1.0f - g) + d[start + i] * g;
            }
        }
    }

    // Stutter para la subida: cada golpe repite su propio inicio (re-disparo), asi la subida
    // sigue creciendo mientras tartamudea. "accelerate" = los cortes se van haciendo mas cortos.
    inline void stutterRiser (juce::AudioBuffer<float>& b, double bpm, double sr, float amount, bool accelerate)
    {
        const int n = b.getNumSamples();
        const int region = juce::jlimit (64, n, (int) ((double) n * (0.15 + 0.85 * (double) amount)));
        const int start = n - region;
        const int minSlice = (int) (0.025 * sr);
        juce::AudioBuffer<float> src; src.makeCopyOf (b);
        const double sixteenth = 60.0 / bpm / 4.0 * sr;

        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            const float* s = src.getReadPointer (ch);
            float* d = b.getWritePointer (ch);
            int pos = start;
            int k = 0;
            while (pos < n)
            {
                double sl = accelerate ? sixteenth * 2.0 * std::pow (0.5, 2.0 * (double) (pos - start) / (double) juce::jmax (1, region)) : sixteenth;
                const int slice = juce::jmax (minSlice, (int) sl);
                const int len = juce::jmin (slice, n - pos);
                // cada corte = 2 golpes que re-disparan el inicio del corte, con un hueco entre
                // golpes (en una reverb lisa, sin hueco no se oiria el tartamudeo)
                const int grain = juce::jmax (minSlice / 2, slice / 2);
                const int on = juce::jmax (8, (int) ((double) grain * (0.72 - 0.25 * (double) amount)));
                const int fade = juce::jmax (1, juce::jmin (on / 4, (int) (0.003 * sr)));
                for (int i = 0; i < len; ++i)
                {
                    const int gi = i % grain;
                    float g = 0.0f;
                    if (gi < on)
                    {
                        g = 1.0f;
                        if (gi < fade) g = (float) gi / (float) fade;
                        if (gi > on - fade) g = juce::jmin (g, (float) (on - gi) / (float) fade);
                    }
                    d[pos + i] = s[pos + gi] * g;
                }
                pos += len;
                ++k;
            }
        }
    }

    inline void timeFx (juce::AudioBuffer<float>& b, int type, float amount, double bpm, double sr)
    {
        if (type <= 0 || b.getNumSamples() < 64)
            return;

        switch (type)
        {
            case 1: reversePart (b, amount, sr); break;
            case 2: tapeStop (b, amount); break;
            case 3:
                b.reverse (0, b.getNumSamples());
                tapeStop (b, amount);
                b.reverse (0, b.getNumSamples());
                break;
            case 4: stutter (b, bpm, sr, amount, false); break;
            case 5: stutter (b, bpm, sr, amount, true); break;
            default: break;
        }
    }
}

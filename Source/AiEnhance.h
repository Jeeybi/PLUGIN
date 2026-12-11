#pragma once
// "AI Enhance": limpieza de ruido con red neuronal (RNNoise, BSD) + pulido inteligente del resultado.
// Solo se ejecuta cuando el usuario activa el boton AI dentro del plugin.

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <cmath>
#include <algorithm>

extern "C"
{
#include "rnnoise/rnnoise.h"
}

namespace aiEnhance
{
    constexpr double kPi = 3.14159265358979323846;

    // ---------------------------------------------------------------
    // Remuestreo de calidad (sinc con ventana Blackman, 16 cruces por cero)
    // ---------------------------------------------------------------
    inline std::vector<float> resample (const std::vector<float>& x, double srcRate, double dstRate)
    {
        if (std::abs (srcRate - dstRate) < 0.5 || x.empty())
            return x;

        const double ratio = dstRate / srcRate;
        const int outLen = (int) std::floor ((double) x.size() * ratio);
        std::vector<float> y ((size_t) juce::jmax (0, outLen), 0.0f);
        const double cut = juce::jmin (1.0, ratio) * 0.97;
        const int half = 16;
        const int n = (int) x.size();

        for (int j = 0; j < outLen; ++j)
        {
            const double t = (double) j / ratio;
            const int i0 = (int) std::floor (t);
            const double frac = t - (double) i0;
            double acc = 0.0;

            for (int k = -half + 1; k <= half; ++k)
            {
                const int idx = i0 + k;
                if (idx < 0 || idx >= n) continue;
                const double d = ((double) k - frac);
                const double arg = d * cut;
                const double sinc = std::abs (arg) < 1.0e-9 ? 1.0 : std::sin (kPi * arg) / (kPi * arg);
                const double u = (d + (double) half) / (2.0 * (double) half);
                const double w = 0.42 - 0.5 * std::cos (2.0 * kPi * u) + 0.08 * std::cos (4.0 * kPi * u);
                acc += (double) x[(size_t) idx] * sinc * w * cut;
            }
            y[(size_t) j] = (float) acc;
        }
        return y;
    }

    struct BiquadHP
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void set (double sr, double fc, bool high, double q = 0.7071)
        {
            const double w = 2.0 * kPi * fc / sr, c = std::cos (w), s = std::sin (w), al = s / (2.0 * q);
            const double a0 = 1.0 + al;
            if (high) { b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = (1 + c) / 2 / a0; }
            else      { b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0;  b2 = (1 - c) / 2 / a0; }
            a1 = -2.0 * c / a0; a2 = (1.0 - al) / a0; z1 = z2 = 0;
        }
        inline float run (float x)
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return (float) y;
        }
    };

    // ---------------------------------------------------------------
    // Limpieza de ruido (red neuronal recurrente RNNoise, 48 kHz)
    // amount: 0..1 (mezcla entre original y limpio)
    // ---------------------------------------------------------------
    inline std::vector<float> denoiseChannel (const std::vector<float>& in, double sr, float amount)
    {
        const int frame = 480;
        auto x48 = resample (in, sr, 48000.0);
        const int len48 = (int) x48.size();
        if (len48 < frame)
            return in;

        const int frames = (len48 + frame - 1) / frame + 2;      // +2: vaciar el retardo interno
        std::vector<float> src ((size_t) frames * frame, 0.0f), dst ((size_t) frames * frame, 0.0f);
        for (int i = 0; i < len48; ++i)
            src[(size_t) i] = x48[(size_t) i] * 32768.0f;

        DenoiseState* st = rnnoise_create (nullptr);
        for (int f = 0; f < frames; ++f)
            rnnoise_process_frame (st, dst.data() + (size_t) f * frame, src.data() + (size_t) f * frame);
        rnnoise_destroy (st);

        // RNNoise entrega el audio con un retardo de una trama (10 ms)
        std::vector<float> clean ((size_t) len48, 0.0f);
        for (int i = 0; i < len48; ++i)
        {
            const int k = i + frame;
            clean[(size_t) i] = k < (int) dst.size() ? dst[(size_t) k] / 32768.0f : 0.0f;
        }

        auto back = resample (clean, 48000.0, sr);
        back.resize (in.size(), 0.0f);

        // Aire natural: la red suele dejar los agudos (> 7 kHz) "apagados o fantasmales".
        // Por encima del cruce usamos el sonido ORIGINAL, atenuado solo cuando la red
        // detecta que ahi hay ruido (ganancia suavizada en el tiempo, sin "bombeo").
        std::vector<float> outv (in.size());
        const double fc = juce::jmin (7000.0, 0.40 * sr);
        BiquadHP lpO1, lpO2, lpC1, lpC2, bpO, bpC, bpO2, bpC2;
        lpO1.set (sr, fc, false); lpO2.set (sr, fc, false);
        lpC1.set (sr, fc, false); lpC2.set (sr, fc, false);
        bpO.set (sr, fc, true);  bpO2.set (sr, fc, true);     // banda alta del original
        bpC.set (sr, fc, true);  bpC2.set (sr, fc, true);     // banda alta de la limpia
        const float aS = (float) std::exp (-1.0 / (0.004 * sr)), rS = (float) std::exp (-1.0 / (0.060 * sr));
        float eO = 1.0e-9f, eC = 1.0e-9f, gS = 1.0f;
        for (size_t i = 0; i < in.size(); ++i)
        {
            const float lowC = lpC2.run (lpC1.run (back[i]));
            const float hiO  = bpO2.run (bpO.run (in[i]));
            const float hiC  = bpC2.run (bpC.run (back[i]));
            const float aO = std::abs (hiO), aC = std::abs (hiC);
            eO = aO > eO ? aS * eO + (1.0f - aS) * aO : rS * eO + (1.0f - rS) * aO;
            eC = aC > eC ? aS * eC + (1.0f - aS) * aC : rS * eC + (1.0f - rS) * aC;
            const float gT = juce::jlimit (0.15f, 1.0f, eC / (eO + 1.0e-9f) * 1.5f);
            gS = gT < gS ? aS * gS + (1.0f - aS) * gT : rS * gS + (1.0f - rS) * gT;
            outv[i] = lowC + hiO * gS;
        }
        (void) lpO1; (void) lpO2;

        // Mezcla con el original: deja un poco de "suelo de ruido" natural en vez de silencio digital
        std::vector<float> out (in.size());
        for (size_t i = 0; i < in.size(); ++i)
            out[i] = amount * outv[i] + (1.0f - amount) * in[i];
        return out;
    }

    inline void denoise (juce::AudioBuffer<float>& b, double sr, float amount = 0.80f)
    {
        const int n = b.getNumSamples();
        if (n < 960)
            return;

        bool dualMono = b.getNumChannels() < 2;
        if (! dualMono)
        {
            float diff = 0.0f;
            for (int i = 0; i < n; ++i)
                diff = juce::jmax (diff, std::abs (b.getSample (0, i) - b.getSample (1, i)));
            dualMono = diff < 1.0e-5f;
        }

        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            if (dualMono && ch > 0)
            {
                b.copyFrom (ch, 0, b, 0, 0, n);
                continue;
            }
            std::vector<float> v (b.getReadPointer (ch), b.getReadPointer (ch) + n);
            auto c = denoiseChannel (v, sr, amount);
            std::copy (c.begin(), c.end(), b.getWritePointer (ch));
        }
    }

    // ---------------------------------------------------------------
    // Pulido inteligente del resultado (adaptativo): balance tonal, control de
    // asperezas/sibilancia, y volumen con limitador de picos.
    // ---------------------------------------------------------------
    // Ecualizacion automatica hacia una curva tonal equilibrada (suave: maximo +-3 dB)
    inline void autoBalance (juce::AudioBuffer<float>& b, double sr, float strength)
    {
        const int N = 4096, hop = N / 4, half = N / 2;
        const int n = b.getNumSamples();
        if (n < N * 2) return;

        // FFT sencilla (radix-2) local
        auto fft = [] (std::vector<double>& re, std::vector<double>& im, bool inv)
        {
            const int sz = (int) re.size();
            for (int i = 1, j = 0; i < sz; ++i)
            {
                int bit = sz >> 1;
                for (; j & bit; bit >>= 1) j ^= bit;
                j ^= bit;
                if (i < j) { std::swap (re[(size_t) i], re[(size_t) j]); std::swap (im[(size_t) i], im[(size_t) j]); }
            }
            for (int len = 2; len <= sz; len <<= 1)
            {
                const double ang = 2.0 * kPi / len * (inv ? 1 : -1);
                const double wr = std::cos (ang), wi = std::sin (ang);
                for (int i = 0; i < sz; i += len)
                {
                    double cr = 1, ci = 0;
                    for (int k = 0; k < len / 2; ++k)
                    {
                        const int a = i + k, c = i + k + len / 2;
                        const double tr = re[(size_t) c] * cr - im[(size_t) c] * ci;
                        const double ti = re[(size_t) c] * ci + im[(size_t) c] * cr;
                        re[(size_t) c] = re[(size_t) a] - tr; im[(size_t) c] = im[(size_t) a] - ti;
                        re[(size_t) a] += tr; im[(size_t) a] += ti;
                        const double nr = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = nr;
                    }
                }
            }
            if (inv) for (int i = 0; i < sz; ++i) { re[(size_t) i] /= sz; im[(size_t) i] /= sz; }
        };

        std::vector<double> win ((size_t) N);
        for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5 - 0.5 * std::cos (2.0 * kPi * i / N);

        // 1) espectro medio (potencia) de ambos canales
        std::vector<double> avg ((size_t) half + 1, 0.0);
        std::vector<double> re ((size_t) N), im ((size_t) N);
        int count = 0;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            const float* d = b.getReadPointer (ch);
            for (int pos = 0; pos + N <= n; pos += hop)
            {
                double e = 0.0;
                for (int i = 0; i < N; ++i) { re[(size_t) i] = d[pos + i] * win[(size_t) i]; im[(size_t) i] = 0.0; e += re[(size_t) i] * re[(size_t) i]; }
                if (e < 1.0e-6) continue;                                      // ignorar silencio
                fft (re, im, false);
                for (int k = 0; k <= half; ++k) avg[(size_t) k] += re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k];
                ++count;
            }
        }
        if (count < 4) return;

        // 2) curva de correccion (dB) respecto a un objetivo -3 dB/octava, suavizada a 1/2 octava
        std::vector<double> db ((size_t) half + 1, 0.0), smooth ((size_t) half + 1, 0.0), corr ((size_t) half + 1, 0.0);
        for (int k = 1; k <= half; ++k) db[(size_t) k] = 10.0 * std::log10 (avg[(size_t) k] / count + 1.0e-12);
        for (int k = 1; k <= half; ++k)
        {
            const double f = k * sr / N;
            const int a = juce::jmax (1, (int) std::floor (k / 1.41)), c = juce::jmin (half, (int) std::ceil (k * 1.41));
            double s = 0.0; for (int j = a; j <= c; ++j) s += db[(size_t) j];
            smooth[(size_t) k] = s / (c - a + 1);
            (void) f;
        }
        // referencia: media de la zona 300 Hz - 4 kHz
        double refSum = 0.0; int refCount = 0;
        for (int k = 1; k <= half; ++k)
        {
            const double f = k * sr / N;
            if (f >= 300.0 && f <= 4000.0) { refSum += smooth[(size_t) k] - (-3.0 * std::log2 (f / 1000.0)); ++refCount; }
        }
        const double refOffset = refCount > 0 ? refSum / refCount : 0.0;
        for (int k = 1; k <= half; ++k)
        {
            const double f = k * sr / N;
            if (f < 90.0 || f > 15000.0) { corr[(size_t) k] = 0.0; continue; }
            const double target = refOffset + (-3.0 * std::log2 (f / 1000.0));
            double c = (target - smooth[(size_t) k]) * (double) strength;
            c = juce::jlimit (-2.0, 2.0, c);
            const double edge = juce::jmin (1.0, juce::jmin (std::log2 (f / 90.0), std::log2 (15000.0 / f)) / 1.0);   // entrada/salida suave
            corr[(size_t) k] = c * edge;
        }

        // 3) aplicar el filtro (STFT, 75 % de solape)
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            std::vector<float> in (b.getReadPointer (ch), b.getReadPointer (ch) + n);
            std::vector<double> out ((size_t) n + N, 0.0);

            for (int pos = -N + hop; pos < n; pos += hop)
            {
                for (int i = 0; i < N; ++i)
                {
                    const int idx = pos + i;
                    re[(size_t) i] = (idx >= 0 && idx < n) ? (double) in[(size_t) idx] * win[(size_t) i] : 0.0;
                    im[(size_t) i] = 0.0;
                }
                fft (re, im, false);
                for (int k = 0; k <= half; ++k)
                {
                    const double g = std::pow (10.0, corr[(size_t) k] / 20.0);
                    re[(size_t) k] *= g; im[(size_t) k] *= g;
                    if (k > 0 && k < half) { re[(size_t) (N - k)] = re[(size_t) k]; im[(size_t) (N - k)] = -im[(size_t) k]; }
                }
                im[0] = 0.0; im[(size_t) half] = 0.0;
                fft (re, im, true);
                for (int i = 0; i < N; ++i)
                {
                    const int idx = pos + i;
                    if (idx >= 0 && idx < n) out[(size_t) idx] += re[(size_t) i] * 0.5;   // Hann a 75 % suma 2
                }
            }
            float* d = b.getWritePointer (ch);
            for (int i = 0; i < n; ++i) d[i] = (float) out[(size_t) i];
        }
    }

    // Control dinamico de asperezas (4.5 - 9 kHz): baja solo lo que sobresale
    inline void deHarsh (juce::AudioBuffer<float>& b, double sr)
    {
        const int n = b.getNumSamples();
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            float* d = b.getWritePointer (ch);
            BiquadHP hp1, hp2, lp1, lp2;
            hp1.set (sr, 4500.0, true); hp2.set (sr, 4500.0, true);
            lp1.set (sr, juce::jmin (9000.0, 0.45 * sr), false); lp2.set (sr, juce::jmin (9000.0, 0.45 * sr), false);

            std::vector<float> band ((size_t) n);
            double sumSq = 0.0;
            for (int i = 0; i < n; ++i)
            {
                band[(size_t) i] = lp2.run (lp1.run (hp2.run (hp1.run (d[i]))));
                sumSq += (double) band[(size_t) i] * band[(size_t) i];
            }
            const float mean = (float) std::sqrt (sumSq / juce::jmax (1, n));
            if (mean < 1.0e-6f) continue;

            const float thr = mean * 2.6f;
            const float atk = (float) std::exp (-1.0 / (0.0008 * sr)), rel = (float) std::exp (-1.0 / (0.05 * sr));
            float env = 0.0f;
            for (int i = 0; i < n; ++i)
            {
                const float a = std::abs (band[(size_t) i]);
                env = a > env ? atk * env + (1.0f - atk) * a : rel * env + (1.0f - rel) * a;
                float g = 1.0f;
                if (env > thr) g = std::pow (thr / env, 0.5f);           // relacion 2:1
                d[i] -= band[(size_t) i] * (1.0f - g);
            }
        }
    }

    // Volumen + limitador de picos con anticipacion
    inline void loudnessAndLimit (juce::AudioBuffer<float>& b, double sr, float ceiling, float targetRms)
    {
        const int n = b.getNumSamples();
        double sq = 0.0; int cnt = 0;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            const float* d = b.getReadPointer (ch);
            for (int i = 0; i < n; ++i)
                if (std::abs (d[i]) > 0.001f) { sq += (double) d[i] * d[i]; ++cnt; }       // solo donde hay sonido
        }
        if (cnt < 100) return;
        const float rmsNow = (float) std::sqrt (sq / cnt);
        const float gain = juce::jlimit (0.85f, 1.6f, targetRms / rmsNow);
        b.applyGain (gain);

        // saturacion de pegamento muy suave (solo los picos)
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            float* d = b.getWritePointer (ch);
            for (int i = 0; i < n; ++i)
            {
                const float x = d[i];
                const float a = std::abs (x);
                if (a > 0.6f) d[i] = (x < 0 ? -1.0f : 1.0f) * (0.6f + (ceiling * 1.05f - 0.6f) * std::tanh ((a - 0.6f) / (ceiling * 1.05f - 0.6f)));
            }
        }

        // limitador con anticipacion de 2 ms
        const int look = juce::jmax (1, (int) (0.002 * sr));
        const float rel = (float) std::exp (-1.0 / (0.08 * sr));
        std::vector<float> need ((size_t) n, 1.0f);
        for (int i = 0; i < n; ++i)
        {
            float pk = 0.0f;
            for (int ch = 0; ch < b.getNumChannels(); ++ch) pk = juce::jmax (pk, std::abs (b.getSample (ch, i)));
            need[(size_t) i] = pk > ceiling ? ceiling / pk : 1.0f;
        }
        // minimo en ventana hacia adelante, luego suavizado (ataque inmediato, relajacion lenta)
        std::vector<float> g ((size_t) n, 1.0f);
        {
            std::vector<float> fwd ((size_t) n, 1.0f);
            for (int i = 0; i < n; ++i)
            {
                float m = 1.0f;
                for (int j = i; j < juce::jmin (n, i + look + 1); ++j) m = juce::jmin (m, need[(size_t) j]);
                fwd[(size_t) i] = m;
            }
            float cur = 1.0f;
            for (int i = 0; i < n; ++i)
            {
                cur = fwd[(size_t) i] < cur ? fwd[(size_t) i] : rel * cur + (1.0f - rel) * fwd[(size_t) i];
                g[(size_t) i] = juce::jmin (cur, need[(size_t) i]);
            }
        }
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            float* d = b.getWritePointer (ch);
            for (int i = 0; i < n; ++i) d[i] *= g[(size_t) i];
        }
    }

    inline void polish (juce::AudioBuffer<float>& b, double sr, bool vocal, bool balance = true)
    {
        // 1) Quitar subsonicos
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            BiquadHP hp; hp.set (sr, 28.0, true);
            float* d = b.getWritePointer (ch);
            for (int i = 0; i < b.getNumSamples(); ++i) d[i] = hp.run (d[i]);
        }

        if (balance)                // no se "corrige" un color que tu elegiste (radio, barrido, distorsion)
            autoBalance (b, sr, vocal ? 0.35f : 0.28f);
        deHarsh (b, sr);
        loudnessAndLimit (b, sr, 0.891f, 0.14f);
    }

    // ===============================================================
    // IA para los EFECTOS (lo que se oye de verdad al activar AI ENHANCE)
    // ===============================================================

    // Nivel de "suelo" (ruido/respiraciones) y de voz: percentiles de la energia en 20 ms
    inline void levelStats (const juce::AudioBuffer<float>& b, int start, int len, double sr, float& floorDb, float& voiceDb)
    {
        floorDb = -120.0f; voiceDb = -120.0f;
        const int hop = juce::jmax (1, (int) (0.02 * sr));
        std::vector<float> e;
        for (int p = start; p + hop <= start + len; p += hop)
        {
            double acc = 0.0;
            for (int ch = 0; ch < b.getNumChannels(); ++ch)
            {
                const float* d = b.getReadPointer (ch) + p;
                for (int i = 0; i < hop; ++i) acc += (double) d[i] * d[i];
            }
            e.push_back ((float) (10.0 * std::log10 (acc / (double) (hop * b.getNumChannels()) + 1.0e-14)));
        }
        if (e.size() < 4) return;
        std::sort (e.begin(), e.end());
        floorDb = e[e.size() / 10];
        voiceDb = e[(e.size() * 9) / 10];
    }

    // Cuanto "siseo" hay en las partes mas bajas del sonido: proporcion de cruces por cero en el
    // 5 % de fragmentos mas silenciosos. Un fondo de ruido (hiss) da valores altos (>0.3); la cola
    // de una voz limpia, bajos (<0.15). Sirve para no pasar la red neuronal por una voz limpia.
    inline float quietHiss (const juce::AudioBuffer<float>& b, int start, int len, double sr)
    {
        const int hop = juce::jmax (8, (int) (0.02 * sr));
        std::vector<std::pair<float, float>> fr;   // energia, cruces por cero
        const int nch = b.getNumChannels();
        for (int p = start; p + hop <= start + len; p += hop)
        {
            double acc = 0.0; int zc = 0; float prev = 0.0f;
            for (int i = 0; i < hop; ++i)
            {
                float m = 0.0f;
                for (int ch = 0; ch < nch; ++ch) m += b.getSample (ch, p + i);
                m /= (float) nch;
                acc += (double) m * m;
                if (i > 0 && ((m >= 0.0f) != (prev >= 0.0f))) ++zc;
                prev = m;
            }
            if (acc < 1.0e-12 * hop) continue;           // silencio digital: no cuenta
            fr.push_back ({ (float) acc, (float) zc / (float) hop });
        }
        if (fr.size() < 10) return 0.0f;
        std::sort (fr.begin(), fr.end());
        const size_t q = juce::jmax ((size_t) 3, fr.size() / 20);
        double z = 0.0;
        for (size_t i = 0; i < q; ++i) z += fr[i].second;
        return (float) (z / (double) q);
    }

    // De-esser para lo que ENTRA a la reverb: las "s", "ch" y respiraciones agudas son lo que
    // convierte una reverb en siseo. Devuelve la reduccion media en las partes sibilantes (dB).
    inline float deEssSend (juce::AudioBuffer<float>& b, double sr)
    {
        const int n = b.getNumSamples();
        double redSum = 0.0; int redCnt = 0;
        const float atk = (float) std::exp (-1.0 / (0.002 * sr)), rel = (float) std::exp (-1.0 / (0.06 * sr));
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            float* d = b.getWritePointer (ch);
            BiquadHP h1, h2; h1.set (sr, 5000.0, true); h2.set (sr, 5000.0, true);
            float envH = 0.0f, envF = 0.0f, gs = 1.0f;
            for (int i = 0; i < n; ++i)
            {
                const float hi = h2.run (h1.run (d[i]));
                const float ah = std::abs (hi), af = std::abs (d[i]);
                envH = ah > envH ? atk * envH + (1.0f - atk) * ah : rel * envH + (1.0f - rel) * ah;
                envF = af > envF ? atk * envF + (1.0f - atk) * af : rel * envF + (1.0f - rel) * af;
                // cuanto domina la banda alta sobre el sonido completo
                const float ratioDb = 20.0f * std::log10 ((envH + 1.0e-9f) / (envF + 1.0e-9f));
                const float redDb = juce::jlimit (0.0f, 14.0f, (ratioDb + 9.0f) * 2.2f);
                const float g = juce::Decibels::decibelsToGain (-redDb);
                gs = g < gs ? g : gs + (g - gs) * 0.002f;
                d[i] -= hi * (1.0f - gs);
                if (redDb > 1.0f && ch == 0) { redSum += redDb; ++redCnt; }
            }
        }
        return redCnt > 0 ? (float) (redSum / redCnt) : 0.0f;
    }

    // Puerta suave para lo que entra a la reverb: respiraciones, ruido de cuarto y colas
    // de la toma no se "agrandan" con la reverb. Devuelve cuantos dB se bajo el suelo.
    inline float gateSend (juce::AudioBuffer<float>& b, double sr)
    {
        const int n = b.getNumSamples();
        float floorDb, voiceDb;
        levelStats (b, 0, n, sr, floorDb, voiceDb);
        const float thrDb = juce::jmax (floorDb + 6.0f, voiceDb - 26.0f);
        if (voiceDb - floorDb < 10.0f) return 0.0f;           // sin rango suficiente: no se toca
        const float atk = (float) std::exp (-1.0 / (0.004 * sr)), rel = (float) std::exp (-1.0 / (0.12 * sr));
        float env = 0.0f, gs = 1.0f, minG = 1.0f;
        for (int i = 0; i < n; ++i)
        {
            float a = 0.0f;
            for (int ch = 0; ch < b.getNumChannels(); ++ch) a = juce::jmax (a, std::abs (b.getSample (ch, i)));
            env = a > env ? atk * env + (1.0f - atk) * a : rel * env + (1.0f - rel) * a;
            const float lv = juce::Decibels::gainToDecibels (env, -120.0f);
            const float under = juce::jmax (0.0f, thrDb - lv);
            const float g = juce::Decibels::decibelsToGain (-juce::jmin (24.0f, under * 1.5f));
            gs = g < gs ? gs + (g - gs) * 0.02f : gs + (g - gs) * 0.004f;
            minG = juce::jmin (minG, gs);
            for (int ch = 0; ch < b.getNumChannels(); ++ch) b.getWritePointer (ch)[i] *= gs;
        }
        return -juce::Decibels::gainToDecibels (minG, -40.0f);
    }

    // Limpieza de la reverb: sin barro (corte de graves) y sin aspereza
    inline void cleanWet (juce::AudioBuffer<float>& b, int len, double sr, bool vocal, bool tameHighs = true)
    {
        len = juce::jmin (len, b.getNumSamples());
        const double hz = vocal ? 190.0 : 90.0;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            BiquadHP h1, h2; h1.set (sr, hz, true); h2.set (sr, hz, true);
            float* d = b.getWritePointer (ch);
            for (int i = 0; i < len; ++i) d[i] = h2.run (h1.run (d[i]));
        }
        if (tameHighs)
        {
            juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), b.getNumChannels(), len);
            deHarsh (view, sr);
        }
    }

    // Ducking: la cola baja mientras suena la voz y florece en los huecos (mezcla "pro").
    // Devuelve la reduccion maxima aplicada (dB).
    inline float duckUnder (juce::AudioBuffer<float>& wet, const juce::AudioBuffer<float>& dry, int dryLen, double sr, float depthDb)
    {
        const int n = wet.getNumSamples();
        float floorDb, voiceDb;
        levelStats (dry, 0, juce::jmin (dryLen, dry.getNumSamples()), sr, floorDb, voiceDb);
        const float atk = (float) std::exp (-1.0 / (0.01 * sr)), rel = (float) std::exp (-1.0 / (0.28 * sr));
        float env = 0.0f, maxRed = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            float a = 0.0f;
            if (i < dryLen)
                for (int ch = 0; ch < dry.getNumChannels(); ++ch) a = juce::jmax (a, std::abs (dry.getSample (ch, i)));
            env = a > env ? atk * env + (1.0f - atk) * a : rel * env + (1.0f - rel) * a;
            const float lv = juce::Decibels::gainToDecibels (env, -120.0f);
            // 0 en el suelo, 1 a nivel de voz
            const float x = juce::jlimit (0.0f, 1.0f, (lv - (voiceDb - 24.0f)) / 20.0f);
            const float red = depthDb * x;
            maxRed = juce::jmax (maxRed, red);
            const float g = juce::Decibels::decibelsToGain (-red);
            for (int ch = 0; ch < wet.getNumChannels(); ++ch) wet.getWritePointer (ch)[i] *= g;
        }
        return maxRed;
    }
}

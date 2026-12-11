#pragma once
// ---------------------------------------------------------------------------------
// RIFT "AI Assist": cuando el boton AI esta activo, RIFT escucha el sonido que entra,
// entiende que quiere hacer el usuario (modo + efectos elegidos) y ajusta cada funcion
// para que el resultado salga mas suave y natural. Luego revisa lo que sale y corrige
// solo lo que haga falta (asperezas, imagen estereo, clics).
//
// Las decisiones son AJUSTES ACOTADOS alrededor de lo que eligio el usuario: sus
// perillas siguen mandando. Todo es analisis de senal (rapido, sin red, sin internet).
// ---------------------------------------------------------------------------------

#include <juce_audio_basics/juce_audio_basics.h>
#include <map>
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>

namespace aiAssist
{
    // Una nota para mostrar al usuario: plantilla (en ingles, se traduce) + valor
    struct Note { std::string key; juce::String value; };

    struct Profile
    {
        bool valid = false;
        float voiced = 0.0f;         // 0..1 cuadros con tono claro (voz cantada / instrumento afinado)
        float f0 = 0.0f;             // tono medio (Hz)
        float centroid = 0.0f;       // brillo (Hz)
        float sibilance = -40.0f;    // 5-10 kHz respecto a 300-3 kHz (dB) en las partes fuertes
        float mud = -40.0f;          // 120-300 Hz respecto a 300-3 kHz (dB)
        float crestDb = 0.0f;
        float gapRatio = 0.0f;       // fraccion de silencios/huecos
        float onsetsPerSec = 0.0f;   // que tan "rapido" es (golpes / silabas por segundo)
        float attackMs = 20.0f;      // ataque del primer golpe / silaba
        float width = 0.0f;          // lados / centro
        float corr = 1.0f;           // correlacion L/R del sonido original
        bool percussive = false;
        float spikesPerSec = 0.0f;   // saltos bruscos que YA trae el sonido (mezcla saturada, mp3...)
    };

    // ------------------------------------------------------------------
    // Filtros simples para el analisis
    // ------------------------------------------------------------------
    struct BQ
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void set (double sr, double fc, bool high)
        {
            const double w = 2.0 * juce::MathConstants<double>::pi * juce::jmin (fc, 0.45 * sr) / sr;
            const double c = std::cos (w), s = std::sin (w), al = s / (2.0 * 0.7071), a0 = 1.0 + al;
            if (high) { b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = (1 + c) / 2 / a0; }
            else      { b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0;  b2 = (1 - c) / 2 / a0; }
            a1 = -2.0 * c / a0; a2 = (1.0 - al) / a0; z1 = z2 = 0;
        }
        inline float run (float x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float) y; }
    };

    // energia por cuadro de una banda (hp -> lp)
    inline std::vector<float> bandFrames (const std::vector<float>& x, double sr, double lo, double hi, int hop)
    {
        BQ h1, h2, l1, l2;
        if (lo > 0) { h1.set (sr, lo, true); h2.set (sr, lo, true); }
        if (hi > 0) { l1.set (sr, hi, false); l2.set (sr, hi, false); }
        const int nf = (int) x.size() / hop;
        std::vector<float> e ((size_t) nf, 0.0f);
        for (int f = 0; f < nf; ++f)
        {
            double acc = 0.0;
            for (int i = 0; i < hop; ++i)
            {
                float v = x[(size_t) (f * hop + i)];
                if (lo > 0) v = h2.run (h1.run (v));
                if (hi > 0) v = l2.run (l1.run (v));
                acc += (double) v * v;
            }
            e[(size_t) f] = (float) (acc / hop);
        }
        return e;
    }

    inline float db (double v) { return (float) (10.0 * std::log10 (v + 1.0e-14)); }

    // ------------------------------------------------------------------
    // 1) Escuchar el sonido que entra
    // ------------------------------------------------------------------
    inline Profile analyze (const juce::AudioBuffer<float>& b, int start, int len, double sr)
    {
        Profile p;
        len = juce::jmin (len, (int) (8.0 * sr), b.getNumSamples() - start);
        if (len < (int) (0.08 * sr))
            return p;

        {
            int spikes = 0;
            for (int ch = 0; ch < juce::jmin (2, b.getNumChannels()); ++ch)
            {
                const float* d = b.getReadPointer (ch) + start;
                for (int i = 2; i < len - 1; ++i)
                {
                    const float jump = std::abs (d[i] - d[i - 1]);
                    if (jump > 0.25f && jump > 6.0f * (std::abs (d[i - 1] - d[i - 2]) + std::abs (d[i + 1] - d[i])))
                        ++spikes;
                }
            }
            p.spikesPerSec = (float) spikes / (float) (len / sr);
        }

        std::vector<float> mono ((size_t) len);
        double eM = 0.0, eS = 0.0;
        float peak = 0.0f;
        for (int i = 0; i < len; ++i)
        {
            const float l = b.getSample (0, start + i), r = b.getSample (juce::jmin (1, b.getNumChannels() - 1), start + i);
            mono[(size_t) i] = 0.5f * (l + r);
            eM += 0.25 * (double) (l + r) * (l + r);
            eS += 0.25 * (double) (l - r) * (l - r);
            peak = juce::jmax (peak, std::abs (mono[(size_t) i]));
        }
        p.width = (float) std::sqrt (eS / juce::jmax (1.0e-14, eM));
        {
            double lr = 0, ll = 0, rr = 0;
            for (int i = 0; i < len; ++i)
            {
                const float l = b.getSample (0, start + i), r = b.getSample (juce::jmin (1, b.getNumChannels() - 1), start + i);
                lr += (double) l * r; ll += (double) l * l; rr += (double) r * r;
            }
            p.corr = (float) (lr / std::sqrt (ll * rr + 1.0e-20));
        }

        const int hop = juce::jmax (64, (int) (0.01 * sr));                 // 10 ms
        auto full = bandFrames (mono, sr, 0, 0, hop);
        const int nf = (int) full.size();
        if (nf < 8)
            return p;

        std::vector<float> fullDb ((size_t) nf);
        for (int f = 0; f < nf; ++f) fullDb[(size_t) f] = db (full[(size_t) f]);
        auto sorted = fullDb; std::sort (sorted.begin(), sorted.end());
        const float voiceDb = sorted[(size_t) (nf * 9 / 10)];
        const float floorDb = sorted[(size_t) (nf / 10)];

        double rms = 0.0; for (auto v : mono) rms += (double) v * v; rms = std::sqrt (rms / len);
        p.crestDb = 20.0f * std::log10 (juce::jmax (1.0e-6f, peak) / (float) juce::jmax (1.0e-9, rms));

        int gaps = 0; for (auto v : fullDb) if (v < voiceDb - 25.0f) ++gaps;
        p.gapRatio = (float) gaps / (float) nf;

        // Golpes / silabas: subidas rapidas de energia
        int onsets = 0; int lastOn = -100;
        for (int f = 3; f < nf; ++f)
        {
            const float rise = fullDb[(size_t) f] - fullDb[(size_t) f - 3];
            if (rise > 7.0f && fullDb[(size_t) f] > voiceDb - 20.0f && f - lastOn > 6) { ++onsets; lastOn = f; }
        }
        p.onsetsPerSec = (float) onsets / (float) (len / sr);

        // Ataque del primer golpe: de -30 dB a -3 dB del maximo de los primeros 300 ms
        {
            const int w = juce::jmin (nf, 30);
            float mx = -200.0f; int mxAt = 0;
            for (int f = 0; f < w; ++f) if (fullDb[(size_t) f] > mx) { mx = fullDb[(size_t) f]; mxAt = f; }
            int a = 0; while (a < mxAt && fullDb[(size_t) a] < mx - 30.0f) ++a;
            int c = a; while (c < mxAt && fullDb[(size_t) c] < mx - 3.0f) ++c;
            p.attackMs = (float) (c - a) * 10.0f + 5.0f;
        }

        // Balance tonal en las partes fuertes
        auto bodyE = bandFrames (mono, sr, 300, 3000, hop);
        auto mudE  = bandFrames (mono, sr, 120, 300, hop);
        auto sibE  = bandFrames (mono, sr, 5000, 10000, hop);
        double sB = 0, sM = 0, sS = 0;
        for (int f = 0; f < nf; ++f)
            if (fullDb[(size_t) f] > voiceDb - 12.0f) { sB += bodyE[(size_t) f]; sM += mudE[(size_t) f]; sS += sibE[(size_t) f]; }
        p.mud = db (sM) - db (sB);
        p.sibilance = db (sS) - db (sB);

        // Brillo (centroide por octavas)
        {
            static const double centres[] = { 63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000 };
            double num = 0, den = 0;
            for (double c : centres)
            {
                if (c > 0.45 * sr) break;
                auto e = bandFrames (mono, sr, c / 1.41, c * 1.41, hop);
                double s = 0; for (int f = 0; f < nf; ++f) if (fullDb[(size_t) f] > voiceDb - 12.0f) s += e[(size_t) f];
                const double a = std::sqrt (s);
                num += a * c; den += a;
            }
            p.centroid = den > 0 ? (float) (num / den) : 0.0f;
        }

        // Tono: autocorrelacion en 11 kHz aprox. (cuadros de 46 ms)
        {
            const int dec = juce::jmax (1, (int) std::round (sr / 11025.0));
            const double srd = sr / dec;
            BQ aa; aa.set (sr, 0.4 * srd, false);
            std::vector<float> d; d.reserve ((size_t) (len / dec + 1));
            for (int i = 0; i < len; ++i) { const float v = aa.run (mono[(size_t) i]); if (i % dec == 0) d.push_back (v); }
            const int N = 512, H = 256;
            const int lagMin = (int) (srd / 900.0), lagMax = (int) (srd / 70.0);
            int frames = 0, voicedFrames = 0;
            std::vector<float> f0s;
            for (int s = 0; s + N + lagMax < (int) d.size(); s += H)
            {
                double e0 = 0; for (int i = 0; i < N; ++i) e0 += (double) d[(size_t) (s + i)] * d[(size_t) (s + i)];
                if (db (e0 / N) < voiceDb - 15.0f) continue;
                ++frames;
                double best = 0; int bestLag = 0;
                for (int lag = lagMin; lag <= lagMax; ++lag)
                {
                    double acc = 0, e1 = 0;
                    for (int i = 0; i < N; ++i)
                    {
                        const float x = d[(size_t) (s + i)], y = d[(size_t) (s + i + lag)];
                        acc += (double) x * y; e1 += (double) y * y;
                    }
                    const double r = acc / std::sqrt (e0 * e1 + 1.0e-20);
                    if (r > best) { best = r; bestLag = lag; }
                }
                if (best > 0.6 && bestLag > 0) { ++voicedFrames; f0s.push_back ((float) (srd / bestLag)); }
            }
            p.voiced = frames > 0 ? (float) voicedFrames / (float) frames : 0.0f;
            if (! f0s.empty()) { std::sort (f0s.begin(), f0s.end()); p.f0 = f0s[f0s.size() / 2]; }
        }

        p.percussive = p.attackMs < 15.0f && p.voiced < 0.35f && p.gapRatio > 0.25f;
        juce::ignoreUnused (floorDb);
        p.valid = true;
        return p;
    }

    // ------------------------------------------------------------------
    // 2) Entender que quiere hacer el usuario y ajustar cada funcion
    //    (P se modifica en sitio; las claves "_ai..." son solo internas)
    // ------------------------------------------------------------------
    inline void plan (std::map<std::string, float>& P, const Profile& s, double bpm, bool vocal,
                      std::vector<Note>& detected, std::vector<Note>& actions)
    {
        if (! s.valid)
            return;

        auto get = [&P] (const char* k) { auto it = P.find (k); return it != P.end() ? it->second : 0.0f; };
        auto on  = [&] (const char* k) { return get (k) > 0.5f; };
        const int mode = (int) get ("mode");

        // ---- Lo que escucho ----
        const bool busy    = s.onsetsPerSec > 3.5f;                 // rap / ritmo rapido
        const bool sung    = s.voiced > 0.55f && s.onsetsPerSec < 3.0f;
        const bool bright  = s.centroid > 2600.0f || s.sibilance > -14.0f;
        const bool dark    = s.centroid < 1100.0f && s.sibilance < -24.0f;
        const bool hardHit = s.attackMs < 15.0f;
        const bool softIn  = s.attackMs > 40.0f;
        const bool mono    = s.width < 0.12f;

        // ---- Lo que quieres hacer (se lee de tus ajustes) ----
        const int lengthIdx = (int) get ("length");
        const bool echoes   = on ("deln") && get ("deltype") > 0.5f;
        if (mode == 0)
        {
            if (lengthIdx <= 1)                           detected.push_back ({ "goal: quick swell", {} });
            else if (lengthIdx >= 3)                      detected.push_back ({ "goal: long build", {} });
            else                                          detected.push_back ({ "goal: build into the sound", {} });
            if (get ("tremolo") > 0.5f)                   detected.push_back ({ "pulsing", {} });
        }
        else if (mode == 1)
            detected.push_back ({ echoes ? "goal: echo throw" : "goal: reverb throw", {} });
        else
        {
            const int dt = (int) get ("disttype");
            const bool rough = on ("distn") && (dt >= 3 || (dt > 0 && get ("drive") > 0.6f));
            const int ft = on ("filtn") ? (int) get ("ftype") : 0;
            const bool sweep = ft >= 4;
            const bool radio = ft == 3 || (ft == 1 && get ("cutoff") < 4000.0f) || (ft == 2 && get ("cutoff") > 500.0f);
            const bool wide  = (on ("modn") && get ("modtype") > 0.5f && get ("modamt") > 0.5f) || (on ("spaceon") && get ("size") > 0.75f);
            if (sweep || rough || radio) P["_aiKeepTone"] = 1.0f;   // ese color es lo que buscas: no se corrige
            detected.push_back ({ sweep ? "goal: filter sweep" : rough ? "goal: gritty texture" : (radio ? "goal: radio / filtered" : (wide ? "goal: wide and dreamy" : "goal: colour the sound")), {} });
        }

        detected.push_back ({ s.percussive ? "percussive sound" : (vocal ? "voice" : "instrument"), {} });
        if (busy)      detected.push_back ({ "fast rhythm", {} });
        else if (sung) detected.push_back ({ "sustained notes", {} });
        if (bright)    detected.push_back ({ "bright", {} });
        else if (dark) detected.push_back ({ "warm", {} });
        detected.push_back ({ hardHit ? "hard attack" : (softIn ? "soft attack" : "medium attack"), {} });
        if (s.f0 > 0.0f && s.voiced > 0.3f) detected.push_back ({ "pitch ~%1 Hz", juce::String ((int) std::round (s.f0)) });
        detected.push_back ({ "%1 BPM", juce::String ((int) std::round (bpm)) });

        // ---- Comun: limpiar debajo de la nota mas grave (sin barro ni retumbe) ----
        if (vocal && s.f0 > 0.0f && s.voiced > 0.3f)
        {
            const float lc = juce::jlimit (60.0f, 150.0f, s.f0 * 0.6f);
            if (lc > get ("lowcut"))
            {
                P["lowcut"] = lc;
                actions.push_back ({ "effect clean below %1 Hz", juce::String ((int) std::round (lc)) });
            }
        }

        // ---- Riser ----
        if (mode == 0)
        {
            // envolvente aun mas pareja y sin saltos
            P["_aiRiseAmt"] = 0.93f;
            // como se une con el sonido: ataque suave = cruce largo; golpe = cruce corto
            float junction = softIn ? 170.0f : (hardHit ? 45.0f : 100.0f);
            if (lengthIdx <= 1) junction *= 0.8f;             // subida corta: union mas directa
            P["_aiJunctionMs"] = junction;
            actions.push_back ({ "riser blends into the sound over %1 ms", juce::String ((int) junction) });
            // nivel al llegar: en golpes queda un poco abajo para que el golpe pegue
            const float endDb = hardHit ? -2.5f : (softIn ? 0.8f : 0.0f);
            P["_aiEndDb"] = endDb;
            if (hardHit) actions.push_back ({ "riser leaves room for the hit", {} });
            // imagen: si el sonido es mono, la subida aterriza al centro como el
            P["_aiEndWidth"] = mono ? 0.65f : 0.4f;
            if (mono) actions.push_back ({ "riser lands centered like the sound", {} });
            // brillo
            // brillo: la subida conserva el brillo del sonido (continuidad). Solo si las "s" son
            // muy fuertes se suavizan los agudos; si el sonido es apagado, un poco de aire.
            if (s.sibilance > -8.0f) { P["_aiHf"] = -2.0f; actions.push_back ({ "softer highs in the riser", {} }); }
            else if (dark) { P["_aiHf"] = 2.0f; actions.push_back ({ "a bit more air in the riser", {} }); }
            // subida larga: la tension se guarda para el final (crece despacio y se abre al llegar)
            if (lengthIdx >= 3)
            {
                P["curve"] = juce::jlimit (0.0f, 0.85f, get ("curve") + 0.12f);
                actions.push_back ({ "tension saved for the end", {} });
            }
            // tamano segun el ritmo
            if (busy)
            {
                P["size"] = juce::jlimit (0.0f, 1.0f, get ("size") * 0.9f);
                actions.push_back ({ "tighter space for a fast rhythm", {} });
            }
            else if (sung && lengthIdx < 3)               // en subidas largas el espacio ya es grande
            {
                P["size"] = juce::jlimit (0.0f, 1.0f, get ("size") * 1.08f + 0.02f);
                actions.push_back ({ "longer bloom for sustained notes", {} });
            }
        }

        // ---- Throw ----
        if (mode == 1)
        {
            // pre-delay en tempo (1/64): la cola no tapa la palabra
            const float pd = juce::jlimit (10.0f, 45.0f, (float) (60000.0 / bpm / 16.0));
            P["_aiPredelayMs"] = pd;
            actions.push_back ({ "tail pre-delay %1 ms in tempo", juce::String ((int) std::round (pd)) });
            P["_aiDuckDb"] = busy ? 8.0f : 5.0f;
            if (busy)
            {
                P["size"] = juce::jlimit (0.0f, 1.0f, get ("size") * 0.9f);
                actions.push_back ({ "tighter space for a fast rhythm", {} });
            }
        }

        // ---- Efectos ----
        if (on ("distn") && get ("disttype") > 0.5f && bright)
        {
            P["disttone"] = juce::jlimit (0.2f, 1.0f, get ("disttone") - 0.15f);
            actions.push_back ({ "distortion tamed for a bright sound", {} });
        }
        if (on ("modn") && get ("modtype") > 0.5f && s.width > 0.45f)
        {
            P["modamt"] = get ("modamt") * 0.7f;
            actions.push_back ({ "less modulation: the sound is already wide", {} });
        }
        if (on ("deln") && get ("deltype") > 0.5f && busy)
        {
            P["delfb"]   = get ("delfb") * 0.8f;
            P["deltone"] = juce::jlimit (0.0f, 1.0f, get ("deltone") - 0.1f);
            actions.push_back ({ "cleaner echoes for a fast rhythm", {} });
        }
        if (on ("harmon") && get ("harm") > 0.5f && s.voiced < 0.3f)
        {
            P["harmmix"] = get ("harmmix") * 0.8f;
            actions.push_back ({ "softer harmony: few clear notes", {} });
        }
    }

    // ------------------------------------------------------------------
    // 3) Revisar lo que SALE y corregir solo lo necesario
    // ------------------------------------------------------------------
    // effectStart/effectLen: la parte que es EFECTO (en Riser, solo la subida: el original no se toca)
    inline void checkOutput (juce::AudioBuffer<float>& b, int len, double sr, const Profile& src, std::vector<Note>& actions,
                             int effectStart = 0, int effectLen = -1)
    {
        len = juce::jmin (len, b.getNumSamples());
        const int e0 = juce::jlimit (0, len, effectStart);
        const int e1 = effectLen < 0 ? len : juce::jlimit (e0, len, e0 + effectLen);
        if (len < 256 || b.getNumChannels() < 2)
            return;

        float* L = b.getWritePointer (0);
        float* R = b.getWritePointer (1);

        // a) Compatible en mono: si los canales se cancelan, se cierra un poco el estereo
        {
            double lr = 0, ll = 0, rr = 0;
            for (int i = e0; i < e1; ++i) { lr += (double) L[i] * R[i]; ll += (double) L[i] * L[i]; rr += (double) R[i] * R[i]; }
            const double corr = lr / std::sqrt (ll * rr + 1.0e-20);
            // solo si el EFECTO se cancela en mono mucho mas que el sonido original
            if (corr < 0.15 && corr < (double) src.corr - 0.25 && e1 - e0 > 256)
            {
                const float k = (float) juce::jlimit (0.45, 0.95, 0.45 + (corr + 0.3) * 1.0);
                for (int i = e0; i < e1; ++i)
                {
                    const float m = 0.5f * (L[i] + R[i]), sd = 0.5f * (L[i] - R[i]) * k;
                    L[i] = m + sd; R[i] = m - sd;
                }
                actions.push_back ({ "stereo made mono-safe", {} });
            }
        }

        // b) Asperezas: si la salida es mas aspera que el sonido que entro, se controla
        {
            const int n = e1 - e0;
            if (n < 1024) return;
            std::vector<float> mono ((size_t) n);
            for (int i = 0; i < n; ++i) mono[(size_t) i] = 0.5f * (L[e0 + i] + R[e0 + i]);
            const int hop = juce::jmax (64, (int) (0.01 * sr));
            auto body = bandFrames (mono, sr, 300, 3000, hop);
            auto harsh = bandFrames (mono, sr, 4500, 9000, hop);
            double sb = 0, sh = 0; for (size_t f = 0; f < body.size(); ++f) { sb += body[f]; sh += harsh[f]; }
            const float outHarsh = db (sh) - db (sb);
            const float srcHarsh = src.sibilance + 3.0f;          // referencia aproximada (5-10k vs 4.5-9k)
            if (outHarsh > srcHarsh + 3.0f)
            {
                const float over = outHarsh - srcHarsh;
                const float g = juce::Decibels::decibelsToGain (-juce::jmin (6.0f, over * 0.6f));
                for (int ch = 0; ch < 2; ++ch)
                {
                    float* d = b.getWritePointer (ch);
                    BQ h1, h2, l1, l2; h1.set (sr, 4500, true); h2.set (sr, 4500, true); l1.set (sr, 9000, false); l2.set (sr, 9000, false);
                    for (int i = e0; i < e1; ++i) { const float band = l2.run (l1.run (h2.run (h1.run (d[i])))); d[i] -= band * (1.0f - g); }
                }
                actions.push_back ({ "harshness -%1 dB", juce::String ((int) std::round (juce::jmin (6.0f, over * 0.6f))) });
            }
        }

        // c) Clics: solo en las uniones que crea el plugin (inicio y final del efecto, y la union
        //    con tu sonido). Lo que ya venia en tu audio (consonantes, mezcla saturada) no se toca.
        if (src.spikesPerSec < 0.5f)
        {
            int fixed = 0;
            const int w = juce::jmax (4, (int) (0.0007 * sr));
            const int win = (int) (0.05 * sr);
            const int seams[3][2] = { { e0, e0 + win }, { e1 - win, e1 + (e1 < len ? w + 3 : win) }, { len - win, len } };
            for (int ch = 0; ch < 2; ++ch)
            {
                float* d = b.getWritePointer (ch);
                for (const auto& sm : seams)
                for (int i = juce::jmax (2, sm[0]); i < juce::jmin (len, sm[1]) - w - 2; ++i)
                {
                    const float jump = std::abs (d[i] - d[i - 1]);
                    const float around = std::abs (d[i - 1] - d[i - 2]) + std::abs (d[i + 1] - d[i]);
                    if (jump > 0.25f && jump > 6.0f * around)
                    {
                        const float a = d[i - 1], z = d[i + w];
                        for (int k = 0; k < w; ++k) d[i + k] = a + (z - a) * (float) (k + 1) / (float) (w + 1);
                        ++fixed; i += w;
                    }
                }
            }
            if (fixed > 0) actions.push_back ({ "%1 clicks smoothed", juce::String (fixed) });
        }
    }
}

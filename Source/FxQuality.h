#pragma once
// Efectos de calidad: distorsion con sobremuestreo, flanger/chorus, filtro de espacio
// de estados (24 dB/oct con resonancia saturada) y delay de cinta.
// Se incluye desde FxEngine.h (dentro de namespace fx).

// -------------------------------------------------------------
// Sobremuestreo de fase cero (FIR sinc con ventana Blackman).
// -------------------------------------------------------------
struct Oversampler
{
    int os = 4;
    int taps = 129;
    int M = 64;
    std::vector<float> h;

    void init (int factor)
    {
        os = juce::jmax (1, factor);
        taps = 32 * os + 1;
        M = taps / 2;
        h.assign ((size_t) taps, 0.0f);
        const double fc = 0.47 / (double) os;                   // en ciclos por muestra del ritmo alto
        double sum = 0.0;
        for (int k = 0; k < taps; ++k)
        {
            const double t = (double) (k - M);
            const double s = t == 0.0 ? 2.0 * fc : std::sin (2.0 * kPi * fc * t) / (kPi * t);
            const double w = 0.42 - 0.5 * std::cos (2.0 * kPi * k / (taps - 1)) + 0.08 * std::cos (4.0 * kPi * k / (taps - 1));
            h[(size_t) k] = (float) (s * w);
            sum += s * w;
        }
        for (auto& v : h) v = (float) (v / sum);                // ganancia DC = 1
    }

    void up (const std::vector<float>& x, std::vector<float>& y) const
    {
        const int n = (int) x.size();
        const int N = n * os;
        y.assign ((size_t) N, 0.0f);
        for (int m = 0; m < n; ++m)
        {
            const float v = x[(size_t) m] * (float) os;
            if (v == 0.0f) continue;
            const int base = m * os - M;
            const int k0 = juce::jmax (0, -base);
            const int k1 = juce::jmin (taps, N - base);
            for (int k = k0; k < k1; ++k)
                y[(size_t) (base + k)] += v * h[(size_t) k];
        }
    }

    void down (const std::vector<float>& y, std::vector<float>& x) const
    {
        const int N = (int) y.size();
        const int n = N / os;
        x.assign ((size_t) n, 0.0f);
        for (int i = 0; i < n; ++i)
        {
            const int base = i * os - M;
            const int k0 = juce::jmax (0, -base);
            const int k1 = juce::jmin (taps, N - base);
            float s = 0.0f;
            for (int k = k0; k < k1; ++k)
                s += y[(size_t) (base + k)] * h[(size_t) k];
            x[(size_t) i] = s;
        }
    }
};

// Filtro de espacio de estados (topologia TPT / ZDF)
struct Svf
{
    float g = 0.1f, k = 1.0f, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;

    void set (double fc, double sr, float damping)
    {
        g = (float) std::tan (kPi * juce::jlimit (10.0, 0.47 * sr, fc) / sr);
        k = damping;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    // devuelve low, band, high
    inline void run (float x, float& lo, float& bp, float& hi, bool saturate)
    {
        const float v3 = x - ic2;
        float v1 = a1 * ic1 + a2 * v3;
        if (saturate) v1 = std::tanh (v1 * 0.9f) / 0.9f;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lo = v2; bp = v1; hi = x - k * v1 - v2;
    }
};

inline float dampingFromReso (float reso)
{
    return juce::jmap (std::pow (juce::jlimit (0.0f, 1.0f, reso), 0.7f), 1.414f, 0.07f);
}

// -------------------------------------------------------------
// Distorsion: 1 Soft (valvula calida), 2 Trap (grit duro), 3 Fold (plegador), 4 Crush
// Sobremuestreada x4 (sin aliasing "vidrioso"), con tono posterior y volumen compensado.
// -------------------------------------------------------------
inline void distort (juce::AudioBuffer<float>& b, int type, float drive, float tone, float mix, double sr)
{
    if (type <= 0)
        return;

    const int n = b.getNumSamples();
    juce::AudioBuffer<float> wet;
    wet.makeCopyOf (b);
    const float dryRms = rms (b);

    const float g = 1.0f + 45.0f * std::pow (drive, 1.6f);
    Oversampler osr;
    osr.init (type == 4 ? 1 : 4);

    for (int ch = 0; ch < wet.getNumChannels(); ++ch)
    {
        std::vector<float> x (wet.getReadPointer (ch), wet.getReadPointer (ch) + n), y;
        osr.up (x, y);

        const int N = (int) y.size();
        float hold = 0.0f;
        int holdCount = 0;
        const int down = 1 + (int) (22.0f * drive * drive);
        const float levels = std::pow (2.0f, juce::jmax (2.0f, 11.0f - 9.0f * drive));
        float dcIn = 0.0f, dcOut = 0.0f;

        for (int i = 0; i < N; ++i)
        {
            const float in = y[(size_t) i];
            float o;

            switch (type)
            {
                case 1:   // Soft: tanh asimetrica (armonicos pares e impares, calida)
                {
                    const float bias = 0.28f * std::sqrt (drive);
                    o = std::tanh (g * in + bias) - std::tanh (bias);
                    break;
                }
                case 2:   // Trap: recorte de potencia muy duro con "mordida"
                {
                    const float v = g * 1.3f * in;
                    const float a = std::abs (v);
                    o = v / std::pow (1.0f + std::pow (a, 5.0f), 0.2f);
                    break;
                }
                case 3:   // Fold: plegador de onda (triangular + senoidal)
                {
                    const float th = in * (0.9f + g * 0.55f);
                    const float tri = (2.0f / (float) kPi) * std::asin (juce::jlimit (-1.0f, 1.0f, std::sin (th)));
                    o = 0.65f * tri + 0.35f * std::sin (th * 1.5f);
                    break;
                }
                default:  // Crush: reduccion de bits + de muestreo
                    if (holdCount <= 0)
                    {
                        hold = std::round (juce::jlimit (-1.0f, 1.0f, in * (1.0f + 2.0f * drive)) * levels) / levels;
                        holdCount = down;
                    }
                    --holdCount;
                    o = hold;
                    break;
            }

            // bloqueo de continua (la asimetria genera DC)
            const float dc = o - dcIn + 0.995f * dcOut;
            dcIn = o; dcOut = dc;
            y[(size_t) i] = dc;
        }

        osr.down (y, x);

        // Tono: paso bajo de 2 polos + paso alto suave de limpieza
        {
            const double cutoff = 900.0 * std::pow (20.0, (double) tone);
            Svf lpf; lpf.set (juce::jmin (cutoff, 0.45 * sr), sr, 1.2f);
            Svf hpf; hpf.set (35.0, sr, 1.414f);
            for (int i = 0; i < n; ++i)
            {
                float lo, bp, hi, lo2, bp2, hi2;
                lpf.run (x[(size_t) i], lo, bp, hi, false);
                hpf.run (lo, lo2, bp2, hi2, false);
                x[(size_t) i] = hi2;
            }
        }

        std::copy (x.begin(), x.end(), wet.getWritePointer (ch));
    }

    matchRms (wet, dryRms);

    // Mezcla de igual potencia: con MIX bajo la distorsion ya se oye (sin bajar el volumen a la mitad)
    const float gw = std::sin (juce::jlimit (0.0f, 1.0f, mix) * juce::MathConstants<float>::halfPi);
    const float gd = std::cos (juce::jlimit (0.0f, 1.0f, mix) * juce::MathConstants<float>::halfPi);
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
    {
        float* dst = b.getWritePointer (ch);
        const float* w = wet.getReadPointer (ch);
        for (int i = 0; i < n; ++i)
            dst[i] = dst[i] * gd + w[i] * gw;
    }
}

// -------------------------------------------------------------
// Modulacion: 1 Flanger (a traves de cero), 2 Chorus (3 voces), 3 Robot, 4 Auto-pan
// -------------------------------------------------------------
struct FracDelay
{
    std::vector<float> buf;
    int w = 0;

    void init (int maxSamples) { buf.assign ((size_t) juce::jmax (8, maxSamples) + 4, 0.0f); w = 0; }
    inline void push (float x) { buf[(size_t) w] = x; if (++w >= (int) buf.size()) w = 0; }

    // retardo en muestras (>= 1), interpolacion cubica
    inline float read (double d) const
    {
        const int size = (int) buf.size();
        double rp = (double) w - d;
        while (rp < 0.0) rp += (double) size;
        const int i1 = (int) rp;
        const float f = (float) (rp - (double) i1);
        const float y0 = buf[(size_t) ((i1 - 1 + size) % size)];
        const float y1 = buf[(size_t) (i1 % size)];
        const float y2 = buf[(size_t) ((i1 + 1) % size)];
        const float y3 = buf[(size_t) ((i1 + 2) % size)];
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }
};

inline float triLfo (double phase)     // triangular -1..1
{
    const double p = phase - std::floor (phase);
    return (float) (p < 0.5 ? 4.0 * p - 1.0 : 3.0 - 4.0 * p);
}

inline void modulate (juce::AudioBuffer<float>& b, int type, float amount, float rateHz, double sr)
{
    if (type <= 0)
        return;

    const int n = b.getNumSamples();
    const int chans = juce::jmin (2, b.getNumChannels());
    const float dryRms = rms (b);

    if (type == 4)   // auto-pan
    {
        if (chans < 2) return;
        float* L = b.getWritePointer (0);
        float* R = b.getWritePointer (1);
        const float depth = juce::jmin (1.0f, std::sqrt (juce::jmax (0.0f, amount)) * 1.1f);
        for (int i = 0; i < n; ++i)
        {
            const double t = (double) i / sr;
            const float pan = 0.5f + 0.5f * (float) std::sin (2.0 * kPi * (double) rateHz * t);
            const float gl = std::cos (pan * (float) kPi * 0.5f) * 1.4142f;
            const float gr = std::sin (pan * (float) kPi * 0.5f) * 1.4142f;
            const float m = 0.5f * (L[i] + R[i]);
            L[i] = L[i] * (1.0f - depth) + m * gl * depth;
            R[i] = R[i] * (1.0f - depth) + m * gr * depth;
        }
        return;
    }

    if (type == 3)   // robot: modulacion en anillo + peine resonante
    {
        const float norm = juce::jlimit (0.0f, 1.0f, (rateHz - 0.05f) / 9.95f);
        const double f = 40.0 * std::pow (2.0, (double) norm * 4.2);        // 40 .. ~740 Hz
        const int combLen = juce::jmax (2, (int) std::round (sr / (f * 2.0)));
        const float a = juce::jmin (1.0f, amount * 1.25f);

        for (int ch = 0; ch < chans; ++ch)
        {
            float* d = b.getWritePointer (ch);
            std::vector<float> comb ((size_t) combLen, 0.0f);
            int cp = 0;
            for (int i = 0; i < n; ++i)
            {
                const float x = d[i];
                const float c = (float) std::sin (2.0 * kPi * f * (double) i / sr);
                const float ring = x * c * 1.5f;
                const float y = ring + 0.62f * comb[(size_t) cp];      // peine: timbre metalico
                comb[(size_t) cp] = y;
                if (++cp >= combLen) cp = 0;
                d[i] = x * (1.0f - a) + std::tanh (y * 0.9f) * a;
            }
        }

        juce::AudioBuffer<float> tmp; tmp.makeCopyOf (b);
        const float now = rms (tmp);
        if (now > 1.0e-9f && dryRms > 1.0e-9f) b.applyGain (dryRms / now);
        return;
    }

    const int maxDelay = (int) (0.06 * sr) + 16;

    for (int ch = 0; ch < chans; ++ch)
    {
        float* d = b.getWritePointer (ch);
        const double phaseOff = ch == 0 ? 0.0 : 0.27;

        if (type == 1)
        {
            // Flanger a traves de cero: el original tambien se retrasa, asi la rama modulada
            // cruza por "cero" y aparecen los barridos profundos y los picos metalicos.
            FracDelay line; line.init (maxDelay);
            FracDelay dryLine; dryLine.init (maxDelay);
            const double d0 = 0.0032 * sr;                                  // 3.2 ms de centro
            const float depth = 0.45f + 0.55f * amount;
            const float fb = 0.12f + 0.74f * amount;
            float fbLp = 0.0f;
            const float lpA = (float) (1.0 - std::exp (-2.0 * kPi * 9000.0 / sr));

            for (int i = 0; i < n; ++i)
            {
                const double t = (double) i / sr;
                const float lfo = (float) std::sin (2.0 * kPi * ((double) rateHz * t + phaseOff));
                const double dl = juce::jmax (1.0, d0 * (1.0 + (double) depth * (double) lfo));

                const float x = d[i];
                const float wetS = line.read (dl);
                fbLp += lpA * (wetS - fbLp);
                line.push (x + fb * fbLp);
                dryLine.push (x);
                const float dryS = dryLine.read (d0);

                d[i] = 0.72f * (dryS + wetS);
            }
        }
        else
        {
            // Chorus de 3 voces con LFO triangulares (sonido de ensemble clasico)
            FracDelay line; line.init (maxDelay);
            static const double centerMs[3] = { 9.5, 14.0, 19.5 };
            static const double lfoMul[3]   = { 0.93, 1.0, 1.21 };
            const double depthMs = 0.6 + 5.4 * (double) amount;
            const float wetAmt = 0.3f + 0.75f * amount;

            // paso alto del chorus (mantiene los graves del original limpios)
            float hpState = 0.0f, hpIn = 0.0f;
            const float hpc = (float) std::exp (-2.0 * kPi * 160.0 / sr);

            for (int i = 0; i < n; ++i)
            {
                const double t = (double) i / sr;
                const float x = d[i];
                line.push (x);
                float acc = 0.0f;
                for (int v = 0; v < 3; ++v)
                {
                    const double ph = (double) rateHz * 0.8 * lfoMul[v] * t + phaseOff + (double) v / 3.0;
                    const double dl = (centerMs[v] + depthMs * (double) triLfo (ph)) * 0.001 * sr;
                    acc += line.read (juce::jmax (2.0, dl));
                }
                acc *= (1.0f / 3.0f) * 1.5f;

                const float hpOut = acc - hpIn + hpc * hpState;
                hpIn = acc; hpState = hpOut;

                d[i] = x * (1.0f - 0.25f * amount) + hpOut * wetAmt * (ch == 0 ? 1.0f : -1.0f);   // polaridad opuesta en R: mas ancho
            }
        }
    }

    juce::AudioBuffer<float> tmp; tmp.makeCopyOf (b);
    const float now = rms (tmp);
    if (now > 1.0e-9f && dryRms > 1.0e-9f)
        b.applyGain (juce::jlimit (0.25f, 4.0f, dryRms / now));
}

// -------------------------------------------------------------
// Filtro (24 dB/oct, resonancia saturada tipo analogico)
// 1 LP, 2 HP, 3 Telefono, 4 Barrido arriba, 5 Barrido abajo
// -------------------------------------------------------------
inline void filter (juce::AudioBuffer<float>& b, int type, float cutoff, float reso, double sr)
{
    if (type <= 0)
        return;

    const int n = b.getNumSamples();
    const float dampTone = dampingFromReso (reso);
    const float dampSweep = dampingFromReso (juce::jmax (reso, 0.45f));    // el barrido siempre con "voz"
    const float fcMax = (float) (0.45 * sr);

    for (int ch = 0; ch < b.getNumChannels(); ++ch)
    {
        float* d = b.getWritePointer (ch);
        Svf s1, s2, s3, s4;
        float lo, bp, hi, lo2, bp2, hi2;
        const int update = 8;

        if (type == 1) { s1.set (juce::jmin (cutoff, fcMax), sr, dampTone); s2 = s1; }
        if (type == 2) { s1.set (juce::jmin (cutoff, fcMax), sr, dampTone); s2 = s1; }
        if (type == 3)
        {
            // CUTOFF = centro de la banda (1300 Hz = telefono clasico); RESO = mas nasal
            const double c = juce::jlimit (300.0, 6000.0, (double) cutoff);
            const float dTel = juce::jmap (reso, 1.0f, 0.35f);
            s1.set (c / 2.5, sr, dTel); s2 = s1;
            s3.set (juce::jmin (c * 2.5, (double) fcMax), sr, dTel); s4 = s3;
        }

        for (int i = 0; i < n; ++i)
        {
            float y = d[i];

            if (type >= 4 && (i % update) == 0)
            {
                float u = (float) i / (float) juce::jmax (1, n - 1);
                if (type == 5) u = 1.0f - u;
                // CUTOFF decide el punto mas cerrado del barrido (CUTOFF / 10: con 2 kHz el barrido
                // va de 200 Hz a 17 kHz; mas bajo = barrido mas extremo, mas alto = mas sutil)
                const double fLow = juce::jlimit (40.0, 4000.0, (double) cutoff * 0.1);
                const double f = fLow * std::pow (17000.0 / fLow, (double) (u * u * (3.0f - 2.0f * u)));
                s1.set (juce::jmin (f, (double) fcMax), sr, dampSweep);
                s2.set (juce::jmin (f, (double) fcMax), sr, dampSweep);
            }

            if (type == 1 || type >= 4)
            {
                s1.run (y, lo, bp, hi, true);
                s2.run (lo, lo2, bp2, hi2, true);
                y = lo2;
            }
            else if (type == 2)
            {
                s1.run (y, lo, bp, hi, true);
                s2.run (hi, lo2, bp2, hi2, true);
                y = hi2;
            }
            else
            {
                s1.run (y * 2.2f, lo, bp, hi, false);  s2.run (hi, lo2, bp2, hi2, false);  y = hi2;     // paso alto 520 Hz
                s3.run (y, lo, bp, hi, false);         s4.run (lo, lo2, bp2, hi2, false);  y = lo2;     // paso bajo 3.3 kHz
                y = std::tanh (y * 1.6f) * 0.9f;                                                       // saturacion de radio/telefono
            }

            d[i] = y;
        }
    }
}

// -------------------------------------------------------------
// Delay sincronizado "de cinta" (estilo EchoBoy): cada repeticion pasa por un filtro de
// graves y agudos, una saturacion suave y un pequeno wow/flutter, asi las repeticiones
// se van oscureciendo y "asentando" detras de la voz.
// 1 throw 1/4, 2 throw 1/8, 3 throw 1/8 con puntillo, 4 ping-pong 1/8, 5 ping-pong 1/4.
// Devuelve un buffer mas largo (incluye la cola de repeticiones).
// -------------------------------------------------------------
inline juce::AudioBuffer<float> delayFx (const juce::AudioBuffer<float>& in, int type, float feedback,
                                         float mix, float tone, double bpm, double sr)
{
    const int n = in.getNumSamples();
    if (type <= 0 || n < 16)
        return in;

    const double beat = 60.0 / bpm;
    static const double times[] = { 0.0, 1.0, 0.5, 0.75, 0.5, 1.0 };
    const int delaySamples = juce::jmax (64, (int) (beat * times[juce::jlimit (1, 5, type)] * sr));
    const bool pingPong = type >= 4;
    const float fb = juce::jlimit (0.0f, 0.95f, feedback);

    int repeats = 1;
    if (fb > 0.02f)
        repeats = juce::jlimit (1, 16, (int) std::ceil (std::log (0.004) / std::log ((double) juce::jmax (0.05f, fb))));

    const int tail = juce::jmin ((int) (12.0 * sr), delaySamples * repeats + (int) (0.08 * sr));
    const int total = n + tail;

    juce::AudioBuffer<float> out (2, total);
    out.clear();
    for (int ch = 0; ch < 2; ++ch)
        out.copyFrom (ch, 0, in, juce::jmin (ch, in.getNumChannels() - 1), 0, n);

    // Entrada (mono). "Throw": solo el ultimo tramo del sonido alimenta el delay.
    std::vector<float> feed ((size_t) total, 0.0f);
    const int throwStart = pingPong ? 0 : juce::jmax (0, n - juce::jmax ((int) (0.3 * sr), (int) (n * 0.35)));
    for (int i = throwStart; i < n; ++i)
    {
        float g = 1.0f;
        if (! pingPong)
        {
            const int ramp = juce::jmin (n - throwStart, (int) (0.02 * sr));
            if (i - throwStart < ramp) g = (float) (i - throwStart) / (float) juce::jmax (1, ramp);
        }
        feed[(size_t) i] = 0.5f * (in.getSample (0, i) + in.getSample (juce::jmin (1, in.getNumChannels() - 1), i)) * g;
    }

    // filtros dentro del lazo: paso bajo (tone) y paso alto (~130 Hz)
    const double cutoff = 650.0 * std::pow (24.0, (double) tone);     // 650 Hz (oscuro) .. 15.6 kHz (brillante)
    const float lpA = (float) (1.0 - std::exp (-2.0 * kPi * juce::jmin (cutoff, 0.45 * sr) / sr));
    const float hpC = (float) std::exp (-2.0 * kPi * 130.0 / sr);

    const int maxD = delaySamples + (int) (0.01 * sr) + 8;
    FracDelay lineL, lineR;
    lineL.init (maxD);
    lineR.init (maxD);

    float lpL = 0, lpR = 0, lp2L = 0, lp2R = 0, hpInL = 0, hpInR = 0, hpOutL = 0, hpOutR = 0;
    const double wowDepth = 0.00035 * sr, flutterDepth = 0.00012 * sr;

    float* oL = out.getWritePointer (0);
    float* oR = out.getWritePointer (1);

    auto sat = [] (float x) { return std::tanh (1.25f * x) * 0.8f; };

    for (int i = 0; i < total; ++i)
    {
        const double t = (double) i / sr;
        const double mod = wowDepth * std::sin (2.0 * kPi * 0.55 * t) + flutterDepth * std::sin (2.0 * kPi * 5.3 * t + 1.3);

        float dl = lineL.read ((double) delaySamples + mod);
        float dr = lineR.read ((double) delaySamples - mod * 0.8);

        // lo que sale del delay (repeticion que se oye)
        oL[i] += dl * mix;
        oR[i] += (pingPong ? dr : dl) * mix;

        // Lo que entra al delay pasa por el filtro (TONE): asi TODAS las repeticiones,
        // desde la primera, toman el color elegido y luego se van oscureciendo.
        float inL, inR;
        if (pingPong)
        {
            inL = feed[(size_t) i] + sat (dr * 1.1f) * fb;   // L recibe de R
            inR = sat (dl * 1.1f) * fb;                      // R recibe de L
        }
        else
        {
            inL = inR = feed[(size_t) i] + sat (dl * 1.1f) * fb;
        }
        lpL += lpA * (inL - lpL);  lp2L += lpA * (lpL - lp2L);    // 2 polos: TONE se nota claro
        lpR += lpA * (inR - lpR);  lp2R += lpA * (lpR - lp2R);
        const float yl = lp2L - hpInL + hpC * hpOutL; hpInL = lp2L; hpOutL = yl;
        const float yr = lp2R - hpInR + hpC * hpOutR; hpInR = lp2R; hpOutR = yr;
        lineL.push (yl);
        lineR.push (pingPong ? yr : yl);
    }

    return out;
}

// Motor DSP sin dependencias de JUCE (se puede probar por separado).
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

struct Leveler
{
    static constexpr double windowSec = 0.100;   // ventana RMS por vocal
    static constexpr double leadSec   = 0.200;   // margen para rampas suaves
    static constexpr float  maxGainDb = 18.0f;

    // Controles
    float targetDb = -15.0f, speed = 1.0f, sensitivity = 50.0f;
    bool  firstVowelIsRef = true;

    // Lecturas
    bool  hasRef = false;
    float refDb = -15.0f, inDb = -100.0f, outDb = -100.0f, gainDb = 0.0f;
    int   vowels = 0;

    int latency() const { return windowN + leadN; }
    float effectiveTarget() const { return firstVowelIsRef && hasRef ? refDb : targetDb; }
    void resetReference() { hasRef = false; }

    void prepare (double sampleRate, int numChannels)
    {
        fs = sampleRate;
        windowN = (int) std::lround (windowSec * fs);
        leadN   = (int) std::lround (leadSec * fs);
        delay.assign ((size_t) std::max (1, numChannels), std::vector<float> ((size_t) latency(), 0.0f));
        hpA = coef (80.0);  lpA = coef (1000.0);  envA = coef (1.0 / (2.0 * 3.14159265 * 0.008)); // ~8 ms
        reset();
    }

    void reset()
    {
        for (auto& d : delay) std::fill (d.begin(), d.end(), 0.0f);
        pos = 0; now = 0; lastOnset = -1000000; lastLoud = previousEnd = -1000000; measuring = active = false;
        hp = lp = env = low = 0.0; peak = dip = 0.0;
        gainDb = 0.0f; rampLeft = 0; head = tail = 0; inDb = outDb = -100.0f;
    }

    // Procesa UN frame (una muestra por canal) en sitio.
    void processFrame (float* const* ch, int numCh, int i)
    {
        numCh = std::min (numCh, (int) delay.size());
        double mono = 0.0, power = 0.0;
        for (int c = 0; c < numCh; ++c)
        {
            const double x = ch[c][i];
            mono += x; power += x * x;
        }
        mono /= numCh; power /= numCh;

        detect (mono, power);

        // Rampas programadas (lineales en dB)
        if (head != tail && now >= queue[head].start)
        {
            const Event e = queue[head];
            head = (head + 1) % queueSize;
            rampLeft = std::max (1, e.length);
            rampStep = (e.gain - gainDb) / (float) rampLeft;
        }
        if (rampLeft > 0) { gainDb += rampStep; --rampLeft; }

        const float g = std::pow (10.0f, gainDb / 20.0f);
        for (int c = 0; c < numCh; ++c)
        {
            const float delayed = delay[(size_t) c][pos];
            delay[(size_t) c][pos] = ch[c][i];
            ch[c][i] = delayed * g;
        }
        pos = (pos + 1) % (size_t) latency();
        ++now;
    }

private:
    struct Event { long long start; float gain; int length; };
    static constexpr int queueSize = 16;
    Event queue[queueSize] {};
    int head = 0, tail = 0, rampLeft = 0, windowN = 1, leadN = 1, count = 0;
    float rampStep = 0.0f;
    double fs = 44100.0, hpA = 0, lpA = 0, envA = 0, hp = 0, lp = 0, env = 0, low = 0;
    double peak = 0, dip = 0, sum = 0;
    long long now = 0, lastOnset = 0, onsetAt = 0, lastLoud = 0, previousEnd = 0;
    bool measuring = false, active = false;
    std::vector<std::vector<float>> delay;
    size_t pos = 0;

    double coef (double hz) const { return 1.0 - std::exp (-2.0 * 3.14159265 * hz / fs); }

    int rampSamples (bool down) const
    {
        return (int) ((down ? 0.010 : 0.200) / std::max (0.1f, speed) * fs);
    }

    void detect (double mono, double power)
    {
        hp += hpA * (mono - hp);
        const double x = mono - hp;                  // quita retumbe
        lp += lpA * (x - lp);
        env += envA * (x * x - env);
        low += envA * (lp * lp - low);

        // Sensibilidad 0..100 -> umbral -30..-60 dBFS y re-ataque 12..4 dB
        const double s       = sensitivity / 100.0;
        const double gate    = std::pow (10.0, (-30.0 - 30.0 * s) / 10.0);
        const double dipNeed = std::pow (10.0, -(12.0 - 8.0 * s) / 10.0);
        const double rise    = std::pow (10.0,  (12.0 - 8.0 * s) / 20.0);

        const bool voiced = env > gate && low > 0.25 * env;   // descarta "s", "sh", aire
        bool onset = false;
        const bool spaced = now - lastOnset > (long long) (0.150 * fs);

        if (! active)
        {
            if (voiced && spaced) { onset = true; active = true; }
        }
        else
        {
            if (env > peak) { peak = env; dip = env; }
            dip = std::min (dip, env);
            if (env < gate * 0.5) active = false;
            else if (voiced && spaced && dip < peak * dipNeed && env > dip * rise) onset = true; // sílaba ligada
        }

        if (onset)
        {
            previousEnd = lastLoud;                   // fin de la vocal anterior
            lastOnset = onsetAt = now; peak = dip = env;
            measuring = true; sum = 0.0; count = 0;
        }

        if (active && env > gate && env > peak * 0.25) lastLoud = now;

        if (measuring)
        {
            if (env > gate * 0.5) { sum += power; ++count; }
            if (now - onsetAt >= windowN - 1) finishVowel();
        }
    }

    void finishVowel()
    {
        measuring = false;
        if (count < (int) (0.030 * fs)) return;       // demasiado corto: ruido o clic

        inDb = (float) (10.0 * std::log10 (sum / count + 1.0e-12));
        if (firstVowelIsRef && ! hasRef) { refDb = inDb; hasRef = true; }

        const float gain = std::clamp (effectiveTarget() - inDb, -maxGainDb, maxGainDb);
        outDb = inDb + gain;
        ++vowels;

        // La vocal saldrá dentro de leadN muestras. La rampa termina justo ahí
        // (bajar = Attack, subir = Release) sin invadir la vocal anterior.
        const float before = head != tail ? queue[(tail + queueSize - 1) % queueSize].gain : gainDb;
        const long long arrives = now + leadN;
        const int minimum = (int) (0.010 * fs);
        long long start = std::max ({ arrives - rampSamples (gain < before),
                                      previousEnd + latency(), now });
        start = std::min (start, arrives - minimum);
        const int length = std::min (rampSamples (gain < before), (int) (arrives - start));
        queue[tail] = { start, gain, std::max (length, minimum) };
        tail = (tail + 1) % queueSize;
    }
};

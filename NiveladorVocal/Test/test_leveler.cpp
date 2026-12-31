#include "../Source/Leveler.h"
#include <cstdio>

int main()
{
    const double fs = 48000.0;
    const float levels[] = { -15, -22, -10, -28, -18 };
    for (float spd : { 1.0f, 4.0f })
    for (double gapSec : { 0.30, 0.08 })
    {
        std::vector<float> sig ((size_t) (0.5 * fs), 0.0f);
        std::vector<size_t> starts;
        for (float db : levels)
        {
            starts.push_back (sig.size());
            const double amp = std::pow (10.0, db / 20.0) * std::sqrt (2.0);
            for (int n = 0; n < (int) (0.35 * fs); ++n)
            {
                const double fade = std::min ({ 1.0, n / (0.005 * fs), (0.35 * fs - n) / (0.005 * fs) });
                sig.push_back ((float) (amp * fade * std::sin (2 * 3.14159265 * 220.0 * n / fs)));
            }
            sig.insert (sig.end(), (size_t) (gapSec * fs), 0.0f);
        }
        sig.insert (sig.end(), (size_t) fs, 0.0f);

        Leveler l; l.prepare (fs, 1); l.speed = spd;
        float* ch[] = { sig.data() };
        for (int i = 0; i < (int) sig.size(); ++i) l.processFrame (ch, 1, i);

        printf ("speed %.0f, pausa %.0f ms, vocales detectadas %d\n", spd, gapSec * 1000, l.vowels);
        for (size_t v = 0; v < starts.size(); ++v)
        {
            double sum = 0; const size_t a = starts[v] + (size_t) l.latency() + (size_t) (0.01 * fs), n = (size_t) (0.33 * fs);
            for (size_t i = a; i < a + n; ++i) sum += (double) sig[i] * sig[i];
            printf ("  entrada %.0f dB -> salida %.2f dB\n", levels[v], 10 * std::log10 (sum / n));
        }
    }
}

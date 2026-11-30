// Kapitän 1506 - Offline-Test der Klangerzeugung (ohne JUCE)
//   * rendert jeden Werks-Sound (Arp-Sounds im Host-Takt mit gehaltener Taste, andere als kleine Basslinie)
//     in eine WAV-Datei und prüft auf NaN/Inf, Stille, Übersteuerung, Lautheit und hängende Noten
//   * würfelt 160 Zufalls-Sounds + Zufalls-Arps (RANDOM SOUND / RANDOM ARP / VARY) und prüft sie genauso
//   render_test [ausgabeverzeichnis]
#include "../Source/Dsp/Engine.h"
#include "../Source/Presets.h"
#include "../Source/RandomPatch.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

using namespace kp;
static constexpr int kRandomRuns = 160;

static void writeWav (const std::string& path, const std::vector<float>& l, const std::vector<float>& r, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) return;
    const std::uint32_t n = (std::uint32_t) l.size(), dataBytes = n * 4, riff = 36 + dataBytes, fmtLen = 16, rate = (std::uint32_t) sr, byteRate = rate * 4;
    const std::uint16_t pcm = 1, ch = 2, align = 4, bits = 16;
    std::fwrite ("RIFF", 1, 4, f); std::fwrite (&riff, 4, 1, f); std::fwrite ("WAVEfmt ", 1, 8, f);
    std::fwrite (&fmtLen, 4, 1, f); std::fwrite (&pcm, 2, 1, f); std::fwrite (&ch, 2, 1, f);
    std::fwrite (&rate, 4, 1, f); std::fwrite (&byteRate, 4, 1, f); std::fwrite (&align, 2, 1, f); std::fwrite (&bits, 2, 1, f);
    std::fwrite ("data", 1, 4, f); std::fwrite (&dataBytes, 4, 1, f);
    for (std::uint32_t i = 0; i < n; ++i)
    {
        const std::int16_t a = (std::int16_t) std::clamp (l[i] * 32767.f, -32768.f, 32767.f);
        const std::int16_t b = (std::int16_t) std::clamp (r[i] * 32767.f, -32768.f, 32767.f);
        std::fwrite (&a, 2, 1, f); std::fwrite (&b, 2, 1, f);
    }
    std::fclose (f);
}

struct Result { float peak = 0.f; double rmsDb = -100.0, tailRms = 0.0; bool finite = true; };

// Spielt einen Sound: Arp an -> eine Taste 4 s gehalten (Host läuft, 118 BPM); sonst Basslinie aus 8 Noten
static Result render (const std::array<float, NUM_PARAMS>& values, std::vector<float>& l, std::vector<float>& r, int sr)
{
    Params p; p.v = values;
    Engine e;
    e.setDriftAmount (1.f);
    e.prepare (sr);
    e.setParams (p);

    const bool arp = values[ARP_ON] > 0.5f;
    const int hold = sr * 4, tail = sr * 3;
    l.assign ((size_t) (hold + tail), 0.f); r.assign (l.size(), 0.f);
    double ppq = 0.0; const double bpm = 118.0;
    int pos = 0;
    auto run = [&] (int n)
    {
        int bs = 64;
        while (n > 0)
        {
            const int m = std::min (bs, n);
            e.setTempo (bpm); e.setHostPosition (ppq, true);
            e.process (l.data() + pos, r.data() + pos, m);
            ppq += m * bpm / 60.0 / sr; pos += m; n -= m;
            bs = bs == 64 ? 480 : 64;
        }
    };

    if (arp)
    {
        e.noteOn (36, 0.9f);
        run (hold);
        e.noteOff (36);
    }
    else
    {
        const int line[8] = { 36, 36, 48, 36, 43, 36, 46, 38 };
        const int len = hold / 8;
        for (int k = 0; k < 8; ++k)
        {
            e.noteOn (line[k], 0.85f);
            if ((int) std::lround (values[V_MODE]) == VM_POLY) e.noteOn (line[k] + 7, 0.7f);
            run (len * 3 / 4);
            e.noteOff (line[k]); e.noteOff (line[k] + 7);
            run (len - len * 3 / 4);
        }
    }
    run (tail);

    Result res; double sum = 0.0, tailSum = 0.0;
    for (size_t i = 0; i < l.size(); ++i)
    {
        const float a = std::max (std::fabs (l[i]), std::fabs (r[i]));
        if (! std::isfinite (a)) res.finite = false;
        res.peak = std::max (res.peak, a);
        if ((int) i < hold) sum += 0.5 * ((double) l[i] * l[i] + (double) r[i] * r[i]);
        if ((int) i >= hold + tail - sr / 2) tailSum += (double) l[i] * l[i];
    }
    res.rmsDb = 10.0 * std::log10 (sum / hold + 1e-12);
    res.tailRms = std::sqrt (tailSum / (sr / 2));
    return res;
}

int main (int argc, char** argv)
{
    const std::string outDir = argc > 1 ? argv[1] : "";
    const int sr = 48000;
    int failures = 0;
    std::vector<float> l, r;

    std::printf ("--- Werks-Sounds ---\n");
    for (const auto& pr : factoryPresets())
    {
        const auto res = render (pr.values, l, r, sr);
        const bool ok = res.finite && res.peak > 0.1f && res.peak <= 1.0f && res.rmsDb > -30.0 && res.rmsDb < -6.0 && res.tailRms < 0.01;
        std::printf ("%-20s peak %.3f  rms %6.1f dB  tail %.5f  %s\n", pr.name.c_str(), res.peak, res.rmsDb, res.tailRms, ok ? "OK" : "PRUEFEN");
        if (! ok) ++failures;
        if (! outDir.empty())
        {
            std::string fn = outDir + "/" + pr.name + ".wav";
            for (auto& c : fn) if (c == ' ') c = '_';
            writeWav (fn, l, r, sr);
        }
    }

    std::printf ("\n--- Zufalls-Sounds (RANDOM SOUND + RANDOM ARP + VARY) ---\n");
    int bad = 0; double minDb = 0.0, maxDb = -100.0; float maxPeak = 0.f;
    for (int t = 0; t < kRandomRuns; ++t)
    {
        rnd::Dice d ((std::uint32_t) (1000 + t));
        auto v = defaultValues();
        rnd::randomSound (v, d);
        if (t % 2 == 0) rnd::randomArp (v, d);
        if (t % 4 == 0) rnd::varyArp (v, d);
        const auto res = render (v, l, r, sr);
        const bool ok = res.finite && res.peak > 0.05f && res.peak <= 1.0f && res.rmsDb > -36.0 && res.tailRms < 0.01;
        minDb = std::min (minDb, res.rmsDb); maxDb = std::max (maxDb, res.rmsDb); maxPeak = std::max (maxPeak, res.peak);
        if (! ok)
        {
            ++bad;
            std::printf ("Zufall #%d: peak %.3f rms %.1f dB tail %.5f finite %d\n", t, res.peak, res.rmsDb, res.tailRms, (int) res.finite);
            if (! outDir.empty()) writeWav (outDir + "/random_" + std::to_string (t) + ".wav", l, r, sr);
        }
        else if (! outDir.empty() && t < 6)
            writeWav (outDir + "/random_" + std::to_string (t) + ".wav", l, r, sr);
    }
    std::printf ("%d Zufalls-Sounds: %d auffällig, Lautheit %.1f .. %.1f dB, max. Spitze %.3f\n", kRandomRuns, bad, minDb, maxDb, maxPeak);
    failures += bad;

    std::printf (failures ? "\n%d Problem(e)\n" : "\nAlle Sounds OK\n", failures);
    return failures ? 1 : 0;
}

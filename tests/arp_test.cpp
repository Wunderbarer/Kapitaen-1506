// Kapitän 1506 - Test des Arpeggiators (ohne JUCE): Timing im Host-Takt und frei, Swing, Ratchets,
// Chance, Schrittzahl, Modi, TIE / SLIDE, Latch.   arp_test
#include "../Source/Dsp/Engine.h"
#include "../Source/MidiExport.h"
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace kp;

static int failures = 0;
static void check (bool ok, const std::string& what)
{
    std::printf ("%-62s %s\n", what.c_str(), ok ? "OK" : "FEHLER");
    if (! ok) ++failures;
}

struct Rig
{
    static constexpr int sr = 48000;
    Params p;
    Engine e;
    std::vector<ArpEvent> log;
    double ppq = 0.0;
    bool hostPlaying = true;
    double bpm = 120.0;

    Rig()
    {
        p.v = defaultValues();
        p.v[ARP_ON] = 1.f;
        p.v[ARP_SYNC] = 1.f;
        e.testLog = &log;
        e.setDriftAmount (0.f);
    }
    void start() { e.prepare (sr); e.setParams (p); }
    // in Host-Blöcken (unregelmäßige Größen) rendern; Host-Position wird pro Block gesetzt
    void run (int samples)
    {
        std::vector<float> l (1024), r (1024);
        int bs = 256, done = 0;
        while (done < samples)
        {
            const int n = std::min (bs, samples - done);
            e.setTempo (bpm);
            e.setHostPosition (ppq, hostPlaying);
            e.process (l.data(), r.data(), n);
            if (hostPlaying) ppq += (double) n * bpm / 60.0 / sr;
            done += n;
            bs = bs == 256 ? 97 : 256;
        }
    }
    void set (int idx, float v) { p.v[(size_t) idx] = v; e.setParams (p); }
};

static bool near (long long a, long long b, long long tol = 1) { return std::llabs (a - b) <= tol; }

int main()
{
    const int step16 = 6000;   // 1/16 bei 120 BPM / 48 kHz

    {   // 1: Host-Takt, 16 Schritte zu 1/16
        Rig r; r.start();
        r.e.noteOn (48, 1.f);
        r.run (step16 * 16);
        bool ok = r.log.size() == 16;
        for (size_t i = 0; ok && i < r.log.size(); ++i) ok = near (r.log[i].sample, (long long) i * step16) && r.log[i].note == 48;
        check (ok, "Host-Sync: 16 Anschläge exakt im 1/16-Raster");
        bool vel = r.log.size() == 16 && std::fabs (r.log[0].vel - 1.f) < 1e-4f && std::fabs (r.log[1].vel - 0.62f) < 1e-4f;
        check (vel, "Velocity-Spur wird übernommen");
    }
    {   // 2: Schritt aus + Chance 0
        Rig r; r.p.v[stepParam (LN_ON, 2)] = 0.f; r.p.v[stepParam (LN_PROB, 5)] = 0.f; r.start();
        r.e.noteOn (48, 1.f);
        r.run (step16 * 16);
        bool ok = r.log.size() == 14;
        for (auto& ev : r.log) if (near (ev.sample, 2 * step16, 10) || near (ev.sample, 5 * step16, 10)) ok = false;
        check (ok, "Pause-Schritt und Chance 0 % spielen nicht");
    }
    {   // 3: Swing
        Rig r; r.p.v[ARP_SWING] = 0.25f; r.start();
        r.e.noteOn (48, 1.f);
        r.run (step16 * 4);
        bool ok = r.log.size() == 4 && near (r.log[0].sample, 0) && near (r.log[1].sample, step16 + 1500)
                  && near (r.log[2].sample, 2 * step16) && near (r.log[3].sample, 3 * step16 + 1500);
        check (ok, "Swing verschiebt jeden zweiten Schritt");
    }
    {   // 4: Ratchet 4x auf Schritt 1
        Rig r; r.p.v[stepParam (LN_RATCH, 0)] = 3.f; r.start();
        r.e.noteOn (48, 1.f);
        r.run (step16 * 2);
        bool ok = r.log.size() == 5;
        for (int j = 0; ok && j < 4; ++j) ok = near (r.log[(size_t) j].sample, j * 1500) && ! r.log[(size_t) j].legato;
        ok = ok && near (r.log[4].sample, step16);
        check (ok, "Ratchet 4x: vier Anschläge im ersten Schritt");
    }
    {   // 5: 4 Schritte, Modus LINE, Pitch-Spur
        Rig r; r.p.v[ARP_STEPS] = 0.f; r.p.v[ARP_MODE] = (float) AM_LINE;
        const float pitch[4] = { 0.f, 12.f, 7.f, -2.f };
        for (int k = 0; k < 4; ++k) r.p.v[stepParam (LN_PITCH, k)] = pitch[k];
        r.start();
        r.e.noteOn (52, 1.f); r.e.noteOn (40, 1.f);     // tiefste Taste ist Grundton
        r.run (step16 * 8);
        const int want[8] = { 40, 52, 47, 38, 40, 52, 47, 38 };
        bool ok = r.log.size() == 8;
        for (size_t i = 0; ok && i < 8; ++i) ok = r.log[i].note == want[i];
        check (ok, "4 Schritte, Modus LINE: Pitch-Spur schreibt die Basslinie");
    }
    {   // 6: UP über 2 Oktaven
        Rig r; r.p.v[ARP_OCT] = 1.f; r.p.v[ARP_MODE] = (float) AM_UP; r.start();
        r.e.noteOn (55, 1.f); r.e.noteOn (48, 1.f); r.e.noteOn (52, 1.f);
        r.run (step16 * 7);
        const int want[7] = { 48, 52, 55, 60, 64, 67, 48 };
        bool ok = r.log.size() == 7;
        for (size_t i = 0; ok && i < 7; ++i) ok = r.log[i].note == want[i];
        check (ok, "Modus UP, 2 Oktaven");
    }
    {   // 7: UP/DOWN und PEDAL
        Rig r; r.p.v[ARP_MODE] = (float) AM_UPDOWN; r.start();
        r.e.noteOn (48, 1.f); r.e.noteOn (52, 1.f); r.e.noteOn (55, 1.f);
        r.run (step16 * 6);
        const int want[6] = { 48, 52, 55, 52, 48, 52 };
        bool ok = r.log.size() == 6;
        for (size_t i = 0; ok && i < 6; ++i) ok = r.log[i].note == want[i];
        check (ok, "Modus UP/DOWN ohne doppelte Endtöne");

        Rig q; q.p.v[ARP_MODE] = (float) AM_PEDAL; q.start();
        q.e.noteOn (36, 1.f);
        q.run (step16 * 4);
        ok = q.log.size() == 4 && q.log[0].note == 36 && q.log[1].note == 48 && q.log[2].note == 36 && q.log[3].note == 48;
        check (ok, "Modus PEDAL mit einer Taste = Oktav-Bass");
    }
    {   // 8: frei laufend (ohne Host): Start sofort mit der Taste, eigenes Tempo
        Rig r; r.p.v[ARP_SYNC] = 0.f; r.p.v[ARP_BPM] = 100.f; r.hostPlaying = false; r.start();
        r.run (1234);
        r.e.noteOn (48, 1.f);
        r.run (7200 * 3 + 10);
        bool ok = r.log.size() == 4 && near (r.log[0].sample, 1234) && near (r.log[1].sample, 1234 + 7200)
                  && near (r.log[3].sample, 1234 + 3 * 7200);
        check (ok, "Ohne HOST: startet mit der Taste, Tempo-Regler 100 BPM");
    }
    {   // 9: TIE und SLIDE
        Rig r; r.p.v[stepParam (LN_GATE, 0)] = 1.f; r.p.v[ARP_MODE] = (float) AM_LINE;
        r.p.v[stepParam (LN_PITCH, 2)] = 5.f; r.p.v[stepParam (LN_SLIDE, 2)] = 1.f;
        r.start();
        r.e.noteOn (48, 1.f);
        r.run (step16 * 4);
        // Schritt 1 (TIE) -> Schritt 2 gleiche Note: kein neuer Anschlag. Schritt 2 hält wegen SLIDE in Schritt 3.
        bool ok = r.log.size() == 3 && r.log[0].sample == 0 && near (r.log[1].sample, 2 * step16) && r.log[1].legato
                  && r.log[1].note == 53 && ! r.log[2].legato;
        check (ok, "TIE bindet gleiche Note, SLIDE gleitet legato in den Schritt");
    }
    {   // 10: Latch
        Rig r; r.p.v[ARP_LATCH] = 1.f; r.start();
        r.e.noteOn (48, 1.f);
        r.run (step16 * 2);
        r.e.noteOff (48);
        r.run (step16 * 2);
        bool ok = r.log.size() == 4;
        r.e.noteOn (43, 1.f);                       // neuer Griff ersetzt den gehaltenen
        r.e.noteOff (43);
        r.run (step16 * 2);
        ok = ok && r.log.size() == 6 && r.log.back().note == 43;
        check (ok, "LATCH hält nach dem Loslassen, neuer Griff ersetzt");
    }
    {   // 11: Taste kurz nach Schrittbeginn (Host läuft) wird noch mitgenommen
        Rig r; r.start();
        r.run (step16 * 4 + 900);
        r.e.noteOn (48, 1.f);
        r.run (step16);
        bool ok = r.log.size() >= 1 && near (r.log[0].sample, step16 * 4 + 900, 300);
        check (ok, "Verspätete Taste im laufenden Takt spielt sofort");
    }
    {   // 12: 8 Schritte, 1/8 -> Muster wiederholt sich jeden Takt
        Rig r; r.p.v[ARP_STEPS] = 1.f; r.p.v[ARP_RATE] = 1.f; r.p.v[stepParam (LN_ON, 7)] = 0.f; r.start();
        r.e.noteOn (48, 1.f);
        r.run (12000 * 16);
        bool ok = r.log.size() == 14;
        for (auto& ev : r.log) if (near (ev.sample, 7 * 12000, 5) || near (ev.sample, 15 * 12000, 5)) ok = false;
        check (ok, "8 Schritte im 1/8-Raster, Schritt 8 aus (zwei Durchläufe)");
    }
    {   // 13: Akzent-Flag
        Rig r; r.p.v[stepParam (LN_ACC, 1)] = 1.f; r.start();
        r.e.noteOn (48, 1.f);
        r.run (step16 * 3);
        check (r.log.size() == 3 && ! r.log[0].accent && r.log[1].accent && ! r.log[2].accent, "Akzent-Spur");
    }

    {   // 14: MIDI-Clip aus dem Arp (Standardmuster, 2 Takte)
        auto v = defaultValues();
        const auto c = captureArpClip (v, { 36 }, 2);
        bool ok = c.notes.size() == 32 && c.lengthTicks == 2 * 4 * 960;
        for (size_t i = 0; ok && i < c.notes.size(); ++i)
            ok = c.notes[i].note == 36 && c.notes[i].start == (long long) i * 240 && c.notes[i].end == c.notes[i].start + 120;
        ok = ok && c.notes[0].vel == 127 && c.notes[1].vel == (int) std::lround (0.62f * 127.f);
        check (ok, "MIDI-Clip: 32 Noten im 1/16-Raster, Länge und Velocity stimmen");
    }
    {   // 15: MIDI-Clip mit Ratchet, SLIDE (Überlappung) und Pause
        auto v = defaultValues();
        v[ARP_MODE] = (float) AM_LINE; v[ARP_STEPS] = 0.f;
        v[stepParam (LN_RATCH, 0)] = 1.f;
        v[stepParam (LN_PITCH, 2)] = 7.f; v[stepParam (LN_SLIDE, 2)] = 1.f;
        v[stepParam (LN_ON, 3)] = 0.f;
        v[stepParam (LN_ACC, 1)] = 1.f;
        const auto c = captureArpClip (v, { 40 }, 1);
        // je 4 Schritte: Ratchet (2 Noten), Schritt 2 (hält wegen SLIDE), Schritt 3 legato, Schritt 4 Pause -> 4 Noten pro Durchlauf
        bool ok = c.notes.size() == 16;
        if (ok)
        {
            ok = c.notes[0].start == 0 && c.notes[0].end == 60 && c.notes[1].start == 120 && c.notes[1].end == 180
                 && c.notes[2].start == 240 && c.notes[2].end == 480 + 20 && c.notes[3].note == 47 && c.notes[3].start == 480
                 && c.notes[3].end == 480 + 120 && c.notes[2].vel == (int) std::lround (0.62f * 127.f) + 25 && c.notes[4].start == 960;
        }
        check (ok, "MIDI-Clip: Ratchet, Slide-Überlappung, Pause, Akzent");
    }

    std::printf (failures ? "\n%d Fehler\n" : "\nArpeggiator OK\n", failures);
    return failures ? 1 : 0;
}

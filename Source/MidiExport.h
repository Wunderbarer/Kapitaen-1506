// Kapitän 1506 - Arp-Muster als MIDI-Clip (ohne JUCE-Abhängigkeit, damit der Test es prüfen kann)
//
// Der Clip wird nicht nachgebaut, sondern von der echten Klangerzeugung "gespielt": eine Engine ohne Audio
// läuft den Arpeggiator mit den aktuellen Einstellungen durch und protokolliert jede Note. So stimmen
// Swing, Ratchets, TIE, SLIDE, Chance, Modus und Oktaven exakt mit dem überein, was man hört.
//   * Velocity = VELOCITY-Spur, ACCENT hebt die Velocity an
//   * SLIDE / Legato-Übergänge: Noten überlappen leicht (im Modus MONO/LEGATO gleitet der Synth dann)
//   * CUTOFF- und MOD-Spur lassen sich als Noten nicht abbilden (sie bleiben dem Arp vorbehalten)
#pragma once
#include "Dsp/Engine.h"
#include <vector>

namespace kp
{
struct ClipNote { int note; int vel; long long start, end; };   // Zeiten in Ticks

struct Clip
{
    std::vector<ClipNote> notes;
    long long lengthTicks = 0;
    int ppq = 960;
};

inline Clip captureArpClip (const std::array<float, NUM_PARAMS>& values, const std::vector<int>& keys, int bars, int ppq = 960)
{
    constexpr int sr = 48000;
    constexpr long long samplesPerBeat = 24000;     // 120 BPM: Takt-Positionen werden in Viertel umgerechnet
    Params p; p.v = values;
    p.v[ARP_ON] = 1.f; p.v[ARP_SYNC] = 0.f; p.v[ARP_BPM] = 120.f; p.v[ARP_LATCH] = 0.f;

    std::vector<ArpEvent> log;
    Engine e;
    e.captureOnly = true;
    e.noteLog = &log;
    e.setDriftAmount (0.f);
    e.prepare (sr);
    e.setParams (p);
    e.setTempo (120.0);
    e.setHostPosition (0.0, false);
    for (int k : keys) e.noteOn (k, 0.8f);

    const long long total = (long long) std::max (1, bars) * 4 * samplesPerBeat;
    std::vector<float> l (1024), r (1024);
    for (long long done = 0; done < total;)
    {
        const int n = (int) std::min<long long> (1024, total - done);
        e.process (l.data(), r.data(), n);
        done += n;
    }

    Clip clip;
    clip.ppq = ppq;
    clip.lengthTicks = (long long) std::max (1, bars) * 4 * ppq;
    const long long overlap = ppq / 48;                 // Legato: Note endet 1/192 später
    auto tickOf = [&] (long long s) { return s * ppq / samplesPerBeat; };
    int open[128];
    for (auto& o : open) o = -1;

    auto close = [&] (int note, long long t)
    {
        const int idx = open[note];
        if (idx < 0) return;
        auto& cn = clip.notes[(size_t) idx];
        cn.end = std::max (cn.start + 1, std::min (t, clip.lengthTicks));
        open[note] = -1;
    };

    for (const auto& ev : log)
    {
        if (ev.note < 0 || ev.note > 127) continue;
        const long long t = tickOf (ev.sample);
        if (t >= clip.lengthTicks) break;
        if (ev.off)
            close (ev.note, ev.legato ? t + overlap : t);
        else
        {
            close (ev.note, t);
            int vel = (int) std::lround (ev.vel * 127.f) + (ev.accent ? 25 : 0);
            clip.notes.push_back ({ ev.note, std::clamp (vel, 1, 127), t, clip.lengthTicks });
            open[ev.note] = (int) clip.notes.size() - 1;
        }
    }
    for (int n = 0; n < 128; ++n) close (n, clip.lengthTicks);
    return clip;
}
} // namespace kp

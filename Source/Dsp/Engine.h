// Kapitän 1506 - Klangerzeugung (ohne JUCE-Abhängigkeit)
//
// Bass-Synthesizer im Stil der großen 80er-Analogbässe:
//   2 Oszillatoren (Saw / Square / Pulse / Triangle / Sine, Hard Sync) + Sub-Oszillator + Rauschen,
//   Unison bis 4-fach mit Stereo-Breite, Drive -> Filter (Transistor-Ladder 24/12 dB oder SVF Tiefpass/Bandpass)
//   -> Hochpass -> VCA, Filter- und Verstärker-Hüllkurve, Glide, analoge Drift.
// Die Stimmen laufen 2-fach überabgetastet (alias-arme Oszillatoren und Filtersättigung), danach Halbband-Dezimierung.
// Bis zu 8 Stimmen (Poly), sonst Mono / Legato. Der Arpeggiator (16-Schritt-Spuren: An, Velocity, Cutoff, Pitch,
// Gate/Tie, Mod, Chance, Ratchet, Slide, Accent) spielt monophon und folgt auf Wunsch dem DAW-Takt.
// Effekte: Distortion -> Kompressor -> Chorus -> Phaser -> Flanger -> Delay -> Reverb -> Mono-Bass -> Master/Limiter.
#pragma once
#include "../ParamSpec.h"
#include "Effects.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

namespace kp
{
struct Params
{
    std::array<float, NUM_PARAMS> v {};
    float operator[] (int i) const { return v[(size_t) i]; }
};

// Analoge ADSR-Hüllkurve: exponentielle Abschnitte, Attack mit Überschwing-Ziel (konkave Kurve wie bei RC-Gliedern).
// Neustart läuft immer vom aktuellen Pegel aus (klickfrei).
struct Adsr
{
    enum Stage { Idle, Attack, Decay, Sustain, Release };
    Stage st = Idle;
    float lvl = 0.f, ca = 0.01f, cd = 0.001f, cr = 0.001f, sus = 1.f;

    void set (float a, float d, float s, float r, float fs)
    {
        ca  = 1.f - std::exp (-1.79f / (std::max (a, 0.0003f) * fs));   // 0 -> 1 in a Sekunden (Ziel 1.2)
        cd  = 1.f - std::exp (-3.f   / (std::max (d, 0.001f) * fs));    // ca. 95 % des Weges in d Sekunden
        cr  = 1.f - std::exp (-4.6f  / (std::max (r, 0.001f) * fs));    // -40 dB in r Sekunden
        sus = s;
    }
    void gateOn()       { st = Attack; }
    void gateOff()      { if (st != Idle) st = Release; }
    void kill()         { st = Idle; lvl = 0.f; }
    bool active() const { return st != Idle; }

    float tick()
    {
        switch (st)
        {
            case Attack:
                lvl += (1.2f - lvl) * ca;
                if (lvl >= 1.f) { lvl = 1.f; st = Decay; }
                break;
            case Decay:
                lvl += (sus - lvl) * cd;
                if (std::fabs (lvl - sus) < 1.0e-4f) { lvl = sus; st = Sustain; }
                break;
            case Sustain: lvl += (sus - lvl) * cd; break;
            case Release:
                lvl -= lvl * cr;
                if (lvl < 1.0e-5f) { lvl = 0.f; st = Idle; }
                break;
            case Idle: break;
        }
        return lvl;
    }
};

// Oszillator mit BLEP-Korrektur (zwei Samples, 1 Sample Verzögerung): jede Sprungstelle - natürlicher
// Phasenüberlauf, Pulsflanke oder Hard-Sync-Rücksetzung - wird mit ihrer exakten Lage zwischen zwei Samples
// bandbegrenzt geglättet. So klingen auch Sync-Sweeps sauber.
struct BlepOsc
{
    float ph = 0.f, prev = 0.f, cp = 0.f, cc = 0.f;

    static float naive (int w, float p, float pw)
    {
        switch (w)
        {
            case W_SAW:    return 2.f * p - 1.f;
            case W_SQUARE: return p < 0.5f ? 1.f : -1.f;
            case W_PULSE:  return p < pw ? 1.f : -1.f;
            case W_TRI:    return p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p;
            default:       return std::sin (2.f * kPi * p);
        }
    }

    void reset (float phase) { ph = phase; prev = 0.f; }

    // dt: Phasenzuwachs pro Sample; resetT: Zeitpunkt (0..1] einer Sync-Rücksetzung in diesem Sample, < 0 = keine.
    // wrapT (optional): Zeitpunkt des eigenen Phasenüberlaufs, -1 = keiner. Rückgabe: Wert (1 Sample verzögert).
    float tick (float dt, int w, float pw, float resetT = -1.f, float* wrapT = nullptr)
    {
        cp = cc = 0.f;
        if (wrapT != nullptr) *wrapT = -1.f;
        if (resetT >= 0.f)
        {
            seg (dt, 0.f, resetT, w, pw, nullptr);
            const float before = naive (w, ph, pw);
            ph = 0.f;
            disc (naive (w, 0.f, pw) - before, 1.f - resetT);
            seg (dt, resetT, 1.f, w, pw, nullptr);
        }
        else
            seg (dt, 0.f, 1.f, w, pw, wrapT);

        const float cur = naive (w, ph, pw) + cc;
        const float out = prev + cp;
        prev = cur;
        return out;
    }

private:
    void disc (float h, float f)   // Sprung der Höhe h, f = Zeit vom Sprung bis zum aktuellen Sample (0..1]
    {
        cp += 0.5f * h * f * f;
        cc -= 0.5f * h * (1.f - f) * (1.f - f);
    }

    void seg (float dt, float t0, float t1, int w, float pw, float* wrapT)
    {
        float b = ph + dt * (t1 - t0);
        const bool pulse = (w == W_SQUARE || w == W_PULSE);
        const float e = w == W_SQUARE ? 0.5f : pw;
        if (pulse && ph < e && b >= e)
            disc (-2.f, 1.f - (t0 + (e - ph) / dt));
        if (b >= 1.f)
        {
            const float tw = t0 + (1.f - ph) / dt;
            if (w == W_SAW)  disc (-2.f, 1.f - tw);
            else if (pulse)  disc (2.f, 1.f - tw);
            b -= 1.f;
            if (pulse && b >= e) disc (-2.f, 1.f - (tw + e / dt));
            if (wrapT != nullptr) *wrapT = tw;
        }
        ph = std::min (b, 0.999999f);
    }
};

// Transistor-Ladder (Moog-Typ) in Zero-Delay-Feedback-Form (TPT) mit Sättigung am Eingang der Rückkopplung.
// Resonanz bis zur Selbstoszillation, Bassverlust bei hoher Resonanz teilweise ausgeglichen.
struct Ladder
{
    float s[4] = {};
    void clear() { s[0] = s[1] = s[2] = s[3] = 0.f; }

    float process (float x, float g, float k, bool twoPole)
    {
        const float G = g / (1.f + g);
        const float b1 = (1.f - G) * s[0], b2 = (1.f - G) * s[1], b3 = (1.f - G) * s[2], b4 = (1.f - G) * s[3];
        const float G2 = G * G, G4 = G2 * G2;
        const float sig = G2 * G * b1 + G2 * b2 + G * b3 + b4;
        x *= 1.f + 0.45f * k;                                   // Bassausgleich bei Resonanz
        const float y4est = (G4 * x + sig) / (1.f + k * G4);
        float u = x - k * y4est;
        u = fastTanh (u);
        float y = u;
        float out2 = 0.f;
        for (int i = 0; i < 4; ++i)
        {
            const float v = (y - s[i]) * G;
            const float o = v + s[i];
            s[i] = o + v;
            y = o;
            if (i == 1) out2 = o;
        }
        return twoPole ? out2 : y;
    }
};

// State-Variable-Filter (Simper/TPT), Tiefpass oder Bandpass, mit weicher Eingangssättigung
struct Svf
{
    float ic1 = 0.f, ic2 = 0.f;
    void clear() { ic1 = ic2 = 0.f; }
    float process (float x, float g, float k, bool band)
    {
        x = fastTanh (x);
        const float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1;
        ic2 = 2.f * v2 - ic2;
        return band ? v1 * std::max (k, 0.3f) : v2;
    }
};

// Vom Arpeggiator mitgegebene Werte für eine Note
struct NoteMods
{
    float cut = 0.f;      // -1..1 (± 3 Oktaven)
    float mod = 0.f;      // -1..1 (schon mit ARP_MODAMT skaliert)
    bool accent = false;
};

// Protokoll für die Tests (Arpeggiator-Timing)
// Protokoll der Arp-Noten (Tests und MIDI-Export): off = Note endet; legato = Übergang ohne Neuanschlag
struct ArpEvent { long long sample; int note; float vel; bool legato; bool accent; bool off = false; };

class Engine
{
public:
    static constexpr int kMaxVoices = 8;
    static constexpr int kMaxUnison = 4;

    void prepare (double sampleRate);
    void setParams (const Params& p);

    void noteOn (int note, float velocity);
    void noteOff (int note);
    void setSustain (bool down);
    void allNotesOff();
    void allSoundOff();

    void setTempo (double bpm) { tempoBpm = bpm > 20.0 && bpm < 400.0 ? bpm : 120.0; }
    // Taktposition (Viertel) am Anfang des nächsten Blocks; playing = Host-Transport läuft
    void setHostPosition (double ppq, bool playing) { hostPpq = ppq; hostPlaying = playing; hostSamples = 0; }
    void setPitchBend (float v)  { bend = v; }       // -1..1
    void setModWheel (float v)   { modWheel = v; }   // 0..1
    void setAftertouch (float v) { aftertouch = v; } // 0..1
    void setDriftAmount (float a) { driftScale = a; } // 1 = normal; 0 nur für Messungen/Tests

    void process (float* outL, float* outR, int numSamples);

    int  getArpStep() const { return arpStepShown.load (std::memory_order_relaxed); }   // -1 = Arp aus / still
    bool hasActiveVoices() const { for (const auto& v : voices) if (v.active) return true; return false; }

    std::vector<ArpEvent>* testLog = nullptr;    // nur Tests (Anschläge)
    std::vector<ArpEvent>* noteLog = nullptr;    // MIDI-Export: Anschläge und Notenenden
    bool captureOnly = false;                    // MIDI-Export: nur den Arp rechnen, keine Klangerzeugung

private:
    struct Voice
    {
        bool active = false, gate = false;
        int note = -1;
        float vel = 1.f;
        float pitch = 60.f, target = 60.f, glideCoef = 1.f;
        Adsr fenv, aenv;
        BlepOsc o1[kMaxUnison], o2[kMaxUnison], sub;
        Ladder lad[2];
        Svf svf[2];
        float hpL = 0.f, hpR = 0.f;
        float driftNote = 0.f, driftWalk = 0.f, driftTarget = 0.f;
        float uniDrift[kMaxUnison] = {};
        int driftCount = 0;
        NoteMods mods;
        float decayMul = 1.f;
        std::uint64_t age = 0;
        std::uint32_t rng = 1;
    };

    // --- Stimmen ---
    void startVoice (Voice& v, int note, float pitch, float vel, bool legato, float glideSec, const NoteMods& m);
    void releaseVoice (Voice& v) { v.gate = false; v.fenv.gateOff(); v.aenv.gateOff(); }
    void updateVoiceEnvs (Voice& v);
    void renderVoice (Voice& v, float& outL0, float& outR0, float& outL1, float& outR1);
    Voice& allocVoice();
    float rnd();                       // 0..1
    float rndV (Voice& v);             // -1..1, pro Stimme

    // --- Noten-Verwaltung ohne Arp ---
    void monoNoteOn (int note, float vel);
    void monoNoteOff (int note);
    void removeHeld (int note);

    // --- Arpeggiator ---
    void arpTick();
    void arpStep (long long e, int idx, double start, double len);
    void arpTrigger (bool legato, float glideSec);
    int  arpPickNote (const std::vector<int>& notes);
    const std::vector<int>& arpNotes() const { return p[ARP_LATCH] > 0.5f ? latchNotes : held; }
    void arpCloseGate();
    void arpRelease();                 // Arp-Note beenden (und protokollieren)
    float stepVal (int lane, int k) const { return p[stepParam (lane, k)]; }

    double sr = 44100.0, fs2 = 88200.0;
    Params p;
    bool paramsSet = false;

    std::array<Voice, kMaxVoices> voices;
    std::uint64_t ageCounter = 0;
    std::uint32_t rngState = 0x12345678u;

    // Noten
    std::vector<int> held;                     // gehaltene Tasten in Anschlagreihenfolge (inkl. per Pedal gehaltene)
    std::array<float, 128> heldVel {};
    std::array<bool, 128> physDown {}, sustained {};
    std::vector<int> latchNotes;
    bool sustainDown = false;
    int physCount = 0;
    float lastPitch = -1.f;
    int lastMode = -1;
    bool arpWasOn = false;

    // Arp-Zustand
    bool freeRun = false;
    double freePos = 0.0;
    long long lastE = 0;
    bool haveLastE = false;
    int ratchIdx = 0, ratchN = 1;
    bool stepPlays = false, gateOpen = false, openEnded = false;
    double gateEnd = 0.0, curStart = 0.0, curLen = 0.25;
    float curGateFrac = 0.5f;
    int seqIdx = 0;
    int arpNote = -1;
    float arpVel = 0.8f;
    NoteMods arpMods;
    bool notesWereEmpty = true;
    std::atomic<int> arpStepShown { -1 };
    float throwTarget = 0.f, throwVal = 0.f;
    bool pendingHold = false;                  // aktueller Schritt hält bis zum nächsten (TIE / folgender SLIDE)

    // Host / Spielhilfen
    double tempoBpm = 120.0, hostPpq = 0.0;
    bool hostPlaying = false;
    long long hostSamples = 0, sampleCounter = 0;
    float bend = 0.f, modWheel = 0.f, aftertouch = 0.f, driftScale = 1.f;

    // LFO
    double lfoPhase = 0.0;
    float lfoHold = 0.f, lfoLast = 0.f, lfoSmooth = 0.f;
    float gPitch = 0.f, gCut = 0.f, gPw = 0.f;   // pro Sample: globale Modulation (Bend, LFO, Aftertouch)

    // geglättete Parameter
    float sCut = 900.f, sRes = 0.25f, sDrive = 0.2f, sLvl1 = 0.8f, sLvl2 = 0.5f, sSub = 0.4f, sNoise = 0.f, sMaster = 0.7f;
    float smoothCoef = 0.01f;

    // pro Block berechnete Stimmen-Konfiguration
    struct Cfg
    {
        int w1 = 0, w2 = 0, subW = 0, uni = 1, ftype = 0;
        float oct1 = 1.f, oct2 = 1.f, semi2 = 1.f, pw1 = 0.5f;
        bool sync = false, stereo = false;
        float ratio[kMaxUnison] = { 1.f, 1.f, 1.f, 1.f };
        float panL1[kMaxUnison] = {}, panR1[kMaxUnison] = {}, panL2[kMaxUnison] = {}, panR2[kMaxUnison] = {};
        float uniNorm = 1.f;
        float envAmt = 0.f, key = 0.f, velCut = 0.f, velAmp = 0.f, hpCoef = 0.f, accent = 0.f;
        float modAmt = 0.f; int modDest = 0;
        float glide = 0.f;
    } cfg;

    // Halbband-Dezimierung 2:1
    HalfBand hb;
    Down2 downL, downR;

    // Effekte
    Distortion dist;
    Compressor comp;
    Chorus chorus;
    Phaser phaser;
    Flanger flanger;
    Delay delay;
    Reverb reverb;
    MonoBass monoBass;
};
} // namespace kp

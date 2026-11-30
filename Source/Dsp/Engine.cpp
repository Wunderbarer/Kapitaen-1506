// Kapitän 1506 - Klangerzeugung und Arpeggiator
#include "Engine.h"
#include <limits>

namespace kp
{
namespace
{
inline int ival (float v) { return (int) std::lround (v); }
inline float panGainL (float pan) { return std::cos ((pan + 1.f) * kPi * 0.25f) * 1.41421356f; }
inline float panGainR (float pan) { return std::sin ((pan + 1.f) * kPi * 0.25f) * 1.41421356f; }
inline long long floorDivLL (double x) { return (long long) std::floor (x); }
inline int posMod (long long a, int m) { return (int) (((a % m) + m) % m); }
} // namespace

//==============================================================================
void Engine::prepare (double sampleRate)
{
    sr = sampleRate > 1000.0 ? sampleRate : 44100.0;
    fs2 = 2.0 * sr;
    if (! paramsSet) { p.v = defaultValues(); paramsSet = true; }

    hb.design (47, 8.f);
    downL.init (&hb);
    downR.init (&hb);

    std::uint32_t seed = 0x9e3779b9u;
    for (auto& v : voices)
    {
        v = Voice();
        seed = seed * 1664525u + 1013904223u;
        v.rng = seed | 1u;
    }

    const float fsr = (float) sr;
    dist.prepare (fsr); comp.prepare (fsr); chorus.prepare (fsr); phaser.prepare (fsr);
    flanger.prepare (fsr); delay.prepare (fsr); reverb.prepare (fsr); monoBass.prepare (fsr);

    smoothCoef = 1.f - std::exp (-1.f / (0.006f * fsr));
    lfoPhase = 0.0; lfoHold = 0.f; lfoLast = 0.f;
    sCut = p[FLT_CUT]; sRes = p[FLT_RES]; sDrive = p[FLT_DRIVE];
    sLvl1 = p[O1_LEVEL]; sLvl2 = p[O2_LEVEL]; sSub = p[SUB_LEVEL]; sNoise = p[NOISE]; sMaster = p[M_MASTER];

    held.clear(); latchNotes.clear();
    physDown.fill (false); sustained.fill (false);
    physCount = 0; sustainDown = false;
    freeRun = false; haveLastE = false; gateOpen = false; stepPlays = false;
    arpNote = -1; seqIdx = 0; notesWereEmpty = true; throwTarget = throwVal = 0.f;
    arpStepShown.store (-1);
    setParams (p);
}

void Engine::setParams (const Params& np)
{
    p = np;
    paramsSet = true;

    cfg.w1 = std::clamp (ival (p[O1_WAVE]), 0, 4);
    cfg.w2 = std::clamp (ival (p[O2_WAVE]), 0, 4);
    cfg.oct1 = std::exp2 ((float) (std::clamp (ival (p[O1_OCT]), 0, 3) - 2));
    cfg.oct2 = std::exp2 ((float) (std::clamp (ival (p[O2_OCT]), 0, 3) - 2));
    cfg.semi2 = std::exp2 ((p[O2_SEMI] + p[O2_FINE] / 100.f) / 12.f);
    cfg.pw1 = p[O1_PW];
    cfg.sync = p[O2_SYNC] > 0.5f;
    cfg.subW = std::clamp (ival (p[SUB_WAVE]), 0, 3);
    cfg.uni = std::clamp (ival (p[UNI_VOICES]) + 1, 1, kMaxUnison);

    static const float offs[kMaxUnison][kMaxUnison] = { { 0.f, 0.f, 0.f, 0.f }, { -1.f, 1.f, 0.f, 0.f },
                                                        { -1.f, 0.f, 1.f, 0.f }, { -1.f, -1.f / 3.f, 1.f / 3.f, 1.f } };
    const float detCents = p[UNI_DETUNE] * p[UNI_DETUNE] * 40.f;
    const float width = p[UNI_WIDTH];
    for (int j = 0; j < kMaxUnison; ++j)
    {
        const float o = offs[cfg.uni - 1][j];
        cfg.ratio[j] = std::exp2 (o * detCents / 1200.f);
        const float p1 = cfg.uni == 1 ? -0.5f * width : o * width;
        const float p2 = cfg.uni == 1 ?  0.5f * width : -o * width * 0.7f;
        cfg.panL1[j] = panGainL (p1); cfg.panR1[j] = panGainR (p1);
        cfg.panL2[j] = panGainL (p2); cfg.panR2[j] = panGainR (p2);
    }
    cfg.uniNorm = 1.f / std::sqrt ((float) cfg.uni);
    cfg.stereo = width > 0.001f && (cfg.uni > 1 || p[O2_LEVEL] > 0.001f);

    cfg.ftype = std::clamp (ival (p[FLT_TYPE]), 0, 3);
    cfg.envAmt = p[FLT_ENV];
    cfg.key = p[FLT_KEY];
    cfg.velCut = p[FLT_VEL];
    cfg.velAmp = p[V_VELAMP];
    cfg.hpCoef = p[FLT_HPF] > 20.5f ? 1.f - std::exp (-2.f * kPi * p[FLT_HPF] / (float) fs2) : 0.f;
    cfg.accent = p[ARP_ACCENT];
    cfg.modAmt = p[ARP_MODAMT];
    cfg.modDest = std::clamp (ival (p[ARP_MODDEST]), 0, 6);
    cfg.glide = p[V_GLIDE];
}

//==============================================================================
float Engine::rnd()
{
    rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5;
    return (float) (rngState >> 8) * (1.f / 16777216.f);
}

float Engine::rndV (Voice& v)
{
    v.rng ^= v.rng << 13; v.rng ^= v.rng >> 17; v.rng ^= v.rng << 5;
    return (float) (v.rng >> 8) * (2.f / 16777216.f) - 1.f;
}

void Engine::updateVoiceEnvs (Voice& v)
{
    float fd = p[FE_D] * v.decayMul;
    if (v.mods.accent) fd *= 1.f - 0.45f * cfg.accent;       // Akzent: kürzer und knackiger (wie beim TB-Bass)
    v.fenv.set (p[FE_A], fd, p[FE_S], p[FE_R], (float) fs2);
    v.aenv.set (p[AE_A], p[AE_D], p[AE_S], p[AE_R], (float) fs2);
}

void Engine::startVoice (Voice& v, int note, float pitch, float vel, bool legato, float glideSec, const NoteMods& m)
{
    const bool sounding = v.active && v.aenv.lvl > 0.0015f;
    v.mods = m;
    v.decayMul = cfg.modDest == MD_DECAY ? std::exp2 (m.mod * 2.f) : 1.f;
    v.note = note;
    v.vel = std::clamp (vel, 0.f, 1.f);

    const bool retrigger = ! legato || ! v.active || ! v.gate;
    if (retrigger)
    {
        if (! sounding)
        {
            // Key-Sync: definierter Anschlag (gleiche Phase bei jedem Ton), Unison-Kopien versetzt
            for (int j = 0; j < kMaxUnison; ++j)
            {
                v.o1[j].reset (j == 0 ? 0.f : std::fmod (0.37f * (float) j + 0.1f * std::fabs (rndV (v)), 1.f));
                v.o2[j].reset (cfg.uni == 1 ? 0.f : std::fmod (0.61f * (float) j + 0.2f, 1.f));
                v.uniDrift[j] = rndV (v) * 0.03f;
            }
            v.sub.reset (0.f);
            v.lad[0].clear(); v.lad[1].clear(); v.svf[0].clear(); v.svf[1].clear();
            v.hpL = v.hpR = 0.f;
            v.driftNote = rndV (v) * 0.05f;
        }
        v.fenv.gateOn();
        v.aenv.gateOn();
    }

    v.target = pitch;
    if (glideSec > 0.0005f && (sounding || lastPitch >= 0.f))
    {
        if (! sounding) v.pitch = lastPitch;
        v.glideCoef = 1.f - std::exp (-3.f / (glideSec * (float) fs2));
    }
    else
    {
        v.pitch = pitch;
        v.glideCoef = 1.f;
    }
    v.active = true;
    v.gate = true;
    v.age = ++ageCounter;
    updateVoiceEnvs (v);
    lastPitch = pitch;
}

Engine::Voice& Engine::allocVoice()
{
    for (auto& v : voices) if (! v.active) return v;
    Voice* best = nullptr;
    for (auto& v : voices)          // leiseste losgelassene Stimme
        if (! v.gate && (best == nullptr || v.aenv.lvl < best->aenv.lvl)) best = &v;
    if (best != nullptr) return *best;
    best = &voices[0];
    for (auto& v : voices) if (v.age < best->age) best = &v;    // älteste
    return *best;
}

//==============================================================================
// Noten
void Engine::removeHeld (int note)
{
    held.erase (std::remove (held.begin(), held.end(), note), held.end());
}

void Engine::noteOn (int note, float vel)
{
    if (note < 0 || note > 127) return;
    if (vel <= 0.f) { noteOff (note); return; }

    if (! physDown[(size_t) note]) { physDown[(size_t) note] = true; ++physCount; }
    sustained[(size_t) note] = false;
    heldVel[(size_t) note] = vel;
    removeHeld (note);
    if (held.size() < 64) held.push_back (note);

    if (p[ARP_ON] > 0.5f)
    {
        if (p[ARP_LATCH] > 0.5f)
        {
            if (physCount == 1) latchNotes.clear();              // neuer Griff nach dem Loslassen ersetzt den gehaltenen
            if (std::find (latchNotes.begin(), latchNotes.end(), note) == latchNotes.end() && latchNotes.size() < 64)
                latchNotes.push_back (note);
        }
        return;   // der Arpeggiator spielt
    }

    const int mode = std::clamp (ival (p[V_MODE]), 0, 2);
    if (mode == VM_POLY)
    {
        Voice& v = allocVoice();
        startVoice (v, note, (float) note, vel, false, cfg.glide, NoteMods());
    }
    else
        monoNoteOn (note, vel);
}

void Engine::noteOff (int note)
{
    if (note < 0 || note > 127) return;
    if (physDown[(size_t) note]) { physDown[(size_t) note] = false; physCount = std::max (0, physCount - 1); }
    if (sustainDown) { sustained[(size_t) note] = true; return; }

    removeHeld (note);
    if (p[ARP_ON] > 0.5f) return;

    const int mode = std::clamp (ival (p[V_MODE]), 0, 2);
    if (mode == VM_POLY)
    {
        for (auto& v : voices)
            if (v.active && v.gate && v.note == note) releaseVoice (v);
    }
    else
        monoNoteOff (note);
}

void Engine::setSustain (bool down)
{
    sustainDown = down;
    if (down) return;
    for (int n = 0; n < 128; ++n)
        if (sustained[(size_t) n])
        {
            sustained[(size_t) n] = false;
            if (! physDown[(size_t) n]) noteOff (n);
        }
}

void Engine::monoNoteOn (int note, float vel)
{
    Voice& v = voices[0];
    const bool legatoMode = ival (p[V_MODE]) == VM_LEGATO;
    const bool othersHeld = held.size() > 1 && v.active && v.gate;
    if (legatoMode)
        startVoice (v, note, (float) note, vel, othersHeld, othersHeld ? cfg.glide : 0.f, NoteMods());
    else
        startVoice (v, note, (float) note, vel, false, cfg.glide, NoteMods());
}

void Engine::monoNoteOff (int note)
{
    Voice& v = voices[0];
    if (! v.active || ! v.gate || v.note != note) return;
    if (! held.empty())
    {
        const int n = held.back();      // zur zuletzt gehaltenen Taste zurück (Legato)
        startVoice (v, n, (float) n, heldVel[(size_t) n], true, cfg.glide, NoteMods());
    }
    else
        releaseVoice (v);
}

void Engine::allNotesOff()
{
    held.clear(); latchNotes.clear();
    physDown.fill (false); sustained.fill (false);
    physCount = 0;
    for (auto& v : voices) if (v.active) releaseVoice (v);
    gateOpen = false; stepPlays = false; freeRun = false; arpNote = -1; throwTarget = 0.f;
}

void Engine::allSoundOff()
{
    allNotesOff();
    for (auto& v : voices) { v.active = false; v.gate = false; v.aenv.kill(); v.fenv.kill(); }
}

//==============================================================================
// Arpeggiator
int Engine::arpPickNote (const std::vector<int>& notes)
{
    if (notes.empty()) return 60;
    const int mode = std::clamp (ival (p[ARP_MODE]), 0, 6);

    int base[16]; int nb = 0;
    for (int n : notes) { if (nb >= 16) break; base[nb++] = n; }
    if (mode != AM_PLAYED) std::sort (base, base + nb);
    if (mode == AM_LINE) { ++seqIdx; return base[0]; }

    const int octs = std::clamp (ival (p[ARP_OCT]) + 1, 1, 4);
    int list[64]; int len = 0;
    for (int o = 0; o < octs; ++o)
        for (int i = 0; i < nb; ++i)
            list[len++] = std::min (127, base[i] + 12 * o);

    const int q = seqIdx++;
    int note = list[0];
    switch (mode)
    {
        case AM_UP:     note = list[q % len]; break;
        case AM_DOWN:   note = list[len - 1 - q % len]; break;
        case AM_UPDOWN:
        {
            if (len == 1) { note = list[0]; break; }
            const int period = 2 * len - 2, r = q % period;
            note = list[r < len ? r : period - r];
            break;
        }
        case AM_PLAYED: note = list[q % len]; break;
        case AM_RANDOM: note = list[std::min (len - 1, (int) (rnd() * (float) len))]; break;
        case AM_PEDAL:
        {
            if (q % 2 == 0) { note = list[0]; break; }
            if (len == 1) { note = std::min (127, list[0] + 12); break; }    // eine Taste: Oktav-Bass
            note = list[1 + (q / 2) % (len - 1)];
            break;
        }
        default: break;
    }
    return note;
}

void Engine::arpRelease()
{
    if (noteLog != nullptr && arpNote >= 0) noteLog->push_back ({ sampleCounter, arpNote, 0.f, false, false, true });
    releaseVoice (voices[0]);
}

void Engine::arpCloseGate()
{
    if (gateOpen) arpRelease();
    gateOpen = false;
    stepPlays = false;
    openEnded = false;
    throwTarget = 0.f;
}

void Engine::arpTrigger (bool legato, float glideSec)
{
    startVoice (voices[0], arpNote, (float) arpNote, arpVel, legato, glideSec, arpMods);
    if (cfg.modDest == MD_THROW) throwTarget = std::clamp (arpMods.mod * 2.f, 0.f, 1.f);
    else                         throwTarget = 0.f;
    if (testLog != nullptr) testLog->push_back ({ sampleCounter, arpNote, arpVel, legato, arpMods.accent });
    if (noteLog != nullptr) noteLog->push_back ({ sampleCounter, arpNote, arpVel, legato, arpMods.accent });
}

void Engine::arpStep (long long e, int idx, double start, double len)
{
    (void) e;
    arpStepShown.store (idx, std::memory_order_relaxed);
    curStart = start; curLen = len; ratchIdx = 0;

    const bool on = stepVal (LN_ON, idx) > 0.5f && rnd() < stepVal (LN_PROB, idx);
    if (! on)
    {
        if (gateOpen) arpCloseGate();        // Pause nach einem gehaltenen (TIE) Schritt beendet die Note
        stepPlays = false;
        return;
    }
    stepPlays = true;

    const int steps = arpStepsFromIndex (ival (p[ARP_STEPS]));
    const int base = arpPickNote (arpNotes());
    const int note = std::clamp (base + ival (stepVal (LN_PITCH, idx)), 0, 127);
    const bool slide = stepVal (LN_SLIDE, idx) > 0.5f;
    const int nIdx = (idx + 1) % steps;
    const bool nextSlide = stepVal (LN_SLIDE, nIdx) > 0.5f && stepVal (LN_ON, nIdx) > 0.5f;
    const float g = stepVal (LN_GATE, idx);
    const bool tie = g >= 0.99f;

    ratchN = std::clamp (1 + ival (stepVal (LN_RATCH, idx)), 1, 4);
    curGateFrac = std::clamp (g * p[ARP_GATE], 0.05f, 0.95f);
    const bool hold = tie || nextSlide;           // Note läuft bis zum nächsten Schritt weiter

    arpMods.cut = stepVal (LN_CUT, idx);
    arpMods.mod = stepVal (LN_MOD, idx) * cfg.modAmt;
    arpMods.accent = stepVal (LN_ACC, idx) > 0.5f;
    arpVel = std::max (0.05f, stepVal (LN_VEL, idx));

    const bool legato = gateOpen && ratchN == 1;
    float glide = 0.f;
    if (slide && legato) glide = cfg.glide > 0.001f ? cfg.glide : 0.065f;
    else if (legato)     glide = cfg.glide;

    if (legato && ! slide && note == arpNote)
    {
        // gebundener Ton gleicher Höhe (TIE): weiterklingen lassen, nur Werte übernehmen
        voices[0].mods = arpMods;
        voices[0].vel = arpVel;
    }
    else
    {
        if (gateOpen && ! legato) arpRelease();
        const int prevNote = arpNote;
        arpNote = note;
        arpTrigger (legato, glide);
        if (legato && noteLog != nullptr && prevNote >= 0 && prevNote != note)
            noteLog->push_back ({ sampleCounter, prevNote, 0.f, true, false, true });   // alte Note endet erst nach dem Legato-Übergang
    }

    gateOpen = true;
    openEnded = hold && ratchN == 1;
    gateEnd = start + (len / (double) ratchN) * (double) curGateFrac;
    pendingHold = hold;
}

void Engine::arpTick()
{
    const auto& notes = arpNotes();
    const bool sync = p[ARP_SYNC] > 0.5f;
    const bool hostRun = sync && hostPlaying;
    const double bpm = sync ? tempoBpm : (double) p[ARP_BPM];

    if (notes.empty())
    {
        if (gateOpen) arpCloseGate();
        freeRun = false;
        notesWereEmpty = true;
        if (! hostRun) { arpStepShown.store (-1, std::memory_order_relaxed); return; }
    }

    double pos;
    if (hostRun)
        pos = hostPpq + (double) hostSamples * tempoBpm / 60.0 / sr;
    else
    {
        if (! freeRun) { freeRun = true; freePos = 0.0; haveLastE = false; }
        pos = freePos;
        freePos += bpm / 60.0 / sr;
    }

    const int steps = arpStepsFromIndex (ival (p[ARP_STEPS]));
    const double sb = arpRateBeats (ival (p[ARP_RATE]));
    const double swingD = (double) p[ARP_SWING] * sb;
    const long long k = floorDivLL (pos / sb);
    const double off = pos - (double) k * sb;
    const bool kOdd = posMod (k, 2) == 1;
    const long long e = (kOdd && off < swingD) ? k - 1 : k;
    const bool eOdd = posMod (e, 2) == 1;
    const double start = (double) e * sb + (eOdd ? swingD : 0.0);
    const double len = sb + (eOdd ? -swingD : swingD);
    const int idx = posMod (e, steps);

    if (notes.empty())
    {
        haveLastE = true; lastE = e;
        arpStepShown.store (idx, std::memory_order_relaxed);
        return;
    }

    bool trig = ! haveLastE || e != lastE;
    if (! trig && notesWereEmpty && pos - start < 0.3 * len) trig = true;   // Taste kurz nach dem Schritt gedrückt: noch mitnehmen
    notesWereEmpty = false;

    if (trig)
    {
        haveLastE = true; lastE = e;
        arpStep (e, idx, start, len);
    }
    else if (stepPlays && ratchN > 1)
    {
        const double sub = curLen / (double) ratchN;
        const int j = (int) std::floor ((pos - curStart) / sub);
        if (j > ratchIdx && j < ratchN)
        {
            ratchIdx = j;
            if (gateOpen) arpRelease();
            arpTrigger (false, 0.f);
            gateOpen = true;
            openEnded = pendingHold && j == ratchN - 1;
            gateEnd = curStart + sub * ((double) j + (double) curGateFrac);
        }
    }

    if (gateOpen && ! openEnded && pos >= gateEnd)
    {
        arpRelease();
        gateOpen = false;
        throwTarget = 0.f;
    }
}

//==============================================================================
void Engine::renderVoice (Voice& v, float& l0, float& r0, float& l1, float& r1)
{
    // --- Tonhöhe ---
    if (--v.driftCount <= 0)
    {
        v.driftCount = 1500 + (int) (std::fabs (rndV (v)) * 3000.f);
        v.driftTarget = rndV (v) * 0.06f;
    }
    const float driftAmt = p[V_DRIFT] * driftScale;
    v.driftWalk += (v.driftTarget - v.driftWalk) * 0.0015f;

    v.pitch += (v.target - v.pitch) * v.glideCoef;
    v.pitch += (v.target - v.pitch) * v.glideCoef;
    const float semis = v.pitch + gPitch + driftAmt * (v.driftNote + v.driftWalk);
    const float baseHz = 440.f * std::exp2 ((semis - 69.f) / 12.f);
    const float inv = 1.f / (float) fs2;
    const float dt1 = std::min (baseHz * cfg.oct1 * inv, 0.45f);
    const float dt2 = std::min (baseHz * cfg.oct2 * cfg.semi2 * inv, 0.45f);

    // --- Modulationsziele der Arp-Spur ---
    const float m = v.mods.mod;
    const int md = cfg.modDest;
    const float pw   = std::clamp (cfg.pw1 + gPw + (md == MD_PW ? m * 0.4f : 0.f), 0.05f, 0.95f);
    const float lvl1 = sLvl1;
    const float lvl2 = std::clamp (sLvl2 + (md == MD_OSC2 ? m * 0.8f : 0.f), 0.f, 1.f);
    const float subL = std::clamp (sSub + (md == MD_SUB ? m * 0.8f : 0.f), 0.f, 1.f);
    const float res  = std::clamp (sRes + (md == MD_RES ? m * 0.5f : 0.f), 0.f, 1.f);
    const float drv  = std::clamp (sDrive + (md == MD_DRIVE ? m * 0.6f : 0.f), 0.f, 1.f);
    const float pre  = 0.45f * (1.f + 3.f * drv + 6.f * drv * drv);
    const float post = 1.f / (0.8f + 0.35f * drv);

    // --- Cutoff (ohne Hüllkurve) in Oktaven ---
    const float acc = v.mods.accent ? cfg.accent : 0.f;
    const float noteOffs = (v.pitch - 60.f) / 12.f;
    const float cutOct = cfg.key * noteOffs + cfg.velCut * (v.vel - 1.f) * 3.f + v.mods.cut * 3.f + gCut + acc * 0.7f;
    const float envOct = cfg.envAmt * 6.f * (1.f + acc * 0.6f);

    const bool ladder = cfg.ftype <= F_LADDER12;
    const bool twoPole = cfg.ftype == F_LADDER12;
    const bool band = cfg.ftype == F_SVFBP;
    const float k = ladder ? 4.15f * res * res * (3.f - 2.f * res) : 2.f * (1.f - 0.985f * res);
    const float velGain = 1.f - cfg.velAmp * (1.f - v.vel);
    const float accGain = 1.f + 0.45f * acc;

    const int subWave = cfg.subW < 2 ? W_SQUARE : W_SINE;
    const float subDt = dt1 / (cfg.subW % 2 == 0 ? 2.f : 4.f);   // eine bzw. zwei Oktaven unter Oszillator 1
    const int n = cfg.uni;

    for (int os = 0; os < 2; ++os)
    {
        const float fe = v.fenv.tick();
        const float ae = v.aenv.tick();

        float L = 0.f, R = 0.f;
        for (int j = 0; j < n; ++j)
        {
            const float dr = cfg.ratio[j] * (1.f + driftAmt * v.uniDrift[j] * 0.06f);
            float wT = -1.f;
            float s1 = v.o1[j].tick (dt1 * dr, cfg.w1, pw, -1.f, cfg.sync ? &wT : nullptr);
            if (cfg.w1 == W_PULSE) s1 -= 2.f * pw - 1.f;
            float s2 = v.o2[j].tick (dt2 * dr, cfg.w2, pw, cfg.sync ? wT : -1.f);
            if (cfg.w2 == W_PULSE) s2 -= 2.f * pw - 1.f;
            const float a = s1 * lvl1, b = s2 * lvl2;
            if (cfg.stereo) { L += a * cfg.panL1[j] + b * cfg.panL2[j]; R += a * cfg.panR1[j] + b * cfg.panR2[j]; }
            else            { L += a + b; }
        }
        L *= cfg.uniNorm;
        R *= cfg.uniNorm;

        const float sb = v.sub.tick (subDt, subWave, 0.5f) * subL;
        v.rng ^= v.rng << 13; v.rng ^= v.rng >> 17; v.rng ^= v.rng << 5;
        const float nz = ((float) (v.rng >> 8) * (2.f / 16777216.f) - 1.f) * sNoise * 0.6f;
        L += sb + nz;
        if (cfg.stereo) R += sb + nz;

        // --- Filter ---
        const float fc = std::clamp (sCut * std::exp2 (cutOct + envOct * fe), 18.f, 0.46f * (float) fs2);
        const float g = std::tan (kPi * fc / (float) fs2);
        float yL, yR = 0.f;
        if (ladder)
        {
            yL = v.lad[0].process (L * pre, g, k, twoPole);
            if (cfg.stereo) yR = v.lad[1].process (R * pre, g, k, twoPole);
        }
        else
        {
            yL = v.svf[0].process (L * pre, g, k, band);
            if (cfg.stereo) yR = v.svf[1].process (R * pre, g, k, band);
        }
        if (cfg.hpCoef > 0.f)
        {
            v.hpL += cfg.hpCoef * (yL - v.hpL); yL -= v.hpL;
            if (cfg.stereo) { v.hpR += cfg.hpCoef * (yR - v.hpR); yR -= v.hpR; }
        }
        if (! cfg.stereo) yR = yL;

        const float amp = ae * velGain * accGain * post;
        if (os == 0) { l0 += yL * amp; r0 += yR * amp; }
        else         { l1 += yL * amp; r1 += yR * amp; }
    }
}

//==============================================================================
void Engine::process (float* outL, float* outR, int numSamples)
{
    const int mode = std::clamp (ival (p[V_MODE]), 0, 2);
    if (mode != lastMode)
    {
        if (lastMode >= 0) for (auto& v : voices) if (v.active) releaseVoice (v);
        lastMode = mode;
    }

    const bool arpOn = p[ARP_ON] > 0.5f;
    if (arpOn != arpWasOn)
    {
        for (auto& v : voices) if (v.active) releaseVoice (v);
        arpWasOn = arpOn;
        freeRun = false; haveLastE = false; gateOpen = false; stepPlays = false; openEnded = false;
        seqIdx = 0; arpNote = -1; throwTarget = 0.f; notesWereEmpty = true;
        latchNotes.clear();
        if (arpOn && p[ARP_LATCH] > 0.5f) latchNotes = held;
        if (! arpOn) arpStepShown.store (-1);
    }
    if (arpOn && p[ARP_LATCH] < 0.5f && ! latchNotes.empty()) latchNotes.clear();
    if (arpOn && p[ARP_LATCH] > 0.5f && latchNotes.empty() && ! held.empty()) latchNotes = held;

    for (auto& v : voices) if (v.active) updateVoiceEnvs (v);

    // --- Werte für den ganzen Block ---
    const float bendSemis = bend * p[V_BEND];
    const bool lfoSync = p[LFO_SYNC] > 0.5f;
    const double lfoBeats = divBeats (ival (p[LFO_DIV]));
    const int lfoShape = ival (p[LFO_SHAPE]);
    const float lfoP = p[LFO_PITCH] * p[LFO_PITCH] * 3.f + modWheel * modWheel * 0.6f;
    const float lfoC = p[LFO_CUT] * 3.f;
    const float lfoW = p[LFO_PWM] * 0.45f;
    const float atCut = aftertouch * 1.5f;

    const int dsType = ival (p[DS_TYPE]);
    const float dsDrive = p[DS_DRIVE], dsTone = p[DS_TONE], dsMix = p[DS_MIX];
    const float compAmt = p[M_COMP];
    const float dlTime = p[DL_SYNC] > 0.5f ? (float) (divBeats (ival (p[DL_DIV])) * 60000.0 / tempoBpm) : p[DL_TIME];
    const bool throwMode = cfg.modDest == MD_THROW && arpOn && cfg.modAmt > 0.001f;
    const float dlMix = throwMode ? std::max (p[DL_MIX], 0.55f) : p[DL_MIX];
    const bool monoB = p[M_MONOBASS] > 0.5f;
    const float tCut = std::log2 (p[FLT_CUT]);
    float lCut = std::log2 (sCut);

    for (int i = 0; i < numSamples; ++i)
    {
        if (arpOn) arpTick();
        ++hostSamples;
        ++sampleCounter;
        if (captureOnly) { outL[i] = outR[i] = 0.f; continue; }

        // --- LFO ---
        float lv;
        {
            double ph;
            if (lfoSync && hostPlaying)
                ph = (hostPpq + (double) hostSamples * tempoBpm / 60.0 / sr) / lfoBeats;
            else
            {
                const double hz = lfoSync ? tempoBpm / 60.0 / lfoBeats : (double) p[LFO_RATE];
                lfoPhase += hz / sr;
                ph = lfoPhase;
            }
            ph -= std::floor (ph);
            if (ph < (double) lfoLast && lfoShape == 5) lfoHold = rnd() * 2.f - 1.f;   // Sample & Hold: neuer Wert pro Periode
            lfoLast = (float) ph;
            if (lfoPhase > 1.0e6) lfoPhase -= std::floor (lfoPhase);
            const float f = (float) ph;
            switch (lfoShape)
            {
                case 1:  lv = 1.f - 4.f * std::fabs (f - 0.5f); break;
                case 2:  lv = 2.f * f - 1.f; break;
                case 3:  lv = 1.f - 2.f * f; break;
                case 4:  lv = f < 0.5f ? 1.f : -1.f; break;
                case 5:  lv = lfoHold; break;
                default: lv = std::sin (2.f * kPi * f); break;
            }
            lfoSmooth += (lv - lfoSmooth) * 0.06f;   // Ecken von Rechteck/S&H minimal verrunden (klickfrei)
            lv = lfoSmooth;
        }
        gPitch = bendSemis + lv * lfoP;
        gCut = lv * lfoC + atCut;
        gPw = lv * lfoW;

        // --- geglättete Regler ---
        lCut += (tCut - lCut) * smoothCoef;
        sCut = std::exp2 (lCut);
        sRes += (p[FLT_RES] - sRes) * smoothCoef;
        sDrive += (p[FLT_DRIVE] - sDrive) * smoothCoef;
        sLvl1 += (p[O1_LEVEL] - sLvl1) * smoothCoef;
        sLvl2 += (p[O2_LEVEL] - sLvl2) * smoothCoef;
        sSub += (p[SUB_LEVEL] - sSub) * smoothCoef;
        sNoise += (p[NOISE] - sNoise) * smoothCoef;
        sMaster += (p[M_MASTER] - sMaster) * smoothCoef;

        // --- Stimmen (2-fach überabgetastet) ---
        float l0 = 0.f, r0 = 0.f, l1 = 0.f, r1 = 0.f;
        for (auto& v : voices)
        {
            if (! v.active) continue;
            renderVoice (v, l0, r0, l1, r1);
            if (! v.aenv.active()) { v.active = false; v.gate = false; }
        }
        float L = downL.process (l0, l1);
        float R = downR.process (r0, r1);

        // --- Effekte ---
        throwVal += (throwTarget - throwVal) * 0.004f;
        dist.process (L, R, dsType, dsDrive, dsTone, dsMix);
        comp.process (L, R, compAmt);
        chorus.process (L, R, p[CH_RATE], p[CH_DEPTH], p[CH_MIX]);
        phaser.process (L, R, p[PH_RATE], p[PH_DEPTH], p[PH_FB], p[PH_MIX]);
        flanger.process (L, R, p[FL_RATE], p[FL_DEPTH], p[FL_FB], p[FL_MIX]);
        delay.process (L, R, dlTime, p[DL_FB], dlMix, p[DL_PING] > 0.5f, throwMode ? throwVal : 1.f);
        reverb.process (L, R, p[RV_SIZE], p[RV_DAMP], p[RV_MIX]);
        if (monoB) monoBass.process (L, R);

        // --- Master + weicher Limiter ---
        const float mg = sMaster * sMaster * 1.3f;
        L *= mg; R *= mg;
        auto soft = [] (float x)
        {
            const float a = std::fabs (x);
            if (a <= 0.75f) return x;
            const float y = 0.75f + 0.24f * fastTanh ((a - 0.75f) / 0.24f);
            return x < 0.f ? -y : y;
        };
        outL[i] = soft (L);
        outR[i] = soft (R);
    }
}
} // namespace kp

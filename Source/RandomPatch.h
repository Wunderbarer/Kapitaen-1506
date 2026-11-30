// Kapitän 1506 - Zufallsgenerator für Sounds und Arp-Muster (ohne JUCE-Abhängigkeit)
//
// Der Zufall arbeitet nicht "blind" über alle Regler, sondern innerhalb musikalischer Grenzen:
//  * RANDOM SOUND wählt zuerst einen Bass-Typ (Pluck, Sub, Saw, Square, Sync, Acid, Reese, Hollow) und
//    würfelt dann nur in Bereichen, die für diesen Typ funktionieren. Effekte bleiben dezent, Pegel ausgewogen.
//  * RANDOM ARP baut aus Rhythmus-Vorlagen, Akzenten auf den Zählzeiten, Tonleiter-Intervallen (Moll/Dorisch),
//    Motiv-Wiederholung, sparsamen Slides/Ratchets und einer Cutoff-Kurve ein Muster, das sofort groovt.
//  * VARY ARP verändert ein bestehendes Muster nur an wenigen Stellen (Variation statt Neuanfang).
#pragma once
#include "ParamSpec.h"
#include <array>
#include <cstdint>
#include <random>

namespace kp
{
namespace rnd
{
using Values = std::array<float, NUM_PARAMS>;

struct Dice
{
    std::mt19937 g;
    explicit Dice (std::uint32_t seed) : g (seed) {}
    float u (float a, float b) { return std::uniform_real_distribution<float> (a, b) (g); }
    int   i (int a, int b)     { return std::uniform_int_distribution<int> (a, b) (g); }   // inklusive b
    bool  p (float prob)       { return u (0.f, 1.f) < prob; }
    template <size_t N> int pick (const float (&w)[N])
    {
        float t = 0.f; for (float x : w) t += x;
        float r = u (0.f, t);
        for (size_t k = 0; k < N; ++k) { if (r < w[k]) return (int) k; r -= w[k]; }
        return (int) N - 1;
    }
};

enum Archetype { A_PLUCK, A_SUB, A_SAW, A_SQUARE, A_SYNC, A_ACID, A_REESE, A_HOLLOW, NUM_ARCH };

inline void randomSound (Values& v, Dice& d)
{
    auto set = [&] (int idx, float x) { v[(size_t) idx] = x; };

    // neutrale Ausgangslage für alle Klangparameter (der Arp bleibt unberührt)
    const auto def = defaultValues();
    for (int i = 0; i < ARP_ON; ++i) v[(size_t) i] = def[(size_t) i];

    static const float w[NUM_ARCH] = { 22.f, 10.f, 16.f, 14.f, 10.f, 10.f, 10.f, 8.f };
    const int a = d.pick (w);

    set (V_MODE, d.p (0.7f) ? (float) VM_MONO : (float) VM_LEGATO);
    set (V_GLIDE, d.p (0.65f) ? 0.f : d.u (0.02f, 0.12f));
    set (V_DRIFT, d.u (0.15f, 0.45f));
    set (V_VELAMP, d.u (0.3f, 0.6f));
    set (FLT_VEL, d.u (0.1f, 0.5f));
    set (FLT_KEY, d.u (0.2f, 0.6f));
    set (O1_OCT, d.p (0.8f) ? 2.f : 1.f);
    set (O2_OCT, v[O1_OCT]);
    set (FLT_TYPE, (float) F_LADDER24);
    set (NOISE, d.p (0.15f) ? d.u (0.02f, 0.08f) : 0.f);

    auto envFast = [&] (float dLo, float dHi)
    {
        set (FE_A, d.u (0.0005f, 0.003f)); set (FE_D, d.u (dLo, dHi)); set (FE_S, d.u (0.f, 0.12f)); set (FE_R, d.u (0.08f, 0.3f));
        set (AE_A, d.u (0.0005f, 0.002f)); set (AE_D, d.u (0.25f, 0.8f)); set (AE_S, d.u (0.35f, 0.8f)); set (AE_R, d.u (0.04f, 0.14f));
    };

    switch (a)
    {
        case A_PLUCK:
            set (O1_WAVE, W_SAW); set (O2_WAVE, d.p (0.5f) ? W_SAW : W_SQUARE);
            set (O2_FINE, d.u (4.f, 12.f)); set (O2_LEVEL, d.u (0.3f, 0.6f)); set (SUB_LEVEL, d.u (0.3f, 0.6f));
            set (FLT_CUT, d.u (120.f, 420.f)); set (FLT_RES, d.u (0.1f, 0.45f)); set (FLT_ENV, d.u (0.45f, 0.85f));
            set (FLT_DRIVE, d.u (0.1f, 0.4f)); envFast (0.12f, 0.45f);
            break;
        case A_SUB:
            set (O1_WAVE, d.p (0.5f) ? W_TRI : W_SINE); set (O2_WAVE, W_SINE); set (O2_LEVEL, d.u (0.f, 0.3f));
            set (O2_OCT, 3.f); set (O2_FINE, 0.f);
            set (SUB_WAVE, 2.f); set (SUB_LEVEL, d.u (0.5f, 0.8f));
            set (FLT_CUT, d.u (300.f, 900.f)); set (FLT_RES, d.u (0.f, 0.2f)); set (FLT_ENV, d.u (0.1f, 0.3f));
            envFast (0.2f, 0.6f); set (AE_S, d.u (0.8f, 1.f));
            break;
        case A_SAW:
            set (O1_WAVE, W_SAW); set (O2_WAVE, W_SAW); set (O2_FINE, d.u (5.f, 15.f)); set (O2_LEVEL, d.u (0.5f, 0.8f));
            set (SUB_LEVEL, d.u (0.2f, 0.5f));
            set (FLT_CUT, d.u (250.f, 900.f)); set (FLT_RES, d.u (0.15f, 0.4f)); set (FLT_ENV, d.u (0.3f, 0.6f));
            envFast (0.2f, 0.6f); set (FE_S, d.u (0.1f, 0.3f)); set (AE_S, d.u (0.7f, 1.f));
            if (d.p (0.3f)) { set (UNI_VOICES, 1.f); set (UNI_DETUNE, d.u (0.15f, 0.35f)); set (UNI_WIDTH, d.u (0.2f, 0.6f)); }
            break;
        case A_SQUARE:
            set (O1_WAVE, d.p (0.5f) ? W_PULSE : W_SQUARE); set (O1_PW, d.u (0.3f, 0.5f));
            set (O2_WAVE, W_SQUARE); set (O2_LEVEL, d.p (0.5f) ? 0.f : d.u (0.2f, 0.5f)); set (O2_OCT, 1.f); set (O2_FINE, d.u (0.f, 6.f));
            set (SUB_LEVEL, d.u (0.4f, 0.7f));
            set (FLT_CUT, d.u (200.f, 700.f)); set (FLT_RES, d.u (0.2f, 0.5f)); set (FLT_ENV, d.u (0.4f, 0.7f));
            envFast (0.15f, 0.4f);
            if (d.p (0.4f)) { set (LFO_PWM, d.u (0.1f, 0.3f)); set (LFO_RATE, d.u (0.3f, 1.5f)); }
            break;
        case A_SYNC:
            set (O1_WAVE, W_SAW); set (O1_LEVEL, d.u (0.3f, 0.5f));
            set (O2_WAVE, W_SAW); set (O2_SYNC, 1.f); set (O2_SEMI, (float) d.i (5, 12)); set (O2_FINE, 0.f); set (O2_LEVEL, d.u (0.7f, 1.f));
            set (SUB_LEVEL, d.u (0.35f, 0.6f));
            set (FLT_TYPE, d.p (0.5f) ? (float) F_LADDER12 : (float) F_SVF12);
            set (FLT_CUT, d.u (700.f, 2500.f)); set (FLT_RES, d.u (0.1f, 0.3f)); set (FLT_ENV, d.u (0.3f, 0.5f));
            envFast (0.2f, 0.5f);
            break;
        case A_ACID:
            set (O1_WAVE, d.p (0.6f) ? W_SAW : W_SQUARE); set (O2_LEVEL, 0.f); set (SUB_LEVEL, d.u (0.f, 0.2f));
            set (FLT_CUT, d.u (150.f, 400.f)); set (FLT_RES, d.u (0.6f, 0.85f)); set (FLT_ENV, d.u (0.5f, 0.9f));
            set (FLT_DRIVE, d.u (0.3f, 0.6f)); envFast (0.15f, 0.35f); set (FE_S, 0.f);
            set (V_GLIDE, d.u (0.05f, 0.1f));
            if (d.p (0.5f)) { set (DS_MIX, d.u (0.2f, 0.5f)); set (DS_DRIVE, d.u (0.2f, 0.5f)); }
            break;
        case A_REESE:
            set (O1_WAVE, W_SAW); set (O2_WAVE, W_SAW); set (O2_FINE, d.u (12.f, 30.f)); set (O2_LEVEL, d.u (0.6f, 0.9f));
            set (UNI_VOICES, (float) d.i (1, 2)); set (UNI_DETUNE, d.u (0.3f, 0.6f)); set (UNI_WIDTH, d.u (0.5f, 0.9f));
            set (SUB_WAVE, 2.f); set (SUB_LEVEL, d.u (0.3f, 0.5f));
            set (FLT_CUT, d.u (300.f, 800.f)); set (FLT_RES, d.u (0.1f, 0.3f)); set (FLT_ENV, d.u (0.1f, 0.3f));
            envFast (0.5f, 1.f); set (AE_S, 0.9f);
            set (CH_MIX, d.u (0.1f, 0.3f));
            break;
        default: // A_HOLLOW
            set (O1_WAVE, d.p (0.5f) ? W_TRI : W_PULSE); set (O1_PW, d.u (0.15f, 0.3f));
            set (O2_WAVE, W_TRI); set (O2_LEVEL, d.u (0.2f, 0.5f)); set (O2_SEMI, 12.f);
            set (SUB_LEVEL, d.u (0.3f, 0.5f));
            set (FLT_TYPE, d.p (0.5f) ? (float) F_SVFBP : (float) F_SVF12);
            set (FLT_CUT, d.u (400.f, 1200.f)); set (FLT_RES, d.u (0.4f, 0.7f)); set (FLT_ENV, d.u (0.3f, 0.6f));
            envFast (0.2f, 0.5f);
            break;
    }

    if (d.p (0.25f))   // langsame, taktsynchrone Filterbewegung
    {
        set (LFO_SYNC, 1.f); set (LFO_DIV, (float) d.i (8, 11)); set (LFO_SHAPE, d.p (0.5f) ? 0.f : 1.f);
        set (LFO_CUT, d.u (0.08f, 0.25f));
    }

    // Effekte: dezent
    set (M_COMP, d.u (0.2f, 0.5f));
    if (d.p (0.3f) && v[DS_MIX] <= 0.f) { set (DS_TYPE, d.p (0.8f) ? 0.f : 1.f); set (DS_DRIVE, d.u (0.2f, 0.6f)); set (DS_MIX, d.u (0.1f, 0.4f)); }
    if (d.p (0.4f) && v[CH_MIX] <= 0.f) { set (CH_MIX, d.u (0.1f, 0.35f)); set (CH_DEPTH, d.u (0.3f, 0.6f)); set (CH_RATE, d.u (0.3f, 1.f)); }
    if (d.p (0.08f)) { set (PH_MIX, d.u (0.2f, 0.5f)); set (PH_RATE, d.u (0.1f, 0.6f)); }
    if (d.p (0.05f)) { set (FL_MIX, d.u (0.15f, 0.35f)); set (FL_RATE, d.u (0.05f, 0.3f)); }
    if (d.p (0.45f))
    {
        static const float divs[4] = { 6.f, 5.f, 7.f, 3.f };   // 1/8.  1/8  1/4T  1/16.
        set (DL_SYNC, 1.f); set (DL_DIV, divs[d.i (0, 3)]); set (DL_FB, d.u (0.2f, 0.45f)); set (DL_MIX, d.u (0.08f, 0.25f));
    }
    if (d.p (0.5f)) { set (RV_MIX, d.u (0.05f, 0.18f)); set (RV_SIZE, d.u (0.3f, 0.6f)); }
    set (M_MONOBASS, 1.f);
    set (M_MASTER, 0.7f);
}

// ---------------------------------------------------------------------------------------------
inline void randomArp (Values& v, Dice& d)
{
    auto set = [&] (int idx, float x) { v[(size_t) idx] = x; };
    auto st  = [&] (int lane, int k, float x) { v[(size_t) stepParam (lane, k)] = x; };
    auto gv  = [&] (int lane, int k) { return v[(size_t) stepParam (lane, k)]; };

    static const float wSteps[3] = { 10.f, 30.f, 60.f };
    const int stepsIdx = d.pick (wSteps);
    const int steps = arpStepsFromIndex (stepsIdx);
    static const float wRate[6] = { 3.f, 15.f, 6.f, 65.f, 8.f, 3.f };     // 1/4 1/8 1/8T 1/16 1/16T 1/32
    int rate = d.pick (wRate);
    if (steps == 4 && rate == 5) rate = 3;
    static const float wMode[7] = { 14.f, 12.f, 12.f, 8.f, 8.f, 16.f, 30.f };   // Up Down UpDown Played Random Pedal Line
    const int mode = d.pick (wMode);
    static const float wOct[4] = { 55.f, 38.f, 7.f, 0.f };

    set (ARP_ON, 1.f); set (ARP_SYNC, 1.f);
    set (ARP_STEPS, (float) stepsIdx); set (ARP_RATE, (float) rate); set (ARP_MODE, (float) mode);
    set (ARP_OCT, mode == AM_LINE ? 0.f : (float) d.pick (wOct));
    set (ARP_GATE, d.u (0.75f, 1.1f));
    set (ARP_SWING, d.p (0.7f) ? 0.f : d.u (0.05f, 0.22f));
    set (ARP_ACCENT, d.u (0.35f, 0.8f));

    // --- Rhythmus ---
    static const char* const tpl[] = {
        "xxxxxxxxxxxxxxxx", "x.xxx.xxx.xxx.xx", "x.x.x.x.x.x.x.x.", "xxx.xxx.xxx.xxx.", "x.xx.xx.x.xx.xx.",
        "..x...x...x...x.", "x..x..x..x..x.x.", "xxxxxxx.xxxxxxx.", "x.xxx.x.x.xxx.x.", "xx.xx.xxxx.xx.xx",
        "x.xx.x.xx.xx.x.x", "xxxxxxxxxxxx.x.x" };
    const int nt = (int) (sizeof (tpl) / sizeof (tpl[0]));
    const char* pat = tpl[d.i (0, nt - 1)];
    if (rate == 1 || rate == 2 || rate == 0) pat = d.p (0.6f) ? tpl[0] : pat;   // langsame Raster: meist durchgehend
    for (int k = 0; k < kMaxSteps; ++k) st (LN_ON, k, pat[k] == 'x' ? 1.f : 0.f);
    for (int f = d.i (0, 2); f > 0; --f)                                          // kleine Abweichung von der Vorlage
    {
        const int k = d.i (1, steps - 1);
        st (LN_ON, k, gv (LN_ON, k) > 0.5f ? 0.f : 1.f);
    }
    bool any = false;
    for (int k = 0; k < steps; ++k) any = any || gv (LN_ON, k) > 0.5f;
    if (! any) st (LN_ON, 0, 1.f);

    // --- Velocity: Betonung auf den Zählzeiten ---
    const float base = d.u (0.58f, 0.76f);
    for (int k = 0; k < kMaxSteps; ++k)
    {
        float x = base + d.u (-0.06f, 0.06f);
        if (k % 4 == 0) x = d.u (0.9f, 1.f);
        else if (k % 2 == 0) x += 0.08f;
        st (LN_VEL, k, std::clamp (x, 0.3f, 1.f));
    }

    // --- Cutoff-Kurve ---
    const int shape = d.i (0, 5);
    const float amt = d.u (0.2f, 0.6f);
    for (int k = 0; k < kMaxSteps; ++k)
    {
        const float t = steps > 1 ? (float) (k % steps) / (float) (steps - 1) : 0.f;
        float c = 0.f;
        switch (shape)
        {
            case 1: c = (t * 2.f - 1.f) * amt; break;                    // steigend
            case 2: c = (1.f - t * 2.f) * amt; break;                    // fallend
            case 3: c = (k % 2 == 0 ? 0.5f : -0.5f) * amt; break;        // abwechselnd
            case 4: c = (k % 4 == 3 ? 1.f : -0.25f) * amt; break;        // jede 4. auf
            case 5: c = d.u (-1.f, 1.f) * amt * 0.7f; break;             // locker zufällig
            default: c = 0.f; break;
        }
        st (LN_CUT, k, std::clamp (c, -1.f, 1.f));
    }

    // --- Tonhöhe ---
    if (mode == AM_LINE)
    {
        // Motiv über 4 oder 8 Schritte, dann wiederholt; Intervalle aus Moll/Dorisch, Grundton bevorzugt
        static const float ivals[] = { 0.f, 12.f, 7.f, 10.f, 3.f, 5.f, -2.f, -5.f, 15.f, -12.f };
        static const float wInt[]  = { 46.f, 16.f, 10.f, 6.f, 5.f, 5.f, 5.f, 3.f, 2.f, 2.f };
        const int motif = steps >= 8 ? (d.p (0.5f) ? 4 : 8) : steps;
        float mot[16] = {};
        for (int k = 0; k < motif; ++k) mot[k] = k == 0 ? 0.f : ivals[d.pick (wInt)];
        for (int k = 0; k < kMaxSteps; ++k) st (LN_PITCH, k, mot[k % motif]);
        if (steps >= 8 && d.p (0.6f))                // Schluss des Musters variieren (Turnaround)
        {
            const int k = steps - 1 - d.i (0, 2);
            st (LN_PITCH, k, ivals[d.i (1, 7)]);
        }
    }
    else
        for (int k = 0; k < kMaxSteps; ++k)
            st (LN_PITCH, k, d.p (0.12f) ? 12.f : (d.p (0.04f) ? -12.f : 0.f));

    // --- Gate, Slide, Akzent, Ratchet, Chance ---
    const float gBase = d.u (0.4f, 0.65f);
    const bool line = mode == AM_LINE;
    for (int k = 0; k < kMaxSteps; ++k)
    {
        float g = gBase + d.u (-0.08f, 0.08f);
        if (d.p (0.06f)) g = 1.f;
        else if (d.p (0.1f)) g = d.u (0.18f, 0.3f);
        st (LN_GATE, k, std::clamp (g, 0.05f, 1.f));

        const bool prevOn = k > 0 && gv (LN_ON, k - 1) > 0.5f;
        st (LN_SLIDE, k, prevOn && d.p (line ? 0.12f : 0.06f) ? 1.f : 0.f);
        st (LN_ACC, k, d.p (k % 4 == 0 ? 0.35f : 0.12f) ? 1.f : 0.f);

        float r = 0.f;
        const bool fill = k >= steps - 2;
        if (d.p (fill ? 0.15f : 0.04f)) r = d.p (0.7f) ? 1.f : (float) d.i (2, 3);
        if (rate == 5 || rate == 4) r = 0.f;                   // sehr schnelle Raster: keine Ratchets
        st (LN_RATCH, k, r);

        st (LN_PROB, k, (k % 4 != 0 && d.p (0.1f)) ? d.u (0.5f, 0.85f) : 1.f);
    }

    // --- Mod-Spur ---
    static const float wDest[7] = { 25.f, 20.f, 15.f, 10.f, 10.f, 10.f, 10.f };
    const int dest = d.pick (wDest);
    set (ARP_MODDEST, (float) dest);
    set (ARP_MODAMT, d.p (0.15f) ? 0.f : d.u (0.3f, 0.8f));
    for (int k = 0; k < kMaxSteps; ++k)
    {
        float m;
        if (dest == MD_THROW) m = (k % 8 == 7 || (k % 8 == 6 && d.p (0.3f))) && d.p (0.7f) ? 1.f : 0.f;
        else m = shape == 3 ? (k % 2 == 0 ? 0.6f : -0.6f) : d.u (-0.8f, 0.8f);
        st (LN_MOD, k, m);
    }
}

// ---------------------------------------------------------------------------------------------
inline void varyArp (Values& v, Dice& d)
{
    auto st = [&] (int lane, int k, float x) { v[(size_t) stepParam (lane, k)] = x; };
    auto gv = [&] (int lane, int k) { return v[(size_t) stepParam (lane, k)]; };
    const int steps = arpStepsFromIndex ((int) std::lround (v[ARP_STEPS]));
    const bool line = (int) std::lround (v[ARP_MODE]) == AM_LINE;

    for (int n = d.i (3, 5); n > 0; --n)
    {
        const int k = d.i (1, steps - 1);
        switch (d.i (0, 7))
        {
            case 0: st (LN_ON, k, gv (LN_ON, k) > 0.5f ? 0.f : 1.f); break;
            case 1:
            {
                static const float iv[] = { 0.f, 12.f, 7.f, 10.f, 3.f, 5.f, -2.f, -12.f };
                st (LN_PITCH, k, line ? iv[d.i (0, 7)] : (gv (LN_PITCH, k) == 0.f ? 12.f : 0.f));
                break;
            }
            case 2: st (LN_ACC, k, gv (LN_ACC, k) > 0.5f ? 0.f : 1.f); break;
            case 3: st (LN_VEL, k, std::clamp (gv (LN_VEL, k) + d.u (-0.25f, 0.25f), 0.3f, 1.f)); break;
            case 4: st (LN_CUT, k, std::clamp (gv (LN_CUT, k) + d.u (-0.4f, 0.4f), -1.f, 1.f)); break;
            case 5: st (LN_SLIDE, k, gv (LN_SLIDE, k) > 0.5f ? 0.f : (gv (LN_ON, k - 1) > 0.5f ? 1.f : 0.f)); break;
            case 6: st (LN_RATCH, k, gv (LN_RATCH, k) > 0.5f ? 0.f : 1.f); break;
            default: st (LN_GATE, k, std::clamp (gv (LN_GATE, k) + d.u (-0.2f, 0.2f), 0.1f, 0.9f)); break;
        }
    }
}
} // namespace rnd
} // namespace kp

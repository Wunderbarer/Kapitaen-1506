// Kapitän 1506 - Werks-Sounds (Bank FACTORY). Ohne JUCE-Abhängigkeit, damit der Render-Test sie prüfen kann.
//
// Jeder Sound beginnt bei den Standardwerten; nur die abweichenden Werte werden gesetzt. Arp-Sounds tragen
// ihr Muster (Spuren) mit. Tipp: Arp-Sounds mit EINER Taste spielen - die Pitch-Spur schreibt die Linie.
#pragma once
#include "ParamSpec.h"
#include <array>
#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

namespace kp
{
struct FactoryPreset
{
    std::string name;
    std::array<float, NUM_PARAMS> values;
};

namespace factory
{
struct B
{
    std::array<float, NUM_PARAMS> v = defaultValues();

    B& s (int idx, float x) { v[(size_t) idx] = x; return *this; }
    // Spur aus Zeichen: 'x' = an, '.' = aus (für ON / SLIDE / ACCENT)
    B& pat (int lane, const char* p)
    {
        for (int k = 0; k < kMaxSteps && p[k] != 0; ++k) v[(size_t) stepParam (lane, k)] = p[k] == 'x' ? 1.f : 0.f;
        return *this;
    }
    // Spur aus Zahlen (fehlende Schritte behalten ihren Wert). Kürzere Listen werden wiederholt.
    B& lane (int lane, std::initializer_list<float> vals, bool repeat = true)
    {
        const std::vector<float> a (vals);
        if (a.empty()) return *this;
        for (int k = 0; k < kMaxSteps; ++k)
        {
            if (! repeat && k >= (int) a.size()) break;
            v[(size_t) stepParam (lane, k)] = a[(size_t) k % a.size()];
        }
        return *this;
    }
    B& fill (int lane, float x) { for (int k = 0; k < kMaxSteps; ++k) v[(size_t) stepParam (lane, k)] = x; return *this; }
    B& arp (int mode, int rate = 3, int stepsIdx = 2, int oct = 0)
    {
        return s (ARP_ON, 1.f).s (ARP_SYNC, 1.f).s (ARP_MODE, (float) mode).s (ARP_RATE, (float) rate)
              .s (ARP_STEPS, (float) stepsIdx).s (ARP_OCT, (float) oct);
    }
    B& dly (int div, float mix, float fb = 0.3f) { return s (DL_SYNC, 1.f).s (DL_DIV, (float) div).s (DL_MIX, mix).s (DL_FB, fb); }
    B& rev (float mix, float size = 0.45f) { return s (RV_MIX, mix).s (RV_SIZE, size); }
    B& fenv (float a, float d, float sus, float r) { return s (FE_A, a).s (FE_D, d).s (FE_S, sus).s (FE_R, r); }
    B& aenv (float a, float d, float sus, float r) { return s (AE_A, a).s (AE_D, d).s (AE_S, sus).s (AE_R, r); }
    B& filt (int type, float cut, float res, float env, float drive = 0.2f)
    {
        return s (FLT_TYPE, (float) type).s (FLT_CUT, cut).s (FLT_RES, res).s (FLT_ENV, env).s (FLT_DRIVE, drive);
    }
};

// Grund-Klänge
inline B sawPluck (float cut, float res, float env, float decay)
{
    B b;
    b.s (O1_WAVE, W_SAW).s (O2_WAVE, W_SAW).s (O2_FINE, 7.f).s (O2_LEVEL, 0.45f).s (SUB_LEVEL, 0.45f)
     .filt (F_LADDER24, cut, res, env, 0.25f).fenv (0.001f, decay, 0.05f, 0.15f).aenv (0.001f, 0.5f, 0.6f, 0.08f)
     .s (M_COMP, 0.35f);
    return b;
}
inline B squarePluck (float cut, float res, float env, float decay)
{
    B b;
    b.s (O1_WAVE, W_SQUARE).s (O2_LEVEL, 0.f).s (SUB_LEVEL, 0.6f)
     .filt (F_LADDER24, cut, res, env, 0.35f).fenv (0.001f, decay, 0.f, 0.12f).aenv (0.001f, 0.4f, 0.5f, 0.07f)
     .s (M_COMP, 0.35f);
    return b;
}
} // namespace factory

inline const std::vector<FactoryPreset>& factoryPresets()
{
    using namespace factory;
    static const std::vector<FactoryPreset> list = []
    {
        std::vector<FactoryPreset> L;
        auto add = [&] (const char* name, const B& b) { L.push_back ({ name, b.v }); };

        // ================= Spielbare Bässe (Arp aus) =================
        add ("Init", B());

        add ("Kapitaen Classic", sawPluck (260.f, 0.3f, 0.65f, 0.32f).rev (0.06f));

        add ("Neon Sub", B().s (O1_WAVE, W_TRI).s (O2_WAVE, W_SINE).s (O2_OCT, 3.f).s (O2_FINE, 0.f).s (O2_LEVEL, 0.15f)
                            .s (SUB_WAVE, 2.f).s (SUB_LEVEL, 0.7f).filt (F_LADDER24, 500.f, 0.05f, 0.15f, 0.15f)
                            .fenv (0.002f, 0.4f, 0.2f, 0.2f).aenv (0.002f, 0.6f, 0.95f, 0.12f).s (V_DRIFT, 0.2f).s (M_COMP, 0.3f));

        add ("Pulse Cruiser", B().s (O1_WAVE, W_PULSE).s (O1_PW, 0.38f).s (LFO_PWM, 0.25f).s (LFO_RATE, 0.6f)
                                 .s (O2_WAVE, W_SQUARE).s (O2_OCT, 1.f).s (O2_LEVEL, 0.3f).s (O2_FINE, 3.f).s (SUB_LEVEL, 0.5f)
                                 .filt (F_LADDER24, 420.f, 0.3f, 0.5f).fenv (0.001f, 0.28f, 0.1f, 0.15f).aenv (0.001f, 0.6f, 0.75f, 0.1f)
                                 .s (CH_MIX, 0.25f).s (CH_DEPTH, 0.5f).s (M_COMP, 0.3f));

        add ("Rubber Square", squarePluck (180.f, 0.55f, 0.7f, 0.22f).s (SUB_LEVEL, 0.6f).aenv (0.001f, 0.4f, 0.5f, 0.07f));

        add ("Reese 1986", B().s (O1_WAVE, W_SAW).s (O2_WAVE, W_SAW).s (O2_FINE, 18.f).s (O2_LEVEL, 0.75f)
                              .s (UNI_VOICES, 2.f).s (UNI_DETUNE, 0.45f).s (UNI_WIDTH, 0.7f).s (SUB_WAVE, 2.f).s (SUB_LEVEL, 0.4f)
                              .filt (F_LADDER24, 650.f, 0.2f, 0.2f).fenv (0.003f, 0.8f, 0.4f, 0.3f).aenv (0.002f, 0.8f, 0.9f, 0.15f)
                              .s (V_MODE, VM_LEGATO).s (V_GLIDE, 0.05f).s (CH_MIX, 0.2f).s (M_COMP, 0.35f));

        add ("Sync Blade", B().s (O1_WAVE, W_SAW).s (O1_LEVEL, 0.4f).s (O2_WAVE, W_SAW).s (O2_SYNC, 1.f).s (O2_SEMI, 9.f)
                              .s (O2_FINE, 0.f).s (O2_LEVEL, 0.85f).s (SUB_LEVEL, 0.5f)
                              .filt (F_LADDER12, 1500.f, 0.2f, 0.45f).fenv (0.001f, 0.35f, 0.15f, 0.2f).aenv (0.001f, 0.5f, 0.7f, 0.1f)
                              .s (DS_MIX, 0.15f).s (DS_DRIVE, 0.3f).s (M_COMP, 0.35f));

        add ("Darkwave Drive", B().s (O1_WAVE, W_SAW).s (O2_WAVE, W_SQUARE).s (O2_OCT, 1.f).s (O2_LEVEL, 0.4f).s (O2_FINE, 4.f)
                                  .s (SUB_LEVEL, 0.45f).filt (F_LADDER24, 350.f, 0.35f, 0.6f, 0.7f)
                                  .fenv (0.001f, 0.3f, 0.15f, 0.15f).aenv (0.001f, 0.5f, 0.7f, 0.08f)
                                  .s (DS_MIX, 0.45f).s (DS_DRIVE, 0.5f).s (DS_TONE, 0.5f).s (M_COMP, 0.5f));

        add ("Velvet Deep", B().s (O1_WAVE, W_SAW).s (O2_WAVE, W_TRI).s (O2_OCT, 1.f).s (O2_LEVEL, 0.5f).s (O2_FINE, 2.f)
                               .s (SUB_LEVEL, 0.35f).filt (F_SVF12, 380.f, 0.15f, 0.35f, 0.15f)
                               .fenv (0.002f, 0.5f, 0.2f, 0.25f).aenv (0.002f, 0.7f, 0.9f, 0.14f).rev (0.08f));

        add ("Hollow Band", B().s (O1_WAVE, W_PULSE).s (O1_PW, 0.2f).s (O2_WAVE, W_TRI).s (O2_SEMI, 12.f).s (O2_FINE, 0.f)
                               .s (O2_LEVEL, 0.35f).s (SUB_LEVEL, 0.45f).filt (F_SVFBP, 700.f, 0.55f, 0.45f, 0.2f)
                               .fenv (0.001f, 0.3f, 0.1f, 0.15f).aenv (0.001f, 0.5f, 0.7f, 0.1f).s (M_COMP, 0.35f).s (M_MASTER, 0.8f));

        add ("Glide Lead Bass", B().s (V_MODE, VM_LEGATO).s (V_GLIDE, 0.12f).s (O1_WAVE, W_SAW).s (O2_WAVE, W_SAW).s (O2_OCT, 3.f)
                                   .s (O2_LEVEL, 0.35f).s (O2_FINE, 5.f).s (SUB_LEVEL, 0.35f).filt (F_LADDER24, 900.f, 0.25f, 0.35f)
                                   .fenv (0.003f, 0.5f, 0.35f, 0.2f).aenv (0.002f, 0.6f, 1.f, 0.12f).dly (5, 0.12f, 0.3f));

        add ("Poly Stack", B().s (V_MODE, VM_POLY).s (UNI_VOICES, 1.f).s (UNI_DETUNE, 0.25f).s (UNI_WIDTH, 0.6f)
                              .s (O1_WAVE, W_SAW).s (O2_WAVE, W_SQUARE).s (O2_LEVEL, 0.4f).s (SUB_LEVEL, 0.25f)
                              .filt (F_LADDER24, 1100.f, 0.2f, 0.3f).fenv (0.003f, 0.6f, 0.3f, 0.3f).aenv (0.003f, 0.8f, 0.8f, 0.25f)
                              .s (CH_MIX, 0.3f).rev (0.12f).s (M_MASTER, 0.6f));

        // ================= Arp-Sounds =================
        add ("Outrun Octaves", sawPluck (230.f, 0.35f, 0.7f, 0.2f).arp (AM_PEDAL)
                                  .lane (LN_CUT, { 0.f, 0.2f }).pat (LN_ACC, "x.......x.......").dly (6, 0.12f, 0.3f).rev (0.08f));

        add ("Night Drive 16th", sawPluck (260.f, 0.3f, 0.6f, 0.22f).arp (AM_UP, 3, 2, 1)
                                    .lane (LN_CUT, { -0.4f, -0.35f, -0.3f, -0.25f, -0.2f, -0.15f, -0.1f, -0.05f, 0.f, 0.05f, 0.1f, 0.15f, 0.2f, 0.25f, 0.3f, 0.4f })
                                    .pat (LN_ACC, "x...x...x...x...").dly (3, 0.1f, 0.3f).rev (0.07f));

        add ("Munich Pump", squarePluck (300.f, 0.3f, 0.7f, 0.15f).s (O2_LEVEL, 0.35f).s (O2_WAVE, W_SAW).arp (AM_LINE)
                               .lane (LN_PITCH, { 0, 0, 12, 0, 0, 12, 0, 10, 0, 0, 12, 0, 0, 12, 7, 10 })
                               .fill (LN_GATE, 0.35f).dly (6, 0.1f, 0.25f));

        add ("Gallop Runner", sawPluck (280.f, 0.3f, 0.6f, 0.24f).arp (AM_LINE).pat (LN_ON, "x.xxx.xxx.xxx.xx")
                                 .lane (LN_PITCH, { 0, 0, 0, 0, 0, 0, 0, 0, -4, -4, -4, -4, -2, -2, -2, -2 })
                                 .lane (LN_VEL, { 1.f, 0.5f, 0.7f, 0.75f }).pat (LN_ACC, "x...x...x...x...").rev (0.06f));

        add ("Laser Grid", B().s (O1_WAVE, W_SAW).s (O1_LEVEL, 0.4f).s (O2_WAVE, W_SAW).s (O2_SYNC, 1.f).s (O2_SEMI, 7.f)
                              .s (O2_FINE, 0.f).s (O2_LEVEL, 0.8f).s (SUB_LEVEL, 0.5f)
                              .filt (F_LADDER12, 900.f, 0.25f, 0.5f).fenv (0.001f, 0.2f, 0.f, 0.1f).aenv (0.001f, 0.3f, 0.4f, 0.06f)
                              .arp (AM_UP, 3, 2, 1).lane (LN_CUT, { -0.3f, -0.3f, -0.3f, 0.5f }).lane (LN_RATCH, { 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 3 })
                              .s (ARP_MODDEST, MD_PW).dly (5, 0.1f, 0.35f).s (M_COMP, 0.35f));

        add ("Acid Harbor", B().s (O1_WAVE, W_SAW).s (O2_LEVEL, 0.f).s (SUB_LEVEL, 0.15f)
                               .filt (F_LADDER24, 220.f, 0.75f, 0.75f, 0.45f).fenv (0.001f, 0.25f, 0.f, 0.1f).aenv (0.001f, 0.4f, 0.6f, 0.06f)
                               .s (V_GLIDE, 0.07f).arp (AM_LINE).s (ARP_ACCENT, 0.7f)
                               .lane (LN_PITCH, { 0, 0, 12, 0, 3, 0, 15, 0, 0, 10, 0, 12, 7, 0, 5, 3 })
                               .pat (LN_SLIDE, "...x...x....x...").pat (LN_ACC, "x...x...x....x..")
                               .lane (LN_GATE, { 0.5f, 0.45f, 0.6f, 0.5f })
                               .s (DS_MIX, 0.3f).s (DS_DRIVE, 0.35f).dly (6, 0.1f, 0.3f).s (M_COMP, 0.4f));

        add ("VHS Offbeat", squarePluck (400.f, 0.25f, 0.45f, 0.3f).s (SUB_LEVEL, 0.7f).arp (AM_LINE).pat (LN_ON, "..x...x...x...x.")
                               .lane (LN_PITCH, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 12, 0 }).fill (LN_GATE, 0.8f)
                               .s (CH_MIX, 0.3f).s (CH_DEPTH, 0.6f));

        add ("Chrome Chase", sawPluck (600.f, 0.2f, 0.4f, 0.25f).arp (AM_UPDOWN, 3, 2, 1).pat (LN_ACC, "x...x...x...x...")
                                .s (CH_MIX, 0.2f).dly (5, 0.1f, 0.3f));

        add ("Turbo Ratchet", squarePluck (260.f, 0.4f, 0.6f, 0.18f).arp (AM_LINE)
                                 .lane (LN_PITCH, { 0, 0, 12, 0, 0, 0, 12, 0, 0, 0, 12, 0, 0, 7, 10, 12 })
                                 .lane (LN_RATCH, { 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2, 3 }).fill (LN_GATE, 0.45f));

        add ("Midnight Throw", sawPluck (300.f, 0.3f, 0.6f, 0.25f).arp (AM_LINE)
                                  .lane (LN_PITCH, { 0, 0, 0, 12, 0, 0, 7, 0, 0, 0, 0, 12, 0, 10, 0, 7 })
                                  .s (ARP_MODDEST, MD_THROW).s (ARP_MODAMT, 0.6f)
                                  .lane (LN_MOD, { 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1 })
                                  .s (DL_SYNC, 1.f).s (DL_DIV, 6.f).s (DL_FB, 0.45f).s (DL_MIX, 0.f).rev (0.1f));

        add ("Triplet Drift", sawPluck (350.f, 0.3f, 0.5f, 0.3f).arp (AM_UP, 4, 2, 1).s (UNI_VOICES, 1.f).s (UNI_WIDTH, 0.5f)
                                 .pat (LN_ACC, "x.....x.....x...").dly (6, 0.12f, 0.35f).rev (0.1f));

        add ("Darkwave Pulse", B().s (O1_WAVE, W_SAW).s (O2_WAVE, W_SQUARE).s (O2_OCT, 1.f).s (O2_LEVEL, 0.4f).s (SUB_LEVEL, 0.45f)
                                  .filt (F_LADDER24, 300.f, 0.35f, 0.6f, 0.5f).fenv (0.001f, 0.2f, 0.f, 0.1f).aenv (0.001f, 0.35f, 0.5f, 0.06f)
                                  .arp (AM_LINE).lane (LN_PITCH, { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, -2, -2 })
                                  .s (ARP_MODDEST, MD_DRIVE).s (ARP_MODAMT, 0.6f).lane (LN_MOD, { 0.8f, -0.4f, 0.2f, -0.4f })
                                  .s (DS_MIX, 0.35f).s (DS_DRIVE, 0.45f).s (M_COMP, 0.5f));

        add ("Coastline Sway", B().s (O1_WAVE, W_SAW).s (O2_WAVE, W_TRI).s (O2_OCT, 1.f).s (O2_LEVEL, 0.5f).s (SUB_LEVEL, 0.35f)
                                  .filt (F_SVF12, 420.f, 0.2f, 0.4f).fenv (0.002f, 0.35f, 0.1f, 0.2f).aenv (0.002f, 0.6f, 0.7f, 0.15f)
                                  .arp (AM_PEDAL, 1, 1, 0).s (ARP_SWING, 0.18f).fill (LN_GATE, 0.6f).dly (6, 0.15f, 0.35f).rev (0.15f, 0.6f));

        add ("Synthwave Funk", sawPluck (330.f, 0.4f, 0.65f, 0.15f).arp (AM_LINE).pat (LN_ON, "x.xx.x.xx.x.x.xx")
                                  .lane (LN_PITCH, { 0, 0, 12, 0, 0, 10, 0, 12, 0, 0, 7, 0, 0, 12, 10, 7 })
                                  .lane (LN_VEL, { 1.f, 0.4f, 0.8f, 0.5f, 0.9f, 0.6f, 0.4f, 0.7f })
                                  .lane (LN_PROB, { 1.f, 1.f, 1.f, 0.6f, 1.f, 1.f, 1.f, 0.7f }).fill (LN_GATE, 0.4f));

        add ("Pedal Motor", sawPluck (300.f, 0.25f, 0.55f, 0.22f).arp (AM_PEDAL, 3, 2, 0).pat (LN_ACC, "x...x...x...x...")
                               .lane (LN_CUT, { 0.f, -0.2f, 0.1f, -0.2f }).dly (3, 0.08f, 0.25f));

        add ("Neon Chance", B().s (O1_WAVE, W_SAW).s (O2_WAVE, W_SAW).s (O2_FINE, 14.f).s (O2_LEVEL, 0.6f).s (UNI_VOICES, 1.f)
                               .s (UNI_DETUNE, 0.3f).s (UNI_WIDTH, 0.6f).s (SUB_LEVEL, 0.35f)
                               .filt (F_LADDER24, 450.f, 0.25f, 0.45f).fenv (0.002f, 0.3f, 0.1f, 0.15f).aenv (0.001f, 0.5f, 0.6f, 0.1f)
                               .arp (AM_UP, 3, 2, 1).lane (LN_PROB, { 1.f, 0.6f, 0.85f, 0.6f }).dly (6, 0.12f, 0.3f).rev (0.1f));

        add ("Tie Walker", B().s (O1_WAVE, W_SAW).s (O2_WAVE, W_SAW).s (O2_FINE, 6.f).s (O2_LEVEL, 0.5f).s (SUB_LEVEL, 0.4f)
                              .filt (F_LADDER24, 500.f, 0.25f, 0.4f).fenv (0.002f, 0.4f, 0.2f, 0.2f).aenv (0.002f, 0.6f, 0.85f, 0.12f)
                              .s (V_GLIDE, 0.08f).arp (AM_LINE, 1, 1)
                              .lane (LN_PITCH, { 0, 0, 3, 5, 5, 7, 10, 12 }).lane (LN_GATE, { 1.f, 0.5f, 0.5f, 1.f, 0.5f, 0.5f, 0.5f, 0.5f })
                              .pat (LN_SLIDE, "..x..x..").rev (0.08f));

        add ("Arcade Bounce", squarePluck (350.f, 0.35f, 0.55f, 0.2f).arp (AM_LINE, 3, 0).lane (LN_PITCH, { 0, 12, 0, 7 })
                                 .lane (LN_VEL, { 1.f, 0.6f, 0.8f, 0.6f }));

        add ("Retro Cop Show", squarePluck (320.f, 0.45f, 0.6f, 0.2f).s (O2_LEVEL, 0.3f).s (O2_WAVE, W_SAW).arp (AM_LINE)
                                  .pat (LN_ON, "x.x.x.xxx.x.x.xx")
                                  .lane (LN_PITCH, { 0, 0, 0, 0, 0, 0, 3, 5, 0, 0, 0, 0, 0, 0, -2, -5 })
                                  .s (CH_MIX, 0.2f).dly (6, 0.08f, 0.25f));

        add ("Neon Random", sawPluck (380.f, 0.3f, 0.55f, 0.2f).arp (AM_RANDOM, 3, 2, 1).pat (LN_ACC, "x..x..x...x..x..")
                               .dly (6, 0.15f, 0.35f).rev (0.08f));

        add ("Cyber Sequence", sawPluck (280.f, 0.35f, 0.6f, 0.2f).arp (AM_LINE).lane (LN_PITCH, { 0, 12 })
                                  .s (ARP_MODDEST, MD_RES).s (ARP_MODAMT, 0.7f)
                                  .lane (LN_MOD, { -0.6f, -0.4f, -0.2f, 0.f, 0.2f, 0.4f, 0.6f, 0.8f, 0.6f, 0.4f, 0.2f, 0.f, -0.2f, -0.4f, -0.6f, -0.8f })
                                  .lane (LN_CUT, { 0.f, 0.15f }).dly (5, 0.1f, 0.3f));

        add ("Sunset Glide", B().s (V_GLIDE, 0.09f).s (O1_WAVE, W_SAW).s (O2_WAVE, W_SAW).s (O2_FINE, 8.f).s (O2_LEVEL, 0.55f)
                                .s (SUB_LEVEL, 0.4f).filt (F_LADDER24, 600.f, 0.3f, 0.35f).fenv (0.002f, 0.45f, 0.3f, 0.2f)
                                .aenv (0.002f, 0.6f, 0.9f, 0.15f).arp (AM_LINE, 1, 1)
                                .lane (LN_PITCH, { 0, 0, 7, 5, 3, 3, 0, -2 }).pat (LN_SLIDE, "..xx..x.").fill (LN_GATE, 0.7f)
                                .dly (6, 0.14f, 0.35f).rev (0.12f, 0.6f));

        return L;
    }();
    return list;
}
} // namespace kp

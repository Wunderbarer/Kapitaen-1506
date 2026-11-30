// Kapitän 1506 - erzeugt die Soundbank "Kapitaen 99 Sounds.kap1506bank" (ohne JUCE)
//   make_bank <ausgabedatei>
// Die 99 Sounds sind so verteilt, dass jede Klang- und Arp-Möglichkeit mindestens einmal sinnvoll vorkommt:
// alle Wellenformen, Oktavlagen, Sub-Typen, Unison 1-4, alle Filtertypen, alle LFO-Formen und -Ziele,
// MONO/LEGATO/POLY, alle Effekte, alle Arp-Modi, Raster, Schrittzahlen, Oktaven und Mod-Ziele.
#include "../Source/Presets.h"
#include <cstdio>
#include <string>
#include <vector>

using namespace kp;
using namespace kp::factory;

namespace
{
struct Entry { std::string name; B b; };
std::vector<Entry> bank;
void add (const char* n, const B& b) { bank.push_back ({ n, b }); }

// ---------------- Grundklänge ----------------
B saw (float cut, float res, float env, float dec) { return sawPluck (cut, res, env, dec); }
B sq (float cut, float res, float env, float dec)  { return squarePluck (cut, res, env, dec); }
B sub (int o1Wave, float cut)
{
    B b; b.s (O1_WAVE, (float) o1Wave).s (O2_WAVE, W_SINE).s (O2_OCT, 3.f).s (O2_FINE, 0.f).s (O2_LEVEL, 0.12f)
         .s (SUB_WAVE, 2.f).s (SUB_LEVEL, 0.7f).filt (F_LADDER24, cut, 0.05f, 0.15f, 0.15f)
         .fenv (0.002f, 0.4f, 0.2f, 0.2f).aenv (0.002f, 0.6f, 0.95f, 0.12f).s (V_DRIFT, 0.2f).s (M_COMP, 0.3f);
    return b;
}
B fat (float cut, float res, float env, float dec)
{
    B b; b.s (O1_WAVE, W_SAW).s (O2_WAVE, W_SAW).s (O2_FINE, 9.f).s (O2_LEVEL, 0.7f).s (SUB_LEVEL, 0.4f)
         .filt (F_LADDER24, cut, res, env, 0.3f).fenv (0.002f, dec, 0.25f, 0.2f).aenv (0.001f, 0.7f, 0.9f, 0.1f).s (M_COMP, 0.35f);
    return b;
}
B pulse (float pw, float cut, float res, float env, float dec)
{
    B b; b.s (O1_WAVE, W_PULSE).s (O1_PW, pw).s (O2_WAVE, W_SQUARE).s (O2_OCT, 1.f).s (O2_LEVEL, 0.3f).s (O2_FINE, 3.f)
         .s (SUB_LEVEL, 0.5f).filt (F_LADDER24, cut, res, env, 0.25f).fenv (0.001f, dec, 0.1f, 0.15f)
         .aenv (0.001f, 0.6f, 0.75f, 0.1f).s (M_COMP, 0.3f);
    return b;
}
B sync (int semi, float cut, int ftype, float dec)
{
    B b; b.s (O1_WAVE, W_SAW).s (O1_LEVEL, 0.4f).s (O2_WAVE, W_SAW).s (O2_SYNC, 1.f).s (O2_SEMI, (float) semi)
         .s (O2_FINE, 0.f).s (O2_LEVEL, 0.85f).s (SUB_LEVEL, 0.5f).filt (ftype, cut, 0.2f, 0.45f)
         .fenv (0.001f, dec, 0.15f, 0.2f).aenv (0.001f, 0.5f, 0.7f, 0.1f).s (M_COMP, 0.35f);
    return b;
}
B acid (int wave, float cut, float res, float env)
{
    B b; b.s (O1_WAVE, (float) wave).s (O2_LEVEL, 0.f).s (SUB_LEVEL, 0.15f)
         .filt (F_LADDER24, cut, res, env, 0.45f).fenv (0.001f, 0.25f, 0.f, 0.1f).aenv (0.001f, 0.4f, 0.6f, 0.06f)
         .s (V_GLIDE, 0.07f).s (M_COMP, 0.4f);
    return b;
}
B reese (int uniIdx, float det, float width, float cut)
{
    B b; b.s (O1_WAVE, W_SAW).s (O2_WAVE, W_SAW).s (O2_FINE, 18.f).s (O2_LEVEL, 0.75f)
         .s (UNI_VOICES, (float) uniIdx).s (UNI_DETUNE, det).s (UNI_WIDTH, width).s (SUB_WAVE, 2.f).s (SUB_LEVEL, 0.4f)
         .filt (F_LADDER24, cut, 0.2f, 0.2f).fenv (0.003f, 0.8f, 0.4f, 0.3f).aenv (0.002f, 0.8f, 0.9f, 0.15f)
         .s (V_MODE, VM_LEGATO).s (V_GLIDE, 0.05f).s (CH_MIX, 0.15f).s (M_COMP, 0.35f);
    return b;
}
B hollow (int wave, int ftype, float cut, float res)
{
    B b; b.s (O1_WAVE, (float) wave).s (O1_PW, 0.2f).s (O2_WAVE, W_TRI).s (O2_SEMI, 12.f).s (O2_FINE, 0.f)
         .s (O2_LEVEL, 0.35f).s (SUB_LEVEL, 0.45f).filt (ftype, cut, res, 0.45f, 0.2f)
         .fenv (0.001f, 0.3f, 0.1f, 0.15f).aenv (0.001f, 0.5f, 0.7f, 0.1f).s (M_COMP, 0.35f).s (M_MASTER, 0.8f);
    return b;
}
B dark (float cut, float drive, int dsType, float dsMix)
{
    B b; b.s (O1_WAVE, W_SAW).s (O2_WAVE, W_SQUARE).s (O2_OCT, 1.f).s (O2_LEVEL, 0.4f).s (O2_FINE, 4.f).s (SUB_LEVEL, 0.45f)
         .filt (F_LADDER24, cut, 0.35f, 0.6f, drive).fenv (0.001f, 0.3f, 0.15f, 0.15f).aenv (0.001f, 0.5f, 0.7f, 0.08f)
         .s (DS_TYPE, (float) dsType).s (DS_MIX, dsMix).s (DS_DRIVE, 0.5f).s (DS_TONE, 0.5f).s (M_COMP, 0.5f);
    return b;
}
B lead (float glide, float cut, int o2Oct)
{
    B b; b.s (V_MODE, VM_LEGATO).s (V_GLIDE, glide).s (O1_WAVE, W_SAW).s (O2_WAVE, W_SAW).s (O2_OCT, (float) o2Oct)
         .s (O2_LEVEL, 0.35f).s (O2_FINE, 5.f).s (SUB_LEVEL, 0.35f).filt (F_LADDER24, cut, 0.25f, 0.35f)
         .fenv (0.003f, 0.5f, 0.35f, 0.2f).aenv (0.002f, 0.6f, 1.f, 0.12f);
    return b;
}

// ---------------- Arp-Linien und Rhythmen ----------------
const std::initializer_list<float> L_OUTRUN = { 0, 0, 12, 0, 0, 0, 12, 0, -2, -2, 10, -2, -4, -4, 8, -4 };
const std::initializer_list<float> L_PROG   = { 0, 0, 0, 0, 0, 0, 0, 0, -4, -4, -4, -4, -2, -2, -2, -2 };
const std::initializer_list<float> L_NIGHT  = { 0, 0, 0, 12, 0, 0, 7, 0, 0, 0, 0, 12, 0, 10, 0, 7 };
const std::initializer_list<float> L_ACID   = { 0, 0, 12, 0, 3, 0, 15, 0, 0, 10, 0, 12, 7, 0, 5, 3 };
const std::initializer_list<float> L_BOUNCE = { 0, 12, 7, 12, 0, 12, 10, 12 };
const std::initializer_list<float> L_WALK   = { 0, 0, 3, 5, 7, 5, 3, 0 };
const std::initializer_list<float> L_FALL   = { 0, -5, 0, -2, 0, 3, 0, 5 };
const std::initializer_list<float> L_COP    = { 0, 0, 0, 0, 0, 0, 3, 5, 0, 0, 0, 0, 0, 0, -2, -5 };
const std::initializer_list<float> L_TRI    = { 0, 7, 12, 7 };
const std::initializer_list<float> L_PAIRS  = { 0, 0, 12, 12, 0, 0, 10, 10, 0, 0, 7, 7, 0, 0, 5, 5 };
const std::initializer_list<float> L_OCTUP  = { 0, 12, 0, 15, 0, 12, 0, 10 };
const std::initializer_list<float> L_MINOR  = { 0, 0, -2, 0, 3, 0, -2, 0 };
const std::initializer_list<float> L_FUNK   = { 0, 0, 12, 0, 0, 10, 0, 12, 0, 0, 7, 0, 0, 12, 10, 7 };
const std::initializer_list<float> L_PHRYG  = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, -2, -2 };
const std::initializer_list<float> L_SUNSET = { 0, 0, 7, 5, 3, 3, 0, -2 };
const std::initializer_list<float> L_ROOT12 = { 0, 12 };

const char* R_ALL    = "xxxxxxxxxxxxxxxx";
const char* R_GALLOP = "x.xxx.xxx.xxx.xx";
const char* R_8TH    = "x.x.x.x.x.x.x.x.";
const char* R_OFF    = "..x...x...x...x.";
const char* R_TRES   = "x..x..x..x..x.x.";
const char* R_THREE  = "xxx.xxx.xxx.xxx.";
const char* R_FUNK   = "x.xx.x.xx.xx.x.x";
const char* R_DRIVE2 = "xx.xx.xxxx.xx.xx";
const char* R_SYNC   = "x.xxx.x.x.xxx.x.";
const char* A_BEAT   = "x...x...x...x...";
const char* A_BAR    = "x.......x.......";
const char* A_SYNCO  = "x..x..x...x..x..";
} // namespace

static void build()
{
    // ===================== PLUCKS =====================
    add ("Pluck Outrun",        saw (240.f, 0.32f, 0.7f, 0.2f).arp (AM_LINE).lane (LN_PITCH, L_OUTRUN).pat (LN_ACC, A_BEAT).dly (6, 0.12f).rev (0.08f));
    add ("Pluck Night Grid",    saw (280.f, 0.3f, 0.6f, 0.22f).arp (AM_UP, 3, 2, 1).lane (LN_CUT, { -0.4f, -0.2f, 0.f, 0.2f }).dly (3, 0.1f));
    add ("Pluck Neon Octave",   saw (230.f, 0.35f, 0.7f, 0.18f).s (LFO_SYNC, 1.f).s (LFO_DIV, 6.f).s (LFO_CUT, 0.1f).arp (AM_PEDAL).lane (LN_CUT, { 0.f, 0.25f }).pat (LN_ACC, A_BAR).dly (6, 0.12f));
    add ("Pluck Glass Edge",    saw (420.f, 0.45f, 0.5f, 0.15f).s (O2_WAVE, W_TRI).s (O2_OCT, 3.f).s (O2_LEVEL, 0.35f).arp (AM_UPDOWN, 3, 2, 1).s (CH_MIX, 0.2f).dly (2, 0.08f));
    add ("Pluck Funk Machine",  saw (330.f, 0.4f, 0.65f, 0.15f).arp (AM_LINE).pat (LN_ON, R_FUNK).lane (LN_PITCH, L_FUNK)
                                    .lane (LN_VEL, { 1.f, 0.4f, 0.8f, 0.5f, 0.9f, 0.6f, 0.4f, 0.7f }).lane (LN_PROB, { 1.f, 1.f, 1.f, 0.6f }).fill (LN_GATE, 0.4f).s (ARP_SWING, 0.12f));
    add ("Pluck Gallop",        saw (280.f, 0.3f, 0.6f, 0.24f).arp (AM_LINE).pat (LN_ON, R_GALLOP).lane (LN_PITCH, L_PROG).lane (LN_VEL, { 1.f, 0.5f, 0.7f, 0.75f }).pat (LN_ACC, A_BEAT));
    add ("Pluck Short Fuse",    saw (180.f, 0.5f, 0.85f, 0.09f).fenv (0.0005f, 0.09f, 0.f, 0.05f).arp (AM_LINE).lane (LN_PITCH, L_NIGHT).fill (LN_GATE, 0.3f));
    add ("Pluck Velocity Wave", saw (300.f, 0.35f, 0.55f, 0.2f).s (FLT_VEL, 0.9f).s (V_VELAMP, 0.7f).arp (AM_LINE)
                                    .lane (LN_VEL, { 1.f, 0.3f, 0.5f, 0.3f, 0.8f, 0.3f, 0.5f, 0.3f, 0.9f, 0.3f, 0.6f, 0.4f, 1.f, 0.5f, 0.7f, 0.9f }).lane (LN_PITCH, L_ROOT12));
    add ("Pluck Swing Coast",   saw (350.f, 0.3f, 0.5f, 0.25f).arp (AM_PEDAL, 1, 1).s (ARP_SWING, 0.2f).fill (LN_GATE, 0.6f).dly (6, 0.15f, 0.35f).rev (0.12f, 0.6f));
    add ("Pluck Triplet Cruise", saw (340.f, 0.3f, 0.5f, 0.28f).arp (AM_UP, 4, 2, 1).pat (LN_ACC, "x.....x.....x...").dly (4, 0.12f, 0.35f).rev (0.08f));
    add ("Pluck Random Lights", saw (380.f, 0.3f, 0.55f, 0.2f).arp (AM_RANDOM, 3, 2, 2).pat (LN_ACC, A_SYNCO).dly (6, 0.15f, 0.35f).rev (0.08f));

    // ===================== SUB / DEEP =====================
    add ("Sub Neon Floor",      sub (W_TRI, 500.f));
    add ("Sub Pure Sine",       sub (W_SINE, 400.f).s (SUB_LEVEL, 0.5f).s (O2_LEVEL, 0.f).s (M_MASTER, 0.75f).s (M_MASTER, 0.65f));
    add ("Sub Deep Two",        sub (W_TRI, 350.f).s (SUB_WAVE, 3.f).s (SUB_LEVEL, 0.6f));
    add ("Sub Square Floor",    sub (W_SQUARE, 260.f).s (SUB_WAVE, 1.f).s (SUB_LEVEL, 0.45f).s (FLT_ENV, 0.25f));
    add ("Sub Offbeat",         sub (W_TRI, 600.f).arp (AM_LINE).pat (LN_ON, R_OFF).fill (LN_GATE, 0.8f).lane (LN_PITCH, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 12, 0 }));
    add ("Sub Low Octave",         sub (W_SINE, 700.f).s (O1_OCT, 1.f).s (O2_OCT, 2.f).s (O2_LEVEL, 0.25f).s (SUB_LEVEL, 0.3f));
    add ("Sub Eighths",         sub (W_TRI, 450.f).fenv (0.001f, 0.2f, 0.f, 0.1f).s (FLT_ENV, 0.35f).arp (AM_LINE, 1, 1).lane (LN_PITCH, L_MINOR).fill (LN_GATE, 0.7f));
    add ("Sub Breath",          sub (W_TRI, 520.f).s (NOISE, 0.06f).s (FLT_HPF, 30.f).rev (0.06f));

    // ===================== SAW / FAT =====================
    add ("Fat Midnight",        fat (420.f, 0.25f, 0.4f, 0.5f).rev (0.06f));
    add ("Fat Turbo 16",        fat (320.f, 0.3f, 0.55f, 0.25f).s (LFO_SYNC, 1.f).s (LFO_DIV, 4.f).s (LFO_CUT, 0.08f).arp (AM_LINE).lane (LN_PITCH, L_OUTRUN).fill (LN_GATE, 0.45f).dly (3, 0.08f));
    add ("Fat Unison Stack",    fat (500.f, 0.2f, 0.35f, 0.5f).s (UNI_VOICES, 1.f).s (UNI_DETUNE, 0.25f).s (UNI_WIDTH, 0.5f).s (LFO_SYNC, 1.f).s (LFO_DIV, 9.f).s (LFO_SHAPE, 1.f).s (LFO_CUT, 0.1f));
    add ("Fat Brass Bass",      fat (700.f, 0.15f, 0.45f, 0.4f).fenv (0.03f, 0.4f, 0.4f, 0.2f).aenv (0.01f, 0.6f, 0.9f, 0.12f).s (CH_MIX, 0.15f));
    add ("Fat 16 Foot Wall",    fat (380.f, 0.25f, 0.5f, 0.35f).s (O1_OCT, 1.f).s (O2_OCT, 2.f).s (SUB_LEVEL, 0.2f));
    add ("Fat Pairs",           fat (300.f, 0.35f, 0.6f, 0.22f).arp (AM_LINE).lane (LN_PITCH, L_PAIRS).pat (LN_ACC, A_BEAT).dly (6, 0.1f));
    add ("Fat Three Step",      fat (340.f, 0.3f, 0.55f, 0.2f).arp (AM_LINE).pat (LN_ON, R_THREE).lane (LN_PITCH, L_PROG).dly (5, 0.1f));
    add ("Fat Updown Chase",    fat (450.f, 0.25f, 0.45f, 0.25f).arp (AM_UPDOWN, 3, 2, 2).pat (LN_ACC, A_BEAT).s (CH_MIX, 0.2f).dly (1, 0.08f));
    add ("Fat Slow Filter",     fat (260.f, 0.3f, 0.3f, 1.2f).s (LFO_SYNC, 1.f).s (LFO_DIV, 11.f).s (LFO_SHAPE, 1.f).s (LFO_CUT, 0.25f));
    add ("Fat Down Runner",     fat (360.f, 0.3f, 0.5f, 0.2f).arp (AM_DOWN, 3, 2, 1).pat (LN_ON, R_DRIVE2).pat (LN_ACC, A_BEAT).dly (3, 0.08f));

    // ===================== SQUARE / PULSE =====================
    add ("Pulse Cruiser",       pulse (0.38f, 420.f, 0.3f, 0.5f, 0.28f).s (LFO_PWM, 0.25f).s (LFO_RATE, 0.6f).s (CH_MIX, 0.25f));
    add ("Pulse Arcade",        sq (350.f, 0.35f, 0.55f, 0.2f).arp (AM_LINE, 3, 0).lane (LN_PITCH, { 0, 12, 0, 7 }).lane (LN_VEL, { 1.f, 0.6f, 0.8f, 0.6f }));
    add ("Pulse Narrow Bite",   pulse (0.12f, 520.f, 0.3f, 0.45f, 0.25f).s (SUB_LEVEL, 0.6f).s (O2_WAVE, W_PULSE));
    add ("Pulse PW Sequence",   pulse (0.5f, 380.f, 0.3f, 0.5f, 0.2f).arp (AM_LINE).lane (LN_PITCH, L_NIGHT).s (ARP_MODDEST, MD_PW).s (ARP_MODAMT, 0.8f)
                                     .lane (LN_MOD, { -0.9f, -0.5f, 0.f, 0.5f, 0.9f, 0.5f, 0.f, -0.5f }));
    add ("Pulse Cop Show",      sq (320.f, 0.45f, 0.6f, 0.2f).s (O2_LEVEL, 0.3f).s (O2_WAVE, W_SAW).arp (AM_LINE).pat (LN_ON, "x.x.x.xxx.x.x.xx").lane (LN_PITCH, L_COP).s (CH_MIX, 0.2f));
    add ("Pulse Munich",        sq (300.f, 0.3f, 0.7f, 0.15f).s (O2_LEVEL, 0.35f).s (O2_WAVE, W_SAW).arp (AM_LINE).lane (LN_PITCH, { 0, 0, 12, 0, 0, 12, 0, 10 }).fill (LN_GATE, 0.35f));
    add ("Pulse Square Chord",  sq (450.f, 0.3f, 0.45f, 0.3f).arp (AM_PLAYED, 3, 2, 1).pat (LN_ACC, A_BEAT).dly (5, 0.1f));
    add ("Pulse Sample Hold",   pulse (0.3f, 450.f, 0.35f, 0.4f, 0.22f).s (LFO_SHAPE, 5.f).s (LFO_SYNC, 1.f).s (LFO_DIV, 2.f).s (LFO_PWM, 0.35f).s (LFO_CUT, 0.15f));
    add ("Pulse 4 Foot Ping",   sq (600.f, 0.3f, 0.4f, 0.2f).s (O1_OCT, 3.f).s (SUB_WAVE, 1.f).s (SUB_LEVEL, 0.7f).arp (AM_LINE, 3, 1).lane (LN_PITCH, L_BOUNCE).dly (6, 0.12f));

    // ===================== SYNC =====================
    add ("Sync Laser Grid",     sync (7, 900.f, F_LADDER12, 0.2f).aenv (0.001f, 0.3f, 0.4f, 0.06f).arp (AM_UP, 3, 2, 1).lane (LN_CUT, { -0.3f, -0.3f, -0.3f, 0.5f })
                                     .lane (LN_RATCH, { 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 3 }).dly (5, 0.1f));
    add ("Sync Sweep LFO",      sync (12, 1200.f, F_SVF12, 0.4f).s (LFO_PITCH, 0.f).s (LFO_SYNC, 1.f).s (LFO_DIV, 8.f).s (LFO_SHAPE, 3.f).s (LFO_CUT, 0.2f));
    add ("Sync Octave Pedal",   sync (5, 1100.f, F_LADDER12, 0.25f).arp (AM_PEDAL, 3, 2, 1).pat (LN_ACC, A_BAR));
    add ("Sync Metal Line",     sync (11, 1600.f, F_LADDER24, 0.3f).arp (AM_LINE).lane (LN_PITCH, L_OCTUP).s (LFO_SYNC, 1.f).s (LFO_DIV, 1.f).s (LFO_SHAPE, 1.f).s (LFO_CUT, 0.1f).s (ARP_MODDEST, MD_OSC2).s (ARP_MODAMT, 0.6f)
                                     .lane (LN_MOD, { 0.8f, -0.6f, 0.4f, -0.6f }));
    add ("Sync Hard Run",       sync (8, 1000.f, F_LADDER12, 0.2f).s (DS_TYPE, 1.f).s (DS_MIX, 0.25f).arp (AM_LINE).pat (LN_ON, R_DRIVE2).lane (LN_PITCH, L_PROG));
    add ("Sync Chord Stab",     sync (7, 2000.f, F_SVF12, 0.3f).s (V_MODE, VM_POLY).s (M_MASTER, 0.6f).rev (0.1f));
    add ("Sync Phase Shift",    sync (10, 1300.f, F_LADDER12, 0.3f).s (PH_MIX, 0.4f).s (PH_RATE, 0.25f).arp (AM_LINE, 1, 1).lane (LN_PITCH, L_WALK));

    // ===================== ACID =====================
    add ("Acid Square Squelch", acid (W_SQUARE, 180.f, 0.8f, 0.8f).arp (AM_LINE).lane (LN_PITCH, L_OCTUP).pat (LN_SLIDE, "..x...x.").pat (LN_ACC, A_SYNCO));
    add ("Acid Resonance Ride", acid (W_SAW, 250.f, 0.7f, 0.7f).arp (AM_LINE).lane (LN_PITCH, L_NIGHT).s (ARP_MODDEST, MD_RES).s (ARP_MODAMT, 0.8f)
                                     .lane (LN_MOD, { -0.6f, -0.4f, -0.2f, 0.f, 0.2f, 0.4f, 0.6f, 0.8f }));
    add ("Acid Decay Lane",     acid (W_SAW, 200.f, 0.72f, 0.8f).arp (AM_LINE).lane (LN_PITCH, L_ACID).s (ARP_MODDEST, MD_DECAY).s (ARP_MODAMT, 0.8f)
                                     .lane (LN_MOD, { -0.8f, -0.8f, 0.6f, -0.8f }).pat (LN_ACC, A_BEAT));
    add ("Acid Tie Walker",     acid (W_SAW, 260.f, 0.65f, 0.6f).arp (AM_LINE, 1, 1).lane (LN_PITCH, L_WALK)
                                     .lane (LN_GATE, { 1.f, 0.5f, 0.5f, 1.f, 0.5f, 0.5f, 0.5f, 0.5f }).pat (LN_SLIDE, "..x..x.."));
    add ("Acid Hard Clip",      acid (W_SAW, 230.f, 0.78f, 0.75f).s (DS_TYPE, 1.f).s (DS_MIX, 0.35f).s (DS_DRIVE, 0.4f).arp (AM_LINE).lane (LN_PITCH, L_FUNK)
                                     .pat (LN_SLIDE, ".....x.....x....").pat (LN_ACC, A_SYNCO));
    add ("Acid Chance Line",    acid (W_SQUARE, 210.f, 0.75f, 0.7f).arp (AM_LINE).lane (LN_PITCH, L_ACID).lane (LN_PROB, { 1.f, 0.7f, 0.9f, 0.6f }).pat (LN_ACC, A_BEAT).s (ARP_SWING, 0.1f));
    add ("Acid Ladder 12",      acid (W_SAW, 240.f, 0.7f, 0.7f).s (FLT_TYPE, F_LADDER12).arp (AM_UPDOWN, 3, 2, 1).pat (LN_SLIDE, "....x.......x...").pat (LN_ACC, A_BEAT));

    // ===================== REESE / UNISON =====================
    add ("Reese Wide Four",     reese (3, 0.5f, 0.9f, 550.f).s (M_MASTER, 0.65f).s (M_MONOBASS, 0.f));
    add ("Reese Duo",           reese (1, 0.35f, 0.6f, 700.f).s (CH_MIX, 0.f));
    add ("Reese Throw",         reese (2, 0.4f, 0.7f, 600.f).s (V_MODE, VM_MONO).fenv (0.002f, 0.3f, 0.2f, 0.2f).aenv (0.002f, 0.4f, 0.6f, 0.1f)
                                     .arp (AM_LINE).lane (LN_PITCH, L_PROG).s (ARP_MODDEST, MD_THROW).s (ARP_MODAMT, 0.6f)
                                     .lane (LN_MOD, { 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1 }).s (DL_DIV, 6.f).s (DL_FB, 0.45f).s (DL_SYNC, 1.f));
    add ("Reese Flanged",       reese (2, 0.4f, 0.7f, 600.f).s (FL_MIX, 0.3f).s (FL_RATE, 0.12f).s (FL_FB, 0.6f));
    add ("Reese Wobble",        reese (1, 0.35f, 0.6f, 350.f).s (LFO_SYNC, 1.f).s (LFO_DIV, 5.f).s (LFO_SHAPE, 1.f).s (LFO_CUT, 0.45f).s (FLT_RES, 0.35f));
    add ("Reese Neon Chance",   reese (1, 0.3f, 0.6f, 450.f).s (V_MODE, VM_MONO).fenv (0.002f, 0.3f, 0.1f, 0.15f).aenv (0.001f, 0.5f, 0.6f, 0.1f)
                                     .arp (AM_UP, 3, 2, 1).lane (LN_PROB, { 1.f, 0.6f, 0.85f, 0.6f }).dly (6, 0.12f).rev (0.1f).s (M_MASTER, 0.85f));
    add ("Reese Drift",         reese (2, 0.25f, 0.5f, 800.f).s (V_DRIFT, 0.8f).s (UNI_DETUNE, 0.6f));

    // ===================== HOLLOW / BAND =====================
    add ("Hollow Tube",         hollow (W_PULSE, F_SVFBP, 420.f, 0.5f).s (O1_PW, 0.35f).s (SUB_LEVEL, 0.75f).s (M_MASTER, 1.f).arp (AM_LINE).lane (LN_PITCH, L_TRI).dly (7, 0.1f));
    add ("Hollow Velvet",       hollow (W_SAW, F_SVF12, 380.f, 0.15f).s (O2_OCT, 1.f).s (O2_SEMI, 0.f).s (O2_LEVEL, 0.5f).s (FLT_ENV, 0.35f).rev (0.08f).s (M_MASTER, 0.7f));
    add ("Hollow Bounce",       hollow (W_PULSE, F_SVFBP, 800.f, 0.5f).arp (AM_LINE).lane (LN_PITCH, L_BOUNCE).lane (LN_CUT, { 0.f, 0.3f, -0.2f, 0.3f }).s (M_MASTER, 1.f));
    add ("Hollow Smooth Line",  hollow (W_TRI, F_SVF12, 650.f, 0.4f).arp (AM_LINE, 2, 1).lane (LN_PITCH, L_SUNSET).pat (LN_SLIDE, "..xx..x.").s (V_GLIDE, 0.08f).rev (0.1f).s (M_MASTER, 0.65f));
    add ("Hollow High Pass",    hollow (W_SAW, F_SVF12, 900.f, 0.35f).s (FLT_HPF, 180.f).s (O2_SEMI, 7.f).s (LFO_SYNC, 1.f).s (LFO_DIV, 10.f).s (LFO_SHAPE, 2.f).s (LFO_CUT, 0.2f).arp (AM_UP, 3, 2, 1).dly (6, 0.12f));

    // ===================== DRIVE / DARKWAVE =====================
    add ("Dark Pulse Line",     dark (300.f, 0.5f, 0, 0.35f).fenv (0.001f, 0.2f, 0.f, 0.1f).aenv (0.001f, 0.35f, 0.5f, 0.06f).arp (AM_LINE).lane (LN_PITCH, L_PHRYG)
                                     .s (ARP_MODDEST, MD_DRIVE).s (ARP_MODAMT, 0.6f).lane (LN_MOD, { 0.8f, -0.4f, 0.2f, -0.4f }));
    add ("Dark Fold",           dark (400.f, 0.4f, 2, 0.35f));
    add ("Dark Hard Clip",      dark (320.f, 0.6f, 1, 0.4f).arp (AM_LINE).pat (LN_ON, R_SYNC).lane (LN_PITCH, L_PHRYG).pat (LN_ACC, A_BEAT));
    add ("Dark Industrial",     dark (280.f, 0.9f, 1, 0.55f).s (NOISE, 0.05f).s (FLT_HPF, 40.f).s (LFO_SYNC, 1.f).s (LFO_DIV, 0.f).s (LFO_SHAPE, 4.f).s (LFO_CUT, 0.12f).arp (AM_LINE).lane (LN_RATCH, { 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2, 3 }));
    add ("Dark Sub Distort",    dark (250.f, 0.5f, 0, 0.3f).s (SUB_WAVE, 2.f).s (SUB_LEVEL, 0.7f).s (O2_LEVEL, 0.2f));
    add ("Dark Tremor",         dark (330.f, 0.6f, 0, 0.4f).s (LFO_SYNC, 1.f).s (LFO_DIV, 3.f).s (LFO_SHAPE, 4.f).s (LFO_CUT, 0.3f));
    add ("Dark Gallop Fold",    dark (300.f, 0.5f, 2, 0.3f).arp (AM_LINE).pat (LN_ON, R_GALLOP).lane (LN_PITCH, L_PHRYG).lane (LN_VEL, { 1.f, 0.5f, 0.7f, 0.75f }));

    // ===================== MODULATION / FX =====================
    add ("Mod Vibrato Bass",    lead (0.f, 700.f, 2).s (V_MODE, VM_MONO).s (LFO_RATE, 5.5f).s (LFO_PITCH, 0.25f));
    add ("Mod Midnight Throw",  saw (300.f, 0.3f, 0.6f, 0.25f).arp (AM_LINE).lane (LN_PITCH, L_NIGHT).s (ARP_MODDEST, MD_THROW).s (ARP_MODAMT, 0.6f)
                                     .lane (LN_MOD, { 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1 }).s (DL_SYNC, 1.f).s (DL_DIV, 6.f).s (DL_FB, 0.45f).rev (0.1f));
    add ("Mod Sub Pump",        saw (320.f, 0.3f, 0.5f, 0.25f).arp (AM_LINE).lane (LN_PITCH, L_ROOT12).s (ARP_MODDEST, MD_SUB).s (ARP_MODAMT, 0.8f)
                                     .lane (LN_MOD, { 0.8f, -0.8f }));
    add ("Mod Phaser Drift",    fat (450.f, 0.25f, 0.4f, 0.4f).s (PH_MIX, 0.5f).s (PH_RATE, 0.15f).s (PH_FB, 0.6f).s (LFO_SYNC, 1.f).s (LFO_DIV, 7.f).s (LFO_CUT, 0.1f).arp (AM_LINE, 1, 1).lane (LN_PITCH, L_MINOR));
    add ("Mod Jet Flanger",     sq (400.f, 0.3f, 0.5f, 0.25f).s (FL_MIX, 0.4f).s (FL_RATE, 0.08f).s (FL_FB, -0.7f).arp (AM_PEDAL).pat (LN_ACC, A_BEAT));
    add ("Mod Ratchet Storm",   sq (260.f, 0.4f, 0.6f, 0.18f).arp (AM_LINE).lane (LN_PITCH, L_OUTRUN).lane (LN_RATCH, { 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 2, 0, 0, 1, 2, 3 }).fill (LN_GATE, 0.45f));
    add ("Mod Free Delay",      saw (350.f, 0.3f, 0.55f, 0.22f).s (DL_SYNC, 0.f).s (DL_TIME, 333.f).s (DL_MIX, 0.18f).s (DL_FB, 0.4f).s (DL_PING, 0.f).rev (0.1f));
    add ("Mod 32nd Rush",       saw (300.f, 0.3f, 0.55f, 0.12f).arp (AM_UP, 5, 2, 1).lane (LN_VEL, { 1.f, 0.4f, 0.6f, 0.4f }).fill (LN_GATE, 0.5f).dly (0, 0.1f, 0.2f));

    // ===================== POLY =====================
    add ("Poly Stack",          fat (1100.f, 0.2f, 0.3f, 0.6f).s (V_MODE, VM_POLY).s (UNI_VOICES, 1.f).s (UNI_DETUNE, 0.25f).s (UNI_WIDTH, 0.6f)
                                     .s (O2_WAVE, W_SQUARE).s (O2_LEVEL, 0.4f).s (SUB_LEVEL, 0.25f).aenv (0.003f, 0.8f, 0.8f, 0.25f).s (CH_MIX, 0.3f).rev (0.12f).s (M_MASTER, 0.6f));
    add ("Poly Stab 80s",       sq (900.f, 0.25f, 0.4f, 0.25f).s (V_MODE, VM_POLY).s (O2_LEVEL, 0.4f).s (O2_WAVE, W_SAW).s (SUB_LEVEL, 0.2f).s (CH_MIX, 0.3f).rev (0.12f).s (M_MASTER, 0.6f));
    add ("Poly Pluck Keys",     saw (800.f, 0.25f, 0.45f, 0.3f).s (V_MODE, VM_POLY).s (SUB_LEVEL, 0.2f).aenv (0.001f, 0.6f, 0.4f, 0.3f).dly (9, 0.12f).rev (0.15f).s (M_MASTER, 0.6f));
    add ("Poly Soft Pad Bass",  hollow (W_SAW, F_SVF12, 900.f, 0.2f).s (V_MODE, VM_POLY).s (O2_SEMI, 0.f).s (O2_FINE, 8.f).s (O2_WAVE, W_SAW).s (O2_LEVEL, 0.5f)
                                     .fenv (0.15f, 0.8f, 0.4f, 0.5f).aenv (0.08f, 1.f, 0.85f, 0.6f).s (CH_MIX, 0.3f).rev (0.2f, 0.7f).dly (10, 0.1f).s (M_MASTER, 0.6f));

    // ===================== GLIDE / LEAD BASS =====================
    add ("Glide Lead Bass",     lead (0.12f, 900.f, 3).dly (5, 0.12f));
    add ("Glide Sunset Line",   lead (0.09f, 600.f, 2).s (FLT_ENV, 0.35f).arp (AM_LINE, 1, 1).lane (LN_PITCH, L_SUNSET).pat (LN_SLIDE, "..xx..x.").fill (LN_GATE, 0.7f).dly (6, 0.14f).rev (0.12f));
    add ("Glide Portamento",    lead (0.25f, 750.f, 2).s (V_MODE, VM_MONO));
    add ("Glide Slide Funk",    lead (0.06f, 500.f, 2).arp (AM_LINE).pat (LN_ON, R_FUNK).lane (LN_PITCH, L_FUNK).pat (LN_SLIDE, "...x.....x...x..").fill (LN_GATE, 0.45f).s (ARP_SWING, 0.15f));
    add ("Glide Falling Line",  lead (0.07f, 650.f, 2).arp (AM_LINE).lane (LN_PITCH, L_FALL).pat (LN_SLIDE, ".x.x.x.x"));
    add ("Glide Octave Leap",   lead (0.1f, 800.f, 3).arp (AM_UP, 1, 1, 3).pat (LN_SLIDE, ".x.x.x.x"));
    add ("Glide Bend Wide",     lead (0.08f, 700.f, 2).s (V_BEND, 12.f).s (LFO_PITCH, 0.15f).s (LFO_RATE, 4.5f));
    add ("Glide Tie Groove",    lead (0.05f, 550.f, 2).arp (AM_LINE).lane (LN_PITCH, L_PAIRS).lane (LN_GATE, { 1.f, 0.4f, 1.f, 0.4f }));
    add ("Glide Quarter Pulse", lead (0.1f, 500.f, 2).arp (AM_LINE, 0, 0).lane (LN_PITCH, { 0, 3, -2, 5 }).fill (LN_GATE, 0.8f).rev (0.1f).dly (8, 0.1f));

    // ===================== EXTRAS (Spezialfälle) =====================
    add ("Extra Triangle Bass", B().s (O1_WAVE, W_TRI).s (O2_WAVE, W_TRI).s (O2_OCT, 1.f).s (O2_LEVEL, 0.4f).s (SUB_LEVEL, 0.3f)
                                     .filt (F_LADDER24, 1200.f, 0.1f, 0.2f).fenv (0.002f, 0.4f, 0.3f, 0.2f).aenv (0.002f, 0.6f, 0.9f, 0.12f).s (M_MASTER, 0.75f).s (M_MASTER, 0.65f));
    add ("Extra Sine Stack",    B().s (O1_WAVE, W_SINE).s (O2_WAVE, W_SINE).s (O2_SEMI, 12.f).s (O2_FINE, 0.f).s (O2_LEVEL, 0.3f).s (SUB_WAVE, 2.f).s (SUB_LEVEL, 0.5f)
                                     .filt (F_LADDER24, 2000.f, 0.f, 0.1f, 0.4f).aenv (0.002f, 0.6f, 0.9f, 0.12f).s (M_MASTER, 0.75f).s (M_MASTER, 0.6f));
    add ("Extra Noise Hit",     saw (300.f, 0.4f, 0.7f, 0.12f).s (NOISE, 0.25f).arp (AM_LINE).pat (LN_ON, R_TRES).lane (LN_PITCH, L_MINOR).pat (LN_ACC, A_BEAT));
    add ("Extra Latch Pedal",   saw (280.f, 0.3f, 0.6f, 0.2f).arp (AM_PEDAL, 3, 2, 0).s (ARP_LATCH, 1.f).pat (LN_ACC, A_BEAT).dly (3, 0.08f));
    add ("Extra Free Tempo",    saw (300.f, 0.3f, 0.55f, 0.22f).arp (AM_LINE).s (ARP_SYNC, 0.f).s (ARP_BPM, 100.f).lane (LN_PITCH, L_OUTRUN));
    add ("Extra 4 Octave Run",  saw (400.f, 0.25f, 0.45f, 0.15f).arp (AM_UP, 4, 2, 3).fill (LN_GATE, 0.45f).dly (6, 0.1f));
    add ("Extra Big Reverb",    fat (380.f, 0.25f, 0.45f, 0.4f).rev (0.3f, 0.85f).s (RV_DAMP, 0.6f).dly (11, 0.08f, 0.2f));
}

static std::string esc (const std::string& s)
{
    std::string o;
    for (char c : s)
        switch (c) { case '&': o += "&amp;"; break; case '<': o += "&lt;"; break; case '>': o += "&gt;"; break; case '"': o += "&quot;"; break; default: o += c; }
    return o;
}

int main (int argc, char** argv)
{
    build();
    std::printf ("%d Sounds\n", (int) bank.size());
    if (argc < 2) return bank.size() == 99 ? 0 : 1;

    FILE* f = std::fopen (argv[1], "wb");
    if (! f) return 1;
    std::fprintf (f, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n\n<KapitaenBank version=\"1\" synth=\"Kapitaen 1506\" name=\"Kapitaen 99 Sounds\">\n");
    const auto def = defaultValues();
    for (const auto& e : bank)
    {
        std::fprintf (f, "  <KapitaenPreset name=\"%s\">\n", esc (e.name).c_str());
        for (int i = 0; i < NUM_PARAMS; ++i)
        {
            if (i == PITCHWHEEL) continue;
            const float v = e.b.v[(size_t) i];
            if (std::fabs (v - def[(size_t) i]) < 1e-6f) continue;
            std::fprintf (f, "    <P id=\"%s\" v=\"%.6g\"/>\n", specs()[(size_t) i].id.c_str(), (double) v);
        }
        std::fprintf (f, "  </KapitaenPreset>\n");
    }
    std::fprintf (f, "</KapitaenBank>\n");
    std::fclose (f);

    // Werte-Abdeckung als Datei für die Prüfung (eine Zeile pro Sound: Name, dann alle Werte)
    if (argc > 2)
        if (FILE* g = std::fopen (argv[2], "wb"))
        {
            for (const auto& e : bank)
            {
                std::fprintf (g, "%s", e.name.c_str());
                for (int i = 0; i < NUM_PARAMS; ++i) std::fprintf (g, "\t%g", (double) e.b.v[(size_t) i]);
                std::fprintf (g, "\n");
            }
            std::fclose (g);
        }
    return 0;
}

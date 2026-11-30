// Kapitän 1506 - Parameter-Tabelle (ohne JUCE-Abhängigkeit, damit auch die Tests sie nutzen können)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace kp
{
constexpr int kMaxSteps = 16;

// Spuren (Lanes) des Arpeggiators: jede Spur hat 16 Schritte
enum Lane
{
    LN_ON,       // Schritt spielt / Pause
    LN_VEL,      // Anschlagstärke 0..1
    LN_CUT,      // Cutoff-Versatz -1..1 (± 3 Oktaven)
    LN_PITCH,    // Transponierung in Halbtönen -24..24
    LN_GATE,     // Notenlänge 0.05..1 (1 = TIE, Note wird gehalten)
    LN_MOD,      // frei zuweisbare Modulation -1..1 (Ziel: ARP_MODDEST)
    LN_PROB,     // Wahrscheinlichkeit 0..1
    LN_RATCH,    // Ratchet 1x..4x (Schritt wird mehrfach angeschlagen)
    LN_SLIDE,    // in diesen Schritt hineingleiten (Legato + Glide)
    LN_ACC,      // Akzent
    NUM_LANES
};

enum Param
{
    // --- Oszillatoren ---
    O1_WAVE, O1_OCT, O1_PW, O1_LEVEL,
    O2_WAVE, O2_OCT, O2_SEMI, O2_FINE, O2_LEVEL, O2_SYNC,
    SUB_WAVE, SUB_LEVEL, NOISE, UNI_VOICES, UNI_DETUNE, UNI_WIDTH,
    // --- Filter ---
    FLT_TYPE, FLT_CUT, FLT_RES, FLT_DRIVE, FLT_ENV, FLT_KEY, FLT_VEL, FLT_HPF,
    // --- Hüllkurven ---
    FE_A, FE_D, FE_S, FE_R,
    AE_A, AE_D, AE_S, AE_R,
    // --- Stimme / Spielhilfen ---
    V_MODE, V_GLIDE, V_BEND, V_DRIFT, V_VELAMP,
    // --- LFO ---
    LFO_SYNC, LFO_RATE, LFO_DIV, LFO_SHAPE, LFO_PITCH, LFO_CUT, LFO_PWM,
    // --- Master ---
    M_COMP, M_MONOBASS, M_MASTER,
    // --- Effekte ---
    DS_TYPE, DS_DRIVE, DS_TONE, DS_MIX,
    CH_RATE, CH_DEPTH, CH_MIX,
    PH_RATE, PH_DEPTH, PH_FB, PH_MIX,
    FL_RATE, FL_DEPTH, FL_FB, FL_MIX,
    DL_SYNC, DL_TIME, DL_DIV, DL_FB, DL_MIX, DL_PING,
    RV_SIZE, RV_DAMP, RV_MIX,
    // --- Arpeggiator ---
    ARP_ON, ARP_SYNC, ARP_LATCH, ARP_STEPS, ARP_RATE, ARP_MODE, ARP_OCT,
    ARP_GATE, ARP_SWING, ARP_BPM, ARP_ACCENT, ARP_MODDEST, ARP_MODAMT,
    ST_FIRST,                                            // Schritt-Spuren: ST_FIRST + Lane * 16 + Schritt
    PITCHWHEEL = ST_FIRST + NUM_LANES * kMaxSteps,       // Pitch Wheel (-1..1), vom Host aufzeichenbar; nicht in Presets
    NUM_PARAMS
};

inline constexpr int stepParam (int lane, int step) { return ST_FIRST + lane * kMaxSteps + step; }

// Auswahl-Indizes, die die Klangerzeugung kennt
enum Wave      { W_SAW, W_SQUARE, W_PULSE, W_TRI, W_SINE };
enum FltType   { F_LADDER24, F_LADDER12, F_SVF12, F_SVFBP };
enum VoiceMode { VM_MONO, VM_LEGATO, VM_POLY };
enum ArpMode   { AM_UP, AM_DOWN, AM_UPDOWN, AM_PLAYED, AM_RANDOM, AM_PEDAL, AM_LINE };
enum ModDest   { MD_RES, MD_DECAY, MD_DRIVE, MD_PW, MD_OSC2, MD_SUB, MD_THROW };

inline const std::vector<std::string>& arpStepChoices() { static const std::vector<std::string> c { "4", "8", "16" }; return c; }
inline int arpStepsFromIndex (int i) { return i <= 0 ? 4 : i == 1 ? 8 : 16; }
// Notenwert des Arpeggiators in Vierteln
inline double arpRateBeats (int i)
{
    static const double b[6] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };   // 1/4 1/8 1/8T 1/16 1/16T 1/32
    return b[std::clamp (i, 0, 5)];
}
// Notenwert für Delay und LFO in Vierteln
inline double divBeats (int i)
{
    static const double b[12] = { 0.125, 1.0 / 6.0, 0.25, 0.375, 1.0 / 3.0, 0.5, 0.75, 2.0 / 3.0, 1.0, 1.5, 2.0, 4.0 };
    return b[std::clamp (i, 0, 11)];
}
inline const std::vector<std::string>& divChoices()
{
    static const std::vector<std::string> c { "1/32", "1/16T", "1/16", "1/16.", "1/8T", "1/8", "1/8.", "1/4T", "1/4", "1/4.", "1/2", "1 Bar" };
    return c;
}

enum class Kind { Float, Choice, Toggle };
enum class Fmt { Ten, Percent, Bipolar, Hz, HzLfo, Seconds, Cents, Semis, Bpm, Plain };

struct ParamSpec
{
    std::string id, name;
    Kind kind = Kind::Float;
    float min = 0.f, max = 1.f, def = 0.f;
    float centre = 0.f;   // >0: Skew so, dass dieser Wert in der Reglermitte liegt
    float step = 0.f;
    Fmt fmt = Fmt::Ten;
    std::vector<std::string> choices;
};

inline std::string formatValue (const ParamSpec& s, float v)
{
    char b[64];
    if (s.kind == Kind::Choice)
    {
        const int i = std::clamp ((int) std::lround (v), 0, (int) s.choices.size() - 1);
        return s.choices[(size_t) i];
    }
    if (s.kind == Kind::Toggle)
        return v > 0.5f ? "On" : "Off";

    switch (s.fmt)
    {
        case Fmt::Ten:     std::snprintf (b, sizeof b, "%.1f", v * 10.f); break;
        case Fmt::Percent: std::snprintf (b, sizeof b, "%.0f %%", v * 100.f); break;
        case Fmt::Bipolar: std::snprintf (b, sizeof b, "%+.0f %%", v * 100.f); break;
        case Fmt::Hz:
            if (v >= 1000.f)     std::snprintf (b, sizeof b, "%.2f kHz", v / 1000.f);
            else if (v >= 100.f) std::snprintf (b, sizeof b, "%.0f Hz", v);
            else                 std::snprintf (b, sizeof b, "%.1f Hz", v);
            break;
        case Fmt::HzLfo:   std::snprintf (b, sizeof b, "%.2f Hz", v); break;
        case Fmt::Seconds:
            if (v < 1.f) std::snprintf (b, sizeof b, "%.0f ms", v * 1000.f);
            else         std::snprintf (b, sizeof b, "%.2f s", v);
            break;
        case Fmt::Cents:   std::snprintf (b, sizeof b, "%+.0f ct", v); break;
        case Fmt::Semis:   std::snprintf (b, sizeof b, "%+.0f st", v); break;
        case Fmt::Bpm:     std::snprintf (b, sizeof b, "%.0f BPM", v); break;
        case Fmt::Plain:
        default:           std::snprintf (b, sizeof b, "%.2f", v); break;
    }
    return b;
}

// Standard-Muster der Schritt-Spuren (ergibt beim ersten Einschalten einen treibenden 16tel-Bass)
inline float defaultStepValue (int lane, int k)
{
    switch (lane)
    {
        case LN_ON:    return 1.f;
        case LN_VEL:   return k % 4 == 0 ? 1.f : (k % 2 == 0 ? 0.78f : 0.62f);
        case LN_GATE:  return 0.5f;
        case LN_PROB:  return 1.f;
        default:       return 0.f;
    }
}

inline const std::array<ParamSpec, NUM_PARAMS>& specs()
{
    static const std::array<ParamSpec, NUM_PARAMS> table = []
    {
        std::array<ParamSpec, NUM_PARAMS> a;

        auto F = [&] (int i, const std::string& id, const std::string& name, float mn, float mx, float def,
                      Fmt fmt, float centre = 0.f, float step = 0.f)
        {
            ParamSpec s; s.id = id; s.name = name; s.kind = Kind::Float;
            s.min = mn; s.max = mx; s.def = def; s.fmt = fmt; s.centre = centre; s.step = step;
            a[(size_t) i] = s;
        };
        auto C = [&] (int i, const std::string& id, const std::string& name, std::vector<std::string> ch, int def)
        {
            ParamSpec s; s.id = id; s.name = name; s.kind = Kind::Choice;
            s.choices = std::move (ch); s.min = 0.f; s.max = (float) s.choices.size() - 1.f; s.def = (float) def; s.step = 1.f;
            a[(size_t) i] = s;
        };
        auto T = [&] (int i, const std::string& id, const std::string& name, bool def)
        {
            ParamSpec s; s.id = id; s.name = name; s.kind = Kind::Toggle;
            s.min = 0.f; s.max = 1.f; s.def = def ? 1.f : 0.f; s.step = 1.f;
            a[(size_t) i] = s;
        };

        const std::vector<std::string> waves { "Saw", "Square", "Pulse", "Triangle", "Sine" };
        const std::vector<std::string> octs { "32'", "16'", "8'", "4'" };

        C (O1_WAVE,  "o1_wave",  "Osc 1 Wave", waves, W_SAW);
        C (O1_OCT,   "o1_oct",   "Osc 1 Octave", octs, 2);
        F (O1_PW,    "o1_pw",    "Osc 1 Pulse Width", 0.05f, 0.95f, 0.5f, Fmt::Percent);
        F (O1_LEVEL, "o1_level", "Osc 1 Level", 0.f, 1.f, 0.8f, Fmt::Ten);

        C (O2_WAVE,  "o2_wave",  "Osc 2 Wave", waves, W_SAW);
        C (O2_OCT,   "o2_oct",   "Osc 2 Octave", octs, 2);
        F (O2_SEMI,  "o2_semi",  "Osc 2 Semitones", -12.f, 12.f, 0.f, Fmt::Semis, 0.f, 1.f);
        F (O2_FINE,  "o2_fine",  "Osc 2 Fine", -50.f, 50.f, 7.f, Fmt::Cents);
        F (O2_LEVEL, "o2_level", "Osc 2 Level", 0.f, 1.f, 0.5f, Fmt::Ten);
        T (O2_SYNC,  "o2_sync",  "Osc 2 Hard Sync", false);

        C (SUB_WAVE,   "sub_wave",   "Sub Wave", { "Square -1", "Square -2", "Sine -1", "Sine -2" }, 0);
        F (SUB_LEVEL,  "sub_level",  "Sub Level", 0.f, 1.f, 0.4f, Fmt::Ten);
        F (NOISE,      "noise",      "Noise", 0.f, 1.f, 0.f, Fmt::Ten);
        C (UNI_VOICES, "uni_voices", "Unison Voices", { "1", "2", "3", "4" }, 0);
        F (UNI_DETUNE, "uni_detune", "Unison Detune", 0.f, 1.f, 0.25f, Fmt::Ten);
        F (UNI_WIDTH,  "uni_width",  "Stereo Width", 0.f, 1.f, 0.5f, Fmt::Ten);

        C (FLT_TYPE,  "flt_type",  "Filter Type", { "Ladder 24", "Ladder 12", "SVF 12", "SVF Band" }, F_LADDER24);
        F (FLT_CUT,   "flt_cut",   "Cutoff", 20.f, 18000.f, 900.f, Fmt::Hz, 600.f);
        F (FLT_RES,   "flt_res",   "Resonance", 0.f, 1.f, 0.25f, Fmt::Ten);
        F (FLT_DRIVE, "flt_drive", "Filter Drive", 0.f, 1.f, 0.2f, Fmt::Ten);
        F (FLT_ENV,   "flt_env",   "Filter Env Amount", -1.f, 1.f, 0.5f, Fmt::Bipolar);
        F (FLT_KEY,   "flt_key",   "Key Track", 0.f, 1.f, 0.3f, Fmt::Ten);
        F (FLT_VEL,   "flt_vel",   "Velocity > Cutoff", 0.f, 1.f, 0.3f, Fmt::Ten);
        F (FLT_HPF,   "flt_hpf",   "High Pass", 20.f, 1000.f, 20.f, Fmt::Hz, 120.f);

        F (FE_A, "fe_a", "Filter Attack",  0.0005f, 10.f, 0.002f, Fmt::Seconds, 0.3f);
        F (FE_D, "fe_d", "Filter Decay",   0.005f, 10.f, 0.35f, Fmt::Seconds, 0.5f);
        F (FE_S, "fe_s", "Filter Sustain", 0.f, 1.f, 0.f, Fmt::Ten);
        F (FE_R, "fe_r", "Filter Release", 0.005f, 10.f, 0.2f, Fmt::Seconds, 0.4f);
        F (AE_A, "ae_a", "Amp Attack",     0.0005f, 10.f, 0.001f, Fmt::Seconds, 0.3f);
        F (AE_D, "ae_d", "Amp Decay",      0.005f, 10.f, 0.6f, Fmt::Seconds, 0.5f);
        F (AE_S, "ae_s", "Amp Sustain",    0.f, 1.f, 0.8f, Fmt::Ten);
        F (AE_R, "ae_r", "Amp Release",    0.005f, 10.f, 0.08f, Fmt::Seconds, 0.4f);

        C (V_MODE,   "v_mode",   "Voice Mode", { "Mono", "Legato", "Poly" }, VM_MONO);
        F (V_GLIDE,  "v_glide",  "Glide", 0.f, 2.f, 0.f, Fmt::Seconds, 0.2f);
        F (V_BEND,   "v_bend",   "Bend Range", 1.f, 12.f, 2.f, Fmt::Semis, 0.f, 1.f);
        F (V_DRIFT,  "v_drift",  "Analog Drift", 0.f, 1.f, 0.3f, Fmt::Ten);
        F (V_VELAMP, "v_velamp", "Velocity > Volume", 0.f, 1.f, 0.4f, Fmt::Ten);

        T (LFO_SYNC,  "lfo_sync",  "LFO Host Sync", false);
        F (LFO_RATE,  "lfo_rate",  "LFO Rate", 0.05f, 20.f, 4.f, Fmt::HzLfo, 2.f);
        C (LFO_DIV,   "lfo_div",   "LFO Note Value", divChoices(), 8);
        C (LFO_SHAPE, "lfo_shape", "LFO Shape", { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "Sample&Hold" }, 0);
        F (LFO_PITCH, "lfo_pitch", "LFO > Pitch", 0.f, 1.f, 0.f, Fmt::Ten);
        F (LFO_CUT,   "lfo_cut",   "LFO > Cutoff", 0.f, 1.f, 0.f, Fmt::Ten);
        F (LFO_PWM,   "lfo_pwm",   "LFO > PWM", 0.f, 1.f, 0.f, Fmt::Ten);

        F (M_COMP,     "comp",     "Compressor", 0.f, 1.f, 0.25f, Fmt::Ten);
        T (M_MONOBASS, "monobass", "Mono Bass (below 120 Hz)", true);
        F (M_MASTER,   "master",   "Master Volume", 0.f, 1.f, 0.7f, Fmt::Ten);

        C (DS_TYPE,  "ds_type",  "Distortion Type", { "Soft", "Hard", "Fold" }, 0);
        F (DS_DRIVE, "ds_drive", "Distortion Drive", 0.f, 1.f, 0.4f, Fmt::Ten);
        F (DS_TONE,  "ds_tone",  "Distortion Tone",  0.f, 1.f, 0.6f, Fmt::Ten);
        F (DS_MIX,   "ds_mix",   "Distortion Mix",   0.f, 1.f, 0.f, Fmt::Ten);
        F (CH_RATE,  "ch_rate",  "Chorus Rate",  0.05f, 5.f, 0.6f, Fmt::HzLfo, 0.8f);
        F (CH_DEPTH, "ch_depth", "Chorus Depth", 0.f, 1.f, 0.5f, Fmt::Ten);
        F (CH_MIX,   "ch_mix",   "Chorus Mix",   0.f, 1.f, 0.f, Fmt::Ten);
        F (PH_RATE,  "ph_rate",  "Phaser Rate",  0.05f, 8.f, 0.4f, Fmt::HzLfo, 0.8f);
        F (PH_DEPTH, "ph_depth", "Phaser Depth", 0.f, 1.f, 0.6f, Fmt::Ten);
        F (PH_FB,    "ph_fb",    "Phaser Feedback", 0.f, 0.95f, 0.4f, Fmt::Ten);
        F (PH_MIX,   "ph_mix",   "Phaser Mix",   0.f, 1.f, 0.f, Fmt::Ten);
        F (FL_RATE,  "fl_rate",  "Flanger Rate",  0.05f, 5.f, 0.25f, Fmt::HzLfo, 0.6f);
        F (FL_DEPTH, "fl_depth", "Flanger Depth", 0.f, 1.f, 0.6f, Fmt::Ten);
        F (FL_FB,    "fl_fb",    "Flanger Feedback", -0.95f, 0.95f, 0.5f, Fmt::Ten);
        F (FL_MIX,   "fl_mix",   "Flanger Mix",   0.f, 1.f, 0.f, Fmt::Ten);
        T (DL_SYNC,  "dl_sync",  "Delay Host Sync", true);
        F (DL_TIME,  "dl_time",  "Delay Time", 20.f, 1200.f, 375.f, Fmt::Seconds, 300.f);
        C (DL_DIV,   "dl_div",   "Delay Note Value", divChoices(), 6);
        F (DL_FB,    "dl_fb",    "Delay Feedback", 0.f, 0.95f, 0.35f, Fmt::Ten);
        F (DL_MIX,   "dl_mix",   "Delay Mix", 0.f, 1.f, 0.f, Fmt::Ten);
        T (DL_PING,  "dl_ping",  "Delay Ping-Pong", true);
        F (RV_SIZE,  "rv_size",  "Reverb Size", 0.f, 1.f, 0.45f, Fmt::Ten);
        F (RV_DAMP,  "rv_damp",  "Reverb Damping", 0.f, 1.f, 0.5f, Fmt::Ten);
        F (RV_MIX,   "rv_mix",   "Reverb Mix", 0.f, 1.f, 0.f, Fmt::Ten);
        a[(size_t) DL_TIME].fmt = Fmt::Plain;   // Millisekunden: eigene Darstellung unten

        T (ARP_ON,      "arp_on",      "Arp On", false);
        T (ARP_SYNC,    "arp_sync",    "Arp Host Sync", true);
        T (ARP_LATCH,   "arp_latch",   "Arp Latch", false);
        C (ARP_STEPS,   "arp_steps",   "Arp Steps", arpStepChoices(), 2);
        C (ARP_RATE,    "arp_rate",    "Arp Rate", { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 3);
        C (ARP_MODE,    "arp_mode",    "Arp Mode", { "Up", "Down", "Up/Down", "Played", "Random", "Pedal", "Line" }, AM_UP);
        C (ARP_OCT,     "arp_oct",     "Arp Octaves", { "1", "2", "3", "4" }, 0);
        F (ARP_GATE,    "arp_gate",    "Arp Gate", 0.25f, 1.5f, 1.f, Fmt::Percent);
        F (ARP_SWING,   "arp_swing",   "Arp Swing", 0.f, 0.5f, 0.f, Fmt::Percent);
        F (ARP_BPM,     "arp_bpm",     "Arp Tempo", 60.f, 200.f, 118.f, Fmt::Bpm, 0.f, 1.f);
        F (ARP_ACCENT,  "arp_accent",  "Arp Accent", 0.f, 1.f, 0.5f, Fmt::Ten);
        C (ARP_MODDEST, "arp_moddest", "Arp Mod Target", { "Resonance", "Filter Decay", "Drive", "Pulse Width", "Osc 2 Level", "Sub Level", "Delay Throw" }, MD_RES);
        F (ARP_MODAMT,  "arp_modamt",  "Arp Mod Amount", 0.f, 1.f, 0.5f, Fmt::Ten);

        static const char* const laneIds[NUM_LANES]   = { "on", "vel", "cut", "pitch", "gate", "mod", "prob", "ratch", "slide", "acc" };
        static const char* const laneNames[NUM_LANES] = { "On", "Velocity", "Cutoff", "Pitch", "Gate", "Mod", "Chance", "Ratchet", "Slide", "Accent" };
        for (int L = 0; L < NUM_LANES; ++L)
            for (int k = 0; k < kMaxSteps; ++k)
            {
                const int i = stepParam (L, k);
                const std::string id = std::string ("s") + laneIds[L] + "_" + std::to_string (k + 1);
                const std::string nm = std::string ("Step ") + std::to_string (k + 1) + " " + laneNames[L];
                const float d = defaultStepValue (L, k);
                switch (L)
                {
                    case LN_ON:    T (i, id, nm, d > 0.5f); break;
                    case LN_SLIDE: T (i, id, nm, false); break;
                    case LN_ACC:   T (i, id, nm, false); break;
                    case LN_VEL:   F (i, id, nm, 0.f, 1.f, d, Fmt::Percent); break;
                    case LN_CUT:   F (i, id, nm, -1.f, 1.f, d, Fmt::Bipolar); break;
                    case LN_PITCH: F (i, id, nm, -24.f, 24.f, d, Fmt::Semis, 0.f, 1.f); break;
                    case LN_GATE:  F (i, id, nm, 0.05f, 1.f, d, Fmt::Percent); break;
                    case LN_MOD:   F (i, id, nm, -1.f, 1.f, d, Fmt::Bipolar); break;
                    case LN_PROB:  F (i, id, nm, 0.f, 1.f, d, Fmt::Percent); break;
                    case LN_RATCH: C (i, id, nm, { "1x", "2x", "3x", "4x" }, 0); break;
                    default: break;
                }
            }

        F (PITCHWHEEL, "pitchwheel", "Pitch Wheel", -1.f, 1.f, 0.f, Fmt::Ten);
        return a;
    }();
    return table;
}

inline std::string formatParam (int index, float v)
{
    const auto& s = specs()[(size_t) index];
    if (index == DL_TIME) { char b[32]; std::snprintf (b, sizeof b, "%.0f ms", v); return b; }
    if (index >= stepParam (LN_GATE, 0) && index < stepParam (LN_GATE + 1, 0) && v >= 0.99f) return "TIE";
    return formatValue (s, v);
}

inline int indexOf (const std::string& id)
{
    static const std::vector<std::pair<std::string, int>> sorted = []
    {
        std::vector<std::pair<std::string, int>> v;
        for (int i = 0; i < NUM_PARAMS; ++i) v.emplace_back (specs()[(size_t) i].id, i);
        std::sort (v.begin(), v.end());
        return v;
    }();
    auto it = std::lower_bound (sorted.begin(), sorted.end(), std::make_pair (id, -1));
    return (it != sorted.end() && it->first == id) ? it->second : -1;
}

inline std::array<float, NUM_PARAMS> defaultValues()
{
    std::array<float, NUM_PARAMS> v {};
    for (int i = 0; i < NUM_PARAMS; ++i) v[(size_t) i] = specs()[(size_t) i].def;
    return v;
}
} // namespace kp

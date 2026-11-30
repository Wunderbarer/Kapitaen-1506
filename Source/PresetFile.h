// Kapitän 1506 - Sound-Dateiformat (.kap1506): schlichtes XML, benötigt nur juce_core.
//
//   <KapitaenPreset version="1" synth="Kapitaen 1506" name="Mein Bass">
//     <P id="flt_cut" v="420"/>
//     <P id="arp_on" v="1"/>
//     ...
//   </KapitaenPreset>
//
// Soundbank-Datei (.kap1506bank): mehrere Sounds in einer Datei, zum Laden und Weitergeben.
//
//   <KapitaenBank version="1" synth="Kapitaen 1506" name="Meine Bank">
//     <KapitaenPreset name="Sound 1"> <P id="flt_cut" v="420"/> ... </KapitaenPreset>
//   </KapitaenBank>
//
// In Bank-Dateien stehen nur Werte, die vom Standardwert abweichen (kleinere Dateien).
// Ein Sound enthält immer auch sein Arp-Muster (alle Spuren). Optional (beim Speichern gewählt) zusätzlich
//   <MIDIMAP><M cc="74" id="flt_cut"/>...</MIDIMAP>     die MIDI-Zuordnung (Learn).
// Beim Laden ersetzt eine vorhandene MIDIMAP die aktuelle Zuordnung; fehlt sie, bleibt die aktuelle erhalten.
//
// Werte stehen in Klartext-Einheiten (Hz, Sekunden, Choice-Index). Fehlende Parameter erhalten
// ihren Standardwert, unbekannte IDs werden ignoriert, Werte werden auf den gültigen Bereich begrenzt.
#pragma once
#include <juce_core/juce_core.h>
#include "ParamSpec.h"
#include <array>
#include <cmath>
#include <vector>

namespace kp
{
namespace presetfile
{
constexpr juce::int64 kMaxBytes = 2 * 1024 * 1024;   // größere Dateien werden nicht gelesen

inline const char* extension() { return ".kap1506"; }

// Wert auf den gültigen Bereich des Parameters bringen (NaN/Inf -> Standardwert)
inline float legalise (const ParamSpec& s, float v)
{
    if (! std::isfinite (v)) return s.def;
    v = std::clamp (v, s.min, s.max);
    if (s.kind != Kind::Float) return (float) std::lround (v);
    if (s.step > 0.f)
        v = std::clamp (s.min + std::round ((v - s.min) / s.step) * s.step, s.min, s.max);
    return v;
}

// Optionaler Zusatz eines Sounds: MIDI-Zuordnung
struct Extras
{
    bool hasMidi = false;
    std::vector<std::pair<int, juce::String>> midi;     // CC-Nummer -> Parameter-ID
};

inline void addExtras (juce::XmlElement& parent, const Extras* ex)
{
    if (ex == nullptr || ! ex->hasMidi) return;
    auto* m = parent.createNewChildElement ("MIDIMAP");
    for (const auto& kv : ex->midi)
    {
        auto* e = m->createNewChildElement ("M");
        e->setAttribute ("cc", kv.first);
        e->setAttribute ("id", kv.second);
    }
}

inline void readExtras (const juce::XmlElement& parent, Extras& ex)
{
    ex = {};
    if (auto* m = parent.getChildByName ("MIDIMAP"))
    {
        ex.hasMidi = true;
        for (auto* e : m->getChildWithTagNameIterator ("M"))
        {
            const int cc = e->getIntAttribute ("cc", -1);
            const auto id = e->getStringAttribute ("id");
            if (cc < 0 || cc > 127 || indexOf (id.toStdString()) < 0) continue;     // ungültige Einträge überspringen
            ex.midi.emplace_back (cc, id);
        }
    }
}

inline juce::String toXml (const std::array<float, NUM_PARAMS>& values, const juce::String& name, const Extras* extras = nullptr)
{
    juce::XmlElement root ("KapitaenPreset");
    root.setAttribute ("version", 1);
    root.setAttribute ("synth", "Kapitaen 1506");
    root.setAttribute ("name", name);
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        if (i == PITCHWHEEL) continue;          // Spielhilfe, gehört nicht zum Klang
        auto* e = root.createNewChildElement ("P");
        e->setAttribute ("id", juce::String (specs()[(size_t) i].id));
        e->setAttribute ("v", (double) values[(size_t) i]);
    }
    addExtras (root, extras);
    return root.toString();
}

// <KapitaenPreset>-Element -> Parameterwerte. false = keine gültigen Parameter enthalten.
inline bool fromElement (const juce::XmlElement& xml, std::array<float, NUM_PARAMS>& values, Extras* extras = nullptr)
{
    if (extras != nullptr) readExtras (xml, *extras);
    for (int i = 0; i < NUM_PARAMS; ++i)
        values[(size_t) i] = specs()[(size_t) i].def;

    int found = 0;
    for (auto* e : xml.getChildWithTagNameIterator ("P"))
    {
        const int idx = indexOf (e->getStringAttribute ("id").toStdString());
        if (idx < 0 || ! e->hasAttribute ("v")) continue;
        values[(size_t) idx] = legalise (specs()[(size_t) idx], (float) e->getDoubleAttribute ("v"));
        ++found;
    }
    return found > 0;
}

// Text -> Parameterwerte. false = keine gültige Preset-Datei.
inline bool fromXml (const juce::String& text, std::array<float, NUM_PARAMS>& values, Extras* extras = nullptr)
{
    auto xml = juce::XmlDocument::parse (text);
    if (xml == nullptr || ! xml->hasTagName ("KapitaenPreset"))
        return false;
    return fromElement (*xml, values, extras);
}

inline bool readFile (const juce::File& f, std::array<float, NUM_PARAMS>& values, juce::String* textOut = nullptr, Extras* extras = nullptr)
{
    if (! f.existsAsFile()) return false;
    const auto size = f.getSize();
    if (size <= 0 || size > kMaxBytes) return false;

    const auto text = f.loadFileAsString();
    if (! fromXml (text, values, extras)) return false;
    if (textOut != nullptr) *textOut = text;
    return true;
}

// ---------------------------------------------------------------------------------------------
// Soundbanks
constexpr juce::int64 kMaxBankBytes = 32 * 1024 * 1024;
constexpr int kMaxBankPresets = 2000;

inline const char* bankExtension() { return ".kap1506bank"; }

struct BankPreset { juce::String name; std::array<float, NUM_PARAMS> values {}; Extras extras; };
struct Bank       { juce::String name; std::vector<BankPreset> presets; };

inline juce::String bankToXml (const juce::String& bankName, const std::vector<BankPreset>& presets)
{
    juce::XmlElement root ("KapitaenBank");
    root.setAttribute ("version", 1);
    root.setAttribute ("synth", "Kapitaen 1506");
    root.setAttribute ("name", bankName);
    for (const auto& pr : presets)
    {
        auto* e = root.createNewChildElement ("KapitaenPreset");
        e->setAttribute ("name", pr.name);
        for (int i = 0; i < NUM_PARAMS; ++i)
        {
            const auto& sp = specs()[(size_t) i];
            if (std::fabs (pr.values[(size_t) i] - sp.def) < 1e-6f) continue;     // Standardwerte weglassen
            auto* p = e->createNewChildElement ("P");
            p->setAttribute ("id", juce::String (sp.id));
            p->setAttribute ("v", (double) pr.values[(size_t) i]);
        }
        addExtras (*e, &pr.extras);
    }
    return root.toString();
}

// Ungültige Einzelsounds werden übersprungen. false = keine Bank-Datei oder kein einziger gültiger Sound.
inline bool bankFromXml (const juce::String& text, Bank& out)
{
    auto xml = juce::XmlDocument::parse (text);
    if (xml == nullptr || ! xml->hasTagName ("KapitaenBank"))
        return false;

    out.name = xml->getStringAttribute ("name").trim();
    out.presets.clear();
    for (auto* e : xml->getChildWithTagNameIterator ("KapitaenPreset"))
    {
        if ((int) out.presets.size() >= kMaxBankPresets) break;
        BankPreset bp;
        bp.name = e->getStringAttribute ("name").trim();
        if (bp.name.isEmpty()) bp.name = "Sound " + juce::String ((int) out.presets.size() + 1);
        // ein Sound darf auch nur aus Standardwerten bestehen (z. B. "Init"): Element zählt trotzdem
        fromElement (*e, bp.values, &bp.extras);
        out.presets.push_back (std::move (bp));
    }
    return ! out.presets.empty();
}

inline bool readBankFile (const juce::File& f, Bank& out)
{
    if (! f.existsAsFile()) return false;
    const auto size = f.getSize();
    if (size <= 0 || size > kMaxBankBytes) return false;
    if (! bankFromXml (f.loadFileAsString(), out)) return false;
    if (out.name.isEmpty()) out.name = f.getFileNameWithoutExtension();
    return true;
}
} // namespace presetfile
} // namespace kp

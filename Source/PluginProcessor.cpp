#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "RandomPatch.h"
#include "MidiExport.h"

using namespace kp;

namespace
{
// Standard-CC-Zuordnung (jederzeit per MIDI-Learn änderbar). Die Regler/Fader des Oxygen 61 Pro lassen
// sich im Gerät frei belegen - einfach per Learn zuweisen.
struct DefaultCc { int cc; const char* id; };
const DefaultCc kDefaultCc[] = {
    { 7,  "master"    }, { 5,  "v_glide"   },
    { 74, "flt_cut"   }, { 71, "flt_res"   }, { 73, "flt_env"  }, { 72, "fe_d"     },
    { 75, "flt_drive" }, { 76, "arp_gate"  }, { 77, "arp_swing" }, { 78, "lfo_cut" },
    { 91, "rv_mix"    }, { 93, "ch_mix"    }, { 94, "dl_mix"   },
    { 80, "ds_drive"  }, { 83, "ds_mix"    }, { 81, "comp"     },
};

juce::NormalisableRange<float> makeRange (const ParamSpec& s)
{
    juce::NormalisableRange<float> r (s.min, s.max, s.step);
    if (s.centre > s.min && s.centre < s.max)
        r.setSkewForCentre (s.centre);
    return r;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout KapitaenProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const auto& s = specs()[(size_t) i];
        const juce::ParameterID pid { s.id, 1 };
        const juce::String name = s.name;

        switch (s.kind)
        {
            case Kind::Float:
                layout.add (std::make_unique<juce::AudioParameterFloat> (
                    pid, name, makeRange (s), s.def,
                    juce::AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([i] (float v, int) { return juce::String (formatParam (i, v)); })
                        .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); })));
                break;
            case Kind::Choice:
            {
                juce::StringArray items;
                for (auto& c : s.choices) items.add (c);
                layout.add (std::make_unique<juce::AudioParameterChoice> (pid, name, items, (int) s.def));
                break;
            }
            case Kind::Toggle:
                layout.add (std::make_unique<juce::AudioParameterBool> (pid, name, s.def > 0.5f));
                break;
        }
    }
    return layout;
}

KapitaenProcessor::KapitaenProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "KAPITAEN", createLayout())
{
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const auto& id = specs()[(size_t) i].id;
        params[(size_t) i] = apvts.getParameter (id);
        raw[(size_t) i] = apvts.getRawParameterValue (id);
    }
    for (int i = 0; i < NUM_PARAMS; ++i) { ccValue[(size_t) i].store (0.f); ccDirty[(size_t) i].store (false); ccIdle[(size_t) i] = -1; }
    resetMidiMapToDefaults();
    for (auto& k : lastKeys) k.store (36);
    startTimerHz (30);
}

bool KapitaenProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void KapitaenProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    Params p;
    for (int i = 0; i < NUM_PARAMS; ++i) p.v[(size_t) i] = raw[(size_t) i]->load();
    engine.setParams (p);
    engine.prepare (sampleRate);
    scratch.setSize (2, juce::jmax (samplesPerBlock, 1), false, false, true);
}

//==============================================================================
void KapitaenProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    if (scratch.getNumSamples() < numSamples)
        scratch.setSize (2, numSamples, false, false, true);

    for (int c = 0; c < buffer.getNumChannels(); ++c)
        buffer.clear (c, 0, numSamples);

    Params p;
    for (int i = 0; i < NUM_PARAMS; ++i)
        p.v[(size_t) i] = raw[(size_t) i]->load();
    engine.setParams (p);
    {
        const float w = p.v[(size_t) PITCHWHEEL];   // Pitch Wheel als Host-Parameter (Automation/Aufnahme)
        if (w != lastWheelSeen) { lastWheelSeen = w; engine.setPitchBend (w); }
    }
    {
        double bpm = 120.0, ppq = 0.0;
        bool playing = false;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                if (auto q = pos->getPpqPosition()) { ppq = *q; playing = pos->getIsPlaying(); }
            }
        engine.setTempo (bpm);
        engine.setHostPosition (ppq, playing);   // Arp/LFO/Delay folgen dem DAW-Takt
    }

    float* l = scratch.getWritePointer (0);
    float* r = scratch.getWritePointer (1);

    // MIDI sample-genau abarbeiten: Block an jedem Ereignis teilen
    int pos = 0;
    for (const auto meta : midi)
    {
        const int evPos = juce::jlimit (0, numSamples, meta.samplePosition);
        if (evPos > pos)
        {
            engine.process (l + pos, r + pos, evPos - pos);
            pos = evPos;
        }
        handleMidiMessage (meta.getMessage());
    }
    if (pos < numSamples)
        engine.process (l + pos, r + pos, numSamples - pos);

    if (buffer.getNumChannels() >= 2)
    {
        buffer.copyFrom (0, 0, l, numSamples);
        buffer.copyFrom (1, 0, r, numSamples);
    }
    else if (buffer.getNumChannels() == 1)
    {
        float* o = buffer.getWritePointer (0);
        for (int i = 0; i < numSamples; ++i) o[i] = 0.5f * (l[i] + r[i]);
    }
}

void KapitaenProcessor::handleMidiMessage (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
    {
        // neuer Griff nach dem Loslassen aller Tasten ersetzt die gemerkten Tasten (für den MIDI-Export)
        if (keysDown <= 0) { keysDown = 0; lastKeyCount.store (0); }
        ++keysDown;
        const int c = lastKeyCount.load();
        if (c < (int) lastKeys.size()) { lastKeys[(size_t) c].store (m.getNoteNumber()); lastKeyCount.store (c + 1); }
        engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    }
    else if (m.isNoteOff())
    {
        keysDown = juce::jmax (0, keysDown - 1);
        engine.noteOff (m.getNoteNumber());
    }
    else if (m.isAllNotesOff())       engine.allNotesOff();
    else if (m.isAllSoundOff())       engine.allSoundOff();
    else if (m.isPitchWheel())
    {
        engine.setPitchBend ((float) (m.getPitchWheelValue() - 8192) / 8192.f);
        applyNormalised (PITCHWHEEL, (float) m.getPitchWheelValue() / 16383.f);
    }
    else if (m.isChannelPressure())   engine.setAftertouch ((float) m.getChannelPressureValue() / 127.f);
    else if (m.isController())        handleController (m.getControllerNumber(), m.getControllerValue());
}

void KapitaenProcessor::handleController (int cc, int value)
{
    lastCc.store (cc);
    lastCcValue.store (value);

    // Sustain-Pedal und Channel-Mode-Nachrichten haben feste Bedeutung und werden nie gelernt
    if (cc == 64)  { engine.setSustain (value >= 64); return; }
    if (cc == 120) { engine.allSoundOff(); return; }
    if (cc == 123) { engine.allNotesOff(); return; }
    if (cc == 0 || cc == 32 || cc >= 120) return;

    // MIDI-Learn: nächster eingehender CC wird dem gewählten Parameter zugewiesen
    const int learn = learnIndex.load();
    if (learn >= 0)
    {
        for (auto& e : ccMap)
            if (e.load() == learn) e.store (-1);
        ccMap[(size_t) cc].store (learn);
        learnedCc.store (cc);
        learnedParam.store (learn);
        learnEvent.fetch_add (1);
        learnIndex.store (-1);
    }

    const int target = ccMap[(size_t) cc].load();
    if (target >= 0)
    {
        applyNormalised (target, (float) value / 127.f);
        return;
    }
    if (cc == 1)
        engine.setModWheel ((float) value / 127.f);
}

void KapitaenProcessor::applyNormalised (int paramIndex, float normalised)
{
    // Audio-Thread: Wert sofort setzen (der Klang folgt unmittelbar), ohne den Host aufzurufen.
    if (auto* p = params[(size_t) paramIndex])
    {
        p->setValue (normalised);
        ccValue[(size_t) paramIndex].store (normalised);
        ccDirty[(size_t) paramIndex].store (true);
    }
}

void KapitaenProcessor::flushMidiParamChanges()
{
    // Message-Thread: Host (Automation / Parameteranzeige) und Oberfläche über CC-Änderungen informieren.
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        auto* p = params[(size_t) i];
        if (p == nullptr) continue;

        if (ccDirty[(size_t) i].exchange (false))
        {
            if (ccIdle[(size_t) i] < 0) p->beginChangeGesture();
            ccIdle[(size_t) i] = 0;
            p->setValueNotifyingHost (ccValue[(size_t) i].load());
        }
        else if (ccIdle[(size_t) i] >= 0 && ++ccIdle[(size_t) i] > 6)   // ca. 200 ms ohne Bewegung: Geste beenden
        {
            p->endChangeGesture();
            ccIdle[(size_t) i] = -1;
        }
    }
}

//==============================================================================
int KapitaenProcessor::getCcForParam (int paramIndex) const
{
    for (int cc = 0; cc < 128; ++cc)
        if (ccMap[(size_t) cc].load() == paramIndex) return cc;
    return -1;
}

void KapitaenProcessor::clearMappingForParam (int paramIndex)
{
    for (auto& e : ccMap)
        if (e.load() == paramIndex) e.store (-1);
}

void KapitaenProcessor::clearAllMappings()
{
    for (auto& e : ccMap) e.store (-1);
}

void KapitaenProcessor::resetMidiMapToDefaults()
{
    clearAllMappings();
    for (const auto& d : kDefaultCc)
    {
        const int idx = indexOf (d.id);
        if (idx >= 0) ccMap[(size_t) d.cc].store (idx);
    }
}

//==============================================================================
int KapitaenProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const juce::String KapitaenProcessor::getProgramName (int index)
{
    const auto& p = factoryPresets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? juce::String (p[(size_t) index].name) : juce::String();
}

void KapitaenProcessor::setCurrentProgram (int index)
{
    const auto& presets = factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return;
    currentProgram = index;
    clearSelectionLabels();
    bankMode = SoundbankMode;
    applyValues (presets[(size_t) index].values);
}

//==============================================================================
// Anwender-Presets
juce::File KapitaenProcessor::getUserPresetDir()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("CSSynth").getChildFile ("Kapitaen 1506 Sounds");
}

std::vector<juce::File> KapitaenProcessor::scanUserPresets()
{
    std::vector<juce::File> out;
    const auto dir = getUserPresetDir();
    if (! dir.isDirectory()) return out;

    for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*" + juce::String (presetfile::extension())))
        out.push_back (f);

    std::sort (out.begin(), out.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFileName().compareNatural (b.getFileName()) < 0; });
    return out;
}

juce::File KapitaenProcessor::importPresetFile (const juce::File& source)
{
    std::array<float, NUM_PARAMS> values {};
    juce::String text;
    if (! presetfile::readFile (source, values, &text))
        return {};

    const auto dir = getUserPresetDir();
    if (source.getParentDirectory() == dir)       // liegt schon im Preset-Ordner
        return source;
    if (! dir.createDirectory().wasOk())
        return {};

    auto base = juce::File::createLegalFileName (source.getFileNameWithoutExtension()).trim();
    if (base.isEmpty()) base = "Preset";

    auto dest = dir.getChildFile (base + presetfile::extension());
    for (int n = 2; dest.exists() && n < 1000; ++n)   // vorhandene Presets nie überschreiben
        dest = dir.getChildFile (base + " " + juce::String (n) + presetfile::extension());
    if (dest.exists()) return {};

    return dest.replaceWithText (text) ? dest : juce::File();
}

bool KapitaenProcessor::exportPresetToFile (const juce::File& dest, const juce::String& presetName, const presetfile::Extras* extras)
{
    std::array<float, NUM_PARAMS> values {};
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (auto* p = params[(size_t) i])
            values[(size_t) i] = p->convertFrom0to1 (p->getValue());

    if (! dest.getParentDirectory().createDirectory().wasOk()) return false;
    if (! dest.replaceWithText (presetfile::toXml (values, presetName, extras))) return false;

    if (dest.getParentDirectory() == getUserPresetDir())
    {
        clearSelectionLabels();
        currentUserPreset = dest.getFileNameWithoutExtension();
        bankMode = UserMode;
    }
    return true;
}

bool KapitaenProcessor::loadPresetFile (const juce::File& file, juce::String* info)
{
    std::array<float, NUM_PARAMS> values {};
    presetfile::Extras extras;
    if (! presetfile::readFile (file, values, nullptr, &extras))
        return false;

    for (int i = 0; i < NUM_PARAMS; ++i)
        if (auto* p = params[(size_t) i])
            p->setValueNotifyingHost (p->convertTo0to1 (values[(size_t) i]));

    const auto note = applyExtras (extras);
    if (info != nullptr) *info = note;

    clearSelectionLabels();
    currentUserPreset = file.getFileNameWithoutExtension();
    bankMode = UserMode;
    return true;
}

//==============================================================================
// Bänke
juce::File KapitaenProcessor::getBankDir()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("CSSynth").getChildFile ("Kapitaen 1506 Banks");
}

std::vector<juce::File> KapitaenProcessor::scanBankFiles()
{
    std::vector<juce::File> out;
    const auto dir = getBankDir();
    if (! dir.isDirectory()) return out;

    for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*" + juce::String (presetfile::bankExtension())))
        out.push_back (f);

    std::sort (out.begin(), out.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFileName().compareNatural (b.getFileName()) < 0; });
    return out;
}

bool KapitaenProcessor::readBank (const juce::File& file, presetfile::Bank& out)
{
    return presetfile::readBankFile (file, out);
}

juce::File KapitaenProcessor::importBankFile (const juce::File& source, juce::String& message)
{
    presetfile::Bank bank;
    if (! presetfile::readBankFile (source, bank))
    {
        message = "NOT A VALID SOUNDBANK FILE";
        return {};
    }

    const auto dir = getBankDir();
    if (source.getParentDirectory() == dir)           // liegt schon im Bank-Ordner
        return source;
    if (! dir.createDirectory().wasOk())
    {
        message = "COULD NOT CREATE BANK FOLDER";
        return {};
    }

    const auto text = source.loadFileAsString();
    auto base = juce::File::createLegalFileName (source.getFileNameWithoutExtension()).trim();
    if (base.isEmpty()) base = "Soundbank";

    auto dest = dir.getChildFile (base + presetfile::bankExtension());
    for (int n = 2; dest.exists() && n < 1000; ++n)
    {
        if (dest.loadFileAsString() == text) return dest;       // dieselbe Bank ist schon geladen
        dest = dir.getChildFile (base + " " + juce::String (n) + presetfile::bankExtension());
    }
    if (dest.exists()) { message = "TOO MANY BANKS WITH THIS NAME"; return {}; }

    if (! dest.replaceWithText (text)) { message = "COULD NOT COPY BANK FILE"; return {}; }
    return dest;
}

void KapitaenProcessor::applyBankPreset (const juce::String& id, const presetfile::BankPreset& preset, juce::String* info)
{
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (auto* p = params[(size_t) i])
            p->setValueNotifyingHost (p->convertTo0to1 (preset.values[(size_t) i]));

    const auto note = applyExtras (preset.extras);
    if (info != nullptr) *info = note;

    clearSelectionLabels();
    bankMode = SoundbankMode;
    soundbankId = id;
    soundbankPreset = preset.name;
    currentUserPreset = {};
    if (id.isEmpty())
        for (int k = 0; k < getNumPrograms(); ++k)
            if (getProgramName (k) == preset.name) { currentProgram = k; break; }
}

presetfile::Extras KapitaenProcessor::captureExtras (bool includeMidi) const
{
    presetfile::Extras ex;
    if (includeMidi)
    {
        ex.hasMidi = true;
        for (int cc = 0; cc < 128; ++cc)
        {
            const int idx = ccMap[(size_t) cc].load();
            if (idx >= 0) ex.midi.emplace_back (cc, juce::String (specs()[(size_t) idx].id));
        }
    }
    return ex;
}

juce::String KapitaenProcessor::applyExtras (const presetfile::Extras& ex)
{
    juce::String note;
    if (ex.hasMidi)
    {
        learnIndex.store (-1);
        clearAllMappings();
        for (const auto& kv : ex.midi)
        {
            const int idx = indexOf (kv.second.toStdString());
            if (idx >= 0 && juce::isPositiveAndBelow (kv.first, 128)) ccMap[(size_t) kv.first].store (idx);
        }
        note += "+ MIDI MAP";
    }
    return note.trim();
}

juce::File KapitaenProcessor::userPresetFileFor (const juce::String& name)
{
    auto base = juce::File::createLegalFileName (name.trim()).trim();
    if (base.isEmpty()) base = "My Sound";
    return getUserPresetDir().getChildFile (base + presetfile::extension());
}

bool KapitaenProcessor::saveUserPreset (const juce::String& name, bool overwrite, juce::File& savedFile, const presetfile::Extras* extras)
{
    savedFile = userPresetFileFor (name);
    if (savedFile.exists() && ! overwrite) return false;
    return exportPresetToFile (savedFile, savedFile.getFileNameWithoutExtension(), extras);
}

bool KapitaenProcessor::exportUserBank (const juce::File& dest, const juce::String& bankName, int& count)
{
    std::vector<presetfile::BankPreset> list;
    for (const auto& f : scanUserPresets())
    {
        presetfile::BankPreset bp;
        if (! presetfile::readFile (f, bp.values, nullptr, &bp.extras)) continue;
        bp.name = f.getFileNameWithoutExtension();
        list.push_back (std::move (bp));
    }
    count = (int) list.size();
    if (list.empty()) return false;
    if (! dest.getParentDirectory().createDirectory().wasOk()) return false;
    return dest.replaceWithText (presetfile::bankToXml (bankName, list));
}

bool KapitaenProcessor::trashFile (const juce::File& f)
{
    return f.existsAsFile() && (f.moveToTrash() || f.deleteFile());
}

//==============================================================================
void KapitaenProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();

    juce::ValueTree map ("MIDIMAP");
    for (int cc = 0; cc < 128; ++cc)
    {
        const int idx = ccMap[(size_t) cc].load();
        if (idx < 0) continue;
        juce::ValueTree e ("MAP");
        e.setProperty ("cc", cc, nullptr);
        e.setProperty ("param", juce::String (specs()[(size_t) idx].id), nullptr);
        map.appendChild (e, nullptr);
    }
    state.appendChild (map, nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("userPreset", currentUserPreset, nullptr);
    state.setProperty ("bankMode", bankMode, nullptr);
    state.setProperty ("soundbank", soundbankId, nullptr);
    state.setProperty ("soundbankPreset", soundbankPreset, nullptr);

    state.setProperty ("randomLabel", randomLabel, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void KapitaenProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;

    auto tree = juce::ValueTree::fromXml (*xml);

    auto map = tree.getChildWithName ("MIDIMAP");
    if (map.isValid())
    {
        clearAllMappings();
        for (auto e : map)
        {
            const int cc = (int) e.getProperty ("cc", -1);
            const int idx = indexOf (e.getProperty ("param").toString().toStdString());
            if (cc >= 0 && cc < 128 && idx >= 0) ccMap[(size_t) cc].store (idx);
        }
        tree.removeChild (map, nullptr);
    }
    currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) tree.getProperty ("program", 0));
    currentUserPreset = tree.getProperty ("userPreset").toString();
    {
        const int fallback = currentUserPreset.isNotEmpty() ? (int) UserMode : (int) SoundbankMode;   // Zustand aus älterer Version
        bankMode = (int) tree.getProperty ("bankMode", fallback) == (int) UserMode ? UserMode : SoundbankMode;
    }
    soundbankId = tree.getProperty ("soundbank").toString();
    soundbankPreset = tree.getProperty ("soundbankPreset").toString();
    randomLabel = tree.getProperty ("randomLabel").toString();
    undoStack.clear();
    apvts.replaceState (tree);
    if (auto* pw = params[(size_t) PITCHWHEEL]) pw->setValueNotifyingHost (0.5f);   // Wheel nach dem Laden immer in Mittelstellung
    lastWheelSeen = 0.f;
}

//==============================================================================
// Zufall + Undo
std::array<float, NUM_PARAMS> KapitaenProcessor::currentValues() const
{
    std::array<float, NUM_PARAMS> v {};
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (auto* p = params[(size_t) i]) v[(size_t) i] = p->convertFrom0to1 (p->getValue());
    return v;
}

void KapitaenProcessor::applyValues (const std::array<float, NUM_PARAMS>& v)
{
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        if (i == PITCHWHEEL) continue;
        if (auto* p = params[(size_t) i])
        {
            const float n = p->convertTo0to1 (v[(size_t) i]);
            if (std::abs (n - p->getValue()) > 1.0e-6f) p->setValueNotifyingHost (n);
        }
    }
}

void KapitaenProcessor::clearSelectionLabels()
{
    soundbankId = {}; soundbankPreset = {}; currentUserPreset = {}; randomLabel = {};
}

void KapitaenProcessor::pushUndo()
{
    undoStack.push_back (currentValues());
    while (undoStack.size() > 30) undoStack.erase (undoStack.begin());
}

void KapitaenProcessor::randomizeSound()
{
    pushUndo();
    auto v = currentValues();
    const auto seed = (std::uint32_t) juce::Random::getSystemRandom().nextInt();
    rnd::Dice d (seed);
    rnd::randomSound (v, d);
    applyValues (v);
    clearSelectionLabels();
    randomLabel = "RANDOM SOUND " + juce::String::toHexString ((int) (seed & 0xffff)).toUpperCase();
    bankMode = SoundbankMode;
}

void KapitaenProcessor::randomizeArp()
{
    pushUndo();
    auto v = currentValues();
    const auto seed = (std::uint32_t) juce::Random::getSystemRandom().nextInt();
    rnd::Dice d (seed);
    rnd::randomArp (v, d);
    applyValues (v);
    const auto prev = randomLabel;
    clearSelectionLabels();
    randomLabel = (prev.startsWith ("RANDOM SOUND") ? prev.upToFirstOccurrenceOf (" + ", false, false) + " + " : juce::String ("RANDOM "))
                  + "ARP " + juce::String::toHexString ((int) (seed & 0xffff)).toUpperCase();
    bankMode = SoundbankMode;
}

void KapitaenProcessor::varyArp()
{
    pushUndo();
    auto v = currentValues();
    rnd::Dice d ((std::uint32_t) juce::Random::getSystemRandom().nextInt());
    rnd::varyArp (v, d);
    applyValues (v);
}

bool KapitaenProcessor::undoRandom()
{
    if (undoStack.empty()) return false;
    applyValues (undoStack.back());
    undoStack.pop_back();
    return true;
}

//==============================================================================
// Arp-Muster als MIDI-Clip
std::vector<int> KapitaenProcessor::getLastKeys() const
{
    std::vector<int> k;
    const int n = juce::jlimit (0, (int) lastKeys.size(), lastKeyCount.load());
    for (int i = 0; i < n; ++i) k.push_back (juce::jlimit (0, 127, lastKeys[(size_t) i].load()));
    return k;
}

juce::String KapitaenProcessor::clipBaseName() const
{
    juce::String n = currentUserPreset;
    if (n.isEmpty()) n = soundbankPreset;
    if (n.isEmpty()) n = randomLabel;
    if (n.isEmpty()) n = const_cast<KapitaenProcessor*> (this)->getProgramName (currentProgram);
    n = juce::File::createLegalFileName (n).trim();
    return "Kapitaen Arp - " + (n.isEmpty() ? juce::String ("Pattern") : n);
}

juce::File KapitaenProcessor::arpMidiTempFile (int bars) const
{
    return juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Kapitaen 1506")
               .getChildFile (clipBaseName() + " (" + juce::String (bars) + (bars == 1 ? " Bar" : " Bars") + ").mid");
}

juce::File KapitaenProcessor::arpMidiSaveFile (int bars) const
{
    const auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                         .getChildFile ("CSSynth").getChildFile ("Kapitaen 1506 MIDI");
    const auto base = clipBaseName() + " (" + juce::String (bars) + (bars == 1 ? " Bar" : " Bars") + ")";
    auto f = dir.getChildFile (base + ".mid");
    for (int n = 2; f.exists() && n < 1000; ++n) f = dir.getChildFile (base + " " + juce::String (n) + ".mid");
    return f;
}

juce::File KapitaenProcessor::writeArpMidi (const juce::File& dest, int bars, int rootNote, int& noteCount, juce::String& keysText)
{
    static const char* const names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    std::vector<int> keys;
    if (rootNote >= 0) keys.push_back (juce::jlimit (0, 127, rootNote));
    else keys = getLastKeys();
    if (keys.empty()) keys.push_back (36);
    keysText = {};
    for (int k : keys) keysText << (keysText.isEmpty() ? "" : " ") << names[k % 12] << (k / 12);   // MIDI 60 = C5 wie in FL Studio

    const auto clip = kp::captureArpClip (currentValues(), keys, bars);
    noteCount = (int) clip.notes.size();

    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, "Kapitaen 1506 Arp"), 0.0);
    seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);
    for (const auto& n : clip.notes)
    {
        seq.addEvent (juce::MidiMessage::noteOn (1, n.note, (juce::uint8) n.vel), (double) n.start);
        seq.addEvent (juce::MidiMessage::noteOff (1, n.note), (double) n.end);
    }
    seq.updateMatchedPairs();

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (clip.ppq);
    mf.addTrack (seq);

    if (! dest.getParentDirectory().createDirectory().wasOk()) return {};
    dest.deleteFile();
    {
        juce::FileOutputStream os (dest);
        if (! os.openedOk() || ! mf.writeTo (os, 1)) return {};
        os.flush();
    }
    return dest;
}

juce::AudioProcessorEditor* KapitaenProcessor::createEditor() { return new KapitaenEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KapitaenProcessor(); }

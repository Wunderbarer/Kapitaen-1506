#pragma once
#include <atomic>
#include <array>
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include "Dsp/Engine.h"
#include "ParamSpec.h"
#include "Presets.h"
#include "PresetFile.h"

class KapitaenProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    KapitaenProcessor();
    ~KapitaenProcessor() override { stopTimer(); }

    // --- AudioProcessor ---
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Kapitaen 1506"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- Parameter ---
    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter* getParam (int index) const { return params[(size_t) index]; }

    // --- MIDI-Learn / CC-Zuordnung (Oxygen 61 Pro oder beliebiger Controller) ---
    void startLearn (int paramIndex)  { learnIndex.store (paramIndex); }
    void cancelLearn()                { learnIndex.store (-1); }
    void setLearnArmed (bool on)      { learnArmed.store (on); if (! on) learnIndex.store (-1); }
    bool isLearnArmed() const         { return learnArmed.load(); }
    int  getLearnIndex() const        { return learnIndex.load(); }
    int  getCcForParam (int paramIndex) const;
    void clearMappingForParam (int paramIndex);
    void resetMidiMapToDefaults();
    void clearAllMappings();
    int  getLastCc() const            { return lastCc.load(); }
    int  getLastCcValue() const       { return lastCcValue.load(); }
    void flushMidiParamChanges();     // meldet CC-Änderungen an Host und Oberfläche (Message-Thread; läuft per Timer)
    int  getLearnEvent() const        { return learnEvent.load(); }
    int  getLearnedCc() const         { return learnedCc.load(); }
    int  getLearnedParam() const      { return learnedParam.load(); }

    // --- Eigene Sounds (.kap1506): Import / Export. Nur im Message-Thread aufrufen. ---
    static juce::File getUserPresetDir();                              // Dokumente/CSSynth/Kapitaen 1506 Sounds
    static std::vector<juce::File> scanUserPresets();
    static juce::File importPresetFile (const juce::File& source);     // prüfen + in den Sound-Ordner kopieren
    bool exportPresetToFile (const juce::File& dest, const juce::String& presetName, const kp::presetfile::Extras* extras = nullptr);
    bool loadPresetFile (const juce::File& file, juce::String* info = nullptr);
    juce::String getCurrentUserPreset() const { return currentUserPreset; }

    // --- Zwei Bänke: SOUNDBANKS (Werks-Bank + geladene .kap1506bank-Dateien, nur lesen) und USER (eigene Sounds) ---
    enum BankMode { SoundbankMode = 0, UserMode = 1 };
    int  getBankMode() const                    { return bankMode; }
    void setBankMode (int m)                    { bankMode = m == UserMode ? UserMode : SoundbankMode; }
    juce::String getSoundbankId() const         { return soundbankId; }
    juce::String getSoundbankPreset() const     { return soundbankPreset; }

    static juce::File getBankDir();                                          // Dokumente/CSSynth/Kapitaen 1506 Banks
    static std::vector<juce::File> scanBankFiles();
    static juce::File importBankFile (const juce::File& source, juce::String& message);
    static bool readBank (const juce::File& file, kp::presetfile::Bank& out);
    void applyBankPreset (const juce::String& soundbankId, const kp::presetfile::BankPreset& preset, juce::String* info = nullptr);

    static juce::File userPresetFileFor (const juce::String& name);
    bool saveUserPreset (const juce::String& name, bool overwrite, juce::File& savedFile, const kp::presetfile::Extras* extras = nullptr);
    bool exportUserBank (const juce::File& dest, const juce::String& bankName, int& count);
    kp::presetfile::Extras captureExtras (bool includeMidi) const;
    juce::String applyExtras (const kp::presetfile::Extras& ex);
    static bool trashFile (const juce::File& f);

    // --- Zufall (Message-Thread) ---
    void randomizeSound();          // RANDOM SOUND: neuer Klang, Arp-Muster bleibt
    void randomizeArp();            // RANDOM ARP: neues Muster, Klang bleibt
    void varyArp();                 // VARY: Muster an wenigen Stellen abwandeln
    bool undoRandom();              // letzten Zufalls-Schritt zurücknehmen
    bool canUndo() const            { return ! undoStack.empty(); }
    juce::String getRandomLabel() const { return randomLabel; }   // Anzeige im Sound-Feld nach einem Zufalls-Schritt

    int getArpStep() const { return engine.getArpStep(); }

    // --- Arp-Muster als MIDI-Clip (Message-Thread) ---
    // rootNote < 0: zuletzt gespielte Taste(n), sonst diese Note. Ergebnis: geschriebene .mid-Datei ({} = Fehler).
    juce::File writeArpMidi (const juce::File& dest, int bars, int rootNote, int& noteCount, juce::String& keysText);
    juce::File arpMidiTempFile (int bars) const;       // Zieldatei für Drag & Drop (Temp-Ordner)
    juce::File arpMidiSaveFile (int bars) const;       // Dokumente/CSSynth/Kapitaen 1506 MIDI (neuer Name)
    std::vector<int> getLastKeys() const;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleMidiMessage (const juce::MidiMessage&);
    void handleController (int cc, int value);
    void applyNormalised (int paramIndex, float normalised);   // Audio-Thread: wirkt sofort, Host/Oberfläche folgen im Message-Thread
    void timerCallback() override { flushMidiParamChanges(); }  // 30 Hz

    std::array<float, kp::NUM_PARAMS> currentValues() const;
    void applyValues (const std::array<float, kp::NUM_PARAMS>& v);
    void pushUndo();
    void clearSelectionLabels();

    kp::Engine engine;
    std::array<juce::RangedAudioParameter*, kp::NUM_PARAMS> params {};
    std::array<std::atomic<float>*, kp::NUM_PARAMS> raw {};

    std::array<std::atomic<int>, 128> ccMap;   // CC-Nummer -> Parameter-Index (-1 = frei)
    std::atomic<int> learnIndex { -1 };
    std::atomic<bool> learnArmed { false };
    std::atomic<int> lastCc { -1 }, lastCcValue { 0 };
    float lastWheelSeen = 0.f;
    std::atomic<int> learnEvent { 0 }, learnedCc { -1 }, learnedParam { -1 };

    std::array<std::atomic<float>, kp::NUM_PARAMS> ccValue;
    std::array<std::atomic<bool>, kp::NUM_PARAMS> ccDirty;
    std::array<int, kp::NUM_PARAMS> ccIdle {};
    int currentProgram = 0;
    int bankMode = SoundbankMode;
    juce::String soundbankId, soundbankPreset;
    juce::String currentUserPreset;
    juce::String randomLabel;
    std::vector<std::array<float, kp::NUM_PARAMS>> undoStack;

    juce::AudioBuffer<float> scratch;

    // zuletzt gegriffene Taste(n) für den MIDI-Export (Audio-Thread schreibt, Message-Thread liest)
    std::array<std::atomic<int>, 16> lastKeys;
    std::atomic<int> lastKeyCount { 0 };
    int keysDown = 0;
    juce::String clipBaseName() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KapitaenProcessor)
};

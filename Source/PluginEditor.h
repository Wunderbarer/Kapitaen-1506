#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include "PluginProcessor.h"
#include "Look.h"
#include "StepEditor.h"

// Feld "DRAG MIDI": ziehen = MIDI-Clip des Arp-Musters per Drag & Drop in die DAW, klicken = als Datei speichern
class MidiDragButton : public juce::Component
{
public:
    std::function<void()> onDragOut, onClick;

    void mouseEnter (const juce::MouseEvent&) override { over = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { over = false; repaint(); }
    void mouseDown (const juce::MouseEvent&) override  { dragged = false; down = true; repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragged && e.getDistanceFromDragStart() > 5)
        {
            dragged = true;
            if (onDragOut) onDragOut();
        }
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        down = false; repaint();
        if (! dragged && onClick) onClick();
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (1.f);
        glowRect (g, r, col::magenta, 4.f, over ? 0.9f : 0.5f);
        g.setGradientFill (juce::ColourGradient (col::magenta.withAlpha (down ? 0.75f : over ? 0.55f : 0.4f), r.getX(), r.getY(),
                                                 juce::Colour (0xff1a0a24), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.f);
        g.setColour (col::magenta);
        g.drawRoundedRectangle (r, 4.f, 1.3f);
        // kleines Notensymbol (drei Balken) links
        g.setColour (col::ice);
        const float x = r.getX() + 9.f, y = r.getCentreY();
        g.fillRect (x, y - 5.f, 7.f, 2.5f); g.fillRect (x + 4.f, y - 1.f, 7.f, 2.5f); g.fillRect (x + 1.f, y + 3.f, 9.f, 2.5f);
        g.setFont (CyberLook::labelFont (11.f));
        g.drawText ("DRAG MIDI", r.withTrimmedLeft (22.f).toNearestInt(), juce::Justification::centred, false);
    }

private:
    bool over = false, down = false, dragged = false;
};

// Oberfläche in festen Entwurfskoordinaten (1320 x 900), die beim Skalieren des Fensters
// als Ganzes vergrößert/verkleinert wird.
class MainPanel : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    static constexpr int W = 1320, H = 900;

    explicit MainPanel (KapitaenProcessor&);
    ~MainPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Per Drag & Drop ins Fenster: Sound-Dateien (.kap1506) werden importiert, Soundbanks (.kap1506bank) geladen
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    void timerCallback() override;

    // --- Zwei Bänke: SOUNDBANKS (Werks-Bank + geladene Bank-Dateien) und USER (eigene Sounds) ---
    void applyMode (int mode);
    void rebuildBankBox();
    void rebuildPresetBox();
    void syncPresetBox();
    void updateBankControls();
    void stepPreset (int direction);
    void startImport();
    void startSave();
    void saveUserSound (const juce::String& name, bool overwrite, bool withMidi);
    void startDeleteUserSound();
    void startExportBank();
    void startLoadBank();
    void loadBankFile (const juce::File& f);
    void startRemoveBank();
    void importFiles (const juce::Array<juce::File>& files);
    void showNotice (const juce::String& text);
    void askSave (const juce::String& initial, std::function<void (const juce::String&, bool)> onOk);
    void askConfirm (const juce::String& title, const juce::String& message, const juce::String& okText,
                     std::function<void()> onOk);

    template <typename T, typename... Args>
    T* add (Args&&... args)
    {
        auto* c = new T (std::forward<Args> (args)...);
        owned.add (c);
        addAndMakeVisible (c);
        return c;
    }
    KnobCell* knob (int paramIdx, const juce::String& label, juce::Rectangle<int> bounds, int knobSize, int labelH = 16, bool showValue = false);
    FaderCell* fader (int paramIdx, const juce::String& label, juce::Rectangle<int> bounds, bool accent = false);
    ToggleLed* toggle (int paramIdx, const juce::String& label, juce::Rectangle<int> bounds);

    struct Cell { int idx; const char* label; int type; };      // type: 0 Regler, 1 Regler mit Wertanzeige, 2 Taster
    struct Section { const char* title; std::vector<Cell> cells; int cellW; };
    void buildStrip (const std::vector<Section>& secs, int y, int h, int knobSize);

    void buildOscillators();
    void buildFilter();
    void buildEnvelopes();
    void buildArp();
    void selectLane (int lane);

    KapitaenProcessor& proc;
    CyberLook look;
    juce::OwnedArray<juce::Component> owned;
    std::vector<LearnWidget*> learners;

    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, resetMidiBtn { "RESET MIDI MAP" }, learnBtn { "MIDI LEARN: OFF" };
    juce::TextButton btnA { "LOAD BANK" }, btnB { "REMOVE" };
    juce::TextButton tabBtn[2] { juce::TextButton ("SOUNDBANKS"), juce::TextButton ("USER SOUNDS") };
    juce::TextButton deleteBtn { "DELETE" }, exportBtn { "EXPORT BANK" };
    juce::ComboBox bankBox;
    juce::TextButton rndSoundBtn { "RANDOM SOUND" }, rndArpBtn { "RANDOM ARP" }, varyBtn { "VARY ARP" }, undoBtn { "UNDO" };

    static constexpr int kLaneTabs = 7;
    juce::TextButton laneBtn[kLaneTabs];
    juce::ComboBox modDestBox;
    std::unique_ptr<juce::ComboBoxParameterAttachment> modDestAtt;
    StepEditor* stepEditor = nullptr;
    juce::ComboBox midiRootBox, midiBarsBox;
    MidiDragButton midiDrag;
    void dragArpMidi();
    void saveArpMidi();
    int midiBars() const;
    int midiRoot() const;
    TextBlock* laneHint = nullptr;

    int shownMode = -1;
    juce::String viewBankId;
    std::vector<juce::File> bankFiles;
    std::unique_ptr<kp::presetfile::Bank> viewBank;
    juce::String bankCaption;
    int titleRight = 330;
    juce::String midiText = "NO MIDI CC RECEIVED YET";

    std::vector<juce::File> userFiles;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String notice;
    int noticeTicks = 0;
    int seenLearnEvent = 0;

    struct Group { juce::String title; juce::Rectangle<int> r; };
    std::vector<Group> groups;
    std::vector<juce::Rectangle<int>> sections;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};

class KapitaenEditor : public juce::AudioProcessorEditor
{
public:
    explicit KapitaenEditor (KapitaenProcessor&);
    void resized() override;

private:
    MainPanel panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KapitaenEditor)
};

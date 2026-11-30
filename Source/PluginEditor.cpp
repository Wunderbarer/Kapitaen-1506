#include "PluginEditor.h"

using namespace kp;
using juce::Rectangle;

namespace
{
constexpr int kRowAY = 92, kRowAH = 286;          // Oszillatoren / Filter / Hüllkurven
constexpr int kRowBY = 386, kRowBH = 104;         // Stimme / LFO / Ausgang
constexpr int kArpY = 498, kArpH = 268;           // Arpeggiator
constexpr int kFxY = 774, kFxH = 94;              // Effekte
constexpr int kFootY = 872;

const int kLaneOrder[7] = { LN_VEL, LN_CUT, LN_PITCH, LN_GATE, LN_MOD, LN_PROB, LN_RATCH };
const char* const kLaneTab[7] = { "VELOCITY", "CUTOFF", "PITCH", "GATE / TIE", "MOD", "CHANCE", "RATCHET" };
const char* const kLaneHint[7] = {
    "VELOCITY per step: accents and ghost notes (volume and filter follow VEL>VOL and VEL>CUT).",
    "CUTOFF offset per step (up to +/- 3 octaves) on top of the filter envelope.",
    "PITCH per step in semitones (wheel = 1 semitone). Mode LINE: hold ONE key, this lane writes the bassline.",
    "GATE length per step. Drag to the top = TIE: the note is held into the next step (same note = bound, new note = legato).",
    "MOD lane: modulates the target chosen at the top right (resonance, decay, drive, PW, osc 2, sub, delay throw).",
    "CHANCE: probability that the step plays. Keeps long patterns alive and never quite the same.",
    "RATCHET: the step is struck 2, 3 or 4 times within its length (rolls and fills)." };

// Seitenwangen: dunkles Metall mit neonfarbener Kante
void drawSide (juce::Graphics& g, Rectangle<int> r, bool leftSide)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff12142b), (float) r.getX(), 0.f,
                                             juce::Colour (0xff05060d), (float) r.getRight(), 0.f, false));
    g.fillRect (r);
    const int ex = leftSide ? r.getRight() - 2 : r.getX();
    g.setColour (col::cyan.withAlpha (0.18f)); g.fillRect (ex - (leftSide ? 2 : -2), r.getY(), 4, r.getHeight());
    g.setColour (col::cyan.withAlpha (0.9f));  g.fillRect (ex, r.getY(), 2, r.getHeight());
    g.setColour (col::magenta.withAlpha (0.8f));
    for (int y = 40; y < r.getHeight(); y += 140) g.fillRect (r.getX() + 4, y, r.getWidth() - 8, 2);
}

void drawPanel (juce::Graphics& g, Rectangle<int> r, const juce::String& title)
{
    const auto rf = r.toFloat();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff10132a), rf.getX(), rf.getY(),
                                             juce::Colour (0xff080a17), rf.getX(), rf.getBottom(), false));
    g.fillRoundedRectangle (rf, 6.f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (rf.reduced (0.5f), 6.f, 1.f);
    g.setColour (col::cyan.withAlpha (0.75f));
    g.fillRect (rf.getRight() - 40.f, rf.getY() + 0.5f, 38.f, 1.5f);
    g.fillRect (rf.getRight() - 1.5f, rf.getY() + 2.f, 1.f, 14.f);

    if (title.isNotEmpty())
    {
        const auto bar = Rectangle<float> (rf.getX() + 1.f, rf.getY() + 1.f, rf.getWidth() - 2.f, 24.f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1b1f45), bar.getX(), 0.f, juce::Colour (0xff0a0b1a), bar.getRight(), 0.f, false));
        g.fillRoundedRectangle (bar, 5.f);
        g.setColour (col::cyan.withAlpha (0.25f)); g.fillRect (bar.getX() + 10.f, bar.getBottom() - 4.f, 34.f, 5.f);
        g.setColour (col::cyan);    g.fillRect (bar.getX() + 10.f, bar.getBottom() - 3.f, 34.f, 2.f);
        g.setColour (col::magenta); g.fillRect (bar.getX() + 46.f, bar.getBottom() - 3.f, 20.f, 2.f);
        g.setColour (col::violet);  g.fillRect (bar.getX() + 68.f, bar.getBottom() - 3.f, 10.f, 2.f);
        g.setColour (col::ice);
        g.setFont (CyberLook::labelFont (13.f));
        g.drawText (title, (int) bar.getX() + 90, (int) bar.getY(), (int) bar.getWidth() - 100, 22, juce::Justification::centredLeft, false);
    }
}

void drawGroupLabel (juce::Graphics& g, Rectangle<int> r, const juce::String& text)
{
    g.setColour (col::ice);
    g.setFont (CyberLook::labelFont (10.f));
    g.drawFittedText (text, r.getX(), r.getY(), r.getWidth(), 14, juce::Justification::centredLeft, 1, 0.8f);
    g.setColour (col::cyan);    g.fillRect (r.getX(), r.getY() + 16, 22, 2);
    g.setColour (col::magenta); g.fillRect (r.getX() + 24, r.getY() + 16, 12, 2);
    g.setColour (col::violet);  g.fillRect (r.getX() + 38, r.getY() + 16, 6, 2);
}
} // namespace

//==============================================================================
MainPanel::MainPanel (KapitaenProcessor& p) : proc (p)
{
    setLookAndFeel (&look);
    setSize (W, H);

    buildOscillators();
    buildFilter();
    buildEnvelopes();

    buildStrip ({
        { "VOICE", { { V_MODE, "MODE", 1 }, { V_GLIDE, "GLIDE", 0 }, { V_BEND, "BEND", 0 }, { V_VELAMP, "VEL>VOL", 0 }, { V_DRIFT, "DRIFT", 0 } }, 66 },
        { "LFO", { { LFO_SYNC, "HOST SYNC", 2 }, { LFO_RATE, "RATE", 0 }, { LFO_DIV, "NOTE", 1 }, { LFO_SHAPE, "SHAPE", 1 },
                   { LFO_PITCH, "PITCH", 0 }, { LFO_CUT, "CUTOFF", 0 }, { LFO_PWM, "PWM", 0 } }, 66 },
        { "OUTPUT", { { M_COMP, "COMP", 0 }, { M_MONOBASS, "MONO BASS", 2 }, { M_MASTER, "VOLUME", 0 } }, 70 },
    }, kRowBY, kRowBH, 44);

    buildArp();

    buildStrip ({
        { "DISTORTION", { { DS_TYPE, "TYPE", 1 }, { DS_DRIVE, "DRIVE", 0 }, { DS_TONE, "TONE", 0 }, { DS_MIX, "MIX", 0 } }, 46 },
        { "CHORUS", { { CH_RATE, "RATE", 0 }, { CH_DEPTH, "DEPTH", 0 }, { CH_MIX, "MIX", 0 } }, 46 },
        { "PHASER", { { PH_RATE, "RATE", 0 }, { PH_DEPTH, "DEPTH", 0 }, { PH_FB, "FDBK", 0 }, { PH_MIX, "MIX", 0 } }, 46 },
        { "FLANGER", { { FL_RATE, "RATE", 0 }, { FL_DEPTH, "DEPTH", 0 }, { FL_FB, "FDBK", 0 }, { FL_MIX, "MIX", 0 } }, 46 },
        { "DELAY", { { DL_SYNC, "HOST SYNC", 2 }, { DL_TIME, "TIME", 0 }, { DL_DIV, "NOTE", 1 }, { DL_FB, "FDBK", 0 },
                     { DL_MIX, "MIX", 0 }, { DL_PING, "PING-PONG", 2 } }, 48 },
        { "REVERB", { { RV_SIZE, "SIZE", 0 }, { RV_DAMP, "DAMP", 0 }, { RV_MIX, "MIX", 0 } }, 46 },
    }, kFxY, kFxH, 40);

    // Kopfzeile: zwei Bänke. SOUNDBANKS = Werks-Bank + geladene Bank-Dateien (Id 1..N je Bank), USER = eigene Sounds (Id 1000+).
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (proc.getBankMode() == KapitaenProcessor::UserMode || shownMode == KapitaenProcessor::UserMode)
        {
            if (id >= 1000)
            {
                const size_t k = (size_t) (id - 1000);
                juce::String info;
                if (k < userFiles.size() && ! proc.loadPresetFile (userFiles[k], &info))
                {
                    showNotice ("COULD NOT READ SOUND FILE");
                    syncPresetBox();
                }
                else if (info.isNotEmpty())
                    showNotice ("LOADED " + userFiles[k].getFileNameWithoutExtension().toUpperCase() + "  " + info);
                updateBankControls();
            }
            return;
        }
        if (id < 1) return;
        if (viewBank == nullptr)
            proc.setCurrentProgram (id - 1);
        else if ((size_t) (id - 1) < viewBank->presets.size())
        {
            juce::String info;
            proc.applyBankPreset (viewBankId, viewBank->presets[(size_t) (id - 1)], &info);
            if (info.isNotEmpty()) showNotice ("LOADED " + viewBank->presets[(size_t) (id - 1)].name.toUpperCase() + "  " + info);
        }
        updateBankControls();
    };
    addAndMakeVisible (presetBox);

    bankBox.onChange = [this]
    {
        const int id = bankBox.getSelectedId();
        if (id < 1) return;
        viewBankId = id == 1 ? juce::String() : (size_t) (id - 2) < bankFiles.size() ? bankFiles[(size_t) (id - 2)].getFileName() : juce::String();
        rebuildPresetBox();
    };
    addAndMakeVisible (bankBox);

    for (int i = 0; i < 2; ++i)
    {
        tabBtn[i].setClickingTogglesState (false);
        tabBtn[i].onClick = [this, i] { applyMode (i); };
        addAndMakeVisible (tabBtn[i]);
    }
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (+1); };
    addAndMakeVisible (prevBtn);
    addAndMakeVisible (nextBtn);

    btnA.onClick = [this] { if (shownMode == KapitaenProcessor::UserMode) startImport(); else startLoadBank(); };
    btnB.onClick = [this] { if (shownMode == KapitaenProcessor::UserMode) startSave();   else startRemoveBank(); };
    deleteBtn.onClick = [this] { startDeleteUserSound(); };
    exportBtn.onClick = [this] { startExportBank(); };
    addAndMakeVisible (btnA);
    addAndMakeVisible (btnB);
    addAndMakeVisible (deleteBtn);
    addAndMakeVisible (exportBtn);

    // Zufall
    rndSoundBtn.onClick = [this] { proc.randomizeSound(); syncPresetBox(); showNotice ("NEW RANDOM SOUND  -  ARP PATTERN KEPT  (UNDO = BACK)"); };
    rndArpBtn.onClick   = [this] { proc.randomizeArp();   syncPresetBox(); showNotice ("NEW RANDOM ARP PATTERN  -  ARP SWITCHED ON, HOLD A KEY"); };
    varyBtn.onClick     = [this] { proc.varyArp();        showNotice ("ARP PATTERN VARIED"); };
    undoBtn.onClick     = [this] { if (proc.undoRandom()) showNotice ("UNDONE"); };
    for (auto* b : { &rndSoundBtn, &rndArpBtn, &varyBtn, &undoBtn }) addAndMakeVisible (b);

    viewBankId = proc.getSoundbankId();
    applyMode (proc.getBankMode());

    resetMidiBtn.onClick = [this]
    {
        proc.cancelLearn();
        proc.resetMidiMapToDefaults();
        notice = "MIDI MAP RESET TO DEFAULTS"; noticeTicks = 60;
    };
    addAndMakeVisible (resetMidiBtn);

    learnBtn.setClickingTogglesState (true);
    learnBtn.onClick = [this]
    {
        proc.setLearnArmed (learnBtn.getToggleState());
        learnBtn.setButtonText (learnBtn.getToggleState() ? "MIDI LEARN: ON" : "MIDI LEARN: OFF");
        repaint();
    };
    addAndMakeVisible (learnBtn);

    seenLearnEvent = proc.getLearnEvent();
    startTimerHz (20);
}

MainPanel::~MainPanel()
{
    stopTimer();
    modDestAtt.reset();
    setLookAndFeel (nullptr);
}

KnobCell* MainPanel::knob (int idx, const juce::String& label, Rectangle<int> b, int ks, int lh, bool showValue)
{
    auto* k = add<KnobCell> (proc, idx, label, ks, lh, showValue);
    k->setBounds (b);
    learners.push_back (&k->getSlider());
    return k;
}

FaderCell* MainPanel::fader (int idx, const juce::String& label, Rectangle<int> b, bool accent)
{
    auto* f = add<FaderCell> (proc, idx, label, accent);
    f->setBounds (b);
    learners.push_back (&f->getSlider());
    return f;
}

ToggleLed* MainPanel::toggle (int idx, const juce::String& label, Rectangle<int> b)
{
    auto* t = add<ToggleLed> (proc, idx, label);
    t->setBounds (b);
    learners.push_back (t);
    return t;
}

//==============================================================================
void MainPanel::buildOscillators()
{
    const int x0 = 20, y0 = kRowAY, w = 500;
    groups.push_back ({ "OSCILLATORS", { x0, y0, w, kRowAH } });
    const int cx = x0 + 92, cw = 66, ch = 80, ks = 44;

    int y = y0 + 32;
    groups.push_back ({ "OSC 1", { x0 + 12, y + 10, 76, 20 } });
    knob (O1_WAVE,  "WAVE",     { cx + cw * 0, y, cw, ch }, ks, 14, true);
    knob (O1_OCT,   "OCTAVE",   { cx + cw * 1, y, cw, ch }, ks, 14, true);
    knob (O1_PW,    "PULSE W.", { cx + cw * 2, y, cw, ch }, ks, 14);
    knob (O1_LEVEL, "LEVEL",    { cx + cw * 3, y, cw, ch }, ks, 14)->getSlider().getProperties().set ("accent", true);
    auto* hint = add<TextBlock> ("PULSE W. shapes the pulse wave of both oscillators.", 10.f);
    hint->setBounds (cx + cw * 4 + 6, y + 10, cw * 2 - 4, 44);

    y = y0 + 116;
    groups.push_back ({ "OSC 2", { x0 + 12, y + 10, 76, 20 } });
    knob (O2_WAVE,  "WAVE",   { cx + cw * 0, y, cw, ch }, ks, 14, true);
    knob (O2_OCT,   "OCTAVE", { cx + cw * 1, y, cw, ch }, ks, 14, true);
    knob (O2_SEMI,  "SEMI",   { cx + cw * 2, y, cw, ch }, ks, 14);
    knob (O2_FINE,  "FINE",   { cx + cw * 3, y, cw, ch }, ks, 14);
    knob (O2_LEVEL, "LEVEL",  { cx + cw * 4, y, cw, ch }, ks, 14)->getSlider().getProperties().set ("accent", true);
    toggle (O2_SYNC, "HARD SYNC", { cx + cw * 5, y, cw, 62 });

    y = y0 + 200;
    groups.push_back ({ "SUB + UNISON", { x0 + 12, y + 10, 76, 20 } });
    knob (SUB_WAVE,   "SUB WAVE",  { cx + cw * 0, y, cw, ch }, ks, 14, true);
    knob (SUB_LEVEL,  "SUB LEVEL", { cx + cw * 1, y, cw, ch }, ks, 14)->getSlider().getProperties().set ("accent", true);
    knob (NOISE,      "NOISE",     { cx + cw * 2, y, cw, ch }, ks, 14);
    knob (UNI_VOICES, "UNISON",    { cx + cw * 3, y, cw, ch }, ks, 14, true);
    knob (UNI_DETUNE, "DETUNE",    { cx + cw * 4, y, cw, ch }, ks, 14);
    knob (UNI_WIDTH,  "WIDTH",     { cx + cw * 5, y, cw, ch }, ks, 14);
}

void MainPanel::buildFilter()
{
    const int x0 = 530, y0 = kRowAY, w = 340;
    groups.push_back ({ "FILTER", { x0, y0, w, kRowAH } });

    auto* t = add<ChoiceButtons> (proc, FLT_TYPE, juce::StringArray { "Ladder 24", "Ladder 12", "SVF 12", "SVF Band" }, "TYPE");
    t->setBounds (x0 + 10, y0 + 38, 106, t->preferredHeight());
    learners.push_back (t);

    knob (FLT_CUT, "CUTOFF",    { x0 + 118, y0 + 32, 110, 100 }, 80, 16);
    knob (FLT_RES, "RESONANCE", { x0 + 228, y0 + 40, 104, 92 }, 62, 16);

    const int y = y0 + 146, cw = 64;
    knob (FLT_DRIVE, "DRIVE",     { x0 + 10 + cw * 0, y, cw, 80 }, 44, 14);
    knob (FLT_ENV,   "ENV AMT",   { x0 + 10 + cw * 1, y, cw, 80 }, 44, 14);
    knob (FLT_KEY,   "KEY TRK",   { x0 + 10 + cw * 2, y, cw, 80 }, 44, 14);
    knob (FLT_VEL,   "VEL>CUT",   { x0 + 10 + cw * 3, y, cw, 80 }, 44, 14);
    knob (FLT_HPF,   "HIGH PASS", { x0 + 10 + cw * 4, y, cw, 80 }, 44, 14);

    auto* hint = add<TextBlock> ("LADDER 24: round, fat   |   LADDER 12: brighter, more bite   |   SVF 12: smooth   |   SVF BAND: hollow, nasal. ENV AMT is bipolar.", 10.f);
    hint->setBounds (x0 + 14, y0 + 236, w - 28, 44);
}

void MainPanel::buildEnvelopes()
{
    const int x0 = 880, y0 = kRowAY, w = 420;
    groups.push_back ({ "ENVELOPES", { x0, y0, w, kRowAH } });
    const int fw = 44, fy = y0 + 58, fh = 216;
    const int fx = x0 + 18, ax = fx + 4 * fw + 30;
    groups.push_back ({ "FILTER EG", { fx, y0 + 32, 4 * fw, 16 } });
    groups.push_back ({ "AMPLIFIER EG", { ax, y0 + 32, 4 * fw, 16 } });
    const char* lbl[4] = { "A", "D", "S", "R" };
    const int fi[4] = { FE_A, FE_D, FE_S, FE_R };
    const int ai[4] = { AE_A, AE_D, AE_S, AE_R };
    for (int i = 0; i < 4; ++i) fader (fi[i], lbl[i], { fx + i * fw, fy, fw, fh });
    for (int i = 0; i < 4; ++i) fader (ai[i], lbl[i], { ax + i * fw, fy, fw, fh }, i == 2);
}

void MainPanel::buildStrip (const std::vector<Section>& secs, int y, int h, int ks)
{
    int total = 0;
    for (auto& s : secs) total += 16 + (int) s.cells.size() * s.cellW;
    const int margin = 8;
    const int avail = (W - 40) - 2 * margin;
    const float gap = secs.size() > 1 ? (float) (avail - total) / (float) (secs.size() - 1) : 0.f;

    float x = (float) (20 + margin);
    groups.push_back ({ "", { 20, y, W - 40, h } });

    for (auto& s : secs)
    {
        const int sw = 16 + (int) s.cells.size() * s.cellW;
        sections.push_back ({ (int) x, y + 6, sw, h - 12 });
        groups.push_back ({ s.title, { (int) x + 8, y + 10, sw - 16, 14 } });

        int cx = (int) x + 8;
        for (auto& c : s.cells)
        {
            const int top = y + (ks >= 44 ? 32 : 30);
            if (c.type == 2)
                toggle (c.idx, c.label, { cx, top - 2, s.cellW, 60 });
            else
            {
                auto* k = knob (c.idx, c.label, { cx, top, s.cellW, ks + 26 }, ks, 14, c.type == 1);
                if (c.idx == M_MASTER) k->getSlider().getProperties().set ("accent", true);
            }
            cx += s.cellW;
        }
        x += (float) sw + gap;
    }
}

void MainPanel::buildArp()
{
    const int x0 = 20, y0 = kArpY, w = W - 40;
    groups.push_back ({ "ARPEGGIATOR  -  16-STEP BASS SEQUENCER", { x0, y0, w, kArpH } });

    const int cx = x0 + 12, cw = 78, rh = 76;
    int y = y0 + 32;
    toggle (ARP_ON,    "ARP ON",    { cx + cw * 0, y, cw, 62 });
    toggle (ARP_SYNC,  "HOST SYNC", { cx + cw * 1, y, cw, 62 });
    toggle (ARP_LATCH, "LATCH",     { cx + cw * 2, y, cw, 62 });
    knob (ARP_BPM, "TEMPO", { cx + cw * 3, y, cw, 72 }, 44, 14, true);
    y += rh;
    knob (ARP_STEPS, "STEPS",   { cx + cw * 0, y, cw, 72 }, 44, 14, true);
    knob (ARP_RATE,  "RATE",    { cx + cw * 1, y, cw, 72 }, 44, 14, true);
    knob (ARP_MODE,  "MODE",    { cx + cw * 2, y, cw, 72 }, 44, 14, true);
    knob (ARP_OCT,   "OCTAVES", { cx + cw * 3, y, cw, 72 }, 44, 14, true);
    y += rh;
    knob (ARP_GATE,   "GATE",    { cx + cw * 0, y, cw, 72 }, 44, 14);
    knob (ARP_SWING,  "SWING",   { cx + cw * 1, y, cw, 72 }, 44, 14);
    knob (ARP_ACCENT, "ACCENT",  { cx + cw * 2, y, cw, 72 }, 44, 14);
    knob (ARP_MODAMT, "MOD AMT", { cx + cw * 3, y, cw, 72 }, 44, 14);

    const int ex = x0 + 344, ew = x0 + w - 12 - ex;
    for (int i = 0; i < kLaneTabs; ++i)
    {
        laneBtn[i].setButtonText (kLaneTab[i]);
        laneBtn[i].setClickingTogglesState (false);
        laneBtn[i].onClick = [this, i] { selectLane (i); };
        laneBtn[i].setBounds (ex + StepEditor::kLabelW + i * 88, y0 + 32, 84, 22);
        addAndMakeVisible (laneBtn[i]);
    }

    const auto& md = specs()[(size_t) ARP_MODDEST];
    for (size_t i = 0; i < md.choices.size(); ++i) modDestBox.addItem (juce::String (md.choices[i]).toUpperCase(), (int) i + 1);
    modDestAtt = std::make_unique<juce::ComboBoxParameterAttachment> (*proc.getParam (ARP_MODDEST), modDestBox);
    modDestBox.setBounds (ex + ew - 152, y0 + 32, 152, 22);
    addAndMakeVisible (modDestBox);

    stepEditor = add<StepEditor> (proc);
    stepEditor->setBounds (ex, y0 + 62, ew, 172);

    // MIDI-Clip: Tonart/Grundton und Länge, dann "DRAG MIDI" in die DAW ziehen
    static const char* const nn[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    midiRootBox.addItem ("LAST KEYS", 1);
    for (int n = 0; n < 12; ++n) midiRootBox.addItem ("ROOT " + juce::String (nn[n]) + "3", 2 + n);   // MIDI 36..47 (C3 wie in FL Studio)
    midiRootBox.setSelectedId (1, juce::dontSendNotification);
    midiRootBox.setTooltip ("Keys for the MIDI clip: the last key(s) you played, or a fixed root note");
    midiBarsBox.addItem ("1 BAR", 1); midiBarsBox.addItem ("2 BARS", 2); midiBarsBox.addItem ("4 BARS", 4); midiBarsBox.addItem ("8 BARS", 8);
    midiBarsBox.setSelectedId (2, juce::dontSendNotification);
    midiRootBox.setBounds (ex + ew - 344, y0 + 240, 112, 22);
    midiBarsBox.setBounds (ex + ew - 226, y0 + 240, 90, 22);
    midiDrag.setBounds (ex + ew - 130, y0 + 238, 130, 26);
    midiDrag.onDragOut = [this] { dragArpMidi(); };
    midiDrag.onClick = [this] { saveArpMidi(); };
    addAndMakeVisible (midiRootBox);
    addAndMakeVisible (midiBarsBox);
    addAndMakeVisible (midiDrag);

    laneHint = nullptr;
    selectLane (0);
}

void MainPanel::selectLane (int i)
{
    i = juce::jlimit (0, kLaneTabs - 1, i);
    for (int k = 0; k < kLaneTabs; ++k) laneBtn[k].setToggleState (k == i, juce::dontSendNotification);
    if (stepEditor != nullptr) stepEditor->setLane (kLaneOrder[i]);
    if (laneHint != nullptr) { owned.removeObject (laneHint); laneHint = nullptr; }
    const int ex = 20 + 344, ew = 20 + (W - 40) - 12 - ex;
    laneHint = add<TextBlock> (kLaneHint[i], 10.5f);
    laneHint->setBounds (ex + StepEditor::kLabelW, kArpY + 238, ew - StepEditor::kLabelW - 354, 28);
}

int MainPanel::midiBars() const { return juce::jmax (1, midiBarsBox.getSelectedId()); }
int MainPanel::midiRoot() const { const int id = midiRootBox.getSelectedId(); return id >= 2 ? 36 + (id - 2) : -1; }

void MainPanel::dragArpMidi()
{
    int count = 0; juce::String keys;
    const auto f = proc.writeArpMidi (proc.arpMidiTempFile (midiBars()), midiBars(), midiRoot(), count, keys);
    if (f == juce::File()) { showNotice ("COULD NOT CREATE MIDI CLIP"); return; }
    showNotice ("MIDI CLIP: " + juce::String (count) + " NOTES, " + juce::String (midiBars()) + " BAR(S), KEYS " + keys + "  -  DROP IT INTO THE DAW");
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, &midiDrag);
}

void MainPanel::saveArpMidi()
{
    int count = 0; juce::String keys;
    const auto f = proc.writeArpMidi (proc.arpMidiSaveFile (midiBars()), midiBars(), midiRoot(), count, keys);
    if (f == juce::File()) { showNotice ("COULD NOT SAVE MIDI FILE"); return; }
    showNotice ("SAVED: DOCUMENTS/CSSYNTH/KAPITAEN 1506 MIDI/" + f.getFileName().toUpperCase());
}

//==============================================================================
void MainPanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff04050a));

    drawSide (g, { 0, 0, 16, H }, true);
    drawSide (g, { W - 16, 0, 16, H }, false);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0b0d20), 0.f, 0.f, col::body, 0.f, (float) H, false));
    g.fillRect (16, 0, W - 32, H);
    g.setColour (col::cyan.withAlpha (0.035f));
    for (int gx = 16; gx < W - 16; gx += 32) g.fillRect (gx, 0, 1, H);
    for (int gy = 0; gy < H; gy += 32)       g.fillRect (16, gy, W - 32, 1);

    // Kopfzeile
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff15183a), 0.f, 0.f, juce::Colour (0xff070815), 0.f, 82.f, false));
    g.fillRect (16, 0, W - 32, 82);
    g.setColour (col::cyan.withAlpha (0.25f)); g.fillRect (16, 80, W - 32, 6);
    g.setColour (col::cyan);                  g.fillRect (16, 82, W - 32, 2);
    g.setColour (col::magenta);               g.fillRect (16, 84, W - 32, 1);

    // Name: KAPITÄN (Orbitron) mit Leuchten und Farbverlauf
    {
        const auto f = fonts::title (38.f).withExtraKerningFactor (0.04f);
        juce::GlyphArrangement ga;
        ga.addLineOfText (f, juce::String (juce::CharPointer_UTF8 ("KAPIT\xc3\x84N")), 0.f, 0.f);
        juce::Path pth;
        ga.createPath (pth);
        const auto bb = pth.getBounds();
        pth.applyTransform (juce::AffineTransform::translation (46.f - bb.getX(), 52.f - bb.getBottom()));
        const auto pb = pth.getBounds();
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (col::cyan.withAlpha (0.05f * (float) (5 - i)));
            g.strokePath (pth, juce::PathStrokeType ((float) i * 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setGradientFill (juce::ColourGradient (col::cyan.brighter (0.2f), pb.getX(), 0.f, col::magenta, pb.getRight(), 0.f, false));
        g.fillPath (pth);
        titleRight = (int) pb.getRight();
    }
    g.setColour (col::iceDim);
    g.setFont (CyberLook::labelFont (10.5f));
    g.drawText ("SYNTHWAVE BASS SYNTHESIZER", 48, 55, 330, 14, juce::Justification::centredLeft, false);
    g.setColour (col::iceDim.withAlpha (0.8f));
    g.setFont (CyberLook::labelFont (8.f));
    g.drawText (juce::String (juce::CharPointer_UTF8 ("\xc2\xa9")) + " by Christian Saak", 48, 67, 330, 11, juce::Justification::centredLeft, false);

    const Rectangle<float> badge ((float) titleRight + 18.f, 12.f, 112.f, 40.f);
    glowRect (g, badge, col::magenta, 6.f, 0.9f);
    g.setColour (juce::Colour (0xff070815));
    g.fillRoundedRectangle (badge, 6.f);
    g.setColour (col::magenta);
    g.drawRoundedRectangle (badge.reduced (1.f), 6.f, 2.f);
    g.setColour (col::ice);
    g.setFont (fonts::model (28.f).withExtraKerningFactor (0.06f));
    g.drawText ("1506", badge.toNearestInt(), juce::Justification::centred, false);

    const juce::Colour stripe[3] = { col::cyan, col::magenta, col::violet };
    const int sx = titleRight + 150;
    for (int i = 0; i < 3; ++i)
    {
        g.setColour (stripe[i].withAlpha (0.25f));
        g.fillRect (sx, 15 + i * 10, 826 - sx, 8);
        g.setColour (stripe[i]);
        g.fillRect (sx, 16 + i * 10, 826 - sx, 4);
    }

    g.setColour (col::ice);
    g.setFont (CyberLook::labelFont (10.5f));
    g.drawText (bankCaption, 842, 65, 452, 14, juce::Justification::centredLeft, false);

    // Bereiche
    for (auto& grp : groups)
        if (grp.r.getHeight() > 30) drawPanel (g, grp.r, grp.title);
    for (auto& s : sections)
    {
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.fillRoundedRectangle (s.toFloat(), 4.f);
        g.setColour (col::edge.withAlpha (0.7f));
        g.drawRoundedRectangle (s.toFloat().reduced (0.5f), 4.f, 1.f);
    }
    for (auto& grp : groups)
        if (grp.r.getHeight() <= 30 && grp.title.isNotEmpty()) drawGroupLabel (g, grp.r, grp.title);

    // Arp: Trennlinie und Beschriftung der Mod-Auswahl
    {
        const int sxl = 20 + 336;
        g.setColour (col::edge);
        g.fillRect (sxl, kArpY + 32, 1, kArpH - 44);
        g.setColour (col::cyan.withAlpha (0.6f));
        g.fillRect (sxl, kArpY + 32, 1, 30);
        g.setColour (col::ice);
        g.setFont (CyberLook::labelFont (10.5f));
        const int ex = 20 + 344, ew = 20 + (W - 40) - 12 - ex;
        g.drawText ("MOD LANE >", ex + ew - 240, kArpY + 32, 82, 22, juce::Justification::centredRight, false);
    }

    // Fußzeile
    g.setColour (col::iceDim);
    g.setFont (CyberLook::labelFont (10.5f, false));
    g.drawText ("RIGHT-CLICK: MIDI LEARN   |   DOUBLE-CLICK: DEFAULT   |   WHEEL: FINE   |   ARP: HOLD ONE KEY",
                36, kFootY, 600, 26, juce::Justification::centredLeft, false);
    g.setColour (col::magenta);
    g.setFont (CyberLook::labelFont (11.f));
    g.drawText (midiText, 600, kFootY, 390, 26, juce::Justification::centredRight, false);
}

void MainPanel::resized()
{
    tabBtn[0].setBounds (842, 8, 108, 20);
    tabBtn[1].setBounds (954, 8, 108, 20);
    bankBox.setBounds (1068, 8, 226, 20);
    deleteBtn.setBounds (1068, 8, 110, 20);
    exportBtn.setBounds (1182, 8, 112, 20);
    presetBox.setBounds (842, 32, 220, 30);
    prevBtn.setBounds (1068, 32, 34, 30);
    nextBtn.setBounds (1106, 32, 34, 30);
    btnA.setBounds (1146, 32, 78, 30);
    btnB.setBounds (1228, 32, 66, 30);

    rndSoundBtn.setBounds (430, 56, 112, 22);
    rndArpBtn.setBounds (548, 56, 104, 22);
    varyBtn.setBounds (658, 56, 92, 22);
    undoBtn.setBounds (756, 56, 70, 22);

    learnBtn.setBounds (1000, kFootY + 2, 140, 22);
    resetMidiBtn.setBounds (1150, kFootY + 2, 140, 22);
}

//==============================================================================
//==============================================================================
// Preset-Auswahl, Import, Export
void MainPanel::applyMode (int mode)
{
    mode = mode == KapitaenProcessor::UserMode ? KapitaenProcessor::UserMode : KapitaenProcessor::SoundbankMode;
    proc.setBankMode (mode);
    shownMode = mode;
    for (int i = 0; i < 2; ++i) tabBtn[i].setToggleState (i == mode, juce::dontSendNotification);

    const bool user = mode == KapitaenProcessor::UserMode;
    bankBox.setVisible (! user);
    deleteBtn.setVisible (user);
    exportBtn.setVisible (user);

    if (! user) rebuildBankBox();
    rebuildPresetBox();
}

void MainPanel::rebuildBankBox()
{
    bankFiles = KapitaenProcessor::scanBankFiles();
    bankBox.clear (juce::dontSendNotification);
    bankBox.addItem ("FACTORY  (" + juce::String (proc.getNumPrograms()) + " SOUNDS)", 1);
    for (size_t k = 0; k < bankFiles.size(); ++k)
        bankBox.addItem (bankFiles[k].getFileNameWithoutExtension(), 2 + (int) k);

    int want = 1;
    if (viewBankId.isNotEmpty())
    {
        bool found = false;
        for (size_t k = 0; k < bankFiles.size(); ++k)
            if (bankFiles[k].getFileName() == viewBankId) { want = 2 + (int) k; found = true; break; }
        if (! found) viewBankId = {};          // Datei existiert nicht mehr: Werks-Bank zeigen
    }
    bankBox.setSelectedId (want, juce::dontSendNotification);
}

void MainPanel::rebuildPresetBox()
{
    presetBox.clear (juce::dontSendNotification);

    if (shownMode == KapitaenProcessor::UserMode)
    {
        userFiles = KapitaenProcessor::scanUserPresets();
        presetBox.setTextWhenNothingSelected (userFiles.empty() ? "NO USER SOUNDS YET - SAVE ONE" : "SELECT A USER SOUND");
        for (size_t k = 0; k < userFiles.size(); ++k)
            presetBox.addItem (userFiles[k].getFileNameWithoutExtension(), 1000 + (int) k);
    }
    else
    {
        viewBank.reset();
        if (viewBankId.isNotEmpty())
        {
            auto b = std::make_unique<kp::presetfile::Bank>();
            if (KapitaenProcessor::readBank (KapitaenProcessor::getBankDir().getChildFile (viewBankId), *b))
                viewBank = std::move (b);
            else
            {
                showNotice ("COULD NOT READ SOUNDBANK - SHOWING FACTORY");
                viewBankId = {};
                bankBox.setSelectedId (1, juce::dontSendNotification);
            }
        }
        presetBox.setTextWhenNothingSelected ("SELECT A SOUND");
        if (viewBank == nullptr)
            for (int i = 0; i < proc.getNumPrograms(); ++i)
                presetBox.addItem (proc.getProgramName (i), i + 1);
        else
            for (size_t i = 0; i < viewBank->presets.size(); ++i)
                presetBox.addItem (viewBank->presets[i].name, (int) i + 1);
    }
    syncPresetBox();
    updateBankControls();
}

void MainPanel::syncPresetBox()
{
    if (shownMode != proc.getBankMode())       // z. B. Programmwechsel durch die DAW oder Zustand geladen
    {
        viewBankId = proc.getSoundbankId();
        applyMode (proc.getBankMode());
        return;
    }

    int want = 0;
    if (shownMode == KapitaenProcessor::UserMode)
    {
        const auto user = proc.getCurrentUserPreset();
        if (user.isNotEmpty())
            for (size_t k = 0; k < userFiles.size(); ++k)
                if (userFiles[k].getFileNameWithoutExtension() == user) { want = 1000 + (int) k; break; }
    }
    else if (proc.getRandomLabel().isEmpty() && viewBankId == proc.getSoundbankId() && proc.getCurrentUserPreset().isEmpty())   // geladener Sound stammt aus dieser Soundbank
    {
        if (viewBank == nullptr)
            want = proc.getCurrentProgram() + 1;
        else
        {
            const auto name = proc.getSoundbankPreset();
            for (size_t i = 0; i < viewBank->presets.size(); ++i)
                if (viewBank->presets[i].name == name) { want = (int) i + 1; break; }
        }
    }
    if (presetBox.getSelectedId() != want)
    {
        presetBox.setSelectedId (want, juce::dontSendNotification);
        updateBankControls();
    }
    // nach RANDOM: Kennung des gewürfelten Sounds anzeigen (kein Eintrag der Liste)
    const auto rl = proc.getRandomLabel();
    if (want == 0 && rl.isNotEmpty() && presetBox.getText() != rl)
        presetBox.setText (rl, juce::dontSendNotification);
}

void MainPanel::updateBankControls()
{
    const bool user = shownMode == KapitaenProcessor::UserMode;
    btnA.setButtonText (user ? "IMPORT" : "LOAD BANK");
    btnB.setButtonText (user ? "SAVE" : "REMOVE");
    btnB.setEnabled (user || viewBankId.isNotEmpty());       // die Werks-Bank lässt sich nicht entfernen
    deleteBtn.setEnabled (user && proc.getCurrentUserPreset().isNotEmpty() && presetBox.getSelectedId() >= 1000);
    exportBtn.setEnabled (user && ! userFiles.empty());

    juce::String c;
    if (user)
        c = "USER BANK  -  " + juce::String ((int) userFiles.size()) + (userFiles.size() == 1 ? " SOUND" : " SOUNDS")
            + "  -  YOUR OWN SOUNDS (SAVE)";
    else if (viewBank == nullptr)
        c = "SOUNDBANK: FACTORY  -  " + juce::String (proc.getNumPrograms()) + " SOUNDS";
    else
        c = "SOUNDBANK: " + viewBank->name.toUpperCase() + "  -  " + juce::String ((int) viewBank->presets.size()) + " SOUNDS";
    if (c != bankCaption)
    {
        bankCaption = c;
        repaint (842, 64, 452, 16);
    }
}

void MainPanel::stepPreset (int direction)
{
    std::vector<int> ids;
    for (int i = 0; i < presetBox.getNumItems(); ++i)
        if (presetBox.getItemId (i) > 0) ids.push_back (presetBox.getItemId (i));
    if (ids.empty()) return;

    const auto it = std::find (ids.begin(), ids.end(), presetBox.getSelectedId());
    const int n = (int) ids.size();
    int next;
    if (it == ids.end()) next = direction > 0 ? 0 : n - 1;      // noch nichts gewählt: erster bzw. letzter Sound
    else                 next = ((int) (it - ids.begin()) + direction + n) % n;
    presetBox.setSelectedId (ids[(size_t) next], juce::sendNotificationSync);
}

void MainPanel::showNotice (const juce::String& text)
{
    notice = text;
    noticeTicks = 120;   // ca. 6 Sekunden bei 20 Hz
}

//------------------------------------------------------------------------------
// kleine Dialoge (Text eingeben / bestätigen)
void MainPanel::askSave (const juce::String& initial, std::function<void (const juce::String&, bool)> onOk)
{
    auto* aw = new juce::AlertWindow ("SAVE TO USER BANK", "Name of your sound (sound + arp pattern are saved together):",
                                      juce::MessageBoxIconType::NoIcon, this);
    aw->addTextEditor ("name", initial, "");
    aw->addComboBox ("midi", { "DO NOT SAVE MIDI MAPPING", "SAVE MIDI MAPPING WITH THE SOUND" }, "");
    aw->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    aw->enterModalState (true, juce::ModalCallbackFunction::create ([aw, onOk] (int r)
    {
        if (r != 1) return;
        const bool midi = aw->getComboBoxComponent ("midi")->getSelectedItemIndex() == 1;
        onOk (aw->getTextEditorContents ("name"), midi);
    }), true);
}

void MainPanel::askConfirm (const juce::String& title, const juce::String& message, const juce::String& okText,
                            std::function<void()> onOk)
{
    auto* aw = new juce::AlertWindow (title, message, juce::MessageBoxIconType::QuestionIcon, this);
    aw->addButton (okText, 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    aw->enterModalState (true, juce::ModalCallbackFunction::create ([onOk] (int r)
    {
        if (r == 1) onOk();
    }), true);
}

//------------------------------------------------------------------------------
// USER-Bank
void MainPanel::startImport()
{
    chooser = std::make_unique<juce::FileChooser> ("Import sounds into the USER bank",
                                                   juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                                                   "*.kap1506;*.xml");
    juce::Component::SafePointer<MainPanel> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::canSelectMultipleItems,
                          [safe] (const juce::FileChooser& fc)
                          {
                              if (safe != nullptr) safe->importFiles (fc.getResults());
                          });
}

void MainPanel::startSave()
{
    juce::String initial = proc.getCurrentUserPreset();
    if (initial.isEmpty()) initial = proc.getSoundbankPreset();
    if (initial.isEmpty() && proc.getRandomLabel().isEmpty()) initial = proc.getProgramName (proc.getCurrentProgram());
    if (initial.isEmpty()) initial = "My Bass";

    juce::Component::SafePointer<MainPanel> safe (this);
    askSave (initial, [safe] (const juce::String& name, bool withMidi)
    {
        if (safe == nullptr) return;
        const auto clean = name.trim();
        if (clean.isEmpty()) { safe->showNotice ("PLEASE ENTER A NAME"); return; }

        if (KapitaenProcessor::userPresetFileFor (clean).exists())
            safe->askConfirm ("SOUND ALREADY EXISTS", "\"" + clean + "\" is already in your USER bank. Replace it?", "REPLACE",
                              [safe, clean, withMidi]
                              { if (safe != nullptr) safe->saveUserSound (clean, true, withMidi); });
        else
            safe->saveUserSound (clean, false, withMidi);
    });
}

void MainPanel::saveUserSound (const juce::String& name, bool overwrite, bool withMidi)
{
    juce::File saved;
    const auto extras = proc.captureExtras (withMidi);
    if (proc.saveUserPreset (name, overwrite, saved, &extras))
    {
        applyMode (KapitaenProcessor::UserMode);
        juce::String msg = "SAVED TO USER BANK: " + saved.getFileNameWithoutExtension().toUpperCase();
        if (extras.hasMidi) msg += "  + MIDI MAP";
        showNotice (msg);
    }
    else
        showNotice ("COULD NOT SAVE SOUND");
}

void MainPanel::startDeleteUserSound()
{
    const auto id = presetBox.getSelectedId();
    if (id < 1000 || (size_t) (id - 1000) >= userFiles.size()) return;
    const auto file = userFiles[(size_t) (id - 1000)];

    juce::Component::SafePointer<MainPanel> safe (this);
    askConfirm ("DELETE SOUND", "Move \"" + file.getFileNameWithoutExtension() + "\" to the recycle bin?", "DELETE",
                [safe, file]
                {
                    if (safe == nullptr) return;
                    if (KapitaenProcessor::trashFile (file))
                    {
                        safe->rebuildPresetBox();
                        safe->showNotice ("DELETED: " + file.getFileNameWithoutExtension().toUpperCase());
                    }
                    else
                        safe->showNotice ("COULD NOT DELETE SOUND");
                });
}

void MainPanel::startExportBank()
{
    chooser = std::make_unique<juce::FileChooser> ("Export USER bank as soundbank file",
                                                   juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                                       .getChildFile ("My Kapitaen Bank" + juce::String (kp::presetfile::bankExtension())),
                                                   "*" + juce::String (kp::presetfile::bankExtension()));
    juce::Component::SafePointer<MainPanel> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr) return;
                              auto f = fc.getResult();
                              if (f == juce::File()) return;
                              f = f.withFileExtension (kp::presetfile::bankExtension());
                              int n = 0;
                              if (safe->proc.exportUserBank (f, f.getFileNameWithoutExtension(), n))
                                  safe->showNotice ("EXPORTED " + juce::String (n) + " SOUNDS: " + f.getFileName().toUpperCase());
                              else
                                  safe->showNotice ("NOTHING TO EXPORT");
                          });
}

//------------------------------------------------------------------------------
// SOUNDBANKS
void MainPanel::startLoadBank()
{
    chooser = std::make_unique<juce::FileChooser> ("Load a soundbank",
                                                   juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                                                   "*" + juce::String (kp::presetfile::bankExtension()));
    juce::Component::SafePointer<MainPanel> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe] (const juce::FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (safe != nullptr && f != juce::File()) safe->loadBankFile (f);
                          });
}

void MainPanel::loadBankFile (const juce::File& f)
{
    juce::String msg;
    const auto dest = KapitaenProcessor::importBankFile (f, msg);
    if (dest == juce::File())
    {
        showNotice (msg.isNotEmpty() ? msg : juce::String ("NOT A VALID SOUNDBANK FILE"));
        return;
    }
    viewBankId = dest.getFileName();
    applyMode (KapitaenProcessor::SoundbankMode);
    showNotice ("LOADED SOUNDBANK: " + dest.getFileNameWithoutExtension().toUpperCase()
                + (viewBank != nullptr ? "  (" + juce::String ((int) viewBank->presets.size()) + " SOUNDS)" : juce::String()));
}

void MainPanel::startRemoveBank()
{
    if (viewBankId.isEmpty()) return;
    const auto file = KapitaenProcessor::getBankDir().getChildFile (viewBankId);
    juce::Component::SafePointer<MainPanel> safe (this);
    askConfirm ("REMOVE SOUNDBANK", "Move \"" + file.getFileNameWithoutExtension() + "\" to the recycle bin?\n"
                "(Your USER sounds are not affected.)", "REMOVE",
                [safe, file]
                {
                    if (safe == nullptr) return;
                    if (KapitaenProcessor::trashFile (file))
                    {
                        safe->viewBankId = {};
                        safe->applyMode (KapitaenProcessor::SoundbankMode);
                        safe->showNotice ("REMOVED SOUNDBANK: " + file.getFileNameWithoutExtension().toUpperCase());
                    }
                    else
                        safe->showNotice ("COULD NOT REMOVE SOUNDBANK");
                });
}

void MainPanel::importFiles (const juce::Array<juce::File>& files)
{
    int good = 0, bad = 0;
    juce::File first;

    for (const auto& f : files)
    {
        const auto dest = KapitaenProcessor::importPresetFile (f);
        if (dest == juce::File()) { ++bad; continue; }
        ++good;
        if (first == juce::File()) first = dest;
    }

    if (first != juce::File())
    {
        proc.loadPresetFile (first);      // den ersten importierten Sound sofort laden (wechselt in die USER-Bank)
        applyMode (KapitaenProcessor::UserMode);
    }

    if (good == 0 && bad == 0) return;    // Dialog ohne Auswahl geschlossen
    juce::String msg = "IMPORTED " + juce::String (good) + (good == 1 ? " SOUND" : " SOUNDS") + " INTO USER BANK";
    if (bad > 0) msg += " | " + juce::String (bad) + " SKIPPED";
    showNotice (msg);
}

bool MainPanel::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
    {
        const auto ext = juce::File (f).getFileExtension().toLowerCase();
        if (ext == kp::presetfile::extension() || ext == ".xml" || ext == kp::presetfile::bankExtension()) return true;
    }
    return false;
}

void MainPanel::filesDropped (const juce::StringArray& files, int, int)
{
    juce::Array<juce::File> presets;
    juce::File bank;
    for (const auto& name : files)
    {
        const juce::File f (name);
        const auto ext = f.getFileExtension().toLowerCase();
        if (ext == kp::presetfile::bankExtension()) bank = f;
        else if (ext == kp::presetfile::extension() || ext == ".xml") presets.add (f);
    }
    if (bank != juce::File()) loadBankFile (bank);
    if (presets.size() > 0) importFiles (presets);
}

void MainPanel::timerCallback()
{
    for (auto* l : learners) l->refreshLearn();
    if (stepEditor != nullptr) stepEditor->setPlaying (proc.getArpStep());
    undoBtn.setEnabled (proc.canUndo());

    syncPresetBox();

    if (const int ev = proc.getLearnEvent(); ev != seenLearnEvent)
    {
        seenLearnEvent = ev;
        const int pi = proc.getLearnedParam();
        if (pi >= 0)
        {
            notice = "LEARNED:  CC " + juce::String (proc.getLearnedCc()) + "  >  " + juce::String (kp::specs()[(size_t) pi].name).toUpperCase();
            noticeTicks = 60;
        }
    }

    juce::String t;
    if (noticeTicks > 0)
    {
        --noticeTicks;
        t = notice;
    }
    else if (proc.getLearnIndex() >= 0)
        t = "MIDI LEARN: MOVE A CONTROLLER ...";
    else if (proc.getLastCc() >= 0)
        t = "LAST CC " + juce::String (proc.getLastCc()) + " = " + juce::String (proc.getLastCcValue());
    else
        t = "NO MIDI CC RECEIVED YET";
    if (t != midiText)
    {
        midiText = t;
        repaint (600, kFootY, 390, 26);
    }
}

//==============================================================================
KapitaenEditor::KapitaenEditor (KapitaenProcessor& p) : juce::AudioProcessorEditor (&p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (MainPanel::W / 2, MainPanel::H / 2, MainPanel::W * 2, MainPanel::H * 2);
    getConstrainer()->setFixedAspectRatio ((double) MainPanel::W / (double) MainPanel::H);

    // Startgröße: 100 %, auf kleinen Bildschirmen so verkleinert, dass das Fenster ganz sichtbar ist
    double scale = 1.0;
    if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        const auto area = d->userArea;
        scale = juce::jmin (1.0, (area.getHeight() - 90.0) / MainPanel::H, (area.getWidth() - 40.0) / MainPanel::W);
        scale = juce::jmax (0.5, scale);
    }
    setSize (juce::roundToInt (MainPanel::W * scale), juce::roundToInt (MainPanel::H * scale));
}

void KapitaenEditor::resized()
{
    panel.setBounds (0, 0, MainPanel::W, MainPanel::H);
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) MainPanel::W));
}

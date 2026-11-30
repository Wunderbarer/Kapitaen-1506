// Kapitän 1506 - Schritt-Editor des Arpeggiators
//
// Oben die gewählte Werte-Spur als Balken (VELOCITY, CUTOFF, PITCH, GATE, MOD, CHANCE, RATCHET),
// darunter drei Schalter-Reihen: ON (Schritt spielt), SLIDE (in den Schritt gleiten), ACCENT.
// Maus: Balken zeichnen (ziehen über mehrere Schritte), Doppelklick = Standardwert, Mausrad = fein
// (PITCH in Halbtönen). Schalter: klicken oder über mehrere Schritte ziehen.
#pragma once
#include "Look.h"

class StepEditor : public juce::Component
{
public:
    static constexpr int kLabelW = 62;

    explicit StepEditor (KapitaenProcessor& p) : proc (p)
    {
        for (int L = 0; L < kp::NUM_LANES; ++L)
            for (int k = 0; k < kp::kMaxSteps; ++k)
            {
                const int idx = kp::stepParam (L, k);
                att[L][k] = std::make_unique<juce::ParameterAttachment> (*p.getParam (idx),
                    [this, L, k] (float v) { val[L][k] = v; repaint(); }, nullptr);
                att[L][k]->sendInitialUpdate();
            }
        stepsAtt = std::make_unique<juce::ParameterAttachment> (*p.getParam (kp::ARP_STEPS),
            [this] (float v) { steps = kp::arpStepsFromIndex ((int) std::lround (v)); repaint(); }, nullptr);
        stepsAtt->sendInitialUpdate();
        onAtt = std::make_unique<juce::ParameterAttachment> (*p.getParam (kp::ARP_ON),
            [this] (float v) { arpOn = v > 0.5f; repaint(); }, nullptr);
        onAtt->sendInitialUpdate();
    }

    void setLane (int lane) { if (lane != curLane) { curLane = lane; repaint(); } }
    int  getLane() const    { return curLane; }
    void setPlaying (int step) { if (step != playing) { playing = step; repaint(); } }

    //------------------------------------------------------------------------------
    void paint (juce::Graphics& g) override
    {
        layout();
        const float cw = cellW();

        // linke Beschriftung
        g.setFont (CyberLook::labelFont (10.5f));
        g.setColour (col::cyan);
        g.drawFittedText (laneTitle (curLane), 0, (int) barArea.getY(), kLabelW - 6, (int) barArea.getHeight(), juce::Justification::centredLeft, 3, 0.8f);
        const char* rowNames[3] = { "ON", "SLIDE", "ACCENT" };
        for (int rI = 0; rI < 3; ++rI)
        {
            g.setColour (col::ice);
            g.drawText (rowNames[rI], 0, (int) rowArea[rI].getY(), kLabelW - 6, (int) rowArea[rI].getHeight(), juce::Justification::centredLeft, false);
        }

        // Balken
        for (int k = 0; k < kp::kMaxSteps; ++k)
        {
            const bool act = k < steps;
            const bool stepOn = val[kp::LN_ON][k] > 0.5f;
            const auto cell = juce::Rectangle<float> (barArea.getX() + (float) k * cw + 2.f, barArea.getY(), cw - 4.f, barArea.getHeight());
            g.setColour (act ? juce::Colour (0xff0b0d1e) : juce::Colour (0xff06070f));
            g.fillRoundedRectangle (cell, 3.f);
            const bool isPlay = arpOn && k == playing && act;
            g.setColour (isPlay ? col::yellow : (k % 4 == 0 ? col::edge.brighter (0.2f) : col::edge.withAlpha (0.55f)));
            g.drawRoundedRectangle (cell.reduced (0.5f), 3.f, isPlay ? 1.8f : 1.f);
            drawBar (g, cell.reduced (4.f, 5.f), k, act, stepOn);
        }

        // Schalter-Reihen
        const int lanes[3] = { kp::LN_ON, kp::LN_SLIDE, kp::LN_ACC };
        const juce::Colour colours[3] = { col::cyan, col::violet, col::magenta };
        for (int rI = 0; rI < 3; ++rI)
            for (int k = 0; k < kp::kMaxSteps; ++k)
            {
                const bool act = k < steps;
                const bool on = val[lanes[rI]][k] > 0.5f;
                const auto r = juce::Rectangle<float> (rowArea[rI].getX() + (float) k * cw + 2.f, rowArea[rI].getY() + 1.f, cw - 4.f, rowArea[rI].getHeight() - 2.f);
                auto c = colours[rI];
                if (on && act) glowRect (g, r, c, 3.f, 0.45f);
                g.setGradientFill (juce::ColourGradient (on ? c.withAlpha (act ? 0.55f : 0.18f) : juce::Colour (0xff15193a), r.getX(), r.getY(),
                                                         on ? c.darker (0.6f).withAlpha (act ? 0.9f : 0.3f) : juce::Colour (0xff090a18), r.getX(), r.getBottom(), false));
                g.fillRoundedRectangle (r, 3.f);
                g.setColour (on ? c.withAlpha (act ? 1.f : 0.35f) : col::edge.withAlpha (act ? 0.9f : 0.4f));
                g.drawRoundedRectangle (r.reduced (0.5f), 3.f, 1.f);
                const auto led = juce::Rectangle<float> (r.getCentreX() - 3.f, r.getCentreY() - 3.f, 6.f, 6.f);
                g.setColour (on ? c.brighter (0.6f).withAlpha (act ? 1.f : 0.4f) : juce::Colour (0xff1a2744));
                g.fillEllipse (led);
            }

        // Schrittnummern
        g.setFont (CyberLook::labelFont (10.f));
        for (int k = 0; k < kp::kMaxSteps; ++k)
        {
            const bool act = k < steps;
            g.setColour (act ? (k % 4 == 0 ? col::ice : col::iceDim) : col::iceDim.withAlpha (0.3f));
            g.drawText (juce::String (k + 1), (int) (barArea.getX() + (float) k * cw), (int) numArea.getY(), (int) cw, (int) numArea.getHeight(),
                        juce::Justification::centred, false);
        }
    }

    //------------------------------------------------------------------------------
    void mouseDown (const juce::MouseEvent& e) override
    {
        layout();
        dragLane = -1; dragStep = -1; dragLaneActive = -1;
        const int k = stepAt (e.position.x);
        if (k < 0) return;

        if (barArea.contains (e.position))
        {
            if (e.getNumberOfClicks() > 1)
            {
                const int idx = kp::stepParam (curLane, k);
                att[curLane][k]->setValueAsCompleteGesture (kp::specs()[(size_t) idx].def);
                return;
            }
            dragLane = curLane;
            drawValue (k, e.position.y);
            return;
        }
        const int lanes[3] = { kp::LN_ON, kp::LN_SLIDE, kp::LN_ACC };
        for (int rI = 0; rI < 3; ++rI)
            if (rowArea[rI].contains (e.position))
            {
                dragLane = lanes[rI];
                paintState = val[dragLane][k] > 0.5f ? 0.f : 1.f;
                setToggle (k);
                return;
            }
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragLane < 0) return;
        const int k = juce::jlimit (0, kp::kMaxSteps - 1, stepAtClamped (e.position.x));
        if (dragLane == kp::LN_ON || dragLane == kp::LN_SLIDE || dragLane == kp::LN_ACC) { if (k != dragStep) setToggle (k); }
        else drawValue (k, e.position.y);
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragStep >= 0 && dragLaneActive >= 0) att[dragLaneActive][dragStep]->endGesture();
        dragLane = -1; dragStep = -1; dragLaneActive = -1;
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        layout();
        const int k = stepAt (e.position.x);
        if (k < 0 || ! barArea.contains (e.position) || w.deltaY == 0.f) return;
        const int idx = kp::stepParam (curLane, k);
        const auto& s = kp::specs()[(size_t) idx];
        const float dir = w.deltaY > 0.f ? 1.f : -1.f;
        float stepSize = curLane == kp::LN_PITCH || curLane == kp::LN_RATCH ? 1.f : (s.max - s.min) * 0.02f;
        const float nv = juce::jlimit (s.min, s.max, val[curLane][k] + dir * stepSize);
        att[curLane][k]->setValueAsCompleteGesture (nv);
    }

    static juce::String laneTitle (int lane)
    {
        switch (lane)
        {
            case kp::LN_VEL:   return "VELOCITY";
            case kp::LN_CUT:   return "CUTOFF";
            case kp::LN_PITCH: return "PITCH";
            case kp::LN_GATE:  return "GATE / TIE";
            case kp::LN_MOD:   return "MOD";
            case kp::LN_PROB:  return "CHANCE";
            case kp::LN_RATCH: return "RATCHET";
            default:           return {};
        }
    }

private:
    void layout()
    {
        const auto b = getLocalBounds().toFloat();
        const float numH = 14.f, rowH = 19.f, gap = 4.f;
        const float x = (float) kLabelW, w = b.getWidth() - (float) kLabelW;
        numArea = { x, b.getBottom() - numH, w, numH };
        float y = numArea.getY() - 2.f;
        for (int rI = 2; rI >= 0; --rI) { y -= rowH; rowArea[rI] = { x, y, w, rowH }; y -= 1.f; }
        barArea = { x, 0.f, w, y - gap };
    }
    float cellW() const { return barArea.getWidth() / (float) kp::kMaxSteps; }
    int stepAt (float x) const
    {
        if (x < barArea.getX() || x >= barArea.getRight()) return -1;
        return juce::jlimit (0, kp::kMaxSteps - 1, (int) ((x - barArea.getX()) / cellW()));
    }
    int stepAtClamped (float x) const { return (int) std::floor ((x - barArea.getX()) / cellW()); }

    static bool bipolar (int lane) { return lane == kp::LN_CUT || lane == kp::LN_MOD || lane == kp::LN_PITCH; }

    void drawBar (juce::Graphics& g, juce::Rectangle<float> r, int k, bool act, bool stepOn)
    {
        const int L = curLane;
        const auto& s = kp::specs()[(size_t) kp::stepParam (L, k)];
        const float v = val[L][k];
        const float dim = act ? (stepOn ? 1.f : 0.35f) : 0.18f;

        if (L == kp::LN_RATCH)
        {
            const int n = juce::jlimit (1, 4, (int) std::lround (v) + 1);
            const float bh = (r.getHeight() - 9.f) / 4.f;
            for (int i = 0; i < 4; ++i)
            {
                const auto blk = juce::Rectangle<float> (r.getX() + 2.f, r.getBottom() - (float) (i + 1) * (bh + 3.f) + 3.f, r.getWidth() - 4.f, bh);
                const bool lit = i < n;
                const auto c = (lit ? col::value (0.35f + 0.2f * (float) i) : col::edge).withMultipliedAlpha (dim);
                if (lit && act && stepOn) glowRect (g, blk, c, 2.f, 0.35f);
                g.setColour (lit ? c : c.withAlpha (0.25f * dim));
                g.fillRoundedRectangle (blk, 2.f);
            }
            g.setColour (col::ice.withMultipliedAlpha (dim));
            g.setFont (CyberLook::labelFont (10.f));
            g.drawText (juce::String (n) + "x", r.toNearestInt().removeFromTop (14), juce::Justification::centred, false);
            return;
        }

        float t = (v - s.min) / (s.max - s.min);
        const bool tie = L == kp::LN_GATE && v >= 0.99f;
        juce::Rectangle<float> bar;
        if (bipolar (L))
        {
            const float mid = r.getCentreY();
            const float y = r.getBottom() - t * r.getHeight();
            bar = { r.getX(), std::min (y, mid), r.getWidth(), std::max (2.f, std::abs (y - mid)) };
            g.setColour (col::ice.withAlpha (0.25f * dim));
            g.drawLine (r.getX() - 2.f, mid, r.getRight() + 2.f, mid, 1.f);
            if (L == kp::LN_PITCH)      // Oktav-Linien
            {
                g.setColour (col::edge.withAlpha (0.6f * dim));
                for (float o : { -12.f, 12.f })
                {
                    const float yy = r.getBottom() - ((o - s.min) / (s.max - s.min)) * r.getHeight();
                    g.drawLine (r.getX(), yy, r.getRight(), yy, 0.8f);
                }
            }
        }
        else
        {
            const float h = std::max (2.f, t * r.getHeight());
            bar = { r.getX(), r.getBottom() - h, r.getWidth(), h };
        }

        const float tone = bipolar (L) ? 0.5f + 0.5f * std::abs (2.f * t - 1.f) : t;
        auto c = tie ? col::magenta : col::value (0.25f + 0.75f * tone);
        c = c.withMultipliedAlpha (dim);
        if (act && stepOn) glowRect (g, bar, c, 2.f, 0.3f + 0.35f * tone);
        g.setColour (c);
        g.fillRoundedRectangle (bar.expanded (tie ? 3.f : 0.f, 0.f), 2.f);

        // Werte-Anzeige
        juce::String txt;
        if (L == kp::LN_PITCH) txt = v == 0.f ? juce::String ("0") : (v > 0.f ? "+" : "") + juce::String ((int) std::lround (v));
        else if (tie) txt = "TIE";
        if (txt.isNotEmpty())
        {
            g.setColour (col::ice.withMultipliedAlpha (dim));
            g.setFont (CyberLook::labelFont (10.f));
            g.drawText (txt, r.toNearestInt().removeFromTop (14), juce::Justification::centred, false);
        }
    }

    void beginOn (int lane, int k)
    {
        if (dragStep >= 0 && (dragStep != k || dragLaneActive != lane)) att[dragLaneActive][dragStep]->endGesture();
        if (dragStep != k || dragLaneActive != lane) { att[lane][k]->beginGesture(); dragStep = k; dragLaneActive = lane; }
    }

    void drawValue (int k, float y)
    {
        const int L = dragLane;
        const int idx = kp::stepParam (L, k);
        const auto& s = kp::specs()[(size_t) idx];
        const auto r = barArea.reduced (0.f, 5.f);
        float t = juce::jlimit (0.f, 1.f, (r.getBottom() - y) / r.getHeight());
        float v = s.min + t * (s.max - s.min);
        if (L == kp::LN_PITCH || L == kp::LN_RATCH) v = std::round (v);
        else if (bipolar (L)) { v = std::round (v * 20.f) / 20.f; }          // rastet bei 0 sauber ein
        else v = std::round (v * 40.f) / 40.f;
        if (L == kp::LN_GATE && v > 0.96f) v = 1.f;                           // ganz oben = TIE
        v = juce::jlimit (s.min, s.max, v);
        beginOn (L, k);
        att[L][k]->setValueAsPartOfGesture (v);
    }

    void setToggle (int k)
    {
        beginOn (dragLane, k);
        att[dragLane][k]->setValueAsPartOfGesture (paintState);
    }

    KapitaenProcessor& proc;
    std::unique_ptr<juce::ParameterAttachment> att[kp::NUM_LANES][kp::kMaxSteps], stepsAtt, onAtt;
    float val[kp::NUM_LANES][kp::kMaxSteps] {};
    int steps = 16, playing = -1, curLane = kp::LN_VEL;
    bool arpOn = false;
    int dragLane = -1, dragStep = -1, dragLaneActive = -1;
    float paintState = 1.f;
    juce::Rectangle<float> barArea, rowArea[3], numArea;
};

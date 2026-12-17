#pragma once
#include <JuceHeader.h>
#include "Processor.h"

namespace thermal {
    static const juce::Colour hull(0xff04070f), hull2(0xff0a1220), panel(0xff0d1626),
        cold(0xff1b3a5c), hud(0xff37c8ff), heat(0xffff6a00), hot(0xffffd24a),
        bio(0xff39ff6a), warn(0xffff2e63), bone(0xffe8f4ff);
}

struct ThermalLnF : public juce::LookAndFeel_V4 {
    ThermalLnF() {
        setColour(juce::Slider::textBoxTextColourId, thermal::hot);
        setColour(juce::TextButton::buttonColourId, thermal::panel);
        setColour(juce::TextButton::buttonOnColourId, thermal::heat);
        setColour(juce::TextButton::textColourOffId, thermal::hud);
        setColour(juce::TextButton::textColourOnId, thermal::hull);
        setColour(juce::ComboBox::backgroundColourId, thermal::panel);
        setColour(juce::ComboBox::textColourId, thermal::hot);
        setColour(juce::ComboBox::outlineColourId, thermal::cold);
        setColour(juce::ComboBox::arrowColourId, thermal::heat);
    }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                          const float sa, const float ea, juce::Slider&) override {
        auto b = juce::Rectangle<int>(x, y, w, h).toFloat().reduced(7);
        auto c = b.getCentre(); float r = b.getWidth() * 0.5f;
        float toA = sa + pos * (ea - sa);
        juce::Path bg; bg.addArc(c.x - r, c.y - r, r * 2, r * 2, sa, ea);
        g.setColour(thermal::cold); g.strokePath(bg, juce::PathStrokeType(4.f));
        juce::Path arc; arc.addArc(c.x - r, c.y - r, r * 2, r * 2, sa, toA);
        g.setColour(thermal::heat); g.strokePath(arc, juce::PathStrokeType(4.f));
        g.setColour(thermal::hull2); g.fillEllipse(b.reduced(r * 0.42f));
        g.setColour(thermal::cold); g.drawEllipse(b.reduced(r * 0.42f), 1.5f);
        g.setColour(thermal::hot);
        g.drawLine(c.x + std::cos(toA) * r * 0.18f, c.y + std::sin(toA) * r * 0.18f,
                   c.x + std::cos(toA) * r * 0.40f, c.y + std::sin(toA) * r * 0.40f, 2.5f);
    }
    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                          float, float, juce::Slider::SliderStyle, juce::Slider&) override {
        auto tr = juce::Rectangle<float>(x, y + h * 0.5f - 2, w, 4);
        g.setColour(thermal::cold); g.fillRoundedRectangle(tr, 2);
        g.setColour(thermal::heat);
        g.fillRoundedRectangle(juce::Rectangle<float>(x, tr.getY(), w * pos, 4), 2);
        g.setColour(thermal::hot);
        g.fillRoundedRectangle(juce::Rectangle<float>(x + w * pos - 4, y, 8, h), 3);
    }
};

class TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
public:
    TurbineEditor(TurbineProcessor& p) : AudioProcessorEditor(&p), proc(p) {
        setSize(980, 640); setResizable(false, false); setLookAndFeel(&lnf);
        paintAssets();
        const char* kId[7] = { P::fanSpeed, P::breath, P::master, P::fanDepth, P::fanTurb, P::plCut, P::plRes };
        const char* kLb[7] = { "FAN", "BREATH", "MASTER", "DEPTH", "TURB", "CUTOFF", "RES" };
        for (int i = 0; i < 7; ++i) {
            auto s = std::make_unique<juce::Slider>();
            s->setSliderStyle(juce::Slider::RotaryVerticalDrag);
            s->setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
            addAndMakeVisible(*s);
            att.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, kId[i], *s));
            knobs.push_back(std::move(s)); kLabel[i] = kLb[i];
        }
        seqRate.setSliderStyle(juce::Slider::LinearHorizontal);
        seqRate.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        addAndMakeVisible(seqRate);
        att.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, P::seqRate, seqRate));
        const char* sId[8] = { P::seq1,P::seq2,P::seq3,P::seq4,P::seq5,P::seq6,P::seq7,P::seq8 };
        for (int i = 0; i < 8; ++i) {
            auto b = std::make_unique<juce::TextButton>(juce::String(i + 1));
            b->setClickingTogglesState(true);
            b->onClick = [this, i] { proc.apvts.getParameter(sId[i])->setValueNotifyingHost(proc.apvts.getRawParameterValue(sId[i])->load() > 0.5f ? 0.f : 1.f); };
            addAndMakeVisible(*b); seq.push_back(std::move(b));
        }
        sync.setButtonText("SYNC"); sync.setClickingTogglesState(true);
        sync.onClick = [this] { proc.apvts.getParameter(P::fanSync)->setValueNotifyingHost(sync.getToggleState() ? 1.f : 0.f); };
        addAndMakeVisible(sync);
        rev.setButtonText("REV AIR"); rev.setClickingTogglesState(true);
        rev.onClick = [this] { proc.apvts.getParameter(P::airReverse)->setValueNotifyingHost(rev.getToggleState() ? 1.f : 0.f); };
        addAndMakeVisible(rev);
        for (int i = 0; i < P::srcNames.size(); ++i) srcBox.addItem(P::srcNames[i], i + 1);
        addAndMakeVisible(srcBox);
        srcAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, P::L(0, "src"), srcBox);
        for (int i = 0; i < P::fanModes.size(); ++i) modeBox.addItem(P::fanModes[i], i + 1);
        addAndMakeVisible(modeBox);
        modeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, P::fanMode, modeBox);
        startTimerHz(30);
    }
    ~TurbineEditor() override { setLookAndFeel(nullptr); }

    // ---- compiled-in artwork: painted once, cached, drawn as bitmaps ----
    void paintAssets() {
        bg = juce::Image(juce::Image::ARGB, 980, 640, true);
        { juce::Graphics g(bg);
          g.fillAll(thermal::hull);
          juce::Random rnd(1337);
          // canopy: space + planet + horizon
          juce::Path canopy; canopy.startNewSubPath(0, 0); canopy.lineTo(980, 0);
          canopy.lineTo(980, 96); canopy.lineTo(760, 150); canopy.lineTo(220, 150); canopy.lineTo(0, 96); canopy.closeSubPath();
          g.setColour(thermal::hull2); g.fillPath(canopy);
          g.saveState(); g.reduceClipRegion(canopy);
          for (int i = 0; i < 220; ++i) { g.setColour(thermal::bone.withAlpha(rnd.nextFloat() * 0.8f + 0.1f));
              g.fillRect(rnd.nextFloat() * 980, rnd.nextFloat() * 150, 1.4f, 1.4f); }
          juce::ColourGradient planet(thermal::hud.withAlpha(0.55f), 700, 40, thermal::cold.withAlpha(0.1f), 700, 150, true);
          g.setGradientFill(planet); g.fillEllipse(560.f, -60.f, 300.f, 300.f);
          juce::ColourGradient hor(thermal::heat.withAlpha(0.35f), 490, 150, thermal::hull.withAlpha(0.f), 490, 60, false);
          g.setGradientFill(hor); g.fillRect(0, 60, 980, 90);
          g.restoreState();
          // canopy struts
          g.setColour(thermal::panel);
          for (float sx : { 120.f, 490.f, 860.f }) { juce::Path st; st.startNewSubPath(sx, 0); st.lineTo(sx + (sx < 490 ? 60 : -60), 150);
              g.strokePath(st, juce::PathStrokeType(14.f)); }
          // HUD reticles
          g.setColour(thermal::hud.withAlpha(0.5f));
          for (float cx : { 300.f, 490.f, 680.f }) { g.drawEllipse(cx - 34, 66, 68, 68, 1.f); g.drawEllipse(cx - 20, 80, 40, 40, 1.f);
              g.drawLine(cx - 44, 100, cx + 44, 100, 1.f); g.drawLine(cx, 56, cx, 144, 1.f); }
          // hull ribs + consoles
          g.setColour(thermal::panel); g.fillRect(0, 150, 980, 490);
          g.setColour(thermal::hull2);
          for (int x = 0; x < 980; x += 40) g.fillRect(x, 150, 3, 490);
          g.setColour(thermal::cold.withAlpha(0.6f));
          g.drawRoundedRectangle(14.f, 164.f, 312.f, 312.f, 10.f, 1.5f);
          g.drawRoundedRectangle(344.f, 164.f, 348.f, 312.f, 10.f, 1.5f);
          g.drawRoundedRectangle(704.f, 164.f, 262.f, 312.f, 10.f, 1.5f);
          g.drawRoundedRectangle(14.f, 486.f, 952.f, 60.f, 8.f, 1.5f);
          g.drawRoundedRectangle(14.f, 552.f, 952.f, 76.f, 8.f, 1.5f);
          // hazard chevrons
          g.setColour(thermal::heat.withAlpha(0.8f));
          for (int i = 0; i < 10; ++i) { g.fillRect(20 + i * 12, 480, 6, 4); g.fillRect(860 + i * 12, 480, 6, 4); }
          // scanlines + vignette
          g.setColour(juce::Colours::black.withAlpha(0.16f));
          for (int y = 0; y < 640; y += 3) g.fillRect(0, y, 980, 1);
        }
        housing = juce::Image(juce::Image::ARGB, 300, 300, true);
        { juce::Graphics g(housing); auto c = juce::Point<float>(150, 150);
          juce::ColourGradient ring(thermal::cold, 150, 20, thermal::hull2, 150, 280, true);
          g.setGradientFill(ring); g.fillEllipse(10.f, 10.f, 280.f, 280.f);
          g.setColour(thermal::hull); g.fillEllipse(34.f, 34.f, 232.f, 232.f);
          g.setColour(thermal::heat);
          for (int i = 0; i < 24; ++i) { float a = juce::MathConstants<float>::twoPi * i / 24;
              g.drawLine(c.x + std::cos(a) * 128, c.y + std::sin(a) * 128, c.x + std::cos(a) * 140, c.y + std::sin(a) * 140, 3.f); }
          g.setColour(thermal::panel);
          for (auto q : { juce::Point<float>(24,24), juce::Point<float>(276,24), juce::Point<float>(24,276), juce::Point<float>(276,276) })
              g.fillEllipse(q.x - 7, q.y - 7, 14, 14);
        }
    }

    void timerCallback() override {
        phase += 0.02f + knobs[0]->getValue() * 0.09f;
        lvl = juce::jmax(proc.meterL.load(std::memory_order_relaxed), proc.meterR.load(std::memory_order_relaxed));
        sync.setToggleState(proc.apvts.getRawParameterValue(P::fanSync)->load() > 0.5f, juce::dontSendNotification);
        rev.setToggleState(proc.apvts.getRawParameterValue(P::airReverse)->load() > 0.5f, juce::dontSendNotification);
        const char* sId[8] = { P::seq1,P::seq2,P::seq3,P::seq4,P::seq5,P::seq6,P::seq7,P::seq8 };
        for (int i = 0; i < 8; ++i) seq[i]->setToggleState(proc.apvts.getRawParameterValue(sId[i])->load() > 0.5f, juce::dontSendNotification);
        repaint();
    }

    void paint(juce::Graphics& g) override {
        g.drawImage(bg, 0, 0);
        g.setColour(thermal::hot); g.setFont(juce::Font(juce::FontOptions("Consolas", 20.f, juce::Font::bold)));
        g.drawText("TURBINES", 22, 18, 200, 26, juce::Justification::left);
        g.setColour(thermal::hud); g.setFont(juce::Font(juce::FontOptions("Consolas", 11.f)));
        g.drawText("THERMAL COCKPIT // AIRFLOW ENGINE", 22, 44, 300, 16, juce::Justification::left);
        g.setColour(thermal::heat); g.setFont(juce::Font(juce::FontOptions("Consolas", 15.f, juce::Font::bold)));
        g.drawText(presetIndex >= 0 ? presets[presetIndex].name : "CUSTOM PATCH", 340, 100, 300, 22, juce::Justification::centred);
        // fan (same size as before)
        g.drawImage(housing, 20, 170);
        auto c = juce::Point<float>(170, 320); float R = 104.f;
        g.setColour(thermal::heat.withAlpha(0.18f)); g.fillEllipse(c.x - R * 1.1f, c.y - R * 1.1f, R * 2.2f, R * 2.2f);
        for (int i = 0; i < 7; ++i) {
            float a = phase * 2.f + juce::MathConstants<float>::twoPi * i / 7;
            juce::Path bl; bl.startNewSubPath(c.x, c.y);
            bl.cubicTo(c.x + std::cos(a + 0.5f) * R * 0.7f, c.y + std::sin(a + 0.5f) * R * 0.7f,
                       c.x + std::cos(a + 0.9f) * R, c.y + std::sin(a + 0.9f) * R,
                       c.x + std::cos(a + 0.2f) * R, c.y + std::sin(a + 0.2f) * R);
            bl.closeSubPath();
            juce::ColourGradient hg(thermal::hot, c.x, c.y, thermal::heat, c.x + std::cos(a) * R, c.y + std::sin(a) * R, false);
            g.setGradientFill(hg); g.fillPath(bl);
            g.setColour(thermal::warn.withAlpha(0.5f)); g.strokePath(bl, juce::PathStrokeType(1.f));
        }
        g.setColour(thermal::hot); g.fillEllipse(c.x - 13, c.y - 13, 26, 26);
        g.setColour(thermal::hull); g.fillEllipse(c.x - 5, c.y - 5, 10, 10);
        // thermal meter
        auto mr = juce::Rectangle<float>(326, 170, 12, 300);
        g.setColour(thermal::hull2); g.fillRoundedRectangle(mr, 3);
        float seg = mr.getHeight() / 26;
        for (int i = 0; i < 26; ++i) { bool on = (i / 26.f) < juce::jlimit(0.f, 1.f, lvl * 1.3f);
            juce::Colour cc = i > 20 ? thermal::warn : (i > 13 ? thermal::hot : thermal::bio);
            g.setColour(on ? cc : thermal::cold.withAlpha(0.35f));
            g.fillRect(mr.getX() + 2, mr.getBottom() - (i + 1) * seg + 1, mr.getWidth() - 4, seg - 2); }
        // knob labels
        g.setFont(juce::Font(juce::FontOptions("Consolas", 9.f, juce::Font::bold)));
        for (int i = 0; i < 7; ++i) { g.setColour(thermal::hud);
            g.drawText(kLabel[i], knobs[i]->getBounds().translated(0, 62), juce::Justification::centred); }
        g.setColour(thermal::hud); g.drawText("SEQ RATE", 350, 336, 100, 12, juce::Justification::left);
        g.drawText("STEP SEQUENCER", 350, 380, 200, 12, juce::Justification::left);
        // preset browser
        auto pr = juce::Rectangle<float>(712, 172, 246, 296);
        g.setColour(thermal::hull); g.fillRoundedRectangle(pr, 6);
        g.setColour(thermal::heat); g.drawRoundedRectangle(pr, 6, 1.f);
        g.setColour(thermal::hot); g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::bold)));
        g.drawText("FLUTE PRESETS", pr.reduced(10, 8).removeFromTop(18), juce::Justification::left);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f)));
        for (int i = 0; i < 7; ++i) {
            auto row = juce::Rectangle<float>(716, 200 + i * 37.f, 238, 32);
            if (i == presetIndex) { g.setColour(thermal::heat.withAlpha(0.85f)); g.fillRoundedRectangle(row, 3); }
            g.setColour(i == presetIndex ? thermal::hull : thermal::bio.withAlpha(0.85f));
            g.drawText(presets[i].name, row.reduced(10, 0), juce::Justification::left);
        }
        // keyboard
        drawKeys(g);
        g.setColour(thermal::hud.withAlpha(0.7f)); g.setFont(juce::Font(juce::FontOptions("Consolas", 9.f)));
        g.drawText("CRABCLAW AUDIO // NO FX ONBOARD — SEE TIDE", 640, 620, 320, 12, juce::Justification::right);
    }

    void drawKeys(juce::Graphics& g) {
        auto area = juce::Rectangle<float>(20, 556, 940, 68);
        float ww = area.getWidth() / 14.f;
        for (int i = 0; i < 14; ++i) {
            auto r = juce::Rectangle<float>(area.getX() + i * ww, area.getY(), ww - 2, area.getHeight());
            bool on = (activeNote == 60 + whiteSemi[i]);
            g.setColour(on ? thermal::hot : thermal::bone);
            g.fillRoundedRectangle(r, 3);
            g.setColour(thermal::cold); g.drawRoundedRectangle(r, 3, 1.f);
        }
        for (int i = 0; i < 14; ++i) {
            if (blackAfter[i % 7] < 0) continue;
            int note = 60 + whiteSemi[i] + 1;
            auto r = juce::Rectangle<float>(area.getX() + (i + 1) * ww - ww * 0.32f, area.getY(), ww * 0.64f, area.getHeight() * 0.62f);
            g.setColour(activeNote == note ? thermal::heat : thermal::hull2);
            g.fillRoundedRectangle(r, 3);
            g.setColour(thermal::cold); g.drawRoundedRectangle(r, 3, 1.f);
        }
    }

    int keyAt(juce::Point<float> pt) {
        auto area = juce::Rectangle<float>(20, 556, 940, 68);
        if (!area.contains(pt)) return -1;
        float ww = area.getWidth() / 14.f;
        int i = (int)((pt.x - area.getX()) / ww);
        i = juce::jlimit(0, 13, i);
        if (pt.y < area.getY() + area.getHeight() * 0.62f && blackAfter[i % 7] >= 0) {
            float bx = area.getX() + (i + 1) * ww - ww * 0.32f;
            if (pt.x > bx - ww * 0.3f && pt.x < bx + ww * 0.64f) return 60 + whiteSemi[i] + 1;
        }
        if (blackAfter[(i + 6) % 7] >= 0 && pt.y < area.getY() + area.getHeight() * 0.62f) {
            float bx = area.getX() + i * ww - ww * 0.32f;
            if (pt.x < bx + ww * 0.34f) return 60 + whiteSemi[(i + 6) % 7] + 1;
        }
        return 60 + whiteSemi[i];
    }
    void noteOn(int n) { if (n < 0) return; juce::ScopedLock sl(proc.uiMidiLock);
        proc.uiMidi.addEvent(juce::MidiMessage::noteOn(1, n, (juce::uint8)100), 0); activeNote = n; }
    void noteOff() { if (activeNote < 0) return; juce::ScopedLock sl(proc.uiMidiLock);
        proc.uiMidi.addEvent(juce::MidiMessage::noteOff(1, activeNote), 0); activeNote = -1; }

    void mouseDown(const juce::MouseEvent& e) override {
        int n = keyAt(e.position);
        if (n >= 0) { noteOn(n); return; }
        for (int i = 0; i < 7; ++i) {
            if (juce::Rectangle<float>(716, 200 + i * 37.f, 238, 32).contains(e.position)) { applyPreset(i); return; }
        }
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        int n = keyAt(e.position);
        if (n >= 0 && n != activeNote) { noteOff(); noteOn(n); }
    }
    void mouseUp(const juce::MouseEvent&) override { noteOff(); }

    void applyPreset(int i) {
        presetIndex = i;
        for (auto& kv : presets[i].vals)
            if (auto* p = proc.apvts.getParameter(kv.first))
                p->setValueNotifyingHost(p->convertTo0to1(kv.second));
        repaint();
    }

    void resized() override {
        const int kx[7] = { 352, 436, 520, 604, 352, 436, 520 };
        const int ky[7] = { 176, 176, 176, 176, 262, 262, 262 };
        for (int i = 0; i < 7; ++i) knobs[i]->setBounds(kx[i], ky[i], 72, 72);
        sync.setBounds(604, 262, 72, 30); rev.setBounds(604, 298, 72, 30);
        seqRate.setBounds(352, 350, 324, 22);
        for (int i = 0; i < 8; ++i) seq[i]->setBounds(352 + i * 41, 396, 36, 40);
        srcBox.setBounds(352, 442, 160, 26); modeBox.setBounds(520, 442, 156, 26);
    }

private:
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> vals; };
    const Preset presets[7] = {
        { "INIT PATCH",   { {P::L(0,"src").toRawUTF8(),1},{P::fanMode,3},{P::fanSpeed,2},{P::fanDepth,0.6f},{P::breath,0.6f},{P::master,0},{P::plCut,9000},{P::plRes,0.7f},{P::fanTurb,0.2f},{P::seqRate,1} } },
        { "TURBINE DRIFT",{ {P::L(0,"src").toRawUTF8(),1},{P::fanMode,0},{P::fanSpeed,0.6f},{P::fanDepth,0.8f},{P::breath,0.8f},{P::plCut,6000},{P::fanTurb,0.35f} } },
        { "NIGHT SWEEP",  { {P::L(0,"src").toRawUTF8(),2},{P::fanMode,6},{P::fanSpeed,3},{P::fanDepth,0.7f},{P::plCut,3000},{P::plRes,2},{P::fanTurb,0.6f} } },
        { "CYBER CHOIR",  { {P::L(0,"src").toRawUTF8(),4},{P::fanMode,1},{P::fanSpeed,4},{P::fanDepth,0.5f},{P::plCut,8000},{P::breath,0.7f} } },
        { "GHOST FORMANT",{ {P::L(0,"src").toRawUTF8(),3},{P::fanMode,7},{P::fanSpeed,2},{P::fanDepth,0.9f},{P::plCut,2500},{P::plRes,3},{P::fanTurb,0.5f} } },
        { "NEON PULSE",   { {P::L(0,"src").toRawUTF8(),2},{P::fanMode,5},{P::fanSpeed,8},{P::fanDepth,0.6f},{P::plCut,12000} } },
        { "AMBER SHIFT",  { {P::L(0,"src").toRawUTF8(),5},{P::fanMode,11},{P::fanSpeed,1},{P::fanDepth,0.7f},{P::breath,0.9f},{P::plCut,5000} } },
    };
    TurbineProcessor& proc; ThermalLnF lnf;
    juce::Image bg, housing;
    std::vector<std::unique_ptr<juce::Slider>> knobs;
    std::vector<std::unique_ptr<juce::TextButton>> seq;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> att;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> srcAtt, modeAtt;
    juce::Slider seqRate; juce::TextButton sync, rev; juce::ComboBox srcBox, modeBox;
    juce::String kLabel[7];
    const int whiteSemi[14] = { 0,2,4,5,7,9,11,12,14,16,17,19,21,23 };
    const int blackAfter[7] = { 0,1,-1,3,4,5,-1 };
    float phase = 0, lvl = 0; int activeNote = -1, presetIndex = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineEditor)
};

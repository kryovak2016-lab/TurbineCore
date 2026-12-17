#pragma once
#include <JuceHeader.h>
#include <array>
#include "Processor.h"

namespace thermal {
    static const juce::Colour hull(0xff04070f), hull2(0xff0a1220), panel(0xff0d1626),
        cold(0xff1b3a5c), hud(0xff37c8ff), heat(0xffff6a00), hot(0xffffd24a),
        bio(0xff39ff6a), warn(0xffff2e63), bone(0xffe8f4ff),
        specLo(0xff22d3ee), specHi(0xffff2ea6);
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
        auto b = juce::Rectangle<int>(x, y, w, h).toFloat().reduced(7.f);
        auto c = b.getCentre(); float r = b.getWidth() * 0.5f;
        float toA = sa + pos * (ea - sa);
        juce::Path bg; bg.addArc(c.x - r, c.y - r, r * 2.f, r * 2.f, sa, ea);
        g.setColour(thermal::cold); g.strokePath(bg, juce::PathStrokeType(4.f));
        juce::Path arc; arc.addArc(c.x - r, c.y - r, r * 2.f, r * 2.f, sa, toA);
        g.setColour(thermal::heat); g.strokePath(arc, juce::PathStrokeType(4.f));
        g.setColour(thermal::hull2); g.fillEllipse(b.reduced(r * 0.42f));
        g.setColour(thermal::cold); g.drawEllipse(b.reduced(r * 0.42f), 1.5f);
        g.setColour(thermal::hot);
        g.drawLine(c.x + std::cos(toA) * r * 0.18f, c.y + std::sin(toA) * r * 0.18f,
                   c.x + std::cos(toA) * r * 0.40f, c.y + std::sin(toA) * r * 0.40f, 2.5f);
    }
    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                          float, float, juce::Slider::SliderStyle, juce::Slider&) override {
        auto tr = juce::Rectangle<float>((float)x, (float)y + (float)h * 0.5f - 2.f, (float)w, 4.f);
        g.setColour(thermal::cold); g.fillRoundedRectangle(tr, 2.f);
        g.setColour(thermal::heat);
        g.fillRoundedRectangle(juce::Rectangle<float>((float)x, tr.getY(), (float)w * pos, 4.f), 2.f);
        g.setColour(thermal::hot);
        g.fillRoundedRectangle(juce::Rectangle<float>((float)x + (float)w * pos - 4.f, (float)y, 8.f, (float)h), 3.f);
    }
};

class TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
public:
    TurbineEditor(TurbineProcessor& p) : AudioProcessorEditor(&p), proc(p), fft(10) {
        setSize(980, 640); setResizable(false, false); setLookAndFeel(&lnf);
        for (int i = 0; i < 1024; ++i) win[i] = 0.5f * (1.f - std::cos(juce::MathConstants<float>::twoPi * (float)i / 1023.f));
        paintAssets();
        const char* kId[8] = { "fanSpeed", "airPressure", "breath", "master", "fanDepth", "fanTurb", "plCut", "plRes" };
        const char* kLb[8] = { "FAN", "AIRFLOW", "BREATH", "MASTER", "DEPTH", "TURB", "CUTOFF", "RES" };
        for (int i = 0; i < 8; ++i) {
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
        att.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "seqRate", seqRate));
        const char* sId[8] = { "seq1", "seq2", "seq3", "seq4", "seq5", "seq6", "seq7", "seq8" };
        for (int i = 0; i < 8; ++i) {
            auto b = std::make_unique<juce::TextButton>(juce::String(i + 1));
            b->setClickingTogglesState(true);
            b->onClick = [this, id = juce::String(sId[i])] {
                if (auto* param = proc.apvts.getParameter(id))
                    param->setValueNotifyingHost(param->getValue() > 0.5f ? 0.f : 1.f);
            };
            addAndMakeVisible(*b); seq.push_back(std::move(b));
        }
        sync.setButtonText("SYNC"); sync.setClickingTogglesState(true);
        sync.onClick = [this] { if (auto* p = proc.apvts.getParameter("fanSync")) p->setValueNotifyingHost(sync.getToggleState() ? 1.f : 0.f); };
        addAndMakeVisible(sync);
        rev.setButtonText("REV AIR"); rev.setClickingTogglesState(true);
        rev.onClick = [this] { if (auto* p = proc.apvts.getParameter("airReverse")) p->setValueNotifyingHost(rev.getToggleState() ? 1.f : 0.f); };
        addAndMakeVisible(rev);
        for (int i = 0; i < TurbineProcessor::srcNames.size(); ++i) srcBox.addItem(TurbineProcessor::srcNames[i], i + 1);
        addAndMakeVisible(srcBox);
        srcAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, "src", srcBox);
        for (int i = 0; i < TurbineProcessor::fanModes.size(); ++i) modeBox.addItem(TurbineProcessor::fanModes[i], i + 1);
        addAndMakeVisible(modeBox);
        modeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, "fanMode", modeBox);
        startTimerHz(30);
    }
    ~TurbineEditor() override { setLookAndFeel(nullptr); }

    void paintAssets() {
        bg = juce::Image(juce::Image::ARGB, 980, 640, true);
        { juce::Graphics g(bg);
          g.fillAll(thermal::hull);
          juce::Random rnd(1337);
          juce::Path canopy; canopy.startNewSubPath(0.f, 0.f); canopy.lineTo(980.f, 0.f);
          canopy.lineTo(980.f, 96.f); canopy.lineTo(760.f, 150.f); canopy.lineTo(220.f, 150.f); canopy.lineTo(0.f, 96.f); canopy.closeSubPath();
          g.setColour(thermal::hull2); g.fillPath(canopy);
          g.saveState(); g.reduceClipRegion(canopy);
          for (int i = 0; i < 220; ++i) { g.setColour(thermal::bone.withAlpha(rnd.nextFloat() * 0.8f + 0.1f));
              g.fillRect(rnd.nextFloat() * 980.f, rnd.nextFloat() * 150.f, 1.4f, 1.4f); }
          juce::ColourGradient planet(thermal::hud.withAlpha(0.55f), 700.f, 40.f, thermal::cold.withAlpha(0.1f), 700.f, 150.f, true);
          g.setGradientFill(planet); g.fillEllipse(560.f, -60.f, 300.f, 300.f);
          juce::ColourGradient hor(thermal::heat.withAlpha(0.35f), 490.f, 150.f, thermal::hull.withAlpha(0.f), 490.f, 60.f, false);
          g.setGradientFill(hor); g.fillRect(0, 60, 980, 90);
          g.restoreState();
          g.setColour(thermal::panel);
          for (float sx : { 120.f, 490.f, 860.f }) { juce::Path st; st.startNewSubPath(sx, 0.f); st.lineTo(sx + (sx < 490.f ? 60.f : -60.f), 150.f);
              g.strokePath(st, juce::PathStrokeType(14.f)); }
          g.setColour(thermal::hud.withAlpha(0.5f));
          for (float cx : { 300.f, 490.f, 680.f }) { g.drawEllipse(cx - 34.f, 66.f, 68.f, 68.f, 1.f); g.drawEllipse(cx - 20.f, 80.f, 40.f, 40.f, 1.f);
              g.drawLine(cx - 44.f, 100.f, cx + 44.f, 100.f, 1.f); g.drawLine(cx, 56.f, cx, 144.f, 1.f); }
          g.setColour(thermal::panel); g.fillRect(0, 150, 980, 490);
          g.setColour(thermal::hull2);
          for (int x = 0; x < 980; x += 40) g.fillRect(x, 150, 3, 490);
          g.setColour(thermal::cold.withAlpha(0.6f));
          g.drawRoundedRectangle(14.f, 164.f, 312.f, 312.f, 10.f, 1.5f);
          g.drawRoundedRectangle(344.f, 164.f, 348.f, 312.f, 10.f, 1.5f);
          g.drawRoundedRectangle(704.f, 164.f, 262.f, 312.f, 10.f, 1.5f);
          g.drawRoundedRectangle(14.f, 486.f, 952.f, 60.f, 8.f, 1.5f);
          g.drawRoundedRectangle(14.f, 552.f, 952.f, 76.f, 8.f, 1.5f);
          g.setColour(thermal::heat.withAlpha(0.8f));
          for (int i = 0; i < 10; ++i) { g.fillRect(20 + i * 12, 480, 6, 4); g.fillRect(860 + i * 12, 480, 6, 4); }
          g.setColour(juce::Colours::black.withAlpha(0.16f));
          for (int y = 0; y < 640; y += 3) g.fillRect(0, y, 980, 1);
        }
        housing = juce::Image(juce::Image::ARGB, 300, 300, true);
        { juce::Graphics g(housing); auto c = juce::Point<float>(150.f, 150.f);
          juce::ColourGradient ring(thermal::cold, 150.f, 20.f, thermal::hull2, 150.f, 280.f, true);
          g.setGradientFill(ring); g.fillEllipse(10.f, 10.f, 280.f, 280.f);
          g.setColour(thermal::hull); g.fillEllipse(34.f, 34.f, 232.f, 232.f);
          g.setColour(thermal::heat);
          for (int i = 0; i < 24; ++i) { float a = juce::MathConstants<float>::twoPi * (float)i / 24.f;
              g.drawLine(c.x + std::cos(a) * 128.f, c.y + std::sin(a) * 128.f, c.x + std::cos(a) * 140.f, c.y + std::sin(a) * 140.f, 3.f); }
          g.setColour(thermal::panel);
          for (auto q : { juce::Point<float>(24.f, 24.f), juce::Point<float>(276.f, 24.f), juce::Point<float>(24.f, 276.f), juce::Point<float>(276.f, 276.f) })
              g.fillEllipse(q.x - 7.f, q.y - 7.f, 14.f, 14.f);
        }
    }

    void updateSpectrum() {
        double srate = proc.getSampleRate(); if (srate <= 0) return;
        std::array<float, 1024> ord{};
        { juce::SpinLock::ScopedLockType sl(proc.scopeLock);
          for (int i = 0; i < 1024; ++i) ord[i] = proc.scopeBuf[(proc.scopePos + i) & 1023]; }
        for (int i = 0; i < 1024; ++i) { fftData[i] = ord[i] * win[i]; fftData[1024 + i] = 0.f; }
        fft.performFrequencyOnlyForwardTransform(fftData.data());
        float binHz = (float)(srate / 1024.0);
        for (int b = 0; b < 48; ++b) {
            float f0 = 40.f * std::pow(16000.f / 40.f, (float)b / 48.f);
            float f1 = 40.f * std::pow(16000.f / 40.f, (float)(b + 1) / 48.f);
            int k0 = juce::jlimit(1, 511, (int)(f0 / binHz));
            int k1 = juce::jlimit(k0 + 1, 512, (int)(f1 / binHz));
            float sum = 0.f; for (int k = k0; k < k1; ++k) sum += fftData[k];
            float mag = sum / (float)(k1 - k0) / 512.f;
            float db = 20.f * std::log10(mag + 1e-6f);
            float target = juce::jlimit(0.f, 1.f, (db + 60.f) / 60.f);
            bars[b] += (target - bars[b]) * (target > bars[b] ? 0.5f : 0.12f);
        }
    }

    void timerCallback() override {
        phase += 0.02f + (float)knobs[0]->getValue() * 0.09f;
        lvl = juce::jmax(proc.meterL.load(std::memory_order_relaxed), proc.meterR.load(std::memory_order_relaxed));
        updateSpectrum();
        if (auto* p = proc.apvts.getParameter("fanSync")) sync.setToggleState(p->getValue() > 0.5f, juce::dontSendNotification);
        if (auto* p = proc.apvts.getParameter("airReverse")) rev.setToggleState(p->getValue() > 0.5f, juce::dontSendNotification);
        const char* sId[8] = { "seq1", "seq2", "seq3", "seq4", "seq5", "seq6", "seq7", "seq8" };
        for (int i = 0; i < 8; ++i)
            if (auto* p = proc.apvts.getParameter(sId[i]))
                seq[i]->setToggleState(p->getValue() > 0.5f, juce::dontSendNotification);
        repaint();
    }

    void paint(juce::Graphics& g) override {
        g.drawImageAt(bg, 0, 0);
        g.setColour(thermal::hot); g.setFont(juce::Font(juce::FontOptions("Consolas", 20.f, juce::Font::bold)));
        g.drawText("TURBINES", 22, 18, 200, 26, juce::Justification::left);
        g.setColour(thermal::hud); g.setFont(juce::Font(juce::FontOptions("Consolas", 11.f, juce::Font::plain)));
        g.drawText("THERMAL COCKPIT // AIRFLOW ENGINE", 22, 44, 300, 16, juce::Justification::left);
        g.setColour(thermal::heat); g.setFont(juce::Font(juce::FontOptions("Consolas", 15.f, juce::Font::bold)));
        g.drawText(presetIndex >= 0 ? presetNames[presetIndex] : "CUSTOM PATCH", 340, 100, 300, 22, juce::Justification::centred);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 9.f, juce::Font::bold)));
        g.setColour(thermal::hud); g.drawText("TURBINE CORE", 24, 168, 120, 12, juce::Justification::left);
        g.drawText("MUTATION // AIRFLOW", 352, 168, 200, 12, juce::Justification::left);
        g.drawImageAt(housing, 20, 170);
        auto c = juce::Point<float>(170.f, 320.f); float R = 104.f;
        g.setColour(thermal::heat.withAlpha(0.18f)); g.fillEllipse(c.x - R * 1.1f, c.y - R * 1.1f, R * 2.2f, R * 2.2f);
        for (int i = 0; i < 7; ++i) {
            float a = phase * 2.f + juce::MathConstants<float>::twoPi * (float)i / 7.f;
            juce::Path bl; bl.startNewSubPath(c.x, c.y);
            bl.cubicTo(c.x + std::cos(a + 0.5f) * R * 0.7f, c.y + std::sin(a + 0.5f) * R * 0.7f,
                       c.x + std::cos(a + 0.9f) * R, c.y + std::sin(a + 0.9f) * R,
                       c.x + std::cos(a + 0.2f) * R, c.y + std::sin(a + 0.2f) * R);
            bl.closeSubPath();
            juce::ColourGradient hg(thermal::hot, c.x, c.y, thermal::heat, c.x + std::cos(a) * R, c.y + std::sin(a) * R, false);
            g.setGradientFill(hg); g.fillPath(bl);
            g.setColour(thermal::warn.withAlpha(0.5f)); g.strokePath(bl, juce::PathStrokeType(1.f));
        }
        g.setColour(thermal::hot); g.fillEllipse(c.x - 13.f, c.y - 13.f, 26.f, 26.f);
        g.setColour(thermal::hull); g.fillEllipse(c.x - 5.f, c.y - 5.f, 10.f, 10.f);
        auto mr = juce::Rectangle<float>(326.f, 170.f, 12.f, 300.f);
        g.setColour(thermal::hull2); g.fillRoundedRectangle(mr, 3.f);
        float seg = mr.getHeight() / 26.f;
        for (int i = 0; i < 26; ++i) { bool on = ((float)i / 26.f) < juce::jlimit(0.f, 1.f, lvl * 1.3f);
            juce::Colour cc = i > 20 ? thermal::warn : (i > 13 ? thermal::hot : thermal::bio);
            g.setColour(on ? cc : thermal::cold.withAlpha(0.35f));
            g.fillRect(mr.getX() + 2.f, mr.getBottom() - (float)(i + 1) * seg + 1.f, mr.getWidth() - 4.f, seg - 2.f); }
        g.setFont(juce::Font(juce::FontOptions("Consolas", 9.f, juce::Font::bold)));
        for (int i = 0; i < 8; ++i) { g.setColour(thermal::hud);
            g.drawText(kLabel[i], knobs[i]->getBounds().translated(0, 62), juce::Justification::centred); }
        g.setColour(thermal::hud); g.drawText("SEQ RATE", 510, 336, 80, 12, juce::Justification::left);
        g.drawText("STEP SEQUENCER", 352, 382, 200, 12, juce::Justification::left);
        g.setColour(thermal::hud.withAlpha(0.8f)); g.setFont(juce::Font(juce::FontOptions("Consolas", 8.f, juce::Font::bold)));
        g.drawText("SPACE // OUTPUT SPECTRUM", 22, 489, 260, 10, juce::Justification::left);
        const float base = 534.f, maxH = 38.f, bw = 940.f / 48.f;
        g.setColour(thermal::specLo.withAlpha(0.5f)); g.fillRect(20.f, base, 940.f, 1.f);
        for (int b = 0; b < 48; ++b) {
            float x = 20.f + (float)b * bw; float h = bars[b] * maxH;
            for (float y = 0.f; y < h; y += 4.f) {
                float t = y / maxH;
                g.setColour(thermal::specLo.interpolatedWith(thermal::specHi, t));
                g.fillRect(x, base - y - 3.f, bw - 3.f, 3.f);
            }
            for (float y = 0.f; y < juce::jmin(h, 12.f); y += 4.f) {
                float t = y / maxH;
                g.setColour(thermal::specLo.interpolatedWith(thermal::specHi, t).withAlpha(0.22f * (1.f - y / 12.f)));
                g.fillRect(x, base + 2.f + y, bw - 3.f, 3.f);
            }
        }
        auto pr = juce::Rectangle<float>(712.f, 172.f, 246.f, 296.f);
        g.setColour(thermal::hull); g.fillRoundedRectangle(pr, 6.f);
        g.setColour(thermal::heat); g.drawRoundedRectangle(pr, 6.f, 1.f);
        g.setColour(thermal::hot); g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::bold)));
        g.drawText("FLUTE PRESETS", pr.reduced(10.f, 8.f).removeFromTop(18.f), juce::Justification::left);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::plain)));
        for (int i = 0; i < 7; ++i) {
            auto row = juce::Rectangle<float>(716.f, 200.f + (float)i * 37.f, 238.f, 32.f);
            if (i == presetIndex) { g.setColour(thermal::heat.withAlpha(0.85f)); g.fillRoundedRectangle(row, 3.f); }
            g.setColour(i == presetIndex ? thermal::hull : thermal::bio.withAlpha(0.85f));
            g.drawText(presetNames[i], row.reduced(10.f, 0.f), juce::Justification::left);
        }
        drawKeys(g);
        g.setColour(thermal::hud.withAlpha(0.7f)); g.setFont(juce::Font(juce::FontOptions("Consolas", 9.f, juce::Font::plain)));
        g.drawText("CRABCLAW AUDIO // FX CHAIN LIVES IN TIDE", 640, 620, 320, 12, juce::Justification::right);
    }

    void drawKeys(juce::Graphics& g) {
        auto area = juce::Rectangle<float>(20.f, 556.f, 940.f, 68.f);
        float ww = area.getWidth() / 14.f;
        for (int i = 0; i < 14; ++i) {
            auto r = juce::Rectangle<float>(area.getX() + (float)i * ww, area.getY(), ww - 2.f, area.getHeight());
            bool on = (activeNote == 60 + whiteSemi[i]);
            g.setColour(on ? thermal::hot : thermal::bone);
            g.fillRoundedRectangle(r, 3.f);
            g.setColour(thermal::cold); g.drawRoundedRectangle(r, 3.f, 1.f);
        }
        for (int i = 0; i < 14; ++i) {
            if (blackAfter[i % 7] < 0) continue;
            int note = 60 + whiteSemi[i] + 1;
            auto r = juce::Rectangle<float>(area.getX() + (float)(i + 1) * ww - ww * 0.32f, area.getY(), ww * 0.64f, area.getHeight() * 0.62f);
            g.setColour(activeNote == note ? thermal::heat : thermal::hull2);
            g.fillRoundedRectangle(r, 3.f);
            g.setColour(thermal::cold); g.drawRoundedRectangle(r, 3.f, 1.f);
        }
    }
    int keyAt(juce::Point<float> pt) {
        auto area = juce::Rectangle<float>(20.f, 556.f, 940.f, 68.f);
        if (!area.contains(pt)) return -1;
        float ww = area.getWidth() / 14.f;
        int i = juce::jlimit(0, 13, (int)((pt.x - area.getX()) / ww));
        if (pt.y < area.getY() + area.getHeight() * 0.62f) {
            if (blackAfter[i % 7] >= 0) { float bx = area.getX() + (float)(i + 1) * ww - ww * 0.32f;
                if (pt.x > bx - ww * 0.3f && pt.x < bx + ww * 0.64f) return 60 + whiteSemi[i] + 1; }
            if (blackAfter[(i + 6) % 7] >= 0) { float bx = area.getX() + (float)i * ww - ww * 0.32f;
                if (pt.x < bx + ww * 0.34f) return 60 + whiteSemi[(i + 6) % 7] + 1; }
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
        for (int i = 0; i < 7; ++i)
            if (juce::Rectangle<float>(716.f, 200.f + (float)i * 37.f, 238.f, 32.f).contains(e.position)) { applyPreset(i); return; }
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        int n = keyAt(e.position);
        if (n >= 0 && n != activeNote) { noteOff(); noteOn(n); }
    }
    void mouseUp(const juce::MouseEvent&) override { noteOff(); }

    void applyPreset(int i) {
        presetIndex = i;
        auto set = [&](const juce::String& id, float v) {
            if (auto* p = proc.apvts.getParameter(id))
                p->setValueNotifyingHost(p->convertTo0to1(v));
        };
        switch (i) {
            case 0: set("src",1.f); set("fanMode",3.f); set("fanSpeed",2.f); set("fanDepth",0.6f); set("breath",0.6f); set("master",0.f); set("plCut",9000.f); set("plRes",0.7f); set("fanTurb",0.2f); set("seqRate",1.f); set("airPressure",0.8f); break;
            case 1: set("src",1.f); set("fanMode",0.f); set("fanSpeed",0.6f); set("fanDepth",0.8f); set("breath",0.8f); set("plCut",6000.f); set("fanTurb",0.35f); set("airPressure",0.9f); break;
            case 2: set("src",2.f); set("fanMode",6.f); set("fanSpeed",3.f); set("fanDepth",0.7f); set("plCut",3000.f); set("plRes",2.f); set("fanTurb",0.6f); set("airPressure",0.7f); break;
            case 3: set("src",4.f); set("fanMode",1.f); set("fanSpeed",4.f); set("fanDepth",0.5f); set("plCut",8000.f); set("breath",0.7f); set("airPressure",0.8f); break;
            case 4: set("src",3.f); set("fanMode",7.f); set("fanSpeed",2.f); set("fanDepth",0.9f); set("plCut",2500.f); set("plRes",3.f); set("fanTurb",0.5f); set("airPressure",0.6f); break;
            case 5: set("src",2.f); set("fanMode",5.f); set("fanSpeed",8.f); set("fanDepth",0.6f); set("plCut",12000.f); set("airPressure",0.85f); break;
            case 6: set("src",5.f); set("fanMode",11.f); set("fanSpeed",1.f); set("fanDepth",0.7f); set("breath",0.9f); set("plCut",5000.f); set("airPressure",0.9f); break;
            default: break;
        }
        repaint();
    }

    void resized() override {
        const int kx[8] = { 352, 436, 520, 604, 352, 436, 520, 604 };
        const int ky[8] = { 186, 186, 186, 186, 272, 272, 272, 272 };
        for (int i = 0; i < 8; ++i) knobs[i]->setBounds(kx[i], ky[i], 72, 72);
        sync.setBounds(352, 350, 70, 26); rev.setBounds(430, 350, 70, 26);
        seqRate.setBounds(510, 352, 166, 22);
        for (int i = 0; i < 8; ++i) seq[i]->setBounds(352 + i * 41, 396, 36, 36);
        srcBox.setBounds(352, 440, 160, 26); modeBox.setBounds(520, 440, 156, 26);
    }

private:
    const char* presetNames[7] = { "INIT PATCH", "TURBINE DRIFT", "NIGHT SWEEP", "CYBER CHOIR", "GHOST FORMANT", "NEON PULSE", "AMBER SHIFT" };
    TurbineProcessor& proc; ThermalLnF lnf;
    juce::Image bg, housing;
    juce::dsp::FFT fft;
    std::array<float, 2048> fftData{};
    std::array<float, 1024> win{};
    std::array<float, 48> bars{};
    std::vector<std::unique_ptr<juce::Slider>> knobs;
    std::vector<std::unique_ptr<juce::TextButton>> seq;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> att;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> srcAtt, modeAtt;
    juce::Slider seqRate; juce::TextButton sync, rev; juce::ComboBox srcBox, modeBox;
    juce::String kLabel[8];
    const int whiteSemi[14] = { 0,2,4,5,7,9,11,12,14,16,17,19,21,23 };
    const int blackAfter[7] = { 0,1,-1,3,4,5,-1 };
    float phase = 0.f, lvl = 0.f; int activeNote = -1, presetIndex = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineEditor)
};

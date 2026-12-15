#pragma once
#include <JuceHeader.h>
#include "Processor.h"

// --- SKIN SYSTEM ---
struct Skin {
    juce::String name;
    juce::Colour bg, panel, accent, text, lcd, glow, line, well, knobCap, knobEdge, hazardA, hazardB;
    bool thermal = false, lab = false;
    float grain = 0.07f, scan = 0.10f;
};

inline Skin makeSkin(int i) {
    if (i == 1) return { "THERMAL HUNTER", juce::Colour(0xff03050a), juce::Colour(0xff0a0f18), juce::Colour(0xffffb020), juce::Colour(0xffd8f0ff), juce::Colour(0xffa8ff40), juce::Colour(0xffff5a2a), juce::Colour(0xff14304a), juce::Colour(0xff041022), juce::Colour(0xff20262e), juce::Colour(0xff0a0d12), juce::Colour(0xffffd020), juce::Colour(0xff141414), true, false, 0.09f, 0.12f };
    if (i == 2) return { "WHITE LAB", juce::Colour(0xffd8dcdf), juce::Colour(0xfff0f2f4), juce::Colour(0xffff6a13), juce::Colour(0xff1a2026), juce::Colour(0xffc8ffd8), juce::Colour(0xffff8a3a), juce::Colour(0xff9aa4ac), juce::Colour(0xff14181c), juce::Colour(0xffe8ebed), juce::Colour(0xffb0b8be), juce::Colour(0xff3a4148), juce::Colour(0xffffb020), false, true, 0.03f, 0.05f };
    return { "NIGHT OPS", juce::Colour(0xff041006), juce::Colour(0xff0a1a0c), juce::Colour(0xff4dff6a), juce::Colour(0xffc8ffd0), juce::Colour(0xff54ff7a), juce::Colour(0xff4dff6a), juce::Colour(0xff1d4423), juce::Colour(0xff03150a), juce::Colour(0xff10240f), juce::Colour(0xff081406), juce::Colour(0xffffc820), juce::Colour(0xff141414), false, false, 0.07f, 0.12f };
}

inline void paintNV(juce::Graphics& g, juce::Rectangle<int> b, const Skin& sk, juce::uint32 frame) {
    g.setColour(juce::Colours::black.withAlpha(sk.scan));
    for (int y = b.getY(); y < b.getBottom(); y += 3) g.fillRect(b.getX(), y, b.getWidth(), 1);
    g.setColour(sk.accent.withAlpha(0.5f));
    const int L = 18, T = 2, in = 6;
    g.fillRect(b.getX() + in, b.getY() + in, L, T); g.fillRect(b.getX() + in, b.getY() + in, T, L);
    g.fillRect(b.getRight() - in - L, b.getY() + in, L, T); g.fillRect(b.getRight() - in - T, b.getY() + in, T, L);
    g.fillRect(b.getX() + in, b.getBottom() - in - T, L, T); g.fillRect(b.getX() + in, b.getBottom() - in - L, T, L);
    g.fillRect(b.getRight() - in - L, b.getBottom() - in - T, L, T); g.fillRect(b.getRight() - in - T, b.getBottom() - in - L, T, L);
}

// --- LOOK AND FEEL ---
struct TurbineLnF : public juce::LookAndFeel_V4 {
    Skin* skin = nullptr;
};

// --- COMPONENTS ---
struct FanComponent : public juce::Component, public juce::Timer {
    TurbineProcessor& proc; Skin* skin;
    FanComponent(TurbineProcessor& p, Skin* s) : proc(p), skin(s) { startTimerHz(30); }
    void timerCallback() override { repaint(); }
    void paint(juce::Graphics& g) override {
        g.setColour(skin->bg); g.fillAll();
        g.setColour(skin->accent); g.drawEllipse(getLocalBounds().toFloat().reduced(10), 2);
        g.drawText("FAN", getLocalBounds(), juce::Justification::centred);
    }
};

struct Meters : public juce::Component, public juce::Timer {
    TurbineProcessor& proc; Skin* skin;
    Meters(TurbineProcessor& p, Skin* s) : proc(p), skin(s) { startTimerHz(30); }
    void timerCallback() override { repaint(); }
    void paint(juce::Graphics& g) override {
        g.setColour(skin->well); g.fillAll();
        g.setColour(skin->accent); g.drawText("METERS", getLocalBounds(), juce::Justification::centred);
    }
};

struct PillButton : public juce::TextButton {
    bool blue; Skin* skin; std::function<bool()> isActive;
    PillButton(bool b, Skin* s, std::function<bool()> act) : juce::TextButton(b ? "BLUE PILL" : "RED PILL"), blue(b), skin(s), isActive(act) {
        setColour(juce::TextButton::buttonColourId, blue ? juce::Colour(0xff0a3fd0) : juce::Colour(0xffb00f1c));
        setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    }
};

struct PresetBrowser : public juce::Component {
    TurbineProcessor& proc; Skin* skin;
    PresetBrowser(TurbineProcessor& p, Skin* s) : proc(p), skin(s) {}
    void paint(juce::Graphics& g) override {
        g.setColour(skin->panel); g.fillAll();
        g.setColour(skin->lcd); g.drawText("PRESET BROWSER", getLocalBounds(), juce::Justification::centred);
    }
};

struct SkinLoader : public juce::Component {
    TurbineProcessor& proc; std::function<void()> onChange;
    SkinLoader(TurbineProcessor& p, std::function<void()> cb) : proc(p), onChange(cb) {}
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colours::black); g.fillAll();
        g.setColour(juce::Colours::white); g.drawText("SKIN LOADER", getLocalBounds(), juce::Justification::centred);
    }
};

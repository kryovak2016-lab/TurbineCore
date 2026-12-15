#pragma once
#include <JuceHeader.h>
#include "Ui.h"

// --- Custom Glowing Knob ---
struct GlowKnob : public juce::Component {
    TurbineProcessor& proc;
    const char* paramId;
    const char* label;
    Skin* skin;

    GlowKnob(TurbineProcessor& p, const char* id, const char* lbl, Skin* s)
        : proc(p), paramId(id), label(lbl), skin(s) {}

    void paint(juce::Graphics& g) override {
        float val = proc.apvts.getRawParameterValue(paramId)->load();
        auto rect = getLocalBounds().toFloat().reduced(10);
        auto center = rect.getCentre();
        float radius = rect.getWidth() / 2.0f;

        // Background Arc
        g.setColour(skin->well);
        g.drawArc(center.x, center.y, radius, radius,
                  juce::degreesToRadians(-135.0f), juce::degreesToRadians(135.0f), 4.0f);

        // Active Arc (Glow)
        float angleRange = 270.0f * val;
        g.setColour(skin->accent);
        g.drawArc(center.x, center.y, radius, radius,
                  juce::degreesToRadians(-135.0f), juce::degreesToRadians(-135.0f + angleRange), 4.0f);

        // Knob Cap
        g.setColour(skin->knobCap);
        g.fillEllipse(rect.reduced(radius * 0.6f));
        g.setColour(skin->knobEdge);
        g.drawEllipse(rect.reduced(radius * 0.6f), 2.0f);

        // Indicator Line
        float angle = -135.0f + angleRange;
        float rad = juce::degreesToRadians(angle);
        float x1 = center.x + (radius * 0.3f) * std::cos(rad);
        float y1 = center.y + (radius * 0.3f) * std::sin(rad);
        float x2 = center.x + (radius * 0.9f) * std::cos(rad);
        float y2 = center.y + (radius * 0.9f) * std::sin(rad);
        g.setColour(skin->glow);
        g.drawLine(x1, y1, x2, y2, 3.0f);

        // Label
        g.setColour(skin->lcd);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::bold)));
        g.drawText(label, getLocalBounds(), juce::Justification::bottomCenter);
    }

    void mouseDrag(const juce::MouseEvent& e) override {
        float sensitivity = 0.005f;
        float delta = -e.getDistanceFromDragStartY() * sensitivity;
        auto* param = proc.apvts.getParameter(paramId);
        float current = param->getValue();
        param->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, current + delta));
    }
};

// --- Custom Skin Button ---
struct SkinBtn : public juce::Component {
    TurbineProcessor& proc;
    int skinIndex;
    const char* label;
    Skin* skin;

    SkinBtn(TurbineProcessor& p, int idx, const char* lbl, Skin* s)
        : proc(p), skinIndex(idx), label(lbl), skin(s) {}

    void paint(juce::Graphics& g) override {
        int currentSkin = (int)proc.apvts.getRawParameterValue(P::skin)->load();
        bool isActive = (currentSkin == skinIndex);

        auto rect = getLocalBounds().toFloat().reduced(2);
        g.setColour(isActive ? skin->accent : skin->panel);
        g.fillRoundedRectangle(rect, 10.0f);

        g.setColour(isActive ? skin->glow : skin->line);
        g.drawRoundedRectangle(rect, 10.0f, 2.0f);

        g.setColour(isActive ? skin->bg : skin->lcd);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::bold)));
        g.drawText(label, getLocalBounds(), juce::Justification::centred);
    }

    void mouseDown(const juce::MouseEvent&) override {
        proc.apvts.getParameter(P::skin)->setValueNotifyingHost(skinIndex / 2.0f);
    }
};

// --- Main Editor ---
struct TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
    TurbineProcessor& proc;
    Skin skin;
    TurbineLnF lnf;
    std::unique_ptr<GlowKnob> fanKnob, breathKnob, masterKnob;
    std::unique_ptr<SkinBtn> btnNight, btnThermal, btnWhite;

    TurbineEditor(TurbineProcessor& p) : AudioProcessorEditor(&p), proc(p) {
        setSize(800, 400);
        setResizable(false, false);
        updateSkin();
        lnf.skin = &skin;
        setLookAndFeel(&lnf);

        fanKnob = std::make_unique<GlowKnob>(proc, P::fanSpeed, "FAN SPEED", &skin);
        breathKnob = std::make_unique<GlowKnob>(proc, P::breath, "BREATH", &skin);
        masterKnob = std::make_unique<GlowKnob>(proc, P::master, "MASTER", &skin);
        addAndMakeVisible(fanKnob.get()); addAndMakeVisible(breathKnob.get()); addAndMakeVisible(masterKnob.get());

        btnNight = std::make_unique<SkinBtn>(proc, 0, "NIGHT OPS", &skin);
        btnThermal = std::make_unique<SkinBtn>(proc, 1, "THERMAL", &skin);
        btnWhite = std::make_unique<SkinBtn>(proc, 2, "WHITE LAB", &skin);
        addAndMakeVisible(btnNight.get()); addAndMakeVisible(btnThermal.get()); addAndMakeVisible(btnWhite.get());

        startTimerHz(30);
    }

    ~TurbineEditor() override { setLookAndFeel(nullptr); }

    void updateSkin() {
        skin = makeSkin((int)proc.apvts.getRawParameterValue(P::skin)->load());
        lnf.skin = &skin;
        if (fanKnob) fanKnob->skin = &skin;
        if (breathKnob) breathKnob->skin = &skin;
        if (masterKnob) masterKnob->skin = &skin;
        if (btnNight) btnNight->skin = &skin;
        if (btnThermal) btnThermal->skin = &skin;
        if (btnWhite) btnWhite->skin = &skin;
    }

    void timerCallback() override {
        updateSkin();
        repaint();
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(skin.bg);
        // Draw Title
        g.setColour(skin.accent);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 32.f, juce::Font::bold)));
        g.drawText("T U R B I N E", getLocalBounds().removeFromTop(60), juce::Justification::centred);
        // Draw Night Vision Overlay
        paintNV(g, getLocalBounds(), skin, 0);
    }

    void resized() override {
        fanKnob->setBounds(150, 120, 120, 120);
        breathKnob->setBounds(340, 120, 120, 120);
        masterKnob->setBounds(530, 120, 120, 120);

        btnNight->setBounds(150, 280, 120, 40);
        btnThermal->setBounds(340, 280, 120, 40);
        btnWhite->setBounds(530, 280, 120, 40);
    }
};

#pragma once
#include <JuceHeader.h>
#include "Ui.h"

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
        
        // Fill color
        g.setColour(isActive ? skin->accent : skin->panel.brighter(0.1f));
        g.fillRoundedRectangle(rect, 8.0f);

        // Border color
        g.setColour(isActive ? skin->glow : skin->line);
        g.drawRoundedRectangle(rect, 8.0f, 2.0f);

        // Text color
        g.setColour(isActive ? skin->bg : skin->lcd);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::bold)));
        g.drawText(label, getLocalBounds(), juce::Justification::centred);
    }

    void mouseDown(const juce::MouseEvent&) override {
        // 3 choices: 0, 1, 2. Normalized values: 0.0, 0.5, 1.0
        float val = skinIndex / 2.0f;
        proc.apvts.getParameter(P::skin)->setValueNotifyingHost(val);
    }
};

struct TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
    TurbineProcessor& proc;
    Skin skin;
    float knobValue = 0.5f;
    
    std::unique_ptr<SkinBtn> btnNight, btnThermal, btnWhite;

    TurbineEditor(TurbineProcessor& p) : AudioProcessorEditor(&p), proc(p) {
        setSize(900, 600);
        setResizable(false, false);
        updateSkin();
        knobValue = proc.apvts.getRawParameterValue(P::fanSpeed)->load();

        // Create Skin Buttons
        btnNight = std::make_unique<SkinBtn>(proc, 0, "NIGHT OPS", &skin);
        btnThermal = std::make_unique<SkinBtn>(proc, 1, "THERMAL", &skin);
        btnWhite = std::make_unique<SkinBtn>(proc, 2, "WHITE LAB", &skin);
        addAndMakeVisible(btnNight.get());
        addAndMakeVisible(btnThermal.get());
        addAndMakeVisible(btnWhite.get());

        startTimerHz(30);
    }

    void updateSkin() {
        skin = makeSkin((int)proc.apvts.getRawParameterValue(P::skin)->load());
        if (btnNight) btnNight->skin = &skin;
        if (btnThermal) btnThermal->skin = &skin;
        if (btnWhite) btnWhite->skin = &skin;
    }

    void timerCallback() override {
        knobValue = proc.apvts.getRawParameterValue(P::fanSpeed)->load();
        updateSkin();
        repaint();
    }

    void paint(juce::Graphics& g) override {
        // 1. Background
        g.fillAll(skin.bg);

        // 2. Main Flat Vector Panel
        auto panel = getLocalBounds().reduced(20).toFloat();
        g.setColour(skin.panel);
        g.fillRoundedRectangle(panel, 15.0f);
        g.setColour(skin.line);
        g.drawRoundedRectangle(panel, 15.0f, 2.0f);

        // 3. Header Text
        g.setColour(skin.accent);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 36.f, juce::Font::bold)));
        g.drawText("Turnbine by DR.KRYOVAK", panel.removeFromTop(70), juce::Justification::centred);

        // 4. Tornado Logo (Left Side)
        auto logoArea = panel.removeFromLeft(200).reduced(30);
        drawTornadoLogo(g, logoArea);

        // 5. The Big Glowing Knob (Center/Right)
        auto knobArea = panel.removeFromTop(panel.getHeight() * 0.65f).reduced(40);
        drawFlatKnob(g, knobArea, knobValue, "FAN SPEED");

        // 6. Footer Copyright Text
        g.setColour(skin.text.withAlpha(0.5f));
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::plain)));
        g.drawText("COPYRIGHT December 2026", getLocalBounds().removeFromBottom(30), juce::Justification::centred);

        // 7. Night Vision Overlay
        paintNV(g, getLocalBounds(), skin, 0);
    }

    void drawTornadoLogo(juce::Graphics& g, juce::Rectangle<float> area) {
        auto center = area.getCentre();
        float radius = juce::jmin(area.getWidth(), area.getHeight()) / 2.0f;

        juce::Path tornado;
        tornado.startNewSubPath(center.x, center.y + radius * 0.8f);
        tornado.cubicTo(center.x + radius * 1.2f, center.y + radius * 0.2f,
                        center.x + radius * 0.8f, center.y - radius * 0.8f,
                        center.x, center.y - radius * 0.5f);
        tornado.cubicTo(center.x - radius * 0.8f, center.y - radius * 0.2f,
                        center.x - radius * 0.4f, center.y + radius * 0.6f,
                        center.x, center.y + radius * 0.2f);

        g.setColour(skin.accent);
        g.strokePath(tornado, juce::PathStrokeType(8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(skin.glow);
        g.strokePath(tornado, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawFlatKnob(juce::Graphics& g, juce::Rectangle<float> area, float value, const juce::String& label) {
        auto center = area.getCentre();
        float radius = juce::jmin(area.getWidth(), area.getHeight()) / 2.0f;

        g.setColour(skin.knobCap);
        g.fillEllipse(area.reduced(radius * 0.4f));
        g.setColour(skin.knobEdge);
        g.drawEllipse(area.reduced(radius * 0.4f), 2.0f);

        float angleRange = 270.0f * value;

        juce::Path arcPath1;
        arcPath1.addArc(center.x - radius * 1.8f, center.y - radius * 1.8f, radius * 3.6f, radius * 3.6f,
                        juce::degreesToRadians(-135.0f), juce::degreesToRadians(-135.0f + angleRange));
        g.setColour(skin.accent);
        g.strokePath(arcPath1, juce::PathStrokeType(6.0f));

        juce::Path arcPath2;
        arcPath2.addArc(center.x - radius * 1.75f, center.y - radius * 1.75f, radius * 3.5f, radius * 3.5f,
                        juce::degreesToRadians(-135.0f), juce::degreesToRadians(-135.0f + angleRange));
        g.setColour(skin.glow.withAlpha(0.6f));
        g.strokePath(arcPath2, juce::PathStrokeType(2.0f));

        float rad = juce::degreesToRadians(-135.0f + angleRange);
        float x1 = center.x + (radius * 0.2f) * std::cos(rad);
        float y1 = center.y + (radius * 0.2f) * std::sin(rad);
        float x2 = center.x + (radius * 0.85f) * std::cos(rad);
        float y2 = center.y + (radius * 0.85f) * std::sin(rad);
        g.setColour(skin.glow);
        g.drawLine(x1, y1, x2, y2, 4.0f);

        g.setColour(skin.lcd);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 16.f, juce::Font::bold)));
        g.drawText(label, area.removeFromBottom(40), juce::Justification::centred);
    }

    void resized() override {
        // Position Skin Buttons at the bottom of the panel
        auto panel = getLocalBounds().reduced(20);
        int btnY = panel.getBottom() - 70;
        int btnW = 140;
        int btnH = 36;
        int spacing = 20;
        int totalW = (btnW * 3) + (spacing * 2);
        int startX = (getWidth() - totalW) / 2;

        btnNight->setBounds(startX, btnY, btnW, btnH);
        btnThermal->setBounds(startX + btnW + spacing, btnY, btnW, btnH);
        btnWhite->setBounds(startX + (btnW + spacing) * 2, btnY, btnW, btnH);
    }

    void mouseDrag(const juce::MouseEvent& e) override {
        float sensitivity = 0.005f;
        float delta = -e.getDistanceFromDragStartY() * sensitivity;
        auto* param = proc.apvts.getParameter(P::fanSpeed);
        float current = param->getValue();
        param->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, current + delta));
    }
};

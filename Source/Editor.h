#pragma once
#include <JuceHeader.h>
#include "Ui.h"

struct TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
    TurbineProcessor& proc;
    Skin skin;
    float knobValue = 0.5f;

    TurbineEditor(TurbineProcessor& p) : AudioProcessorEditor(&p), proc(p) {
        setSize(900, 600);
        setResizable(false, false);
        updateSkin();
        knobValue = proc.apvts.getRawParameterValue(P::fanSpeed)->load();
        startTimerHz(30);
    }

    void updateSkin() {
        skin = makeSkin((int)proc.apvts.getRawParameterValue(P::skin)->load());
    }

    void timerCallback() override {
        knobValue = proc.apvts.getRawParameterValue(P::fanSpeed)->load();
        repaint();
    }

    void paint(juce::Graphics& g) override {
        // 1. Background
        g.fillAll(skin.bg);

        // 2. Main Hardware Panel
        auto panel = getLocalBounds().reduced(20).toFloat();
        g.setColour(skin.panel);
        g.fillRoundedRectangle(panel, 15.0f);
        g.setColour(skin.line);
        g.drawRoundedRectangle(panel, 15.0f, 2.0f);

        // 3. Corner Brackets (Thermal Hunter style)
        if (skin.thermal) {
            g.setColour(skin.accent);
            int bLen = 30;
            g.drawLine(panel.getX() + 10, panel.getY() + 10, panel.getX() + 10 + bLen, panel.getY() + 10, 2.0f);
            g.drawLine(panel.getX() + 10, panel.getY() + 10, panel.getX() + 10, panel.getY() + 10 + bLen, 2.0f);
            g.drawLine(panel.getRight() - 10, panel.getY() + 10, panel.getRight() - 10 - bLen, panel.getY() + 10, 2.0f);
            g.drawLine(panel.getRight() - 10, panel.getY() + 10, panel.getRight() - 10, panel.getY() + 10 + bLen, 2.0f);
            g.drawLine(panel.getX() + 10, panel.getBottom() - 10, panel.getX() + 10 + bLen, panel.getBottom() - 10, 2.0f);
            g.drawLine(panel.getX() + 10, panel.getBottom() - 10, panel.getX() + 10, panel.getBottom() - 10 - bLen, 2.0f);
            g.drawLine(panel.getRight() - 10, panel.getBottom() - 10, panel.getRight() - 10 - bLen, panel.getBottom() - 10, 2.0f);
            g.drawLine(panel.getRight() - 10, panel.getBottom() - 10, panel.getRight() - 10, panel.getBottom() - 10 - bLen, 2.0f);
        }

        // 4. Header Text
        g.setColour(skin.accent);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 36.f, juce::Font::bold)));
        g.drawText(skin.name, panel.removeFromTop(70), juce::Justification::centred);

        // 5. The Big Glowing Knob
        auto knobArea = panel.removeFromTop(panel.getHeight() * 0.55f).reduced(40);
        drawGlowKnob(g, knobArea, knobValue, "CUTOFF");

        // 6. Bottom Section (Labels, Fan Icon, Buttons)
        auto bottom = panel;
        g.setColour(skin.lcd);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 14.f, juce::Font::bold)));
        g.drawText("FREQ", bottom.removeFromTop(30).removeFromLeft(100), juce::Justification::centred);
        g.drawText("DRIVE", bottom.removeFromTop(30).removeFromLeft(100).withX(bottom.getX() + 150), juce::Justification::centred);
        g.drawText("DECAY", bottom.removeFromTop(30).removeFromLeft(100).withX(bottom.getX() + 300), juce::Justification::centred);

        auto footer = bottom;
        drawFanIcon(g, footer.removeFromLeft(120).reduced(20));

        auto btnArea = footer.reduced(20);
        drawButton(g, btnArea.removeFromLeft(btnArea.getWidth() / 2 - 10).reduced(10), "ENGAGE MODE", true);
        drawButton(g, btnArea.reduced(10), "LOCK TARGET", false);

        // 7. Night Vision Overlay
        paintNV(g, getLocalBounds(), skin, 0);
    }

    void drawGlowKnob(juce::Graphics& g, juce::Rectangle<float> area, float value, const juce::String& label) {
        auto center = area.getCentre();
        float radius = juce::jmin(area.getWidth(), area.getHeight()) / 2.0f;

        // Ticks
        g.setColour(skin.line.withAlpha(0.5f));
        for (int i = 0; i <= 10; i++) {
            float angle = -135.0f + (270.0f * (i / 10.0f));
            float rad = juce::degreesToRadians(angle);
            float x1 = center.x + (radius + 10) * std::cos

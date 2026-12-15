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

        // 4. Tornado Logo (Left Side) - Clean 2D Vector Style
        auto logoArea = panel.removeFromLeft(200).reduced(30);
        drawTornadoLogo(g, logoArea);

        // 5. The Big Glowing Knob (Center/Right)
        auto knobArea = panel.removeFromTop(panel.getHeight() * 0.65f).reduced(40);
        drawFlatKnob(g, knobArea, knobValue, "FAN SPEED");

        // 6. Bottom Section (Labels)
        auto bottom = panel;
        g.setColour(skin.lcd);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 14.f, juce::Font::bold)));
        g.drawText("FREQ", bottom.removeFromTop(30).removeFromLeft(100), juce::Justification::centred);
        g.drawText("DRIVE", bottom.removeFromTop(30).removeFromLeft(100).withX(bottom.getX() + 150), juce::Justification::centred);
        g.drawText("DECAY", bottom.removeFromTop(30).removeFromLeft(100).withX(bottom.getX() + 300), juce::Justification::centred);

        // 7. Footer Copyright Text (Typo fixed!)
        g.setColour(skin.text.withAlpha(0.5f));
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::plain)));
        g.drawText("COPYRIGHT December 2026", getLocalBounds().removeFromBottom(30), juce::Justification::centred);

        // 8. Night Vision Overlay
        paintNV(g, getLocalBounds(), skin, 0);
    }

    void drawTornadoLogo(juce::Graphics& g, juce::Rectangle<float> area) {
        auto center = area.getCentre();
        float radius = juce::jmin(area.getWidth(), area.getHeight()) / 2.0f;

        // Draw a clean 2D spiral/tornado path
        juce::Path tornado;
        tornado.startNewSubPath(center.x, center.y + radius * 0.8f);
        tornado.cubicTo(center.x + radius * 1.2f, center.y + radius * 0.2f,
                        center.x + radius * 0.8f, center.y - radius * 0.8f,
                        center.x, center.y - radius * 0.5f);
        tornado.cubicTo(center.x - radius * 0.8f, center.y - radius * 0.2f,
                        center.x - radius * 0.4f, center.y + radius * 0.6f,
                        center.x, center.y + radius * 0.2f);

        // Outer stroke
        g.setColour(skin.accent);
        g.strokePath(tornado, juce::PathStrokeType(8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Inner glowing highlight for vector pop
        g.setColour(skin.glow);
        g.strokePath(tornado, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawFlatKnob(juce::Graphics& g, juce::Rectangle<float> area, float value, const juce::String& label) {
        auto center = area.getCentre();
        float radius = juce::jmin(area.getWidth(), area.getHeight()) / 2.0f;

        // Knob Body (Flat)
        g.setColour(skin.knobCap);
        g.fillEllipse(area.reduced(radius * 0.4f));
        g.setColour(skin.knobEdge);
        g.drawEllipse(area.reduced(radius * 0.4f), 2.0f);

        // Active Arc (Glow)
        float angleRange = 270.0f * value;
        g.setColour(skin.accent);
        g.drawArc(center.x, center.y, radius * 1.8f, radius * 1.8f,
                  juce::degreesToRadians(-135.0f), juce::degreesToRadians(-135.0f + angleRange), 6.0f);
        g.setColour(skin.glow.withAlpha(0.6f));
        g.drawArc(center.x, center.y, radius * 1.75f, radius * 1.75f,
                  juce::degreesToRadians(-135.0f), juce::degreesToRadians(-135.0f + angleRange), 2.0f);

        // Indicator
        float rad = juce::degreesToRadians(-135.0f + angleRange);
        float x1 = center.x + (radius * 0.2f) * std::cos(rad);
        float y1 = center.y + (radius * 0.2f) * std::sin(rad);
        float x2 = center.x + (radius * 0.85f) * std::cos(rad);
        float y2 = center.y + (radius * 0.85f) * std::sin(rad);
        g.setColour(skin.glow);
        g.drawLine(x1, y1, x2, y2, 4.0f);

        // Label
        g.setColour(skin.lcd);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 16.f, juce::Font::bold)));
        g.drawText(label, area.removeFromBottom(40), juce::Justification::centred);
    }

    // Mouse drag anywhere on the plugin controls the main knob
    void mouseDrag(const juce::MouseEvent& e) override {
        float sensitivity = 0.005f;
        float delta = -e.getDistanceFromDragStartY() * sensitivity;
        auto* param = proc.apvts.getParameter(P::fanSpeed);
        float current = param->getValue();
        param->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, current + delta));
    }
};

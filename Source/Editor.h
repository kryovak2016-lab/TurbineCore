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

        // 2. Main 3D Hardware Panel
        auto panel = getLocalBounds().reduced(20).toFloat();
        // 3D Metallic Gradient for the panel
        juce::ColourGradient panelGrad(skin.panel.brighter(0.15f), panel.getX(), panel.getY(),
                                       skin.panel.darker(0.4f), panel.getX(), panel.getBottom(), false);
        g.setGradientFill(panelGrad);
        g.fillRoundedRectangle(panel, 15.0f);
        
        // Panel Drop Shadow & Bevel
        g.setColour(skin.line.withAlpha(0.8f));
        g.drawRoundedRectangle(panel, 15.0f, 2.0f);
        g.setColour(skin.panel.brighter(0.3f));
        g.drawRoundedRectangle(panel.expanded(1.0f), 16.0f, 1.0f);

        // 3. Header Text (3D Embossed Look)
        g.setColour(skin.accent);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 36.f, juce::Font::bold)));
        g.drawText("Turnbine by DR.KRYOVAK", panel.removeFromTop(70), juce::Justification::centred);

        // 4. Tornado Logo (Left Side)
        auto logoArea = panel.removeFromLeft(200).reduced(30);
        drawTornadoLogo(g, logoArea);

        // 5. The Big 3D Glowing Knob (Center/Right)
        auto knobArea = panel.removeFromTop(panel.getHeight() * 0.65f).reduced(40);
        draw3DKnob(g, knobArea, knobValue, "FAN SPEED");

        // 6. Bottom Section (Labels)
        auto bottom = panel;
        g.setColour(skin.lcd);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 14.f, juce::Font::bold)));
        g.drawText("FREQ", bottom.removeFromTop(30).removeFromLeft(100), juce::Justification::centred);
        g.drawText("DRIVE", bottom.removeFromTop(30).removeFromLeft(100).withX(bottom.getX() + 150), juce::Justification::centred);
        g.drawText("DECAY", bottom.removeFromTop(30).removeFromLeft(100).withX(bottom.getX() + 300), juce::Justification::centred);

        // 7. Footer Copyright Text
        g.setColour(skin.text.withAlpha(0.5f));
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::plain)));
        g.drawText("COPYWRITE December 2026", getLocalBounds().removeFromBottom(30), juce::Justification::centred);

        // 8. Night Vision Overlay
        paintNV(g, getLocalBounds(), skin, 0);
    }

    void drawTornadoLogo(juce::Graphics& g, juce::Rectangle<float> area) {
        auto center = area.getCentre();
        float radius = juce::jmin(area.getWidth(), area.getHeight()) / 2.0f;

        // Draw a 3D-looking spiral/tornado path
        juce::Path tornado;
        tornado.startNewSubPath(center.x, center.y + radius * 0.8f);
        tornado.cubicTo(center.x + radius * 1.2f, center.y + radius * 0.2f,
                        center.x + radius * 0.8f, center.y - radius * 0.8f,
                        center.x, center.y - radius * 0.5f);
        tornado.cubicTo(center.x - radius * 0.8f, center.y - radius * 0.2f,
                        center.x - radius * 0.4f, center.y + radius * 0.6f,
                        center.x, center.y + radius * 0.2f);

        // 3D Gradient for the logo
        juce::ColourGradient logoGrad(skin.accent.brighter(0.6f), center.x, center.y - radius,
                                      skin.accent.darker(0.6f), center.x, center.y + radius, false);
        g.setGradientFill(logoGrad);
        g.strokePath(tornado, juce::PathStrokeType(10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Inner glow/highlight for 3D pop
        g.setColour(skin.glow.withAlpha(0.7f));
        g.strokePath(tornado, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void draw3DKnob(juce::Graphics& g, juce::Rectangle<float> area, float value, const juce::String& label) {
        auto center = area.getCentre();
        float radius = juce::jmin(area.getWidth(), area.getHeight()) / 2.0f;

        // Knob Drop Shadow
        juce::DropShadow knobShadow(juce::Colours::black.withAlpha(0.6f), 12, juce::Point<int>(0, 10));
        juce::Path knobPath;
        knobPath.addEllipse(area.reduced(radius * 0.4f));
        knobShadow.drawForPath(g, knobPath);

        // 3D Knob Body (Radial Gradient for spherical look)
        juce::ColourGradient knobGrad(skin.knobCap.brighter(0.4f), center.x, center.y - radius * 0.4f,
                                      skin.knobCap.darker(0.7f), center.x, center.y + radius * 0.4f, true);
        g.setGradientFill(knobGrad);
        g.fillEllipse(area.reduced(radius * 0.4f));

        // Knob Edge/Bevel
        g.setColour(skin.knobEdge);
        g.drawEllipse(area.reduced(radius * 0.4f), 2.0f);

        // Active Arc (Glow) - 3D bevel effect
        float angleRange = 270.0f * value;
        g.setColour(skin.accent);
        g.drawArc(center.x, center.y, radius * 1.8f, radius * 1.8f,
                  juce::degreesToRadians(-135.0f), juce::degreesToRadians(-135.0f + angleRange), 8.0f);
        // Inner highlight for arc
        g.setColour(skin.glow.withAlpha(0.6f));
        g.drawArc(center.x, center.y, radius * 1.75f, radius * 1.75f,
                  juce::degreesToRadians(-135.0f), juce::degreesToRadians(-135.0f + angleRange), 2.0f);

        // Indicator (3D look)
        float rad = juce::degreesToRadians(-135.0f + angleRange);
        float x1 = center.x + (radius * 0.2f) * std::cos(rad);
        float y1 = center.y + (radius * 0.2f) * std::sin(rad);
        float x2 = center.x + (radius * 0.85f) * std::cos(rad);
        float y2 = center.y + (radius * 0.85f) * std::sin(rad);
        g.setColour(skin.glow);
        g.drawLine(x1, y1, x2, y2, 6.0f);
        g.setColour(juce::Colours::white.withAlpha(0.6f)); // Highlight
        g.drawLine(x1 - 1, y1 - 1, x2 - 1, y2 - 1, 2.0f);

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

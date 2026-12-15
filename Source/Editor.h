#pragma once
#include <JuceHeader.h>
#include "Ui.h"

struct TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
    TurbineProcessor& proc;
    Skin skin;
    float knobValue = 0.5f;

    TurbineEditor(TurbineProcessor& p) : AudioProcessorEditor(&p), proc(p) {
        setSize(800, 500);
        setResizable(true, true);
        updateSkin();
        knobValue = proc.apvts.getRawParameterValue(P::fanSpeed)->load();
        startTimerHz(30);
    }

    void updateSkin() {
        skin = makeSkin((int)proc.apvts.getRawParameterValue(P::skin)->load());
    }

    void timerCallback() override {
        knobValue = proc.apvts.getRawParameterValue(P::fanSpeed)->load();
        updateSkin();
        repaint();
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(skin.bg);

        // Title
        g.setColour(skin.accent);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 32.f, juce::Font::bold)));
        g.drawText("TURBINES", getLocalBounds().removeFromTop(60), juce::Justification::centred);

        // Tornado Logo (Left)
        auto logoArea = getLocalBounds().removeFromLeft(250).reduced(40).toFloat();
        if (logoArea.getWidth() > 0 && logoArea.getHeight() > 0) {
            drawTornadoLogo(g, logoArea);
        }

        // Knob (Right)
        auto knobArea = getLocalBounds().reduced(40).toFloat();
        if (knobArea.getWidth() > 0 && knobArea.getHeight() > 0) {
            drawFlatKnob(g, knobArea, knobValue, "FAN SPEED");
        }

        // Copyright
        g.setColour(skin.text.withAlpha(0.5f));
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::plain)));
        g.drawText("COPYRIGHT December 2026", getLocalBounds().removeFromBottom(30), juce::Justification::centred);
    }

    void drawTornadoLogo(juce::Graphics& g, juce::Rectangle<float> area) {
        auto center = area.getCentre();
        float radius = juce::jmin(area.getWidth(), area.getHeight()) / 2.0f;
        if (radius <= 0) return;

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
        if (radius <= 0) return;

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

    void mouseDrag(const juce::MouseEvent& e) override {
        float sensitivity = 0.005f;
        float delta = -e.getDistanceFromDragStartY() * sensitivity;
        auto* param = proc.apvts.getParameter(P::fanSpeed);
        float current = param->getValue();
        param->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, current + delta));
    }
};

#pragma once
#include <JuceHeader.h>
#include "Ui.h"

class TurbineProcessor;

struct TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
    TurbineProcessor& proc;
    Skin skin;
    
    float animPhase = 0.0f;
    float currentGlow = 0.0f;

    std::unique_ptr<juce::Slider> fanSlider, breathSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fanAtt, breathAtt;

    TurbineEditor(TurbineProcessor& p) 
        : AudioProcessorEditor(&p), proc(p) 
    {
        setSize(960, 640);
        setResizable(true, true);
        updateSkin();
        
        fanSlider = std::make_unique<juce::Slider>();
        fanSlider->setRange(0.0, 1.0, 0.001);
        fanSlider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        fanSlider->setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        addAndMakeVisible(*fanSlider);
        fanAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, P::fanSpeed, *fanSlider);

        breathSlider = std::make_unique<juce::Slider>();
        breathSlider->setRange(0.0, 1.0, 0.001);
        breathSlider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        breathSlider->setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        addAndMakeVisible(*breathSlider);
        breathAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, P::breath, *breathSlider);

        startTimerHz(30);
    }

    void updateSkin() {
        int skinIdx = (int)proc.apvts.getRawParameterValue(P::skin)->load();
        skin = makeSkin(skinIdx);
    }

    void timerCallback() override {
        float fs = fanSlider->getValue();
        float bp = breathSlider->getValue();
        
        float targetGlow = (fs * 0.6f + bp * 0.4f);
        currentGlow += (targetGlow - currentGlow) * 0.1f;
        animPhase += 0.01f + (fs * 0.05f);
        
        updateSkin();
        repaint();
    }

    void paint(juce::Graphics& g) override {
        auto bounds = getLocalBounds().toFloat();
        
        // 1. Deep Void Background (Radial Gradient)
        juce::ColourGradient grad(skin.bg.darker(1.0f), bounds.getCentreX(), bounds.getY(), 
                                  skin.bg, bounds.getCentreX(), bounds.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRect(bounds);

        // 2. Scanline Overlay (CRT / Night Vision)
        g.setColour(juce::Colours::black.withAlpha(0.15f));
        for(int y = 0; y < (int)bounds.getHeight(); y += 2) {
            g.fillRect(bounds.getX(), bounds.getY() + y, bounds.getWidth(), 1.0f);
        }

        // 3. Night Vision Corner Brackets
        drawCornerBrackets(g, bounds, skin.accent);

        // 4. Header
        g.setColour(skin.text);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 28.f, juce::Font::bold)));
        g.drawText("TURBINES // PREDATOR CORE", bounds.removeFromTop(50.0f), juce::Justification::topLeft);
        
        g.setColour(skin.accent.withAlpha(0.7f));
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::plain)));
        g.drawText("BIOMECHANICAL AIRFLOW ENGINE", bounds.removeFromTop(20.0f), juce::Justification::topLeft);

        // 5. Central Biomechanical Turbine Core
        auto centerRect = bounds.reduced(100.0f, 40.0f);
        drawBiomechCore(g, centerRect, fanSlider->getValue(), breathSlider->getValue(), currentGlow);

        // 6. Bottom Control Deck
        auto deck = bounds.removeFromBottom(160.0f);
        drawControlDeck(g, deck, fanSlider->getValue(), breathSlider->getValue());
    }

    void drawCornerBrackets(juce::Graphics& g, juce::Rectangle<float> area, juce::Colour col) {
        g.setColour(col.withAlpha(0.6f));
        float len = 40.0f;
        float thick = 2.0f;
        float margin = 20.0f;
        
        // Top Left
        g.fillRect(area.getX() + margin, area.getY() + margin, len, thick);
        g.fillRect(area.getX() + margin, area.getY() + margin, thick, len);
        // Top Right
        g.fillRect(area.getRight() - margin - len, area.getY() + margin, len, thick);
        g.fillRect(area.getRight() - margin - thick, area.getY() + margin, thick, len);
        // Bottom Left
        g.fillRect(area.getX() + margin, area.getBottom() - margin - thick, len, thick);
        g.fillRect(area.getX() + margin, area.getBottom() - margin - len, thick, len);
        // Bottom Right
        g.fillRect(area.getRight() - margin - len, area.getBottom() - margin - thick, len, thick);
        g.fillRect(area.getRight() - margin - thick, area.getBottom() - margin - len, thick, len);
    }

    void drawBiomechCore(juce::Graphics& g, juce::Rectangle<float> area, float speed, float breath, float glow) {
        auto center = area.getCentre();
        float maxR = juce::jmin(area.getWidth(), area.getHeight()) / 2.0f;
        
        // Outer Ribbed Ring (Mechanical Veins)
        int ribs = 16;
        float rot = animPhase * speed * 2.0f;
        for(int i = 0; i < ribs; ++i) {
            float angle = rot + (juce::MathConstants<float>::twoPi * i / ribs);
            float rInner = maxR * 0.6f;
            float rOuter = maxR * 0.9f;
            
            g.setColour(skin.panel.withAlpha(0.8f));
            g.drawLine(center.x + std::cos(angle) * rInner, center.y + std::sin(angle) * rInner, 
                       center.x + std::cos(angle) * rOuter, center.y + std::sin(angle) * rOuter, 4.0f);
            
            g.setColour(skin.accent.withAlpha(0.3f + glow * 0.5f));
            g.drawLine(center.x + std::cos(angle) * rInner, center.y + std::sin(angle) * rInner, 
                       center.x + std::cos(angle) * rOuter, center.y + std::sin(angle) * rOuter, 1.0f);
        }
        
        // Inner Rotating Blades
        int blades = 6;
        for(int i = 0; i < blades; ++i) {
            float angle = -rot * 1.5f + (juce::MathConstants<float>::twoPi * i / blades);
            float rInner = maxR * 0.1f;
            float rOuter = maxR * 0.5f * (1.0f - breath * 0.2f);
            
            juce::Path blade;
            blade.startNewSubPath(center.x + std::cos(angle) * rInner, center.y + std::sin(angle) * rInner);
            blade.lineTo(center.x + std::cos(angle + 0.3f) * rOuter, center.y + std::sin(angle + 0.3f) * rOuter);
            blade.lineTo(center.x + std::cos(angle - 0.3f) * rOuter, center.y + std::sin(angle - 0.3f) * rOuter);
            blade.closeSubPath();
            
            g.setColour(skin.panel.darker(0.5f));
            g.fillPath(blade);
            g.setColour(skin.line);
            g.strokePath(blade, juce::PathStrokeType(1.0f));
        }
        
        // Glowing Core Orb
        float orbR = maxR * 0.15f * (1.0f + glow * 0.5f);
        g.setColour(skin.glow.withAlpha(0.9f));
        g.fillEllipse(juce::Rectangle<float>(center.x - orbR, center.y - orbR, orbR * 2.0f, orbR * 2.0f));
        
        // Core Halo
        g.setColour(skin.glow.withAlpha(0.3f));
        g.fillEllipse(juce::Rectangle<float>(center.x - orbR * 2.0f, center.y - orbR * 2.0f, orbR * 4.0f, orbR * 4.0f));
    }

    void drawControlDeck(juce::Graphics& g, juce::Rectangle<float> area, float fan, float breath) {
        // Deck Background
        g.setColour(skin.panel.darker(0.3f));
        g.fillRect(area);
        g.setColour(skin.line);
        g.drawRect(area, 1.0f);
        
        // Draw Two Large Vent Knobs
        float knobSize = area.getHeight() * 0.7f;
        float cy = area.getCentreY();
        
        float cx1 = area.getX() + area.getWidth() * 0.3f;
        drawVentKnob(g, juce::Rectangle<float>(cx1 - knobSize / 2.0f, cy - knobSize / 2.0f, knobSize, knobSize), fan, "FAN SPEED");
        
        float cx2 = area.getX() + area.getWidth() * 0.7f;
        drawVentKnob(g, juce::Rectangle<float>(cx2 - knobSize / 2.0f, cy - knobSize / 2.0f, knobSize, knobSize), breath, "BREATH PRESS");
    }

    void drawVentKnob(juce::Graphics& g, juce::Rectangle<float> b, float val, const juce::String& lbl) {
        auto c = b.getCentre();
        float r = b.getWidth() / 2.0f;
        
        // Base
        g.setColour(skin.panel);
        g.fillEllipse(b.reduced(r * 0.1f));
        
        // Ribs (Mechanical Vent Look)
        for(int i = 0; i < 12; ++i) {
            float a = juce::MathConstants<float>::twoPi * i / 12.0f;
            g.setColour(skin.line.withAlpha(0.6f));
            g.drawLine(c.x + std::cos(a) * r * 0.6f, c.y + std::sin(a) * r * 0.6f, 
                       c.x + std::cos(a) * r * 0.9f, c.y + std::sin(a) * r * 0.9f, 2.0f);
        }
        
        // Value Indicator Arc
        float startA = -juce::MathConstants<float>::halfPi;
        float endA = startA + val * juce::MathConstants<float>::twoPi * 0.75f;
        juce::Path arc;
        arc.addArc(c.x - r * 0.8f, c.y - r * 0.8f, r * 1.6f, r * 1.6f, startA, endA);
        g.setColour(skin.glow);
        g.strokePath(arc, juce::PathStrokeType(4.0f));
        
        // Label
        g.setColour(skin.text);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::bold)));
        g.drawText(lbl, b.removeFromBottom(25.0f), juce::Justification::centred);
    }

    void resized() override {
        auto deck = getLocalBounds().removeFromBottom(160).toFloat();
        float knobSize = deck.getHeight() * 0.7f;
        float cy = deck.getCentreY();
        
        float cx1 = deck.getX() + deck.getWidth() * 0.3f;
        fanSlider->setBounds(juce::Rectangle<int>((int)(cx1 - knobSize/2), (int)(cy - knobSize/2), (int)knobSize, (int)knobSize));
        
        float cx2 = deck.getX() + deck.getWidth() * 0.7f;
        breathSlider->setBounds(juce::Rectangle<int>((int)(cx2 - knobSize/2), (int)(cy - knobSize/2), (int)knobSize, (int)knobSize));
    }
};

#pragma once
#include <JuceHeader.h>
#include "Ui.h"

class TurbineProcessor;

struct TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
    TurbineProcessor& proc;
    Skin skin;
    
    float animPhase = 0.0f;
    float currentGlow = 0.0f;
    float rmsLevel = 0.0f;

    std::unique_ptr<juce::Slider> fanSlider, breathSlider, pressSlider;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;

    TurbineEditor(TurbineProcessor& p) 
        : AudioProcessorEditor(&p), proc(p) 
    {
        setSize(960, 640);
        setResizable(true, true);
        updateSkin();
        
        auto createParamSlider = [&](const char* paramId) {
            auto slider = std::make_unique<juce::Slider>();
            slider->setRange(0.0, 1.0, 0.001);
            slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            slider->setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
            addAndMakeVisible(*slider);
            auto att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, paramId, *slider);
            attachments.push_back(std::move(att));
            return slider;
        };

        fanSlider = createParamSlider(P::fanSpeed);
        breathSlider = createParamSlider(P::breath);
        pressSlider = createParamSlider(P::airPressure);

        startTimerHz(60);
    }

    void updateSkin() {
        int skinIdx = (int)proc.apvts.getRawParameterValue(P::skin)->load();
        skin = makeSkin(skinIdx);
    }

    void timerCallback() override {
        float fs = fanSlider->getValue();
        float bp = breathSlider->getValue();
        float ap = pressSlider->getValue();
        
        rmsLevel = (fs * 0.4f + bp * 0.3f + ap * 0.3f) * 0.8f; 
        currentGlow += (rmsLevel - currentGlow) * 0.1f;
        animPhase += 0.02f + (fs * 0.1f);
        
        updateSkin();
        repaint();
    }

    void paint(juce::Graphics& g) override {
        auto bounds = getLocalBounds().toFloat();
        
        // 1. Dynamic Background Gradient
        juce::ColourGradient grad(skin.bg.darker(1.5f), bounds.getCentreX(), bounds.getY(), 
                                  skin.bg.darker(0.5f), bounds.getCentreX(), bounds.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRect(bounds);

        // 2. Technical Hex/Grid Mesh
        drawTechGrid(g, bounds, skin.line.withAlpha(0.15f));

        // 3. Central Biomechanical Turbine Core
        auto coreArea = bounds.reduced(80.0f, 60.0f);
        drawTurbineCore(g, coreArea, fanSlider->getValue(), breathSlider->getValue(), currentGlow);

        // 4. Left Panel: Airflow Stats
        auto leftPanel = bounds.removeFromLeft(200.0f).reduced(20.0f);
        drawDataReadout(g, leftPanel.removeFromTop(80.0f), "AIRFLOW", fanSlider->getValue(), "%", skin.accent);
        drawDataReadout(g, leftPanel.removeFromTop(80.0f), "PRESSURE", pressSlider->getValue(), "PSI", skin.glow);

        // 5. Right Panel: Vox/Formant Visualizer
        auto rightPanel = bounds.removeFromRight(200.0f).reduced(20.0f);
        drawSpectrumBars(g, rightPanel, currentGlow, skin.lcd);

        // 6. Bottom Control Deck
        auto deck = bounds.removeFromBottom(180.0f);
        drawControlDeck(g, deck, fanSlider->getValue(), breathSlider->getValue());

        // 7. Scanline Overlay
        drawScanlines(g, getLocalBounds(), 0.04f);
        
        // 8. Header
        g.setColour(skin.text);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 24.f, juce::Font::bold)));
        g.drawText("TURBINES // PREDATOR CORE", getLocalBounds().removeFromTop(40).toFloat(), juce::Justification::topLeft);
        
        g.setColour(skin.accent);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::plain)));
        g.drawText("CRABCLAW AUDIO ENGINE v2.0", getLocalBounds().removeFromTop(40).removeFromBottom(20).toFloat(), juce::Justification::bottomRight);
    }

    void drawTechGrid(juce::Graphics& g, juce::Rectangle<float> area, juce::Colour col) {
        g.setColour(col);
        float spacing = 40.0f;
        for(float x = area.getX(); x < area.getRight(); x += spacing) 
            g.drawLine(x, area.getY(), x, area.getBottom(), 0.5f);
        for(float y = area.getY(); y < area.getBottom(); y += spacing) 
            g.drawLine(area.getX(), y, area.getRight(), y, 0.5f);
    }

    void drawTurbineCore(juce::Graphics& g, juce::Rectangle<float> area, float speed, float breath, float glow) {
        auto center = area.getCentre();
        float maxR = area.getWidth() / 2.0f;
        
        int blades = 8;
        float rot = animPhase * speed * 2.0f;
        
        for(int i = 0; i < blades; ++i) {
            float angle = rot + (juce::MathConstants<float>::twoPi * i / blades);
            float rInner = maxR * 0.2f;
            float rOuter = maxR * 0.8f * (1.0f - breath * 0.3f);
            
            juce::Path blade;
            blade.startNewSubPath(center.x + std::cos(angle) * rInner, center.y + std::sin(angle) * rInner);
            blade.lineTo(center.x + std::cos(angle + 0.2f) * rOuter, center.y + std::sin(angle + 0.2f) * rOuter);
            blade.lineTo(center.x + std::cos(angle - 0.2f) * rOuter, center.y + std::sin(angle - 0.2f) * rOuter);
            blade.closeSubPath();
            
            g.setColour(skin.panel.withAlpha(0.6f));
            g.fillPath(blade);
            g.setColour(skin.accent.withAlpha(0.8f));
            g.strokePath(blade, juce::PathStrokeType(1.0f));
        }
        
        float orbR = maxR * 0.15f * (1.0f + glow * 0.5f);
        g.setColour(skin.glow.withAlpha(0.8f));
        g.fillEllipse(juce::Rectangle<float>(center.x - orbR, center.y - orbR, orbR * 2.0f, orbR * 2.0f));
        
        g.setColour(skin.accent.withAlpha(glow));
        g.drawEllipse(area.reduced(maxR * 0.1f), 3.0f);
    }

    void drawDataReadout(juce::Graphics& g, juce::Rectangle<float> area, const juce::String& label, float val, const juce::String& unit, juce::Colour col) {
        g.setColour(skin.panel);
        g.fillRect(area);
        g.setColour(col);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 14.f, juce::Font::bold)));
        g.drawText(label, area.reduced(5.0f), juce::Justification::topLeft);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 20.f, juce::Font::bold)));
        g.drawText(juce::String::fromFloat(val, 2) + unit, area.reduced(5.0f), juce::Justification::bottomRight);
    }

    void drawSpectrumBars(juce::Graphics& g, juce::Rectangle<float> area, float energy, juce::Colour col) {
        int bars = 16;
        float barW = area.getWidth() / bars;
        for(int i = 0; i < bars; ++i) {
            float h = area.getHeight() * (energy * 0.5f + 0.1f * std::sin(animPhase + i));
            g.setColour(col.withAlpha(0.3f + 0.7f * (h / area.getHeight())));
            g.fillRect(area.getX() + i * barW, area.getBottom() - h, barW - 2.0f, h);
        }
    }

    void drawControlDeck(juce::Graphics& g, juce::Rectangle<float> area, float fan, float breath) {
        g.setColour(skin.panel.darker(0.2f));
        g.fillRect(area);
        g.setColour(skin.line);
        g.drawRect(area, 1.0f);
        
        float knobSize = area.getHeight() * 0.6f;
        float cx1 = area.getX() + area.getWidth() * 0.25f;
        float cy = area.getCentreY();
        
        drawVentKnob(g, juce::Rectangle<float>(cx1 - knobSize / 2.0f, cy - knobSize / 2.0f, knobSize, knobSize), fan, "FAN SPEED");
        
        float cx2 = area.getX() + area.getWidth() * 0.75f;
        drawVentKnob(g, juce::Rectangle<float>(cx2 - knobSize / 2.0f, cy - knobSize / 2.0f, knobSize, knobSize), breath, "BREATH PRESS");
    }

    void drawVentKnob(juce::Graphics& g, juce::Rectangle<float> b, float val, const juce::String& lbl) {
        auto c = b.getCentre();
        float r = b.getWidth() / 2.0f;
        
        g.setColour(skin.panel);
        g.fillEllipse(b.reduced(r * 0.1f));
        
        for(int i = 0; i < 12; ++i) {
            float a = juce::MathConstants<float>::twoPi * i / 12.0f;
            g.setColour(skin.line.withAlpha(0.5f));
            g.drawLine(c.x + std::cos(a) * r * 0.6f, c.y + std::sin(a) * r * 0.6f, 
                       c.x + std::cos(a) * r * 0.9f, c.y + std::sin(a) * r * 0.9f, 2.0f);
        }
        
        float startA = -juce::MathConstants<float>::halfPi;
        float endA = startA + val * juce::MathConstants<float>::twoPi * 0.75f;
        juce::Path arc;
        arc.addArc(c.x - r * 0.8f, c.y - r * 0.8f, r * 1.6f, r * 1.6f, startA, endA);
        g.setColour(skin.glow);
        g.strokePath(arc, juce::PathStrokeType(4.0f));
        
        g.setColour(skin.text);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 10.f, juce::Font::bold)));
        g.drawText(lbl, b.removeFromBottom(20.0f), juce::Justification::centred);
    }

    void drawScanlines(juce::Graphics& g, juce::Rectangle<int> bounds, float alpha) {
        g.setColour(juce::Colours::black.withAlpha(alpha));
        for(int y = 0; y < bounds.getHeight(); y += 2) {
            g.fillRect(bounds.getX(), bounds.getY() + y, bounds.getWidth(), 1);
        }
    }

    void resized() override {
        auto deck = getLocalBounds().removeFromBottom(180).toFloat();
        float knobSize = deck.getHeight() * 0.6f;
        
        float cx1 = deck.getX() + deck.getWidth() * 0.25f;
        float cy = deck.getCentreY();
        fanSlider->setBounds(juce::Rectangle<int>(cx1 - knobSize/2, cy - knobSize/2, knobSize, knobSize));
        
        float cx2 = deck.getX() + deck.getWidth() * 0.75f;
        breathSlider->setBounds(juce::Rectangle<int>(cx2 - knobSize/2, cy - knobSize/2, knobSize, knobSize));
    }
};

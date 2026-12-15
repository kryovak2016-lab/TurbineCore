#pragma once
#include <JuceHeader.h>
#include "Ui.h"

// Helper struct for drawing biomechanical elements
struct BioDraw {
    static void drawVentKnob(juce::Graphics& g, juce::Rectangle<float> bounds, float value, const juce::Colour& accent, const juce::Colour& glow) {
        auto center = bounds.getCentre();
        float radius = bounds.getWidth() * 0.4f;
        
        // 1. Outer Ring (Mechanical Housing)
        g.setColour(accent.withAlpha(0.3f));
        g.fillEllipse(bounds.reduced(radius * 0.1f));
        
        // 2. Inner Dark Core
        g.setColour(juce::Colours::black);
        g.fillEllipse(bounds.reduced(radius * 0.6f));
        
        // 3. Ribbed Structure (The "Bone" Look)
        int ribs = 12;
        for(int i=0; i<ribs; ++i) {
            float angle = juce::MathConstants<float>::pi * 2 * i / ribs;
            float x1 = center.x + std::cos(angle) * radius * 0.7f;
            float y1 = center.y + std::sin(angle) * radius * 0.7f;
            float x2 = center.x + std::cos(angle) * radius * 0.95f;
            float y2 = center.y + std::sin(angle) * radius * 0.95f;
            
            g.setColour(accent.withAlpha(0.5f));
            g.drawLine(x1, y1, x2, y2, 1.5f);
        }
        
        // 4. Value Indicator Arc (Glowing Energy Flow)
        float startAngle = -juce::MathConstants<float>::halfPi;
        float endAngle = startAngle + (value * juce::MathConstants<float>::twoPi * 0.75f); // 270 degree range
        
        juce::Path arc;
        arc.addArc(center.x - radius, center.y - radius, radius*2, radius*2, startAngle, endAngle);
        
        // Glow Layer
        g.setColour(glow.withAlpha(0.6f));
        g.strokePath(arc, juce::PathStrokeType(8.0f, juce::PathStrokeType::curved));
        
        // Sharp Layer
        g.setColour(glow);
        g.strokePath(arc, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved));
        
        // Center Dot
        g.setColour(glow);
        g.fillEllipse(juce::Rectangle<float>(center.x-3, center.y-3, 6, 6));
    }

    static void drawScanlines(juce::Graphics& g, juce::Rectangle<int> bounds) {
        g.setColour(juce::Colours::white.withAlpha(0.03f));
        for(int y=bounds.getY(); y<bounds.getBottom(); y+=2) {
            g.fillRect(bounds.getX(), y, bounds.getWidth(), 1);
        }
    }
    
    static void drawHexGrid(juce::Graphics& g, juce::Rectangle<int> bounds, const juce::Colour& color) {
        g.setColour(color.withAlpha(0.1f));
        float hexSize = 20.0f;
        for(float y=bounds.getY(); y<bounds.getBottom(); y+=hexSize*1.5f) {
            for(float x=bounds.getX(); x<bounds.getRight(); x+=hexSize*sqrt(3)) {
                float offset = ((int)(y/hexSize)%2==0) ? 0 : hexSize*sqrt(3)/2;
                g.drawPolygon({x+offset, y, x+offset+hexSize, y-hexSize/2, x+offset+hexSize*2, y, x+offset+hexSize*2, y+hexSize, x+offset+hexSize, y+hexSize*1.5f, x+offset, y+hexSize}, 1.0f);
            }
        }
    }
};

struct TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
    TurbineProcessor& proc;
    Skin skin;
    float knobValue = 0.5f;
    float breathValue = 0.5f;
    
    // Components for interaction
    std::unique_ptr<juce::Slider> fanSpeedSlider;
    std::unique_ptr<juce::Slider> breathSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fanAtt, breathAtt;

    TurbineEditor(TurbineProcessor& p) : AudioProcessorEditor(&p), proc(p) {
        setSize(900, 600); // Wider canvas for the art
        setResizable(true, true);
        updateSkin();
        
        // Initialize Sliders (Hidden behind custom paint)
        fanSpeedSlider = std::make_unique<juce::Slider>();
        fanSpeedSlider->setRange(0.0, 1.0, 0.01);
        addAndMakeVisible(*fanSpeedSlider);
        fanAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, P::fanSpeed, *fanSpeedSlider);
        
        breathSlider = std::make_unique<juce::Slider>();
        breathSlider->setRange(0.0, 1.0, 0.01);
        addAndMakeVisible(*breathSlider);
        breathAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, P::breath, *breathSlider);
        
        startTimerHz(30);
    }

    void updateSkin() {
        skin = makeSkin((int)proc.apvts.getRawParameterValue(P::skin)->load());
    }

    void timerCallback() override {
        knobValue = fanSpeedSlider->getValue();
        breathValue = breathSlider->getValue();
        updateSkin();
        repaint();
    }

    void paint(juce::Graphics& g) override {
        // 1. Deep Void Background with Radial Gradient
        auto bgRect = getLocalBounds().toFloat();
        g.setFillType(juce::FillType(bgRect, juce::GradientColors{{0.0f, skin.bg.darker(0.5f)}, {1.0f, skin.bg}}));
        g.fillRect(bgRect);
        
        // 2. Hex Grid Overlay (Technical Blueprint Feel)
        BioDraw::drawHexGrid(g, getLocalBounds(), skin.line);
        
        // 3. Main Title Block (Top Left)
        auto titleArea = getLocalBounds().removeFromTop(80).removeFromLeft(300);
        g.setColour(skin.accent);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 40.f, juce::Font::bold)));
        g.drawText("TURBINES", titleArea.removeFromTop(40), juce::Justification::left);
        
        g.setColour(skin.text.withAlpha(0.7f));
        g.setFont(juce::Font(juce::FontOptions("Consolas", 14.f, juce::Font::plain)));
        g.drawText("BIOMECHANICAL AIRFLOW ENGINE", titleArea, juce::Justification::topLeft);
        
        // 4. Central Tornado Visualization (The Heart)
        auto centerArea = getLocalBounds().reduced(100).removeFromMiddle(300);
        if(centerArea.getWidth() > 0 && centerArea.getHeight() > 0) {
            drawTornadoCore(g, centerArea.toFloat(), knobValue);
        }
        
        // 5. Control Panel (Bottom Strip)
        auto panelArea = getLocalBounds().removeFromBottom(150);
        g.setColour(skin.panel.darker(0.2f));
        g.fillRect(panelArea);
        g.setColour(skin.line);
        g.drawRect(panelArea, 1.0f);
        
        // Draw Knobs in Panel
        int knobCount = 2;
        int knobWidth = panelArea.getWidth() / (knobCount + 1);
        for(int i=0; i<knobCount; ++i) {
            auto knobRect = panelArea.reduced(knobWidth/2).removeFromLeft(knobWidth).reduced(20).toFloat();
            float val = (i==0) ? knobValue : breathValue;
            const char* label = (i==0) ? "FAN SPEED" : "BREATH PRESS";
            
            BioDraw::drawVentKnob(g, knobRect, val, skin.accent, skin.glow);
            
            g.setColour(skin.lcd);
            g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::bold)));
            g.drawText(label, knobRect.removeFromBottom(20), juce::Justification::centred);
        }
        
        // 6. Scanlines Overlay (CRT Effect)
        BioDraw::drawScanlines(g, getLocalBounds());
        
        // 7. Status LED (Top Right)
        auto ledRect = getLocalBounds().removeFromRight(40).removeFromTop(40).reduced(10);
        bool isActive = knobValue > 0.1f;
        g.setColour(isActive ? skin.glow : skin.line.withAlpha(0.3f));
        g.fillEllipse(ledRect);
        if(isActive) {
            g.setColour(skin.glow.withAlpha(0.5f));
            g.fillEllipse(ledRect.expanded(5)); // Glow halo
        }
    }
    
    void drawTornadoCore(juce::Graphics& g, juce::Rectangle<float> area, float speed) {
        auto center = area.getCentre();
        float maxRadius = area.getWidth() / 2.0f;
        
        // Dynamic Rotation based on speed
        float rotationOffset = (float)juce::Time::getMillisecondCounterHiRes() * 0.001f * speed * 5.0f;
        
        // Draw multiple swirling layers
        for(int layer=0; layer<5; ++layer) {
            float layerRadius = maxRadius * (0.3f + layer * 0.15f);
            float alpha = 0.1f + (layer * 0.1f);
            float lineWidth = 2.0f + (layer * 0.5f);
            
            juce::Path spiral;
            float points = 60;
            for(int i=0; i<=points; ++i) {
                float t = (float)i / points;
                float angle = t * juce::MathConstants<float>::twoPi * 3.0f + rotationOffset + (layer * 0.5f);
                float r = layerRadius * (1.0f - t * 0.5f); // Taper inward
                
                float x = center.x + std::cos(angle) * r;
                float y = center.y + std::sin(angle) * r;
                
                if(i==0) spiral.startNewSubPath(x, y);
                else spiral.lineTo(x, y);
            }
            
            g.setColour(skin.accent.withAlpha(alpha));
            g.strokePath(spiral, juce::PathStrokeType(lineWidth, juce::PathStrokeType::curved));
        }
        
        // Core Glow
        g.setColour(skin.glow.withAlpha(0.8f));
        g.fillEllipse(juce::Rectangle<float>(center.x-10, center.y-10, 20, 20));
    }

    void resized() override {
        // Position invisible sliders over the visual knobs for interaction
        auto panelArea = getLocalBounds().removeFromBottom(150);
        int knobWidth = panelArea.getWidth() / 3;
        
        fanSpeedSlider->setBounds(panelArea.reduced(knobWidth/2).removeFromLeft(knobWidth).reduced(20));
        breathSlider->setBounds(panelArea.reduced(knobWidth/2).removeFromLeft(knobWidth).reduced(20));
    }
};

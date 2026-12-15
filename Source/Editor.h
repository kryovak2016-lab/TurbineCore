#pragma once
#include <JuceHeader.h>
#include "Ui.h"

struct SeqButton : public juce::Component {
    TurbineProcessor& proc;
    int stepIndex;
    Skin* skin;
    SeqButton(TurbineProcessor& p, int idx, Skin* s) : proc(p), stepIndex(idx), skin(s) {}
    void paint(juce::Graphics& g) override {
        const char* ids[] = {P::seq1,P::seq2,P::seq3,P::seq4,P::seq5,P::seq6,P::seq7,P::seq8};
        bool isActive = proc.apvts.getRawParameterValue(ids[stepIndex])->load() > 0.5f;
        auto rect = getLocalBounds().toFloat().reduced(2);
        g.setColour(isActive ? skin->accent : skin->panel.darker(0.2f));
        g.fillRoundedRectangle(rect, 6.0f);
        g.setColour(isActive ? skin->glow : skin->line);
        g.drawRoundedRectangle(rect, 6.0f, 1.5f);
    }
    void mouseDown(const juce::MouseEvent&) override {
        const char* ids[] = {P::seq1,P::seq2,P::seq3,P::seq4,P::seq5,P::seq6,P::seq7,P::seq8};
        float val = proc.apvts.getRawParameterValue(ids[stepIndex])->load();
        proc.apvts.getParameter(ids[stepIndex])->setValueNotifyingHost(val > 0.5f ? 0.0f : 1.0f);
    }
};

struct TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
    TurbineProcessor& proc;
    Skin skin;
    float knobValue = 0.5f;
    std::unique_ptr<SeqButton> seqBtns[8];
    std::unique_ptr<juce::Slider> modPitchSlider, modFilterSlider, bloomSlider, dopplerSlider, noiseSlider, metalSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modPitchAtt, modFilterAtt, bloomAtt, dopplerAtt, noiseAtt, metalAtt;

    TurbineEditor(TurbineProcessor& p) : AudioProcessorEditor(&p), proc(p) {
        setSize(800, 550); // Reduced size for better Reason compatibility
        setResizable(false, false);
        updateSkin();
        knobValue = proc.apvts.getRawParameterValue(P::fanSpeed)->load();

        for(int i=0; i<8; ++i) {
            seqBtns[i] = std::make_unique<SeqButton>(proc, i, &skin);
            addAndMakeVisible(seqBtns[i].get());
        }

        auto addKnob = [&](const char* id, std::unique_ptr<juce::Slider>& s, std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& a) {
            s = std::make_unique<juce::Slider>();
            s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            s->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
            addAndMakeVisible(s.get());
            a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, *s);
        };

        addKnob(P::modPitch, modPitchSlider, modPitchAtt);
        addKnob(P::modFilter, modFilterSlider, modFilterAtt);
        addKnob(P::fxBloom, bloomSlider, bloomAtt);
        addKnob(P::fxDoppler, dopplerSlider, dopplerAtt);
        addKnob(P::fxNoise, noiseSlider, noiseAtt);
        addKnob(P::fxMetal, metalSlider, metalAtt);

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
        auto panel = getLocalBounds().reduced(20).toFloat();
        
        // Safety check: ensure panel is valid before drawing
        if (panel.getWidth() <= 0 || panel.getHeight() <= 0) return;

        g.setColour(skin.panel);
        g.fillRoundedRectangle(panel, 15.0f);
        g.setColour(skin.line);
        g.drawRoundedRectangle(panel, 15.0f, 2.0f);

        g.setColour(skin.accent);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 28.f, juce::Font::bold))); // Slightly smaller font
        g.drawText("Turnbine by DR.KRYOVAK", panel.removeFromTop(60), juce::Justification::centred);

        auto logoArea = panel.removeFromLeft(150).reduced(20); // Smaller logo area
        if (logoArea.getWidth() > 0 && logoArea.getHeight() > 0) {
            drawTornadoLogo(g, logoArea);
        }

        auto knobArea = panel.removeFromTop(panel.getHeight() * 0.35f).reduced(30);
        if (knobArea.getWidth() > 0 && knobArea.getHeight() > 0) {
            drawFlatKnob(g, knobArea, knobValue, "FAN SPEED");
        }

        g.setColour(skin.lcd);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::bold)));
        g.drawText("AIRFLOW SEQUENCER", panel.removeFromTop(25), juce::Justification::centred);
        g.drawText("POST-FX CHAIN", panel.removeFromTop(25), juce::Justification::centred);

        g.setColour(skin.text.withAlpha(0.5f));
        g.setFont(juce::Font(juce::FontOptions("Consolas", 10.f, juce::Font::plain)));
        g.drawText("COPYRIGHT December 2026", getLocalBounds().removeFromBottom(25), juce::Justification::centred);

        paintNV(g, getLocalBounds(), skin, 0);
    }

    void drawTornadoLogo(juce::Graphics& g, juce::Rectangle<float> area) {
        auto center = area.getCentre();
        float radius = juce::jmin(area.getWidth(), area.getHeight()) / 2.0f;
        if (radius <= 0) return; // Safety check

        juce::Path tornado;
        tornado.startNewSubPath(center.x, center.y + radius * 0.8f);
        tornado.cubicTo(center.x + radius * 1.2f, center.y + radius * 0.2f,
                        center.x + radius * 0.8f, center.y - radius * 0.8f,
                        center.x, center.y - radius * 0.5f);
        tornado.cubicTo(center.x - radius * 0.8f, center.y - radius * 0.2f,
                        center.x - radius * 0.4f, center.y + radius * 0.6f,
                        center.x, center.y + radius * 0.2f);
        g.setColour(skin.accent);
        g.strokePath(tornado, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(skin.glow);
        g.strokePath(tornado, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawFlatKnob(juce::Graphics& g, juce::Rectangle<float> area, float value, const juce::String& label) {
        auto center = area.getCentre();
        float radius = juce::jmin(area.getWidth(), area.getHeight()) / 2.0f;
        if (radius <= 0) return; // Safety check

        g.setColour(skin.knobCap);
        g.fillEllipse(area.reduced(radius * 0.4f));
        g.setColour(skin.knobEdge);
        g.drawEllipse(area.reduced(radius * 0.4f), 2.0f);
        float angleRange = 270.0f * value;
        juce::Path arcPath1;
        arcPath1.addArc(center.x - radius * 1.8f, center.y - radius * 1.8f, radius * 3.6f, radius * 3.6f,
                        juce::degreesToRadians(-135.0f), juce::degreesToRadians(-135.0f + angleRange));
        g.setColour(skin.accent);
        g.strokePath(arcPath1, juce::PathStrokeType(5.0f));
        float rad = juce::degreesToRadians(-135.0f + angleRange);
        float x1 = center.x + (radius * 0.2f) * std::cos(rad);
        float y1 = center.y + (radius * 0.2f) * std::sin(rad);
        float x2 = center.x + (radius * 0.85f) * std::cos(rad);
        float y2 = center.y + (radius * 0.85f) * std::sin(rad);
        g.setColour(skin.glow);
        g.drawLine(x1, y1, x2, y2, 3.0f);
        g.setColour(skin.lcd);
        g.setFont(juce::Font(juce::FontOptions("Consolas", 14.f, juce::Font::bold)));
        g.drawText(label, area.removeFromBottom(30), juce::Justification::centred);
    }

    void resized() override {
        auto panel = getLocalBounds().reduced(20);
        int seqY = panel.getY() + (int)(panel.getHeight() * 0.55f);
        int btnW = 50; // Smaller buttons
        int btnH = 35;
        int spacing = 8;
        int totalW = (btnW * 8) + (spacing * 7);
        int startX = (getWidth() - totalW) / 2;
        for(int i=0; i<8; ++i) {
            seqBtns[i]->setBounds(startX + i * (btnW + spacing), seqY, btnW, btnH);
        }

        int fxY = seqY + 60;
        int knobSize = 70;
        int knobSpacing = 15;
        int startXKnobs = (getWidth() - (6 * knobSize + 5 * knobSpacing)) / 2;
        
        modPitchSlider->setBounds(startXKnobs, fxY, knobSize, knobSize);
        modFilterSlider->setBounds(startXKnobs + knobSize + knobSpacing, fxY, knobSize, knobSize);
        bloomSlider->setBounds(startXKnobs + 2*(knobSize + knobSpacing), fxY, knobSize, knobSize);
        dopplerSlider->setBounds(startXKnobs + 3*(knobSize + knobSpacing), fxY, knobSize, knobSize);
        noiseSlider->setBounds(startXKnobs + 4*(knobSize + knobSpacing), fxY, knobSize, knobSize);
        metalSlider->setBounds(startXKnobs + 5*(knobSize + knobSpacing), fxY, knobSize, knobSize);
    }

    void mouseDrag(const juce::MouseEvent& e) override {
        float sensitivity = 0.005f;
        float delta = -e.getDistanceFromDragStartY() * sensitivity;
        auto* param = proc.apvts.getParameter(P::fanSpeed);
        float current = param->getValue();
        param->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, current + delta));
    }
};

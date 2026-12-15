#pragma once
#include <JuceHeader.h>
#include "Ui.h"

struct TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
    TurbineProcessor& proc;
    Skin skin;
    TurbineLnF lnf;
    juce::Label title;
    juce::Slider fanSlider, breathSlider, masterSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fanAtt, breathAtt, masterAtt;

    TurbineEditor(TurbineProcessor& p) : AudioProcessorEditor(&p), proc(p) {
        setSize(800, 400);
        setResizable(false, false);
        skin = makeSkin((int)proc.apvts.getRawParameterValue(P::skin)->load());
        lnf.skin = &skin;
        setLookAndFeel(&lnf);

        title.setText("T U R B I N E", juce::dontSendNotification);
        title.setFont(juce::Font(juce::FontOptions("Consolas", 32.f, juce::Font::bold)));
        title.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(title);

        // Fan Speed Knob
        fanSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        fanSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
        addAndMakeVisible(fanSlider);
        fanAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, P::fanSpeed, fanSlider);

        // Breath Knob
        breathSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        breathSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
        addAndMakeVisible(breathSlider);
        breathAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, P::breath, breathSlider);

        // Master Knob
        masterSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        masterSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
        addAndMakeVisible(masterSlider);
        masterAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, P::master, masterSlider);

        startTimerHz(10);
    }

    ~TurbineEditor() override { setLookAndFeel(nullptr); }
    void timerCallback() override { repaint(); }

    void paint(juce::Graphics& g) override {
        g.fillAll(skin.bg);
        g.setColour(skin.accent);
        g.drawText("FAN SPEED", 150, 100, 100, 20, juce::Justification::centred);
        g.drawText("BREATH", 350, 100, 100, 20, juce::Justification::centred);
        g.drawText("MASTER", 550, 100, 100, 20, juce::Justification::centred);
        title.setColour(juce::Label::textColourId, skin.accent);
    }

    void resized() override {
        title.setBounds(0, 10, getWidth(), 40);
        fanSlider.setBounds(150, 120, 100, 100);
        breathSlider.setBounds(350, 120, 100, 100);
        masterSlider.setBounds(550, 120, 100, 100);
    }
};

#pragma once
#include <JuceHeader.h>
#include "Processor.h"

struct ThermalLookAndFeel : public juce::LookAndFeel_V4 {
    ThermalLookAndFeel() {
        setColour(juce::Slider::backgroundColourId, juce::Colour(0xff0d121a));
        setColour(juce::Slider::thumbColourId, juce::Colour(0xffe87a18));
        setColour(juce::Slider::trackColourId, juce::Colour(0xffe87a18));
        
        setColour(juce::TextButton::buttonColourId, juce::Colour(0xff0d121a));
        setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffe87a18));
        setColour(juce::TextButton::textColourOnId, juce::Colour(0xff0a1220));
        setColour(juce::TextButton::textColourOffId, juce::Colour(0xffd0d5c0));

        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0d121a));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xffd0d5c0));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff1e3050));
        setColour(juce::ComboBox::arrowColourId, juce::Colour(0xffe87a18));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                          const float rotaryStartAngle, const float rotaryEndAngle, juce::Slider&) override {
        auto outline = juce::Colour(0xff1e3050);
        auto fill = juce::Colour(0xffe87a18);
        auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(10);
        auto radius = bounds.getWidth() / 2.0f;
        auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        auto lineW = 6.0f;

        juce::Path bgArc;
        bgArc.addArc(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(), rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(outline);
        g.strokePath(bgArc, juce::PathStrokeType(lineW));

        juce::Path fgArc;
        fgArc.addArc(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(), rotaryStartAngle, toAngle, true);
        g.setColour(fill);
        g.strokePath(fgArc, juce::PathStrokeType(lineW));

        g.setColour(juce::Colour(0xff0d0e0b));
        g.fillEllipse(bounds.reduced(radius * 0.4f));
        g.setColour(outline);
        g.drawEllipse(bounds.reduced(radius * 0.4f), 2.0f);
    }
};

class TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
public:
    TurbineEditor(TurbineProcessor& p)
        : AudioProcessorEditor(&p), processor(p) {
        // WIDER WINDOW for the big fan
        setSize(1000, 600);
        setLookAndFeel(&thermalLnF);

        titleLabel.setText("TURBINE CORE", juce::dontSendNotification);
        titleLabel.setFont(juce::Font(40.0f, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xffe87a18));
        addAndMakeVisible(titleLabel);

        subtitleLabel.setText("NEBULA // THERMAL COCKPIT", juce::dontSendNotification);
        subtitleLabel.setFont(juce::Font(14.0f));
        subtitleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff7a8068));
        addAndMakeVisible(subtitleLabel);

        auto setupKnob = [&](juce::Slider& s, const char* paramId) {
            s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
            s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 100, 20);
            s.setRange(0.0, 1.0);
            s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffd0d5c0));
            addAndMakeVisible(s);
            attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.apvts, paramId, s));
        };

        setupKnob(fanSlider, "fanSpeed");
        setupKnob(breathSlider, "breath");
        setupKnob(masterSlider, "master");

        auto setupBox = [&](juce::ComboBox& box, const juce::StringArray& items, const char* paramId) {
            for (int i = 0; i < items.size(); ++i) box.addItem(items[i], i + 1);
            box.setSelectedId(1, juce::dontSendNotification);
            addAndMakeVisible(box);
            boxAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts, paramId, box));
        };

        setupBox(sourceBox, TurbineProcessor::srcNames, "src");
        setupBox(fanModeBox, TurbineProcessor::fanModes, "fanMode");

        btnNight.setButtonText("NIGHT OPS");
        btnThermal.setButtonText("THERMAL");
        btnWhite.setButtonText("NEBULA");
        btnWhite.setToggleState(true, juce::dontSendNotification);
        addAndMakeVisible(btnNight);
        addAndMakeVisible(btnThermal);
        addAndMakeVisible(btnWhite);

        btnNight.onClick = [this]() { setSkin(0); };
        btnThermal.onClick = [this]() { setSkin(1); };
        btnWhite.onClick = [this]() { setSkin(2); };

        startTimerHz(30);
    }

    ~TurbineEditor() override {
        setLookAndFeel(nullptr);
    }

    void timerCallback() override {
        fanPhase += 0.03f + (float)fanSlider.getValue() * 0.12f;
        repaint();
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff0a1220)); 

        // LEFT CONTROL PANEL
        auto panelBounds = juce::Rectangle<float>(50.0f, 110.0f, 460.0f, 330.0f);
        g.setColour(juce::Colour(0xff0d121a)); 
        g.fillRoundedRectangle(panelBounds, 15.0f);
        g.setColour(juce::Colour(0xff1e3050)); 
        g.drawRoundedRectangle(panelBounds, 15.0f, 2.0f);

        drawFan(g); 
    }

    void drawFan(juce::Graphics& g) {
        // MASSIVE FAN on the right side
        const float cx = 750.0f, cy = 320.0f, R = 140.0f; 
        auto ring = juce::Rectangle<float>(cx - R, cy - R, R * 2.0f, R * 2.0f);

        // Housing
        g.setColour(juce::Colour(0xff1e3050));
        g.drawEllipse(ring, 4.0f);
        g.setColour(juce::Colour(0xff0d121a));
        g.fillEllipse(ring.reduced(8.0f));

        // Blades (Thermal Orange)
        g.setColour(juce::Colour(0xffe87a18));
        for (int i = 0; i < 8; ++i) {
            float a = fanPhase + (juce::MathConstants<float>::twoPi * (float)i / 8.0f);
            g.drawLine(cx, cy,
                       cx + std::cos(a) * (R - 15.0f),
                       cy + std::sin(a) * (R - 15.0f), 5.0f);
        }

        // Hub Glow (Scaled up for the big fan)
        g.setColour(juce::Colour(0xffe87a18).withAlpha(0.25f));
        g.fillEllipse(juce::Rectangle<float>(cx - 45.0f, cy - 45.0f, 90.0f, 90.0f));
        g.setColour(juce::Colour(0xffe87a18));
        g.fillEllipse(juce::Rectangle<float>(cx - 20.0f, cy - 20.0f, 40.0f, 40.0f));
        g.setColour(juce::Colour(0xffffffff));
        g.fillEllipse(juce::Rectangle<float>(cx - 8.0f, cy - 8.0f, 16.0f, 16.0f));

        // Fan Label
        g.setColour(juce::Colour(0xffe87a18));
        g.setFont(juce::Font(12.0f, juce::Font::bold));
        g.drawText("TURBINE CORE", juce::Rectangle<float>(cx - 60.0f, cy + 150.0f, 120.0f, 16.0f), juce::Justification::centred);
    }

    void resized() override {
        titleLabel.setBounds(50, 30, 500, 50);
        subtitleLabel.setBounds(50, 75, 500, 20);

        // Knobs in a row on the left panel
        fanSlider.setBounds(80, 130, 120, 150);
        breathSlider.setBounds(220, 130, 120, 150);
        masterSlider.setBounds(360, 130, 120, 150);

        // Dropdowns below knobs
        sourceBox.setBounds(80, 300, 180, 40);
        fanModeBox.setBounds(280, 300, 180, 40);

        // Skin Buttons at the bottom left
        btnNight.setBounds(80, 380, 120, 40);
        btnThermal.setBounds(210, 380, 120, 40);
        btnWhite.setBounds(340, 380, 120, 40);
    }

private:
    void setSkin(int index) {
        btnNight.setToggleState(index == 0, juce::dontSendNotification);
        btnThermal.setToggleState(index == 1, juce::dontSendNotification);
        btnWhite.setToggleState(index == 2, juce::dontSendNotification);
    }

    TurbineProcessor& processor;
    ThermalLookAndFeel thermalLnF;
    float fanPhase = 0.0f;

    juce::Label titleLabel, subtitleLabel;
    juce::Slider fanSlider, breathSlider, masterSlider;
    juce::ComboBox sourceBox, fanModeBox;
    juce::TextButton btnNight, btnThermal, btnWhite;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> boxAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineEditor)
};

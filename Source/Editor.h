#pragma once
#include <JuceHeader.h>
#include "Processor.h"

struct ThermalLookAndFeel : public juce::LookAndFeel_V4 {
    ThermalLookAndFeel() {
        // Dark, industrial knob backgrounds
        setColour(juce::Slider::backgroundColourId, juce::Colour(0xff0d121a));
        setColour(juce::Slider::thumbColourId, juce::Colour(0xffe87a18)); // Thermal Orange
        setColour(juce::Slider::trackColourId, juce::Colour(0xffe87a18));
        
        // Dark buttons
        setColour(juce::TextButton::buttonColourId, juce::Colour(0xff0d121a));
        setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffe87a18));
        setColour(juce::TextButton::textColourOnId, juce::Colour(0xff0a1220));
        setColour(juce::TextButton::textColourOffId, juce::Colour(0xffd0d5c0));

        // Dark dropdowns
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0d121a));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xffd0d5c0));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff1e3050));
        setColour(juce::ComboBox::arrowColourId, juce::Colour(0xffe87a18));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                          const float rotaryStartAngle, const float rotaryEndAngle, juce::Slider&) override {
        auto outline = juce::Colour(0xff1e3050); // Dark blue/grey track
        auto fill = juce::Colour(0xffe87a18);    // Thermal Orange active track
        auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(10);
        auto radius = bounds.getWidth() / 2.0f;
        auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        auto lineW = 6.0f;

        // Background arc
        juce::Path bgArc;
        bgArc.addArc(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(), rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(outline);
        g.strokePath(bgArc, juce::PathStrokeType(lineW));

        // Active arc
        juce::Path fgArc;
        fgArc.addArc(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(), rotaryStartAngle, toAngle, true);
        g.setColour(fill);
        g.strokePath(fgArc, juce::PathStrokeType(lineW));

        // Knob body (dark metal)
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
        setSize(900, 550);
        setLookAndFeel(&thermalLnF); // Switched to Thermal LookAndFeel

        titleLabel.setText("TURBINE CORE", juce::dontSendNotification);
        titleLabel.setFont(juce::Font(40.0f, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xffe87a18)); // Thermal Orange Title
        addAndMakeVisible(titleLabel);

        subtitleLabel.setText("NEBULA // THERMAL COCKPIT", juce::dontSendNotification);
        subtitleLabel.setFont(juce::Font(14.0f));
        subtitleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff7a8068)); // Dim amber subtitle
        addAndMakeVisible(subtitleLabel);

        // KNOBS
        auto setupKnob = [&](juce::Slider& s, const char* paramId) {
            s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
            s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 100, 20);
            s.setRange(0.0, 1.0);
            s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffd0d5c0)); // Readable text
            addAndMakeVisible(s);
            attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.apvts, paramId, s));
        };

        setupKnob(fanSlider, "fanSpeed");
        setupKnob(breathSlider, "breath");
        setupKnob(masterSlider, "master");

        // DROPDOWNS
        auto setupBox = [&](juce::ComboBox& box, const juce::StringArray& items, const char* paramId) {
            for (int i = 0; i < items.size(); ++i) box.addItem(items[i], i + 1);
            box.setSelectedId(1, juce::dontSendNotification);
            addAndMakeVisible(box);
            boxAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts, paramId, box));
        };

        setupBox(sourceBox, TurbineProcessor::srcNames, "src");
        setupBox(fanModeBox, TurbineProcessor::fanModes, "fanMode");

        // SKIN BUTTONS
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
        // 1. Deep space background
        g.fillAll(juce::Colour(0xff0a1220)); 

        // 2. Recessed control panel
        auto panelBounds = juce::Rectangle<float>(80.0f, 130.0f, 740.0f, 240.0f);
        g.setColour(juce::Colour(0xff0d121a)); 
        g.fillRoundedRectangle(panelBounds, 15.0f);
        
        // 3. Panel edge highlight
        g.setColour(juce::Colour(0xff1e3050)); 
        g.drawRoundedRectangle(panelBounds, 15.0f, 2.0f);

        // 4. Draw the fan
        drawFan(g); 
    }

    void drawFan(juce::Graphics& g) {
        const float cx = 765.0f, cy = 465.0f, R = 62.0f;
        auto ring = juce::Rectangle<float>(cx - R, cy - R, R * 2.0f, R * 2.0f);

        // Housing
        g.setColour(juce::Colour(0xff1e3050));
        g.drawEllipse(ring, 3.0f);
        g.setColour(juce::Colour(0xff0d121a));
        g.fillEllipse(ring.reduced(6.0f));

       // Thermal fan: yellow at the hub, cyan at the tips.
        juce::ColourGradient heat(
            juce::Colour(0xffffdf7e), cx, cy,
            juce::Colour(0xff5ee4ff), cx + R - 10.0f, cy,
            true
        );
        heat.addColour(0.28, juce::Colour(0xffff537e));
        heat.addColour(0.65, juce::Colour(0xff9b6aff));
        g.setGradientFill(heat);
        for (int i = 0; i < 8; ++i) {
            float a = fanPhase + (juce::MathConstants<float>::twoPi * (float)i / 8.0f);
            g.drawLine(cx, cy,
                       cx + std::cos(a) * (R - 10.0f),
                       cy + std::sin(a) * (R - 10.0f), 3.0f);
        }

        // Hub Glow
        g.setColour(juce::Colour(0xffe87a18).withAlpha(0.25f));
        g.fillEllipse(juce::Rectangle<float>(cx - 22.0f, cy - 22.0f, 44.0f, 44.0f));
        g.setColour(juce::Colour(0xffe87a18));
        g.fillEllipse(juce::Rectangle<float>(cx - 10.0f, cy - 10.0f, 20.0f, 20.0f));
        g.setColour(juce::Colour(0xffffffff));
        g.fillEllipse(juce::Rectangle<float>(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f));

        // Fan Label
        g.setColour(juce::Colour(0xffe87a18));
        g.setFont(juce::Font(10.0f, juce::Font::bold));
        g.drawText("TURBINE CORE", juce::Rectangle<float>(cx - 60.0f, cy + R + 4.0f, 120.0f, 16.0f), juce::Justification::centred);
    }

    void resized() override {
        titleLabel.setBounds(50, 40, 400, 50);
        subtitleLabel.setBounds(50, 85, 400, 20);

        fanSlider.setBounds(100, 150, 150, 200);
        breathSlider.setBounds(375, 150, 150, 200);
        masterSlider.setBounds(650, 150, 150, 200);

        sourceBox.setBounds(100, 380, 200, 40);
        fanModeBox.setBounds(350, 380, 200, 40);

        btnNight.setBounds(100, 460, 120, 40);
        btnThermal.setBounds(240, 460, 120, 40);
        btnWhite.setBounds(380, 460, 120, 40);
    }

private:
    void setSkin(int index) {
        btnNight.setToggleState(index == 0, juce::dontSendNotification);
        btnThermal.setToggleState(index == 1, juce::dontSendNotification);
        btnWhite.setToggleState(index == 2, juce::dontSendNotification);
    }

    TurbineProcessor& processor;
    ThermalLookAndFeel thermalLnF; // Updated name
    float fanPhase = 0.0f;

    juce::Label titleLabel, subtitleLabel;
    juce::Slider fanSlider, breathSlider, masterSlider;
    juce::ComboBox sourceBox, fanModeBox;
    juce::TextButton btnNight, btnThermal, btnWhite;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> boxAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineEditor)
};

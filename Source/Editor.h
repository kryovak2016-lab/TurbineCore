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
        auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(8);
        auto radius = bounds.getWidth() / 2.0f;
        auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        auto lineW = 5.0f;
        juce::Path bgArc;
        bgArc.addArc(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(), rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(outline); g.strokePath(bgArc, juce::PathStrokeType(lineW));
        juce::Path fgArc;
        fgArc.addArc(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(), rotaryStartAngle, toAngle, true);
        g.setColour(fill); g.strokePath(fgArc, juce::PathStrokeType(lineW));
        g.setColour(juce::Colour(0xff0d0e0b));
        g.fillEllipse(bounds.reduced(radius * 0.35f));
        g.setColour(outline);
        g.drawEllipse(bounds.reduced(radius * 0.35f), 2.0f);
    }
};

class TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
public:
    TurbineEditor(TurbineProcessor& p)
        : AudioProcessorEditor(&p), processor(p) {
        setSize(1100, 700);
        setLookAndFeel(&thermalLnF);

        titleLabel.setText("TURBINE CORE", juce::dontSendNotification);
        titleLabel.setFont(juce::Font(36.0f, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xffe87a18));
        addAndMakeVisible(titleLabel);

        subtitleLabel.setText("NEBULA // THERMAL COCKPIT", juce::dontSendNotification);
        subtitleLabel.setFont(juce::Font(13.0f));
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
        addAndMakeVisible(btnNight); addAndMakeVisible(btnThermal); addAndMakeVisible(btnWhite);
        btnNight.onClick = [this]() { setSkin(0); };
        btnThermal.onClick = [this]() { setSkin(1); };
        btnWhite.onClick = [this]() { setSkin(2); };

        startTimerHz(30);
    }
    ~TurbineEditor() override { setLookAndFeel(nullptr); }

    void timerCallback() override {
        fanPhase += 0.02f + (float)fanSlider.getValue() * 0.10f;
        repaint();
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff0a1220));

        // decorative small fans, top center
        for (int i = 0; i < 3; ++i) {
            float fx = 520.0f + i * 70.0f, fy = 50.0f, fr = 16.0f;
            g.setColour(juce::Colour(0xff1e3050));
            g.drawEllipse(fx - fr, fy - fr, fr * 2, fr * 2, 2.0f);
            g.setColour(juce::Colour(0xffe87a18));
            for (int j = 0; j < 4; ++j) {
                float a = fanPhase * 2.0f + (juce::MathConstants<float>::twoPi * (float)j / 4.0f);
                g.drawLine(fx, fy, fx + std::cos(a) * (fr - 4.0f), fy + std::sin(a) * (fr - 4.0f), 2.0f);
            }
        }

        // bottom control panel
        auto panel = juce::Rectangle<float>(60.0f, 535.0f, 980.0f, 130.0f);
        g.setColour(juce::Colour(0xff0d121a));
        g.fillRoundedRectangle(panel, 14.0f);
        g.setColour(juce::Colour(0xff1e3050));
        g.drawRoundedRectangle(panel, 14.0f, 2.0f);

        drawHazard(g);
        drawFan(g);
    }

    void drawHazard(juce::Graphics& g) {
        const float cx = 550.0f, cy = 300.0f, R = 190.0f;
        int n = 28;
        for (int i = 0; i < n; ++i) {
            float a = (juce::MathConstants<float>::twoPi * (float)i / (float)n);
            float x1 = cx + std::cos(a) * (R - 8.0f), y1 = cy + std::sin(a) * (R - 8.0f);
            float x2 = cx + std::cos(a) * (R + 8.0f), y2 = cy + std::sin(a) * (R + 8.0f);
            g.setColour(i % 2 == 0 ? juce::Colour(0xffe87a18) : juce::Colour(0xff0d0e0b));
            g.drawLine(x1, y1, x2, y2, 9.0f);
        }
    }

    void drawFan(juce::Graphics& g) {
        const float cx = 550.0f, cy = 300.0f, R = 175.0f;
        auto ring = juce::Rectangle<float>(cx - R, cy - R, R * 2.0f, R * 2.0f);
        g.setColour(juce::Colour(0xff1e3050));
        g.drawEllipse(ring, 6.0f);
        g.setColour(juce::Colour(0xff0d121a));
        g.fillEllipse(ring.reduced(12.0f));
        g.setColour(juce::Colour(0xff1e3050));
        g.drawEllipse(ring.reduced(22.0f), 3.0f);

        g.setColour(juce::Colour(0xffe87a18));
        for (int i = 0; i < 12; ++i) {
            float a = fanPhase + (juce::MathConstants<float>::twoPi * (float)i / 12.0f);
            g.drawLine(cx, cy, cx + std::cos(a) * (R - 28.0f), cy + std::sin(a) * (R - 28.0f), 6.0f);
        }

        g.setColour(juce::Colour(0xffe87a18).withAlpha(0.30f));
        g.fillEllipse(juce::Rectangle<float>(cx - 55.0f, cy - 55.0f, 110.0f, 110.0f));
        g.setColour(juce::Colour(0xffe87a18));
        g.fillEllipse(juce::Rectangle<float>(cx - 28.0f, cy - 28.0f, 56.0f, 56.0f));
        g.setColour(juce::Colour(0xffffffff));
        g.fillEllipse(juce::Rectangle<float>(cx - 11.0f, cy - 11.0f, 22.0f, 22.0f));

        g.setColour(juce::Colour(0xffe87a18));
        g.setFont(juce::Font(13.0f, juce::Font::bold));
        g.drawText("TURBINE CORE", juce::Rectangle<float>(cx - 80.0f, cy + 195.0f, 160.0f, 18.0f), juce::Justification::centred);
    }

    void resized() override {
        titleLabel.setBounds(50, 25, 450, 45);
        subtitleLabel.setBounds(50, 65, 450, 20);

        fanSlider.setBounds(110, 545, 120, 110);
        breathSlider.setBounds(260, 545, 120, 110);
        masterSlider.setBounds(410, 545, 120, 110);

        sourceBox.setBounds(580, 555, 160, 38);
        fanModeBox.setBounds(760, 555, 160, 38);

        btnNight.setBounds(580, 610, 110, 35);
        btnThermal.setBounds(700, 610, 110, 35);
        btnWhite.setBounds(820, 610, 110, 35);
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

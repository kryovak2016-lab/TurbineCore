#pragma once
#include <JuceHeader.h>
#include "Ui.h"

// Custom LookAndFeel for the White Lab aesthetic
struct WhiteLabLookAndFeel : public juce::LookAndFeel_V4 {
    WhiteLabLookAndFeel() {
        setColour(juce::Slider::backgroundColourId, juce::Colour(0xffe0e0e0));
        setColour(juce::Slider::thumbColourId, juce::Colour(0xffff5722)); // Vibrant Orange
        setColour(juce::TextButton::buttonColourId, juce::Colour(0xfff0f0f0));
        setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffff5722));
        setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffffff));
        setColour(juce::TextButton::textColourOffId, juce::Colour(0xff212121));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                          const float rotaryStartAngle, const float rotaryEndAngle, juce::Slider& slider) override {
        auto outline = juce::Colour(0xffcccccc);
        auto fill = juce::Colour(0xffff5722); // Orange accent
        auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(10);
        auto radius = bounds.getWidth() / 2.0f;
        auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        auto lineW = 5.0f;

        // Draw background arc
        g.setColour(outline);
        g.drawArc(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(), rotaryStartAngle, rotaryEndAngle, lineW);

        // Draw active arc
        g.setColour(fill);
        g.drawArc(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(), rotaryStartAngle, toAngle, lineW);

        // Draw knob body (clean white circle)
        g.setColour(juce::Colour(0xffffffff));
        g.fillEllipse(bounds.reduced(radius * 0.4f));
        g.setColour(outline);
        g.drawEllipse(bounds.reduced(radius * 0.4f), 2.0f);
    }
};

class TurbineEditor : public juce::AudioProcessorEditor {
public:
    TurbineEditor(TurbineProcessor& p)
        : AudioProcessorEditor(&p), processor(p) {
        setSize(800, 500);
        setLookAndFeel(&whiteLabLnF);

        // Title
        titleLabel.setText("TURBINES", juce::dontSendNotification);
        titleLabel.setFont(juce::Font(40.0f, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff212121));
        addAndMakeVisible(titleLabel);

        subtitleLabel.setText("WHITE LAB // AIRFLOW ENGINE", juce::dontSendNotification);
        subtitleLabel.setFont(juce::Font(14.0f));
        subtitleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff757575));
        addAndMakeVisible(subtitleLabel);

        // Sliders
        fanSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        fanSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 100, 20);
        fanSlider.setRange(0.0, 1.0);
        addAndMakeVisible(fanSlider);
        fanAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.apvts, P::fanSpeed, fanSlider);

        breathSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        breathSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 100, 20);
        breathSlider.setRange(0.0, 1.0);
        addAndMakeVisible(breathSlider);
        breathAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.apvts, P::breath, breathSlider);

        // Skin Buttons
        btnNight.setButtonText("NIGHT OPS");
        btnThermal.setButtonText("THERMAL");
        btnWhite.setButtonText("WHITE LAB");
        btnWhite.setToggleState(true, juce::dontSendNotification);
        addAndMakeVisible(btnNight);
        addAndMakeVisible(btnThermal);
        addAndMakeVisible(btnWhite);

        btnNight.onClick = [this]() { setSkin(0); };
        btnThermal.onClick = [this]() { setSkin(1); };
        btnWhite.onClick = [this]() { setSkin(2); };
    }

    ~TurbineEditor() override {
        setLookAndFeel(nullptr);
    }

    void paint(juce::Graphics& g) override {
        // Clean White Background
        g.fillAll(juce::Colour(0xfff4f5f7));
    }

    void resized() override {
        titleLabel.setBounds(40, 30, 400, 50);
        subtitleLabel.setBounds(40, 70, 400, 30);

        fanSlider.setBounds(150, 150, 150, 200);
        breathSlider.setBounds(450, 150, 150, 200);

        btnNight.setBounds(150, 400, 120, 40);
        btnThermal.setBounds(340, 400, 120, 40);
        btnWhite.setBounds(530, 400, 120, 40);
    }

private:
    void setSkin(int index) {
        processor.apvts.getParameter(P::skin)->setValueNotifyingHost(index / 2.0f);
        btnNight.setToggleState(index == 0, juce::dontSendNotification);
        btnThermal.setToggleState(index == 1, juce::dontSendNotification);
        btnWhite.setToggleState(index == 2, juce::dontSendNotification);
    }

    TurbineProcessor& processor;
    WhiteLabLookAndFeel whiteLabLnF;

    juce::Label titleLabel, subtitleLabel;
    juce::Slider fanSlider, breathSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fanAttachment, breathAttachment;

    juce::TextButton btnNight, btnThermal, btnWhite;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineEditor)
};

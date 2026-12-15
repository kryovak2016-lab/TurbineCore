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
        add

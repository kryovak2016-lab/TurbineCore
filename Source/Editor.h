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

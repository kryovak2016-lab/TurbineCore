#pragma once
#include <JuceHeader.h>
#include "Ui.h"

struct TurbineEditor : public juce::AudioProcessorEditor {
    TurbineProcessor& proc;
    juce::Label label;

    TurbineEditor(TurbineProcessor& p) : AudioProcessorEditor(&p), proc(p) {
        setSize(600, 400);
        setResizable(true, true);
        
        label.setText("TURBINES UI LOADED SUCCESSFULLY", juce::dontSendNotification);
        label.setColour(juce::Label::textColourId, juce::Colours::limegreen);
        label.setFont(juce::Font(30.0f, juce::Font::bold));
        label.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(label);
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff111111));
    }

    void resized() override {
        label.setBounds(getLocalBounds());
    }
};

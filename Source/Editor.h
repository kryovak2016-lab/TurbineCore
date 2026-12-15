#pragma once
#include <JuceHeader.h>
#include "Ui.h"

class TurbineProcessor;

struct TurbineEditor : public juce::AudioProcessorEditor {
    TurbineProcessor& proc;
    juce::Label testLabel;

    TurbineEditor(TurbineProcessor& p) 
        : AudioProcessorEditor(&p), proc(p) 
    {
        setSize(800, 600);
        setResizable(true, true);
        
        testLabel.setText("DIAGNOSTIC MODE: UI LOADED SUCCESSFULLY", juce::dontSendNotification);
        testLabel.setColour(juce::Label::textColourId, juce::Colours::red);
        testLabel.setFont(juce::Font(juce::FontOptions("Consolas", 30.f, juce::Font::bold)));
        testLabel.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(testLabel);
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colours::black);
    }

    void resized() override {
        testLabel.setBounds(getLocalBounds());
    }
};

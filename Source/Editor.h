#pragma once

#include <JuceHeader.h>
#include "Processor.h"
#include <array>
#include <memory>

class TurbineCoreEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TurbineCoreEditor(TurbineCoreAudioProcessor& p)
        : AudioProcessorEditor(&p), processor(p)
    {
        setSize(960, 560);

        addAndMakeVisible(skinSelector);
        skinSelector.addItem("Predator Thermal Vision", 1);
        skinSelector.addItem("Alien Cockpit (Burned Tech)", 2);
        skinSelector.addItem("Cryo-Turbine Nexus", 3);
        skinSelector.setSelectedId(1, juce::dontSendNotification);
        skinSelector.onChange = [this]
        {
            activeSkin = skinSelector.getSelectedId();
            repaint();
        };

        setupKnob(pressureKnob, "Pressure", "airflowPressure");
        setupKnob(turbulenceKnob, "Turbulence", "turbulence");
        setupKnob(breathKnob, "Breath", "breathNoise");
        setupKnob(cutoffKnob, "Cutoff", "filterCutoff");
        setupKnob(rpmKnob, "Fan RPM", "fanRpm");
        setupKnob(driveKnob, "Drive", "pressureDist");
        setupKnob(delayKnob, "Delay", "delayMix");
        setupKnob(reverbKnob, "Reverb", "reverbMix");
        setupKnob(masterKnob, "Master", "masterGain");

        addAndMakeVisible(instrumentBox);
        instrumentBox.addItemList({ "Bamboo Flute", "Pan Flute", "Clay Ocarina", "Wooden Flute", "Shell Horn", "Cryo Pipe" }, 1);
        instrumentAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.apvts, "instrument", instrumentBox);

        addAndMakeVisible(fanModeBox);
        fanModeBox.addItemList({ "Continuous", "Intermittent", "Turbo Burst", "Pressure Pulse", "Reverse Thrust", "Stall & Recover" }, 1);
        fanAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.apvts, "fanMode", fanModeBox);

        startTimerHz(30);
    }

    ~TurbineCoreEditor() override
    {
        stopTimer();
    }

    void paint(juce::Graphics& g) override
    {
        const juce::Colour bg = (activeSkin == 1) ? juce::Colour(0xff040914)
                              : (activeSkin == 2) ? juce::Colour(0xff110906)
                                                  : juce::Colour(0xff08101c);
        const juce::Colour accent = (activeSkin == 1) ? juce::Colour(0xffef4444)
                                  : (activeSkin == 2) ? juce::Colour(0xfff97316)
                                                      : juce::Colour(0xff38bdf8);

        g.fillAll(bg);

        g.setColour(accent.withAlpha(0.45f));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(6.0f), 10.0f, 1.5f);

        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
        g.drawText("TURBINE BY DR.KRYOVAK", 24, 18, 420, 30, juce::Justification::centredLeft);

        const float cx = 145.0f;
        const float cy = 225.0f;
        const float r = 82.0f;
        const float env = processor.getAirflowEngine().getCurrentPressureEnvelope();

        g.setColour(accent.withAlpha(0.22f + env * 0.25f));
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(accent);
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 2.0f);

        for (int i = 0; i < 10; ++i)
        {
            const float a = rotorAngle + static_cast<float>(i) * (juce::MathConstants<float>::twoPi / 10.0f);
            const float x2 = cx + std::cos(a) * (r - 6.0f);
            const float y2 = cy + std::sin(a) * (r - 6.0f);
            g.drawLine(cx, cy, x2, y2, 2.2f);
        }

        const int curStep = processor.getAirflowEngine().getCurrentStepIndex();
        for (int s = 0; s < 16; ++s)
        {
            const float bx = 24.0f + static_cast<float>(s) * 57.0f;
            const float by = 485.0f;
            g.setColour(s == curStep ? accent : accent.withAlpha(0.22f));
            g.fillRoundedRectangle(bx, by, 50.0f, 44.0f, 5.0f);
            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(12.0f));
            g.drawText("S" + juce::String(s + 1), static_cast<int>(bx), static_cast<int>(by), 50, 44, juce::Justification::centred);
        }
    }

    void resized() override
    {
        skinSelector.setBounds(690, 18, 246, 28);
        instrumentBox.setBounds(260, 82, 220, 30);
        fanModeBox.setBounds(500, 82, 220, 30);

        const int startX = 260;
        const int y1 = 140;
        const int y2 = 290;
        const int w = 115;
        const int h = 125;

        pressureKnob.setBounds(startX + w * 0, y1, w, h);
        turbulenceKnob.setBounds(startX + w * 1, y1, w, h);
        breathKnob.setBounds(startX + w * 2, y1, w, h);
        cutoffKnob.setBounds(startX + w * 3, y1, w, h);
        rpmKnob.setBounds(startX + w * 4, y1, w, h);

        driveKnob.setBounds(startX + w * 0, y2, w, h);
        delayKnob.setBounds(startX + w * 1, y2, w, h);
        reverbKnob.setBounds(startX + w * 2, y2, w, h);
        masterKnob.setBounds(startX + w * 3, y2, w, h);
    }

private:
    struct KnobUnit : public juce::Component
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        void resized() override
        {
            label.setBounds(0, 0, getWidth(), 20);
            slider.setBounds(0, 22, getWidth(), getHeight() - 22);
        }
    };

    void setupKnob(KnobUnit& unit, const juce::String& title, const juce::String& paramId)
    {
        addAndMakeVisible(unit);
        unit.addAndMakeVisible(unit.label);
        unit.addAndMakeVisible(unit.slider);

        unit.label.setText(title, juce::dontSendNotification);
        unit.label.setJustificationType(juce::Justification::centred);
        unit.label.setColour(juce::Label::textColourId, juce::Colours::lightgrey);

        unit.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        unit.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
        unit.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.apvts, paramId, unit.slider);
    }

    void timerCallback() override
    {
        rotorAngle += 0.14f + processor.getAirflowEngine().getCurrentPressureEnvelope() * 0.2f;
        repaint();
    }

    TurbineCoreAudioProcessor& processor;
    int activeSkin = 1;
    float rotorAngle = 0.0f;

    juce::ComboBox skinSelector;
    juce::ComboBox instrumentBox;
    juce::ComboBox fanModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> instrumentAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> fanAttachment;

    KnobUnit pressureKnob, turbulenceKnob, breathKnob, cutoffKnob, rpmKnob;
    KnobUnit driveKnob, delayKnob, reverbKnob, masterKnob;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineCoreEditor)
};

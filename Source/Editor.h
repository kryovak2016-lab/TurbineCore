#pragma once
#include <JuceHeader.h>
#include "Ui.h"

// Custom LookAndFeel for the White Lab aesthetic
struct WhiteLabLookAndFeel : public juce::LookAndFeel_V4 {
    WhiteLabLookAndFeel() {
        // Slider Colors
        setColour(juce::Slider::backgroundColourId, juce::Colour(0xffe0e0e0));
        setColour(juce::Slider::thumbColourId, juce::Colour(0xffff5722)); // Vibrant Orange
        setColour(juce::Slider::trackColourId, juce::Colour(0xffff5722));
        
        // Button Colors
        setColour(juce::TextButton::buttonColourId, juce::Colour(0xfff0f0f0));
        setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff212121));
        setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffffff));
        setColour(juce::TextButton::textColourOffId, juce::Colour(0xff212121));

        // ComboBox Colors
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xffffffff));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xff212121));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xffcccccc));
        setColour(juce::ComboBox::arrowColourId, juce::Colour(0xffff5722));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                          const float rotaryStartAngle, const float rotaryEndAngle, juce::Slider& slider) override {
        auto outline = juce::Colour(0xffe0e0e0);
        auto fill = juce::Colour(0xffff5722); // Orange accent
        auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(10);
        auto radius = bounds.getWidth() / 2.0f;
        auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        auto lineW = 6.0f;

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

    juce::Font getLabelFont(juce::Label& label) override {
        return juce::Font(juce::FontOptions("Helvetica Neue", 14.0f, juce::Font::plain));
    }
};

class TurbineEditor : public juce::AudioProcessorEditor {
public:
    TurbineEditor(TurbineProcessor& p)
        : AudioProcessorEditor(&p), processor(p) {
        setSize(900, 550);
        setLookAndFeel(&whiteLabLnF);

        // Title
        titleLabel.setText("TURBINES", juce::dontSendNotification);
        titleLabel.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 42.0f, juce::Font::bold)));
        titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff212121));
        addAndMakeVisible(titleLabel);

        subtitleLabel.setText("WHITE LAB // AIRFLOW ENGINE", juce::dontSendNotification);
        subtitleLabel.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 12.0f, juce::Font::plain)));
        subtitleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff9e9e9e));
        addAndMakeVisible(subtitleLabel);

        // --- KNOBS ---
        auto setupKnob = [&](juce::Slider& s, const char* paramId, juce::String label) {
            s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
            s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 100, 20);
            s.setRange(0.0, 1.0);
            s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xff757575));
            addAndMakeVisible(s);
            attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.apvts, paramId, s));
        };

        setupKnob(fanSlider, P::fanSpeed, "FAN");
        setupKnob(breathSlider, P::breath, "BREATH");
        setupKnob(masterSlider, P::master, "MASTER");

        // --- DROPDOWNS ---
        auto setupBox = [&](juce::ComboBox& box, const juce::StringArray& items, const char* paramId) {
            for (int i = 0; i < items.size(); ++i) box.addItem(items[i], i + 1);
            box.setSelectedId(1);
            addAndMakeVisible(box);
            boxAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts, paramId, box));
        };

        setupBox(sourceBox, P::srcNames, P::L(0, "src"));
        setupBox(fanModeBox, P::fanModes, P::fanMode);

        // --- SKIN BUTTONS ---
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
        g.fillAll(juce::Colour(0xfff4f5f7)); // Clean off-white background
    }

    void resized() override {
        // Header
        titleLabel.setBounds(50, 40, 400, 50);
        subtitleLabel.setBounds(50, 85, 400, 20);

        // Knobs (Top Row)
        fanSlider.setBounds(100, 150, 150, 200);
        breathSlider.setBounds(375, 150, 150, 200);
        masterSlider.setBounds(650, 150, 150, 200);

        // Dropdowns (Middle Row)
        sourceBox.setBounds(100, 380, 200, 40);
        fanModeBox.setBounds(350, 380, 200, 40);

        // Skin Buttons (Bottom Row)
        btnNight.setBounds(100, 460, 120, 40);
        btnThermal.setBounds(240, 460, 120, 40);
        btnWhite.setBounds(380, 460, 120, 40);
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
    juce::Slider fanSlider, breathSlider, masterSlider;
    juce::ComboBox sourceBox, fanModeBox;
    juce::TextButton btnNight, btnThermal, btnWhite;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> boxAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineEditor)
};

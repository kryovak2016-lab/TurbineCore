#pragma once
#include <JuceHeader.h>
#include "Ui.h"

struct TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
    TurbineProcessor& proc;
    Skin skin;
    TurbineLnF lnf;
    juce::Label title;
    juce::Label tagline;
    juce::TextButton loadInst{"LOAD SFZ"};
    juce::TextButton loadVox{"LOAD VOCAL"};
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<FanComponent> fan;
    std::unique_ptr<Meters> meters;
    std::unique_ptr<PresetBrowser> browser;
    std::unique_ptr<SkinLoader> loader;
    std::unique_ptr<PillButton> bluePill;
    std::unique_ptr<PillButton> redPill;
    juce::uint32 nvFrame = 0;

    TurbineEditor(TurbineProcessor& p)
        : AudioProcessorEditor(&p), proc(p) {
        setSize(1280, 780);
        setResizable(false, false);
        skin = makeSkin((int)proc.apvts.getRawParameterValue(P::skin)->load());
        lnf.skin = &skin;
        setLookAndFeel(&lnf);

        title.setText("T U R B I N E", juce::dontSendNotification);
        title.setFont(juce::Font(juce::FontOptions("Consolas", 32.f, juce::Font::bold)));
        title.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(title);

        tagline.setText("Two engines. One seriously twisted instrument.", juce::dontSendNotification);
        tagline.setFont(juce::Font(juce::FontOptions("Consolas", 12.f, juce::Font::italic)));
        tagline.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(tagline);

        fan = std::make_unique<FanComponent>(proc, &skin);
        addAndMakeVisible(fan.get());

        meters = std::make_unique<Meters>(proc, &skin);
        addAndMakeVisible(meters.get());

        bluePill = std::make_unique<PillButton>(true, &skin, [this]{
            int m = (int)proc.apvts.getRawParameterValue(P::voxMode)->load();
            return m == 0 || m == 2;
        });
        addAndMakeVisible(bluePill.get());

        redPill = std::make_unique<PillButton>(false, &skin, [this]{
            int m = (int)proc.apvts.getRawParameterValue(P::voxMode)->load();
            return m == 1 || m == 2;
        });
        addAndMakeVisible(redPill.get());

        browser = std::make_unique<PresetBrowser>(proc, &skin);
        addAndMakeVisible(browser.get());

        loader = std::make_unique<SkinLoader>(proc, [this]{ applySkin(); });
        addAndMakeVisible(loader.get());

        startTimerHz(10);
    }

    ~TurbineEditor() override {
        setLookAndFeel(nullptr);
    }

    void applySkin() {
        skin = makeSkin((int)proc.apvts.getRawParameterValue(P::skin)->load());
        lnf.skin = &skin;
        if (fan) fan->skin = &skin;
        if (meters) meters->skin = &skin;
        if (browser) browser->skin = &skin;
        if (bluePill) bluePill->skin = &skin;
        if (redPill) redPill->skin = &skin;
        repaint();
    }

    void timerCallback() override {
        nvFrame++;
        int s = (int)proc.apvts.getRawParameterValue(P::skin)->load();
        if (skin.name != makeSkin(s).name) applySkin();
        if (bluePill) bluePill->repaint();
        if (redPill) redPill->repaint();
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(skin.bg);
        g.setColour(skin.panel);
        g.fillRect(0, 0, getWidth(), 60);
        g.setColour(skin.accent.withAlpha(0.5f));
        g.fillRect(0, 59, getWidth(), 1);
        title.setColour(juce::Label::textColourId, skin.accent);
        tagline.setColour(juce::Label::textColourId, skin.text.withAlpha(0.6f));
    }

    void paintOverChildren(juce::Graphics& g) override {
        paintNV(g, getLocalBounds(), skin, nvFrame);
    }

    void resized() override {
        title.setBounds(0, 10, getWidth(), 40);
        tagline.setBounds(0, 45, getWidth(), 20);
        if (fan) fan->setBounds(40, 80, 400, 400);
        if (meters) meters->setBounds(getWidth() - 80, 80, 60, 400);
        if (bluePill) bluePill->setBounds(100, 520, 200, 80);
        if (redPill) redPill->setBounds(340, 520, 200, 80);
        if (browser) browser->setBounds(480, 80, getWidth() - 520, 300);
        if (loader) loader->setBounds(40, 520, getWidth() - 80, 220);
    }
};

#pragma once

#include <JuceHeader.h>
#include "Processor.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <functional>
#include <memory>
#include <vector>

class TurbineLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void setSkin(int skinId) noexcept { currentSkin = skinId; }

    juce::Colour getAccentColour() const noexcept
    {
        if (currentSkin == 1) return juce::Colour(0xff4ade80); // P43 NVG Phosphor Green
        if (currentSkin == 2) return juce::Colour(0xfff59e0b); // Amber Cockpit
        return juce::Colour(0xff38bdf8);                       // Radar Blue
    }

    juce::Colour getSecondaryColour() const noexcept
    {
        if (currentSkin == 1) return juce::Colour(0xff10b981); // Deep NVG Emerald
        if (currentSkin == 2) return juce::Colour(0xfff97316); // Cockpit Burned Ember
        return juce::Colour(0xff0ea5e9);                       // Avionics Cyan
    }

    void drawRotarySlider(
        juce::Graphics& g, int x, int y, int width, int height,
        float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
        juce::Slider& slider) override
    {
        const float diameter = static_cast<float>(std::min(width, height)) - 10.0f;
        const float radius = std::max(14.0f, diameter * 0.5f);
        const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        const auto accent = getAccentColour();

        // 1. Calibrated 16-tick outer ring
        for (int t = 0; t <= 16; ++t)
        {
            const float norm = static_cast<float>(t) / 16.0f;
            const float ta = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const float r1 = radius + 2.0f;
            const float r2 = (t % 4 == 0) ? (radius + 6.0f) : (radius + 4.4f);
            g.setColour(norm <= sliderPosProportional ? accent.withAlpha(0.92f) : juce::Colour(0xff1e293b));
            g.drawLine(cx + std::cos(ta) * r1, cy + std::sin(ta) * r1,
                       cx + std::cos(ta) * r2, cy + std::sin(ta) * r2, (t % 4 == 0) ? 1.5f : 1.0f);
        }

        // 2. Recessed dark LED channel
        juce::Path trackArc;
        trackArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff030705));
        g.strokePath(trackArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // 3. Dual-pass glowing active phosphor arc
        if (sliderPosProportional > 0.002f)
        {
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
            g.setColour(accent.withAlpha(0.22f));
            g.strokePath(valArc, juce::PathStrokeType(7.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(accent);
            g.strokePath(valArc, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 4. Cast elliptical drop-shadow underneath physical rotor cap
        const float skirtR = radius * 0.78f;
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.fillEllipse(cx - skirtR, cy - skirtR + 3.0f, skirtR * 2.0f, skirtR * 2.0f);

        // 5. Machined knurled metal skirt
        juce::ColourGradient skirtGrad(
            juce::Colour(0xff475569), cx - skirtR * 0.5f, cy - skirtR * 0.6f,
            juce::Colour(0xff070b09), cx + skirtR * 0.6f, cy + skirtR * 0.6f, true);
        g.setGradientFill(skirtGrad);
        g.fillEllipse(cx - skirtR, cy - skirtR, skirtR * 2.0f, skirtR * 2.0f);

        // 24 rotating radial knurl teeth
        const float knurlIn = skirtR * 0.76f;
        const float knurlOut = skirtR * 0.96f;
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        for (int k = 0; k < 24; ++k)
        {
            const float ka = angle + static_cast<float>(k) * (juce::MathConstants<float>::twoPi / 24.0f);
            g.drawLine(cx + std::cos(ka) * knurlIn, cy + std::sin(ka) * knurlIn,
                       cx + std::cos(ka) * knurlOut, cy + std::sin(ka) * knurlOut, 0.9f);
        }

        // 6. Recessed inner convex anodized rotor cap
        const float capR = skirtR * 0.76f;
        juce::ColourGradient capGrad(
            juce::Colour(0xff334155), cx - capR * 0.45f, cy - capR * 0.5f,
            juce::Colour(0xff040605), cx + capR * 0.55f, cy + capR * 0.6f, true);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        g.setColour(juce::Colours::white.withAlpha(0.16f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // 7. Glowing pointer notch with phosphor halo
        const float pa = angle - juce::MathConstants<float>::halfPi;
        const float px1 = cx + std::cos(pa) * (capR * 0.20f);
        const float py1 = cy + std::sin(pa) * (capR * 0.20f);
        const float px2 = cx + std::cos(pa) * (skirtR - 1.5f);
        const float py2 = cy + std::sin(pa) * (skirtR - 1.5f);

        g.setColour(accent.withAlpha(0.32f));
        g.drawLine(px1, py1, px2, py2, 4.6f);
        g.setColour(slider.isMouseOverOrDragging() ? juce::Colours::white : accent);
        g.drawLine(px1, py1, px2, py2, 2.2f);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& btn, const juce::Colour&,
                              bool isMouseOver, bool isButtonDown) override
    {
        auto bounds = btn.getLocalBounds().toFloat().reduced(0.5f);
        const bool toggled = btn.getToggleState();
        const auto accent = getAccentColour();

        juce::Colour topCol = toggled ? accent.withAlpha(0.28f) : juce::Colour(0xff141f17);
        juce::Colour botCol = toggled ? accent.withAlpha(0.12f) : juce::Colour(0xff080d0a);
        if (isButtonDown) topCol = topCol.brighter(0.22f);
        else if (isMouseOver) topCol = topCol.brighter(0.10f);

        g.setGradientFill(juce::ColourGradient(topCol, bounds.getCentreX(), bounds.getY(),
                                               botCol, bounds.getCentreX(), bounds.getBottom(), false));
        g.fillRoundedRectangle(bounds, 4.0f);

        g.setColour(toggled ? accent : juce::Colour(0xff334155));
        g.drawRoundedRectangle(bounds, 4.0f, toggled ? 1.3f : 1.0f);

        // Subtle top metallic lip highlight
        g.setColour(juce::Colours::white.withAlpha(toggled ? 0.22f : 0.08f));
        g.drawLine(bounds.getX() + 4.0f, bounds.getY() + 1.0f, bounds.getRight() - 4.0f, bounds.getY() + 1.0f, 1.0f);
    }

private:
    int currentSkin = 1;
};

class TurbineCoreEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TurbineCoreEditor(TurbineCoreAudioProcessor& p)
        : AudioProcessorEditor(&p), processor(p)
    {
        setLookAndFeel(&lookAndFeel);
        setSize(1140, 740);

        // Green LCD Preset Next/Prev & Scroll Controls
        presetPrevBtn.setButtonText("<");
        presetPrevBtn.onClick = [this]
        {
            const int total = static_cast<int>(TurbineParams::getFactoryPresets().size());
            const int next = (processor.getCurrentPresetIndex() - 1 + total) % total;
            selectPreset(next);
        };
        addAndMakeVisible(presetPrevBtn);

        presetNextBtn.setButtonText(">");
        presetNextBtn.onClick = [this]
        {
            const int total = static_cast<int>(TurbineParams::getFactoryPresets().size());
            const int next = (processor.getCurrentPresetIndex() + 1) % total;
            selectPreset(next);
        };
        addAndMakeVisible(presetNextBtn);

        // Personality Morph Buttons
        setupTopButton(persBeautifulBtn, "BEAUTIFUL", [this] { applyPersonalityUi(0); });
        setupTopButton(persFuturisticBtn, "FUTURISTIC", [this] { applyPersonalityUi(1); });
        setupTopButton(persAggressiveBtn, "AGGRESSIVE", [this] { applyPersonalityUi(2); });
        syncPersonalityButtons();

        // Play Test Loop Button
        testLoopBtn.setButtonText("PLAY TEST LOOP");
        testLoopBtn.setClickingTogglesState(true);
        testLoopBtn.onClick = [this]
        {
            setTestLoop(testLoopBtn.getToggleState());
        };
        addAndMakeVisible(testLoopBtn);

        // Sequencer Controls
        seqToggleBtn.setButtonText("SEQ ACTIVE");
        seqToggleBtn.setClickingTogglesState(true);
        addAndMakeVisible(seqToggleBtn);
        seqToggleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            processor.apvts, "seqEnabled", seqToggleBtn);

        bpmSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        bpmSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 20);
        bpmSlider.setTextValueSuffix(" BPM");
        addAndMakeVisible(bpmSlider);
        bpmAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.apvts, "seqBpm", bpmSlider);

        // 15 Hardware Knobs
        setupKnob(pressureKnob, "AIRFLOW", "airflowPressure");
        setupKnob(turbulenceKnob, "TURBULENCE", "turbulence");
        setupKnob(breathKnob, "BREATH", "breathNoise");
        setupKnob(driftKnob, "DRIFT", "pitchInstability");
        setupKnob(cutoffKnob, "CUTOFF", "filterCutoff");
        setupKnob(resKnob, "RESONANCE", "filterRes");
        setupKnob(rpmKnob, "FAN SPEED", "fanRpm");
        setupKnob(masterKnob, "MASTER", "masterGain");

        setupKnob(driveKnob, "DRIVE", "pressureDist");
        setupKnob(crystalKnob, "CRYSTAL", "crystalRes");
        setupKnob(subKnob, "DEPTH", "subharmonicGen");
        setupKnob(cycloneKnob, "SWING", "stereoCyclone");
        setupKnob(delayKnob, "DELAY", "delayMix");
        setupKnob(reverbKnob, "REVERB", "reverbMix");
        setupKnob(voxKnob, "VOX MIX", "voxMix");

        startTimerHz(30);
    }

    ~TurbineCoreEditor() override
    {
        setTestLoop(false);
        releaseMouseNote();
        stopTimer();
        setLookAndFeel(nullptr);
    }

    void paint(juce::Graphics& g) override
    {
        const auto accent = lookAndFeel.getAccentColour();
        const auto secondary = lookAndFeel.getSecondaryColour();

        // Blit pre-rendered brushed metal chassis, corner screws & recessed module bays
        if (!chassisCache.isValid() || chassisCache.getWidth() != getWidth() || chassisCache.getHeight() != getHeight() || cachedSkinId != activeSkin)
            rebuildChassisCache();

        g.drawImageAt(chassisCache, 0, 0);

        // Top Title Plate with phosphor glow bloom
        g.setColour(accent.withAlpha(0.28f));
        g.setFont(juce::FontOptions(20.5f, juce::Font::bold));
        g.drawText("TURBINE", 33, 17, 150, 26, juce::Justification::centredLeft);
        g.setColour(accent);
        g.drawText("TURBINE", 32, 16, 150, 26, juce::Justification::centredLeft);

        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText("BY DR.KRYOVAK", 32, 40, 150, 16, juce::Justification::centredLeft);

        // 2-Column Green Phosphor LCD Preset Matrix (Top Left-Center)
        paintLcdPresetMatrix(g);

        // Top-Right SKIN LOAD 3-Thumbnail Picker
        paintSkinLoadCards(g);

        // Personality Label
        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("PERSONALITY MORPH", 844, 108, 170, 14, juce::Justification::centredLeft);

        // Left Console: 14 Wind Instruments + 6 Fan Modes
        g.setColour(accent);
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText("TURBINE CORE | 14 WIND VOICES", 28, 154, 300, 16, juce::Justification::centredLeft);

        const int curInst = static_cast<int>(processor.apvts.getRawParameterValue("instrument")->load());
        static const char* instNames[14] = {
            "Bamboo Flute", "Pan Flute", "Clay Ocarina", "Wooden Flute",
            "Shell Horn", "Cryo-Pipe", "Bansuri Flute", "Armenian Duduk",
            "Balkan Kaval", "Glass Flute", "Bone Whistle", "Didgeridoo",
            "Chinese Dizi", "Chinese Xiao"
        };
        for (int i = 0; i < 14; ++i)
        {
            const auto r = instrumentRects[static_cast<size_t>(i)];
            const bool sel = (i == curInst);

            const juce::Colour topC = sel ? accent.withAlpha(0.32f) : juce::Colour(0xff141e17);
            const juce::Colour botC = sel ? accent.withAlpha(0.14f) : juce::Colour(0xff080d0a);
            g.setGradientFill(juce::ColourGradient(topC, r.getCentreX(), r.getY(), botC, r.getCentreX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, 4.0f);

            g.setColour(sel ? accent : juce::Colour(0xff27352c));
            g.drawRoundedRectangle(r, 4.0f, sel ? 1.4f : 1.0f);
            g.setColour(juce::Colours::white.withAlpha(sel ? 0.24f : 0.06f));
            g.drawLine(r.getX() + 4.0f, r.getY() + 1.0f, r.getRight() - 4.0f, r.getY() + 1.0f, 1.0f);

            g.setColour(sel ? juce::Colours::white : juce::Colour(0xffcbd5e1));
            g.setFont(juce::FontOptions(11.0f, sel ? juce::Font::bold : juce::Font::plain));
            g.drawText(instNames[i], r.toNearestInt(), juce::Justification::centred);
        }

        g.setColour(juce::Colour(0xffcbd5e1));
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText("INDUSTRIAL FAN AIRFLOW MODE", 28, 424, 280, 15, juce::Justification::centredLeft);

        const int curFan = static_cast<int>(processor.apvts.getRawParameterValue("fanMode")->load());
        static const char* fanNames[6] = {
            "Continuous", "Intermittent", "Turbo Burst",
            "Pressure Pulse", "Reverse Thrust", "Stall & Recover"
        };
        for (int i = 0; i < 6; ++i)
        {
            const auto r = fanModeRects[static_cast<size_t>(i)];
            const bool sel = (i == curFan);
            const auto amber = juce::Colour(0xfff59e0b);

            const juce::Colour topC = sel ? amber.withAlpha(0.32f) : juce::Colour(0xff141e17);
            const juce::Colour botC = sel ? amber.withAlpha(0.14f) : juce::Colour(0xff080d0a);
            g.setGradientFill(juce::ColourGradient(topC, r.getCentreX(), r.getY(), botC, r.getCentreX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, 4.0f);

            g.setColour(sel ? amber : juce::Colour(0xff27352c));
            g.drawRoundedRectangle(r, 4.0f, sel ? 1.4f : 1.0f);
            g.setColour(sel ? juce::Colour(0xfffef3c7) : juce::Colour(0xff94a3b8));
            g.setFont(juce::FontOptions(10.5f, sel ? juce::Font::bold : juce::Font::plain));
            g.drawText(fanNames[i], r.toNearestInt(), juce::Justification::centred);
        }

        // Center-Right Top HUD: Bolted Hazard Turbine + Scope + Tall Dual 0dB LED Meters
        paintVisualizerHud(g, accent, secondary, instNames[juce::jlimit(0, 13, curInst)]);

        // Center-Right Bottom Labels
        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("TURBINE & AIRFLOW CONTROLS", 384, 358, 260, 14, juce::Justification::centredLeft);
        g.drawText("SPATIAL, SUB & MODULATION", 384, 456, 260, 14, juce::Justification::centredLeft);

        // Far-Right Capsule Module: Glossy 3D Blue & Red Hardware Switches
        paintBlueRedCapsules(g);

        // Bottom-Upper Strip: Clickable 16-Step Airflow Sequencer
        paintSequencerStrip(g);

        // Bottom Strip: Interactive 2-Octave Audition Keybed (C3 - B4)
        paintKeybed(g, accent);
    }

    void resized() override
    {
        presetPrevBtn.setBounds(504, 18, 22, 22);
        presetNextBtn.setBounds(530, 18, 22, 22);

        // Skin Load Cards geometry
        for (int i = 0; i < 3; ++i)
        {
            skinCardRects[static_cast<size_t>(i)] = juce::Rectangle<float>(
                574.0f + static_cast<float>(i) * 84.0f,
                30.0f,
                78.0f,
                96.0f);
        }

        // Personality & Test Loop (Top-Right)
        persBeautifulBtn.setBounds(844, 18, 88, 26);
        persFuturisticBtn.setBounds(936, 18, 92, 26);
        persAggressiveBtn.setBounds(1032, 18, 92, 26);
        testLoopBtn.setBounds(844, 52, 280, 42);

        // LCD Category + Preset Row Hit Boxes
        for (int c = 0; c < 5; ++c)
        {
            lcdCatRects[static_cast<size_t>(c)] = juce::Rectangle<float>(
                194.0f,
                19.0f + static_cast<float>(c) * 18.0f,
                88.0f,
                17.0f);
        }
        for (int r = 0; r < 5; ++r)
        {
            lcdRowRects[static_cast<size_t>(r)] = juce::Rectangle<float>(
                288.0f,
                19.0f + static_cast<float>(r) * 18.0f,
                210.0f,
                17.0f);
        }

        // Instrument & Fan Mode clickable tile geometry
        for (int i = 0; i < 14; ++i)
        {
            const int col = i % 2;
            const int row = i / 2;
            instrumentRects[static_cast<size_t>(i)] = juce::Rectangle<float>(
                28.0f + static_cast<float>(col) * 162.0f,
                174.0f + static_cast<float>(row) * 35.0f,
                156.0f, 30.0f);
        }

        for (int i = 0; i < 6; ++i)
        {
            const int col = i % 2;
            const int row = i / 2;
            fanModeRects[static_cast<size_t>(i)] = juce::Rectangle<float>(
                28.0f + static_cast<float>(col) * 162.0f,
                442.0f + static_cast<float>(row) * 36.0f,
                156.0f, 32.0f);
        }

        // 15 Rotary Knobs inside Center-Right Bank
        const int kx = 378;
        const int kw = 74;
        const int kh = 84;
        pressureKnob.setBounds(kx + kw * 0, 372, kw, kh);
        turbulenceKnob.setBounds(kx + kw * 1, 372, kw, kh);
        breathKnob.setBounds(kx + kw * 2, 372, kw, kh);
        driftKnob.setBounds(kx + kw * 3, 372, kw, kh);
        cutoffKnob.setBounds(kx + kw * 4, 372, kw, kh);
        resKnob.setBounds(kx + kw * 5, 372, kw, kh);
        rpmKnob.setBounds(kx + kw * 6, 372, kw, kh);
        masterKnob.setBounds(kx + kw * 7, 372, kw, kh);

        driveKnob.setBounds(kx + kw * 0, 470, kw, kh);
        crystalKnob.setBounds(kx + kw * 1, 470, kw, kh);
        subKnob.setBounds(kx + kw * 2, 470, kw, kh);
        cycloneKnob.setBounds(kx + kw * 3, 470, kw, kh);
        delayKnob.setBounds(kx + kw * 4, 470, kw, kh);
        reverbKnob.setBounds(kx + kw * 5, 470, kw, kh);
        voxKnob.setBounds(kx + kw * 6, 470, kw, kh);

        // Blue & Red Capsule Hit Boxes
        blueCapsuleRect = juce::Rectangle<float>(1000.0f, 392.0f, 110.0f, 46.0f);
        redCapsuleRect  = juce::Rectangle<float>(1000.0f, 470.0f, 110.0f, 46.0f);

        // Sequencer Strip
        seqToggleBtn.setBounds(28, 574, 96, 24);
        bpmSlider.setBounds(132, 574, 175, 24);
        for (int s = 0; s < 16; ++s)
        {
            stepRects[static_cast<size_t>(s)] = juce::Rectangle<float>(
                28.0f + static_cast<float>(s) * 68.2f,
                604.0f,
                63.0f,
                38.0f);
        }

        chassisCache = juce::Image();
    }

    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        const juce::Rectangle<float> lcdArea(186.0f, 14.0f, 372.0f, 122.0f);
        if (lcdArea.contains(e.position))
        {
            const int total = static_cast<int>(filteredIndices().size());
            const int maxOff = std::max(0, total - 5);
            lcdScrollOffset = juce::jlimit(0, maxOff, lcdScrollOffset + (wheel.deltaY < 0.0f ? 1 : -1));
            repaint();
        }
        else
        {
            AudioProcessorEditor::mouseWheelMove(e, wheel);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto pos = e.position;

        // 1. Skin Load Thumbnails
        for (int i = 0; i < 3; ++i)
        {
            if (skinCardRects[static_cast<size_t>(i)].contains(pos))
            {
                setSkin(i + 1);
                return;
            }
        }

        // 2. LCD Category Tabs
        for (int c = 0; c < 5; ++c)
        {
            if (lcdCatRects[static_cast<size_t>(c)].contains(pos))
            {
                activeCategoryFilter = c;
                lcdScrollOffset = 0;
                repaint();
                return;
            }
        }

        // 3. LCD Preset Rows
        const auto visible = filteredIndices();
        for (int r = 0; r < 5; ++r)
        {
            const int listIdx = lcdScrollOffset + r;
            if (listIdx < static_cast<int>(visible.size()) && lcdRowRects[static_cast<size_t>(r)].contains(pos))
            {
                selectPreset(visible[static_cast<size_t>(listIdx)]);
                return;
            }
        }

        // 4. Blue & Red Hardware Capsules
        if (blueCapsuleRect.contains(pos))
        {
            if (auto* param = processor.apvts.getParameter("routingMode"))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost(0.0f);
                param->endChangeGesture();
            }
            repaint();
            return;
        }
        if (redCapsuleRect.contains(pos))
        {
            if (auto* param = processor.apvts.getParameter("routingMode"))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost(1.0f);
                param->endChangeGesture();
            }
            repaint();
            return;
        }

        // 5. Wind Instrument Tiles
        for (int i = 0; i < 14; ++i)
        {
            if (instrumentRects[static_cast<size_t>(i)].contains(pos))
            {
                if (auto* param = processor.apvts.getParameter("instrument"))
                {
                    param->beginChangeGesture();
                    param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(i)));
                    param->endChangeGesture();
                }
                repaint();
                return;
            }
        }

        // 6. Fan Mode Tiles
        for (int i = 0; i < 6; ++i)
        {
            if (fanModeRects[static_cast<size_t>(i)].contains(pos))
            {
                if (auto* param = processor.apvts.getParameter("fanMode"))
                {
                    param->beginChangeGesture();
                    param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(i)));
                    param->endChangeGesture();
                }
                repaint();
                return;
            }
        }

        // 7. 16-Step Sequencer Tiles
        for (int s = 0; s < 16; ++s)
        {
            if (stepRects[static_cast<size_t>(s)].contains(pos))
            {
                const juce::String paramId = "step_" + juce::String(s);
                if (auto* param = processor.apvts.getParameter(paramId))
                {
                    const int cur = static_cast<int>(processor.apvts.getRawParameterValue(paramId)->load());
                    const int next = (cur + 1) % 7;
                    param->beginChangeGesture();
                    param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(next)));
                    param->endChangeGesture();
                }
                repaint();
                return;
            }
        }

        // 8. Audition Keyboard
        handleKeyboardPointer(pos);
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (e.position.y >= 656.0f)
            handleKeyboardPointer(e.position);
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        releaseMouseNote();
    }

private:
    struct KnobUnit final : public juce::Component
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        void resized() override
        {
            label.setBounds(0, 0, getWidth(), 13);
            slider.setBounds(2, 13, getWidth() - 4, getHeight() - 13);
        }
    };

    void rebuildChassisCache()
    {
        const int w = std::max(1, getWidth());
        const int h = std::max(1, getHeight());
        chassisCache = juce::Image(juce::Image::ARGB, w, h, true);
        cachedSkinId = activeSkin;

        juce::Graphics g(chassisCache);
        const auto accent = lookAndFeel.getAccentColour();

        const juce::Colour bgTop = (activeSkin == 1) ? juce::Colour(0xff132016)
                                 : (activeSkin == 2) ? juce::Colour(0xff211209)
                                                     : juce::Colour(0xff0f1c33);
        const juce::Colour bgMid = (activeSkin == 1) ? juce::Colour(0xff09110b)
                                 : (activeSkin == 2) ? juce::Colour(0xff110804)
                                                     : juce::Colour(0xff070f1d);
        const juce::Colour bgBot = (activeSkin == 1) ? juce::Colour(0xff030604)
                                 : (activeSkin == 2) ? juce::Colour(0xff070302)
                                                     : juce::Colour(0xff030710);

        juce::ColourGradient hullGrad(bgTop, 0.0f, 0.0f, bgBot, 0.0f, static_cast<float>(h), false);
        hullGrad.addColour(0.45, bgMid);
        g.setGradientFill(hullGrad);
        g.fillAll();

        // Brushed anodized aluminum horizontal micro-grain + subtle metallic speckles
        for (int y = 0; y < h; y += 2)
        {
            g.setColour((y % 4 == 0) ? juce::Colours::white.withAlpha(0.014f) : juce::Colours::black.withAlpha(0.055f));
            g.drawHorizontalLine(y, 0.0f, static_cast<float>(w));
        }
        juce::Random grainRng(1987);
        for (int n = 0; n < 2400; ++n)
        {
            const float gx = grainRng.nextFloat() * static_cast<float>(w);
            const float gy = grainRng.nextFloat() * static_cast<float>(h);
            g.setColour(grainRng.nextBool() ? juce::Colours::white.withAlpha(0.018f) : juce::Colours::black.withAlpha(0.05f));
            g.fillRect(gx, gy, 2.0f + grainRng.nextFloat() * 6.0f, 1.0f);
        }

        // Machined outer armor chamfer + corner hex bolts
        const auto outerRect = juce::Rectangle<float>(6.0f, 6.0f, static_cast<float>(w) - 12.0f, static_cast<float>(h) - 12.0f);
        g.setColour(juce::Colours::white.withAlpha(0.12f));
        g.drawRoundedRectangle(outerRect, 10.0f, 1.5f);
        g.setColour(accent.withAlpha(0.32f));
        g.drawRoundedRectangle(outerRect.reduced(1.5f), 9.0f, 1.0f);

        drawRackScrew(g, 18.0f, 18.0f, 5.5f);
        drawRackScrew(g, static_cast<float>(w) - 18.0f, 18.0f, 5.5f);
        drawRackScrew(g, 18.0f, static_cast<float>(h) - 18.0f, 5.5f);
        drawRackScrew(g, static_cast<float>(w) - 18.0f, static_cast<float>(h) - 18.0f, 5.5f);

        // Recessed hardware module bays
        drawPanelBox(g, 16.0f, 146.0f, 344.0f, 412.0f, accent);  // Left 14-Voice & Fan Console
        drawPanelBox(g, 370.0f, 146.0f, 754.0f, 198.0f, accent); // Visualizer HUD
        drawPanelBox(g, 370.0f, 352.0f, 608.0f, 206.0f, accent); // Dual Knob Bank
        drawPanelBox(g, 986.0f, 352.0f, 138.0f, 206.0f, accent); // Blue/Red Capsule Deck
        drawPanelBox(g, 16.0f, 566.0f, 1108.0f, 84.0f, accent);  // 16-Step Sequencer Bay
    }

    std::vector<int> filteredIndices() const
    {
        const auto& all = TurbineParams::getFactoryPresets();
        static const char* catNames[5] = { "ALL", "BEAUTIFUL", "FUTURISTIC", "AGGRESSIVE", "VOX ALIEN" };
        std::vector<int> out;
        for (int i = 0; i < static_cast<int>(all.size()); ++i)
        {
            if (activeCategoryFilter == 0 || std::strcmp(all[static_cast<size_t>(i)].category, catNames[activeCategoryFilter]) == 0)
                out.push_back(i);
        }
        return out;
    }

    void setupTopButton(juce::TextButton& btn, const juce::String& text, std::function<void()> onClickFn)
    {
        btn.setButtonText(text);
        btn.onClick = std::move(onClickFn);
        addAndMakeVisible(btn);
    }

    void setupKnob(KnobUnit& unit, const juce::String& title, const juce::String& paramId)
    {
        addAndMakeVisible(unit);
        unit.addAndMakeVisible(unit.label);
        unit.addAndMakeVisible(unit.slider);

        unit.label.setText(title, juce::dontSendNotification);
        unit.label.setJustificationType(juce::Justification::centred);
        unit.label.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        unit.label.setColour(juce::Label::textColourId, juce::Colour(0xffcbd5e1));

        unit.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        unit.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 14);
        unit.slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xff94a3b8));
        unit.slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        unit.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.apvts, paramId, unit.slider);
    }

    void setSkin(int skinId)
    {
        activeSkin = skinId;
        lookAndFeel.setSkin(skinId);
        chassisCache = juce::Image();
        repaint();
    }

    void selectPreset(int idx)
    {
        processor.loadFactoryPreset(idx);
        syncPersonalityButtons();
        repaint();
    }

    void applyPersonalityUi(int mode)
    {
        processor.applyPersonality(mode);
        syncPersonalityButtons();
        repaint();
    }

    void syncPersonalityButtons()
    {
        const int pMode = static_cast<int>(processor.apvts.getRawParameterValue("personality")->load());
        persBeautifulBtn.setToggleState(pMode == 0, juce::dontSendNotification);
        persFuturisticBtn.setToggleState(pMode == 1, juce::dontSendNotification);
        persAggressiveBtn.setToggleState(pMode == 2, juce::dontSendNotification);
    }

    void setTestLoop(bool active)
    {
        testLoopActive = active;
        testLoopBtn.setToggleState(active, juce::dontSendNotification);
        testLoopBtn.setButtonText(active ? "STOP TEST LOOP" : "PLAY TEST LOOP");

        if (!active)
        {
            if (testLeadMidi >= 0)
            {
                processor.getKeyboardState().noteOff(1, testLeadMidi, 0.0f);
                testLeadMidi = -1;
            }
            if (testDroneActive)
            {
                processor.getKeyboardState().noteOff(1, 50, 0.0f);
                testDroneActive = false;
            }
        }
        else
        {
            testNoteStep = 0;
            testTickCounter = 99;
            processor.getKeyboardState().noteOn(1, 50, 0.65f);
            testDroneActive = true;
        }
    }

    void handleKeyboardPointer(juce::Point<float> pos)
    {
        if (pos.y < 658.0f || pos.y > 728.0f || pos.x < 16.0f || pos.x > 1124.0f)
        {
            releaseMouseNote();
            return;
        }

        int hitMidi = -1;
        static const int blackSemis[5] = { 1, 3, 6, 8, 10 };
        static const int blackAfterWhite[5] = { 0, 1, 3, 4, 5 };
        static const int whiteSemis[7] = { 0, 2, 4, 5, 7, 9, 11 };

        const float kbX = 16.0f;
        const float kbY = 658.0f;
        const float kbW = 1108.0f;
        const float kbH = 70.0f;
        const float whiteW = kbW / 14.0f;

        if (pos.y < kbY + kbH * 0.60f)
        {
            for (int oct = 0; oct < 2; ++oct)
            {
                for (int b = 0; b < 5; ++b)
                {
                    const int whiteIdx = oct * 7 + blackAfterWhite[b];
                    const float bx = kbX + (static_cast<float>(whiteIdx) + 0.68f) * whiteW;
                    const juce::Rectangle<float> br(bx, kbY, whiteW * 0.64f, kbH * 0.58f);
                    if (br.contains(pos))
                    {
                        hitMidi = 48 + oct * 12 + blackSemis[b];
                        break;
                    }
                }
                if (hitMidi >= 0) break;
            }
        }

        if (hitMidi < 0)
        {
            const int whiteIdx = juce::jlimit(0, 13, static_cast<int>((pos.x - kbX) / whiteW));
            const int oct = whiteIdx / 7;
            hitMidi = 48 + oct * 12 + whiteSemis[whiteIdx % 7];
        }

        if (hitMidi != activeMouseMidiNote)
        {
            releaseMouseNote();
            activeMouseMidiNote = hitMidi;
            processor.getKeyboardState().noteOn(1, activeMouseMidiNote, 0.92f);
            repaint();
        }
    }

    void releaseMouseNote()
    {
        if (activeMouseMidiNote >= 0)
        {
            processor.getKeyboardState().noteOff(1, activeMouseMidiNote, 0.0f);
            activeMouseMidiNote = -1;
            repaint();
        }
    }

    static void drawRackScrew(juce::Graphics& g, float cx, float cy, float r = 4.6f)
    {
        g.setColour(juce::Colours::black.withAlpha(0.85f));
        g.fillEllipse(cx - r, cy - r + 1.0f, r * 2.0f, r * 2.0f);

        juce::ColourGradient sg(juce::Colour(0xff94a3b8), cx - r * 0.35f, cy - r * 0.4f,
                                juce::Colour(0xff0f172a), cx + r * 0.5f, cy + r * 0.5f, true);
        g.setGradientFill(sg);
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

        g.setColour(juce::Colour(0xff05080b));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
        g.drawLine(cx - r * 0.55f, cy - r * 0.32f, cx + r * 0.55f, cy + r * 0.32f, 1.2f);
    }

    void drawPanelBox(juce::Graphics& g, float x, float y, float w, float h, juce::Colour accent) const
    {
        // Drop shadow under module
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillRoundedRectangle(x + 1.0f, y + 2.0f, w, h, 8.0f);

        const juce::Colour topBg = (activeSkin == 1) ? juce::Colour(0xff0a150d)
                                 : (activeSkin == 2) ? juce::Colour(0xff190d07)
                                                     : juce::Colour(0xff091324);
        const juce::Colour botBg = (activeSkin == 1) ? juce::Colour(0xff030704)
                                 : (activeSkin == 2) ? juce::Colour(0xff0a0402)
                                                     : juce::Colour(0xff040811);

        g.setGradientFill(juce::ColourGradient(topBg, x, y, botBg, x, y + h, false));
        g.fillRoundedRectangle(x, y, w, h, 8.0f);

        // Top bevel highlight + subtle colored bezel edge
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.drawLine(x + 8.0f, y + 1.0f, x + w - 8.0f, y + 1.0f, 1.0f);
        g.setColour(accent.withAlpha(0.28f));
        g.drawRoundedRectangle(x, y, w, h, 8.0f, 1.1f);
    }

    void drawArcText(juce::Graphics& g, const char* text, float cx, float cy, float textRadius,
                     float startAngleRad, float stepRad, juce::Colour col) const
    {
        g.setColour(col);
        g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
        const int len = static_cast<int>(std::strlen(text));
        for (int i = 0; i < len; ++i)
        {
            const float ca = startAngleRad + static_cast<float>(i) * stepRad;
            juce::Graphics::ScopedSaveState ss(g);
            g.addTransform(juce::AffineTransform::rotation(ca, cx, cy));
            const juce::String ch = juce::String::charToString(static_cast<juce::juce_wchar>(text[i]));
            g.drawText(ch, static_cast<int>(cx - 6.0f), static_cast<int>(cy - textRadius - 6.0f), 12, 12, juce::Justification::centred);
        }
    }

    void paintLcdPresetMatrix(juce::Graphics& g)
    {
        // Heavy bolted sunken LCD bezel frame
        const juce::Rectangle<float> bezel(182.0f, 12.0f, 382.0f, 128.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1e2922), 182.0f, 12.0f, juce::Colour(0xff070b08), 182.0f, 140.0f, false));
        g.fillRoundedRectangle(bezel, 7.0f);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawRoundedRectangle(bezel, 7.0f, 1.0f);

        const juce::Rectangle<float> lcdFrame(188.0f, 16.0f, 370.0f, 120.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff04190a), 188.0f, 16.0f, juce::Colour(0xff010a04), 188.0f, 136.0f, false));
        g.fillRoundedRectangle(lcdFrame, 5.0f);

        // Subtle CRT phosphor scanlines inside LCD
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(lcdFrame.toNearestInt());
            g.setColour(juce::Colour(0xff4ade80).withAlpha(0.045f));
            for (int sy = static_cast<int>(lcdFrame.getY()); sy < static_cast<int>(lcdFrame.getBottom()); sy += 3)
                g.drawHorizontalLine(sy, lcdFrame.getX(), lcdFrame.getRight());

            // Diagonal glass reflection glint
            juce::Path glassGlint;
            glassGlint.startNewSubPath(lcdFrame.getX(), lcdFrame.getY());
            glassGlint.lineTo(lcdFrame.getX() + 180.0f, lcdFrame.getY());
            glassGlint.lineTo(lcdFrame.getX() + 60.0f, lcdFrame.getBottom());
            glassGlint.lineTo(lcdFrame.getX(), lcdFrame.getBottom());
            glassGlint.closeSubPath();
            g.setColour(juce::Colours::white.withAlpha(0.035f));
            g.fillPath(glassGlint);
        }

        g.setColour(juce::Colour(0xff22c55e).withAlpha(0.45f));
        g.drawRoundedRectangle(lcdFrame, 5.0f, 1.2f);

        // Corner bezel screws
        drawRackScrew(g, 187.0f, 17.0f, 3.0f);
        drawRackScrew(g, 559.0f, 17.0f, 3.0f);
        drawRackScrew(g, 187.0f, 135.0f, 3.0f);
        drawRackScrew(g, 559.0f, 135.0f, 3.0f);

        // Category column divider
        g.setColour(juce::Colour(0xff22c55e).withAlpha(0.24f));
        g.drawLine(284.0f, 20.0f, 284.0f, 110.0f, 1.0f);
        g.drawLine(192.0f, 111.0f, 552.0f, 111.0f, 1.0f);

        static const char* catLabels[5] = { "ALL", "BEAUTIFUL", "FUTURISTIC", "AGGRESSIVE", "VOX ALIEN" };
        for (int c = 0; c < 5; ++c)
        {
            const auto r = lcdCatRects[static_cast<size_t>(c)];
            const bool sel = (c == activeCategoryFilter);
            if (sel)
            {
                g.setColour(juce::Colour(0xff4ade80).withAlpha(0.22f));
                g.fillRoundedRectangle(r, 3.0f);
            }
            g.setColour(sel ? juce::Colour(0xffbbf7d0) : juce::Colour(0xff22c55e).withAlpha(0.75f));
            g.setFont(juce::FontOptions(10.0f, sel ? juce::Font::bold : juce::Font::plain));
            g.drawText(catLabels[c], r.toNearestInt().reduced(4, 0), juce::Justification::centredLeft);
        }

        const auto& allPresets = TurbineParams::getFactoryPresets();
        const auto visible = filteredIndices();
        const int curIdx = processor.getCurrentPresetIndex();
        const int maxOff = std::max(0, static_cast<int>(visible.size()) - 5);
        lcdScrollOffset = juce::jlimit(0, maxOff, lcdScrollOffset);

        for (int r = 0; r < 5; ++r)
        {
            const int listIdx = lcdScrollOffset + r;
            if (listIdx >= static_cast<int>(visible.size())) break;

            const int pIdx = visible[static_cast<size_t>(listIdx)];
            const bool isCur = (pIdx == curIdx);
            const auto rowRect = lcdRowRects[static_cast<size_t>(r)];

            if (isCur)
            {
                g.setColour(juce::Colour(0xff4ade80).withAlpha(0.25f));
                g.fillRoundedRectangle(rowRect.expanded(2.0f, 1.0f), 4.0f);
                g.setColour(juce::Colour(0xff4ade80));
                g.fillRoundedRectangle(rowRect, 3.0f);
            }
            g.setColour(isCur ? juce::Colour(0xff021006) : juce::Colour(0xff4ade80).withAlpha(0.90f));
            g.setFont(juce::FontOptions(11.0f, isCur ? juce::Font::bold : juce::Font::plain));
            g.drawText(allPresets[static_cast<size_t>(pIdx)].name,
                       rowRect.toNearestInt().reduced(5, 0),
                       juce::Justification::centredLeft, true);
        }

        // Bold Active Preset Readout Footer with subtle glow bloom
        const int safeIdx = juce::jlimit(0, static_cast<int>(allPresets.size()) - 1, curIdx);
        const juce::String activeTitle = juce::String(allPresets[static_cast<size_t>(safeIdx)].name).toUpperCase();
        g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
        g.setColour(juce::Colour(0xff4ade80).withAlpha(0.32f));
        g.drawText(activeTitle, 195, 114, 310, 22, juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xffbbf7d0));
        g.drawText(activeTitle, 194, 113, 310, 22, juce::Justification::centredLeft, true);

        g.setColour(juce::Colour(0xff22c55e).withAlpha(0.85f));
        g.setFont(juce::FontOptions(10.0f));
        g.drawText(juce::String(safeIdx + 1) + "/19", 506, 114, 46, 20, juce::Justification::centredRight);
    }

    void paintSkinLoadCards(juce::Graphics& g)
    {
        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("SKIN LOAD", 574, 14, 160, 14, juce::Justification::centredLeft);

        static const char* skinNames[3] = { "P43 NVG", "AMBER", "RADAR BLUE" };
        static const juce::uint32 skinCols[3] = { 0xff4ade80, 0xfff59e0b, 0xff38bdf8 };
        static const juce::uint32 skinBgsTop[3] = { 0xff0d2213, 0xff281408, 0xff0c1e36 };
        static const juce::uint32 skinBgsBot[3] = { 0xff030905, 0xff0c0502, 0xff030914 };

        for (int i = 0; i < 3; ++i)
        {
            const auto r = skinCardRects[static_cast<size_t>(i)];
            const bool sel = (activeSkin == i + 1);
            const juce::Colour sc(skinCols[i]);

            g.setColour(juce::Colours::black.withAlpha(0.65f));
            g.fillRoundedRectangle(r.translated(1.0f, 2.0f), 6.0f);

            g.setGradientFill(juce::ColourGradient(juce::Colour(skinBgsTop[i]), r.getCentreX(), r.getY(),
                                                   juce::Colour(skinBgsBot[i]), r.getCentreX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, 6.0f);

            if (sel)
            {
                g.setColour(sc.withAlpha(0.22f));
                g.drawRoundedRectangle(r.expanded(1.5f), 7.0f, 3.0f);
            }
            g.setColour(sel ? sc : juce::Colour(0xff334155));
            g.drawRoundedRectangle(r, 6.0f, sel ? 1.8f : 1.0f);

            // Miniature cockpit artwork inside card
            const float mcx = r.getCentreX();
            const float mcy = r.getY() + 34.0f;
            g.setColour(juce::Colour(0xff090e0b));
            g.fillRoundedRectangle(mcx - 23.0f, mcy - 23.0f, 46.0f, 46.0f, 4.0f);
            g.setColour(sc.withAlpha(0.45f));
            g.drawRoundedRectangle(mcx - 23.0f, mcy - 23.0f, 46.0f, 46.0f, 4.0f, 1.0f);

            // Hazard mini ring + glowing rotor blades
            g.setColour((i == 2) ? juce::Colour(0xff0ea5e9).withAlpha(0.6f) : juce::Colour(0xffca8a04).withAlpha(0.7f));
            g.drawEllipse(mcx - 19.0f, mcy - 19.0f, 38.0f, 38.0f, 2.2f);

            g.setGradientFill(juce::ColourGradient(sc.withAlpha(0.45f), mcx, mcy, sc.withAlpha(0.02f), mcx + 17.0f, mcy + 17.0f, true));
            g.fillEllipse(mcx - 16.0f, mcy - 16.0f, 32.0f, 32.0f);
            g.setColour(sc);
            for (int b = 0; b < 7; ++b)
            {
                const float ba = static_cast<float>(b) * (juce::MathConstants<float>::twoPi / 7.0f);
                g.drawLine(mcx + std::cos(ba) * 4.0f, mcy + std::sin(ba) * 4.0f,
                           mcx + std::cos(ba + 0.3f) * 15.0f, mcy + std::sin(ba + 0.3f) * 15.0f, 1.6f);
            }
            g.fillEllipse(mcx - 3.5f, mcy - 3.5f, 7.0f, 7.0f);

            // Mini glass specular diagonal
            g.setColour(juce::Colours::white.withAlpha(0.06f));
            g.drawLine(r.getX() + 4.0f, r.getY() + 3.0f, r.getRight() - 4.0f, r.getY() + 3.0f, 1.0f);

            g.setColour(sel ? sc : juce::Colour(0xff94a3b8));
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText(skinNames[i], r.toNearestInt().withTrimmedTop(72), juce::Justification::centred);
        }
    }

    void paintVisualizerHud(juce::Graphics& g, juce::Colour accent, juce::Colour secondary, const char* instName)
    {
        const float env = processor.getAirflowEngine().getCurrentPressureEnvelope();
        const float press = processor.apvts.getRawParameterValue("airflowPressure")->load();
        const float turb = processor.apvts.getRawParameterValue("turbulence")->load();

        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("ENGINE: " + juce::String(instName).toUpperCase(), 384, 152, 300, 14, juce::Justification::centredLeft);
        g.drawText("AIRFLOW " + juce::String(juce::roundToInt(press * 100.0f)) + "% | TURB " + juce::String(juce::roundToInt(turb * 100.0f)) + "%",
                   850, 152, 260, 14, juce::Justification::centredRight);

        // 1. Heavy Bolted Metal Turbine Housing + 45-degree Hazard Ring
        const float cx = 472.0f;
        const float cy = 247.0f;
        const float radius = 66.0f;
        const float boxHalf = 82.0f;

        g.setColour(juce::Colours::black.withAlpha(0.7f));
        g.fillRoundedRectangle(cx - boxHalf + 1.5f, cy - boxHalf + 2.5f, boxHalf * 2.0f, boxHalf * 2.0f, 9.0f);

        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff19231c), cx - boxHalf, cy - boxHalf,
                                               juce::Colour(0xff060a07), cx + boxHalf, cy + boxHalf, false));
        g.fillRoundedRectangle(cx - boxHalf, cy - boxHalf, boxHalf * 2.0f, boxHalf * 2.0f, 9.0f);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawRoundedRectangle(cx - boxHalf, cy - boxHalf, boxHalf * 2.0f, boxHalf * 2.0f, 9.0f, 1.2f);

        drawRackScrew(g, cx - boxHalf + 9.5f, cy - boxHalf + 9.5f, 4.2f);
        drawRackScrew(g, cx + boxHalf - 9.5f, cy - boxHalf + 9.5f, 4.2f);
        drawRackScrew(g, cx - boxHalf + 9.5f, cy + boxHalf - 9.5f, 4.2f);
        drawRackScrew(g, cx + boxHalf - 9.5f, cy + boxHalf - 9.5f, 4.2f);

        // Real 45-degree Diagonal Hazard Stripe Ring clipped cleanly to annular collar
        const float outerCollar = radius + 11.5f;
        const float innerCollar = radius + 1.5f;
        {
            juce::Graphics::ScopedSaveState ss(g);
            juce::Path ringClip;
            ringClip.setUsingNonZeroWinding(false);
            ringClip.addEllipse(cx - outerCollar, cy - outerCollar, outerCollar * 2.0f, outerCollar * 2.0f);
            ringClip.addEllipse(cx - innerCollar, cy - innerCollar, innerCollar * 2.0f, innerCollar * 2.0f);
            g.reduceClipRegion(ringClip);

            g.setColour(juce::Colour(0xff0b0e0c));
            g.fillRect(cx - boxHalf, cy - boxHalf, boxHalf * 2.0f, boxHalf * 2.0f);

            const juce::Colour hazardCol = (activeSkin == 3) ? juce::Colour(0xff0284c7) : juce::Colour(0xffd9980c);
            g.setColour(hazardCol.withAlpha(0.84f));
            for (float s = -boxHalf * 2.0f; s < boxHalf * 2.0f; s += 13.0f)
                g.drawLine(cx + s, cy - boxHalf, cx + s + boxHalf * 2.0f, cy + boxHalf, 6.2f);
        }

        // Steel Retaining Lip around Hazard Ring
        g.setColour(juce::Colour(0xff64748b).withAlpha(0.42f));
        g.drawEllipse(cx - outerCollar, cy - outerCollar, outerCollar * 2.0f, outerCollar * 2.0f, 1.3f);

        // Arc-curved CARRIER / MODULATOR Engraved Stencil Text
        drawArcText(g, "CARRIER", cx, cy, radius + 6.5f, -0.96f, 0.115f, juce::Colour(0xffe2e8f0).withAlpha(0.76f));
        drawArcText(g, "MODULATOR", cx, cy, radius + 6.5f, 0.14f, 0.105f, juce::Colour(0xffe2e8f0).withAlpha(0.76f));

        // Deep Jet-Intake Pit + Luminous Core Glow
        juce::ColourGradient glow(accent.withAlpha(0.36f + env * 0.36f), cx, cy,
                                  juce::Colour(0xff010402), cx + radius, cy + radius, true);
        glow.addColour(0.55, secondary.withAlpha(0.14f));
        g.setGradientFill(glow);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        // 12 Fixed Background Stator Vanes
        g.setColour(accent.withAlpha(0.13f));
        for (int st = 0; st < 12; ++st)
        {
            const float sa = static_cast<float>(st) * (juce::MathConstants<float>::twoPi / 12.0f);
            g.drawLine(cx + std::cos(sa) * (radius * 0.28f), cy + std::sin(sa) * (radius * 0.28f),
                       cx + std::cos(sa + 0.24f) * (radius * 0.96f), cy + std::sin(sa + 0.24f) * (radius * 0.96f), 1.0f);
        }

        // 3D Curved Turbine Blades + 2-Stage Motion Ghost Trails
        const int bladeCount = 9;
        const int curFan = static_cast<int>(processor.apvts.getRawParameterValue("fanMode")->load());
        const float dir = (curFan == 4) ? -1.0f : 1.0f;

        for (int i = 0; i < bladeCount; ++i)
        {
            const float baseA = rotorAngle + static_cast<float>(i) * (juce::MathConstants<float>::twoPi / static_cast<float>(bladeCount));

            // Motion-blur ghost trails
            for (int trail = 0; trail < 2; ++trail)
            {
                const float lag = (trail == 0 ? 0.22f : 0.11f) * dir;
                const float a = baseA - lag;
                const float a2 = a + 0.28f;
                juce::Path ghost;
                ghost.startNewSubPath(cx + std::cos(a) * (radius * 0.25f), cy + std::sin(a) * (radius * 0.25f));
                ghost.quadraticTo(cx + std::cos(a + 0.16f) * (radius * 0.62f), cy + std::sin(a + 0.16f) * (radius * 0.62f),
                                  cx + std::cos(a2) * (radius * 0.92f), cy + std::sin(a2) * (radius * 0.92f));
                ghost.lineTo(cx + std::cos(a2 + 0.16f) * (radius * 0.92f), cy + std::sin(a2 + 0.16f) * (radius * 0.92f));
                ghost.quadraticTo(cx + std::cos(a + 0.22f) * (radius * 0.56f), cy + std::sin(a + 0.22f) * (radius * 0.56f),
                                  cx + std::cos(a + 0.13f) * (radius * 0.25f), cy + std::sin(a + 0.13f) * (radius * 0.25f));
                ghost.closeSubPath();
                g.setColour(accent.withAlpha(trail == 0 ? 0.08f : 0.16f));
                g.fillPath(ghost);
            }

            // Main Illuminated 3D Rotor Blade
            const float a2 = baseA + 0.28f;
            juce::Path blade;
            blade.startNewSubPath(cx + std::cos(baseA) * (radius * 0.25f), cy + std::sin(baseA) * (radius * 0.25f));
            blade.quadraticTo(cx + std::cos(baseA + 0.16f) * (radius * 0.62f), cy + std::sin(baseA + 0.16f) * (radius * 0.62f),
                              cx + std::cos(a2) * (radius * 0.93f), cy + std::sin(a2) * (radius * 0.93f));
            blade.lineTo(cx + std::cos(a2 + 0.16f) * (radius * 0.93f), cy + std::sin(a2 + 0.16f) * (radius * 0.93f));
            blade.quadraticTo(cx + std::cos(baseA + 0.22f) * (radius * 0.56f), cy + std::sin(baseA + 0.22f) * (radius * 0.56f),
                              cx + std::cos(baseA + 0.13f) * (radius * 0.25f), cy + std::sin(baseA + 0.13f) * (radius * 0.25f));
            blade.closeSubPath();

            g.setColour(accent.withAlpha(0.36f));
            g.fillPath(blade);
            g.setColour(accent.withAlpha(0.26f));
            g.strokePath(blade, juce::PathStrokeType(3.2f));
            g.setColour(accent);
            g.strokePath(blade, juce::PathStrokeType(1.3f));
        }

        // Brushed Titanium Multi-Bolt Center Spinner Hub
        juce::ColourGradient hubGrad(juce::Colour(0xff475569), cx - 6.0f, cy - 6.0f,
                                     juce::Colour(0xff040705), cx + 14.0f, cy + 14.0f, true);
        g.setGradientFill(hubGrad);
        g.fillEllipse(cx - 17.5f, cy - 17.5f, 35.0f, 35.0f);
        g.setColour(accent);
        g.drawEllipse(cx - 17.5f, cy - 17.5f, 35.0f, 35.0f, 1.8f);

        g.setColour(juce::Colour(0xffcbd5e1).withAlpha(0.60f));
        for (int b = 0; b < 6; ++b)
        {
            const float ba = rotorAngle + static_cast<float>(b) * (juce::MathConstants<float>::twoPi / 6.0f);
            g.fillEllipse(cx + std::cos(ba) * 11.0f - 1.3f, cy + std::sin(ba) * 11.0f - 1.3f, 2.6f, 2.6f);
        }
        g.setColour(accent);
        g.fillEllipse(cx - 5.5f, cy - 5.5f, 11.0f, 11.0f);

        // 2. Live CRT Oscilloscope + Spectrum Display
        const float sx = 572.0f;
        const float sy = 172.0f;
        const float sw = 476.0f;
        const float sh = 158.0f;

        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff041209), sx, sy, juce::Colour(0xff010603), sx, sy + sh, false));
        g.fillRoundedRectangle(sx, sy, sw, sh, 6.0f);

        // 8x4 CRT Graticule Grid
        g.setColour(accent.withAlpha(0.11f));
        for (int hg = 1; hg < 4; ++hg)
            g.drawHorizontalLine(static_cast<int>(sy + sh * (static_cast<float>(hg) / 4.0f)), sx + 4.0f, sx + sw - 4.0f);
        for (int vg = 1; vg < 8; ++vg)
            g.drawVerticalLine(static_cast<int>(sx + sw * (static_cast<float>(vg) / 8.0f)), sy + 4.0f, sy + sh - 4.0f);

        std::array<float, 64> scope {};
        processor.copyScopeSamples(scope);

        const int bars = 32;
        const float barW = (sw - 16.0f) / static_cast<float>(bars);
        for (int b = 0; b < bars; ++b)
        {
            const float sVal = std::fabs(scope[static_cast<size_t>(b * 2)]) * 1.4f + env * 0.12f;
            const float mag = juce::jlimit(0.04f, 0.90f, sVal);
            const float bh = mag * (sh - 20.0f);
            const float bx = sx + 8.0f + static_cast<float>(b) * barW;
            const float by = sy + sh - 6.0f - bh;

            g.setColour(accent.withAlpha(0.32f + mag * 0.56f));
            g.fillRect(bx + 1.5f, by, std::max(3.0f, barW - 3.0f), bh);
        }

        juce::Path wave;
        for (int i = 0; i < 64; ++i)
        {
            const float px = sx + 8.0f + (static_cast<float>(i) / 63.0f) * (sw - 16.0f);
            const float py = sy + sh * 0.45f - juce::jlimit(-0.95f, 0.95f, scope[static_cast<size_t>(i)]) * (sh * 0.36f);
            if (i == 0) wave.startNewSubPath(px, py);
            else wave.lineTo(px, py);
        }
        g.setColour(accent.withAlpha(0.30f));
        g.strokePath(wave, juce::PathStrokeType(4.6f));
        g.setColour(accent);
        g.strokePath(wave, juce::PathStrokeType(1.8f));

        // Diagonal CRT Glass Sheen
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(juce::Rectangle<float>(sx, sy, sw, sh).toNearestInt());
            juce::Path glass;
            glass.startNewSubPath(sx, sy);
            glass.lineTo(sx + sw * 0.46f, sy);
            glass.lineTo(sx + sw * 0.14f, sy + sh);
            glass.lineTo(sx, sy + sh);
            glass.closeSubPath();
            g.setColour(juce::Colours::white.withAlpha(0.032f));
            g.fillPath(glass);
        }

        g.setColour(accent.withAlpha(0.30f));
        g.drawRoundedRectangle(sx, sy, sw, sh, 6.0f, 1.1f);

        // 3. Vertical 0 dB / -3 dB Dual Stereo LED VU Meter Column
        const float vuL = processor.getPeakL();
        const float vuR = processor.getPeakR();
        g.setColour(juce::Colour(0xff020905));
        g.fillRoundedRectangle(1056.0f, sy, 58.0f, sh, 4.0f);
        g.setColour(accent.withAlpha(0.30f));
        g.drawRoundedRectangle(1056.0f, sy, 58.0f, sh, 4.0f, 1.1f);

        for (int seg = 0; seg < 14; ++seg)
        {
            const float thresh = static_cast<float>(seg + 1) / 14.0f;
            const float ly = sy + sh - 14.0f - static_cast<float>(seg) * 10.4f;
            const juce::Colour ledCol = (seg >= 12) ? juce::Colour(0xffef4444) : (seg >= 9) ? juce::Colour(0xfffacc15) : accent;

            auto drawLed = [&](float lx, bool lit)
            {
                if (lit)
                {
                    g.setColour(ledCol.withAlpha(0.28f));
                    g.fillRect(lx - 1.5f, ly - 1.5f, 15.0f, 11.0f);
                }
                g.setColour(lit ? ledCol : juce::Colour(0xff142018));
                g.fillRect(lx, ly, 12.0f, 8.0f);
                g.setColour(juce::Colours::white.withAlpha(lit ? 0.30f : 0.04f));
                g.fillRect(lx, ly, 12.0f, 2.0f);
            };

            drawLed(1062.0f, vuL >= thresh * 0.7f);
            drawLed(1077.0f, vuR >= thresh * 0.7f);
        }
        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText("0dB", 1091, static_cast<int>(sy + 12.0f), 22, 12, juce::Justification::centredLeft);
        g.drawText("-3",  1091, static_cast<int>(sy + sh * 0.45f), 22, 12, juce::Justification::centredLeft);
    }

    void paintBlueRedCapsules(juce::Graphics& g)
    {
        const int routeMode = static_cast<int>(processor.apvts.getRawParameterValue("routingMode")->load());
        const bool isParallel = (routeMode == 0);

        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("SIGNAL CAPSULES", 994, 362, 122, 14, juce::Justification::centred);

        auto drawGlassCapsule = [&](const juce::Rectangle<float>& r, bool lit,
                                    juce::Colour glowCol, juce::Colour topCol, juce::Colour midCol, juce::Colour botCol,
                                    const char* label)
        {
            // Light bounce reflection spilled onto metal chassis underneath active capsule
            if (lit)
            {
                juce::ColourGradient bounce(glowCol.withAlpha(0.45f), r.getCentreX(), r.getBottom() + 4.0f,
                                            glowCol.withAlpha(0.0f), r.getCentreX(), r.getBottom() + 26.0f, true);
                g.setGradientFill(bounce);
                g.fillEllipse(r.getX() - 8.0f, r.getBottom() - 6.0f, r.getWidth() + 16.0f, 26.0f);
            }

            // Recessed chrome/gunmetal socket cradle
            const auto cradle = r.expanded(3.5f, 3.5f);
            g.setColour(juce::Colours::black.withAlpha(0.85f));
            g.fillRoundedRectangle(cradle.translated(0.0f, 2.0f), 25.0f);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff334155), cradle.getCentreX(), cradle.getY(),
                                                   juce::Colour(0xff090d11), cradle.getCentreX(), cradle.getBottom(), false));
            g.fillRoundedRectangle(cradle, 25.0f);

            // Outer ambient halo when active
            if (lit)
            {
                g.setColour(glowCol.withAlpha(0.32f));
                g.drawRoundedRectangle(r.expanded(2.0f), 24.0f, 4.0f);
            }

            // Main 3D glass capsule dome
            juce::ColourGradient dome(topCol, r.getCentreX(), r.getY(),
                                      botCol, r.getCentreX(), r.getBottom(), false);
            dome.addColour(0.38, midCol);
            g.setGradientFill(dome);
            g.fillRoundedRectangle(r, 23.0f);

            // Top specular glass highlight streak
            const juce::Rectangle<float> glint(r.getX() + 12.0f, r.getY() + 4.0f, r.getWidth() - 24.0f, 9.0f);
            g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(lit ? 0.62f : 0.24f), glint.getCentreX(), glint.getY(),
                                                   juce::Colours::white.withAlpha(0.0f), glint.getCentreX(), glint.getBottom(), false));
            g.fillRoundedRectangle(glint, 4.5f);

            g.setColour(lit ? topCol.brighter(0.35f) : midCol.darker(0.35f));
            g.drawRoundedRectangle(r, 23.0f, lit ? 1.8f : 1.0f);

            g.setColour(juce::Colours::white.withAlpha(lit ? 1.0f : 0.58f));
            g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
            g.drawText(label, r.toNearestInt(), juce::Justification::centred);
        };

        drawGlassCapsule(
            blueCapsuleRect, isParallel,
            juce::Colour(0xff3b82f6),
            isParallel ? juce::Colour(0xff93c5fd) : juce::Colour(0xff1e3a8a),
            isParallel ? juce::Colour(0xff2563eb) : juce::Colour(0xff172554),
            isParallel ? juce::Colour(0xff0f2557) : juce::Colour(0xff091126),
            "PARALLEL");

        drawGlassCapsule(
            redCapsuleRect, !isParallel,
            juce::Colour(0xffef4444),
            !isParallel ? juce::Colour(0xfffca5a5) : juce::Colour(0xff7f1d1d),
            !isParallel ? juce::Colour(0xffdc2626) : juce::Colour(0xff450a0a),
            !isParallel ? juce::Colour(0xff5c1010) : juce::Colour(0xff1c0505),
            "SERIAL");
    }

    void paintSequencerStrip(juce::Graphics& g)
    {
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText("16-STEP AIRFLOW SEQUENCER (CLICK STEPS TO CYCLE MODES)", 320, 578, 520, 16, juce::Justification::centredLeft);

        static const char* stepShort[7] = { "OFF", "SOFT", "HARD", "HARD+", "STOP", "REV", "TURBO" };
        static const juce::uint32 stepColors[7] = {
            0xff334155, 0xff0ea5e9, 0xff22c55e, 0xfff59e0b, 0xff1e293b, 0xffa855f7, 0xffef4444
        };

        const int curStep = processor.getAirflowEngine().getCurrentStepIndex();
        const bool seqOn = processor.apvts.getRawParameterValue("seqEnabled")->load() > 0.5f;

        for (int s = 0; s < 16; ++s)
        {
            const auto r = stepRects[static_cast<size_t>(s)];
            const int stVal = juce::jlimit(0, 6, static_cast<int>(processor.apvts.getRawParameterValue("step_" + juce::String(s))->load()));
            const bool isHead = seqOn && (s == curStep);
            const juce::Colour col(stepColors[stVal]);

            g.setGradientFill(juce::ColourGradient(col.withAlpha(isHead ? 0.62f : 0.30f), r.getCentreX(), r.getY(),
                                                   col.withAlpha(isHead ? 0.34f : 0.14f), r.getCentreX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(isHead ? juce::Colours::white : col.withAlpha(0.88f));
            g.drawRoundedRectangle(r, 4.0f, isHead ? 1.8f : 1.0f);

            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText("S" + juce::String(s + 1), r.toNearestInt().withTrimmedBottom(18), juce::Justification::centred);
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText(stepShort[stVal], r.toNearestInt().withTrimmedTop(15), juce::Justification::centred);
        }
    }

    void paintKeybed(juce::Graphics& g, juce::Colour accent)
    {
        const float kbX = 16.0f;
        const float kbY = 658.0f;
        const float kbW = 1108.0f;
        const float kbH = 70.0f;
        const float whiteW = kbW / 14.0f;

        // Felt strip above keys
        g.setColour(accent.withAlpha(0.45f));
        g.fillRect(kbX, kbY - 2.0f, kbW, 2.0f);

        static const int whiteSemis[7] = { 0, 2, 4, 5, 7, 9, 11 };
        static const int blackSemis[5] = { 1, 3, 6, 8, 10 };
        static const int blackAfterWhite[5] = { 0, 1, 3, 4, 5 };

        for (int i = 0; i < 14; ++i)
        {
            const int midi = 48 + (i / 7) * 12 + whiteSemis[i % 7];
            const bool pressed = processor.getKeyboardState().isNoteOn(1, midi);
            const juce::Rectangle<float> wr(kbX + static_cast<float>(i) * whiteW, kbY, whiteW - 2.0f, kbH);

            const juce::Colour keyTop = pressed ? accent.interpolatedWith(juce::Colours::white, 0.45f) : juce::Colour(0xfff1f5f9);
            const juce::Colour keyBot = pressed ? accent : juce::Colour(0xffcbd5e1);
            g.setGradientFill(juce::ColourGradient(keyTop, wr.getCentreX(), wr.getY(), keyBot, wr.getCentreX(), wr.getBottom(), false));
            g.fillRoundedRectangle(wr, 4.0f);

            g.setColour(juce::Colour(0xff090d0a));
            g.drawRoundedRectangle(wr, 4.0f, 1.0f);

            if (i % 7 == 0)
            {
                g.setColour(juce::Colour(0xff475569));
                g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
                g.drawText("C" + juce::String(3 + i / 7), wr.toNearestInt().withTrimmedTop(48), juce::Justification::centred);
            }
        }

        for (int oct = 0; oct < 2; ++oct)
        {
            for (int b = 0; b < 5; ++b)
            {
                const int midi = 48 + oct * 12 + blackSemis[b];
                const bool pressed = processor.getKeyboardState().isNoteOn(1, midi);
                const int whiteIdx = oct * 7 + blackAfterWhite[b];
                const float bx = kbX + (static_cast<float>(whiteIdx) + 0.68f) * whiteW;
                const juce::Rectangle<float> br(bx, kbY, whiteW * 0.64f, kbH * 0.58f);

                g.setColour(juce::Colours::black.withAlpha(0.55f));
                g.fillRoundedRectangle(br.translated(1.5f, 2.5f), 3.0f);

                g.setGradientFill(juce::ColourGradient(
                    pressed ? accent.brighter(0.2f) : juce::Colour(0xff334155), br.getCentreX(), br.getY(),
                    pressed ? accent.darker(0.3f) : juce::Colour(0xff070b08), br.getCentreX(), br.getBottom(), false));
                g.fillRoundedRectangle(br, 3.0f);

                g.setColour(juce::Colours::white.withAlpha(0.18f));
                g.fillRect(br.getX() + 3.0f, br.getY() + 2.0f, br.getWidth() - 6.0f, 2.0f);

                g.setColour(juce::Colour(0xff1e293b));
                g.drawRoundedRectangle(br, 3.0f, 1.0f);
            }
        }
    }

    void timerCallback() override
    {
        const float env = processor.getAirflowEngine().getCurrentPressureEnvelope();
        const int curFan = static_cast<int>(processor.apvts.getRawParameterValue("fanMode")->load());
        const float dir = (curFan == 4) ? -1.0f : 1.0f;
        rotorAngle += (0.14f + env * 0.24f) * dir;

        if (testLoopActive)
        {
            ++testTickCounter;
            const float bpm = processor.apvts.getRawParameterValue("seqBpm")->load();
            const int ticksPerNote = std::max(5, static_cast<int>(std::round((60.0f / bpm) * 30.0f)));
            if (testTickCounter >= ticksPerNote)
            {
                testTickCounter = 0;
                static const int melody[8] = { 62, 65, 69, 67, 64, 60, 62, 74 };
                if (testLeadMidi >= 0)
                    processor.getKeyboardState().noteOff(1, testLeadMidi, 0.0f);
                testLeadMidi = melody[testNoteStep % 8];
                ++testNoteStep;
                processor.getKeyboardState().noteOn(1, testLeadMidi, 0.85f);
            }
        }

        repaint();
    }

    TurbineCoreAudioProcessor& processor;
    TurbineLookAndFeel lookAndFeel;
    juce::Image chassisCache;
    int cachedSkinId = -1;

    int activeSkin = 1;
    int activeCategoryFilter = 0;
    int lcdScrollOffset = 0;
    float rotorAngle = 0.0f;
    int activeMouseMidiNote = -1;

    bool testLoopActive = false;
    bool testDroneActive = false;
    int testLeadMidi = -1;
    int testNoteStep = 0;
    int testTickCounter = 0;

    std::array<juce::Rectangle<float>, 3> skinCardRects {};
    std::array<juce::Rectangle<float>, 5> lcdCatRects {};
    std::array<juce::Rectangle<float>, 5> lcdRowRects {};
    std::array<juce::Rectangle<float>, 14> instrumentRects {};
    std::array<juce::Rectangle<float>, 6> fanModeRects {};
    std::array<juce::Rectangle<float>, 16> stepRects {};
    juce::Rectangle<float> blueCapsuleRect {};
    juce::Rectangle<float> redCapsuleRect {};

    juce::TextButton presetPrevBtn, presetNextBtn;
    juce::TextButton persBeautifulBtn, persFuturisticBtn, persAggressiveBtn;
    juce::TextButton testLoopBtn;

    juce::TextButton seqToggleBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> seqToggleAttachment;
    juce::Slider bpmSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bpmAttachment;

    KnobUnit pressureKnob, turbulenceKnob, breathKnob, driftKnob, cutoffKnob, resKnob, rpmKnob, masterKnob;
    KnobUnit driveKnob, crystalKnob, subKnob, cycloneKnob, delayKnob, reverbKnob, voxKnob;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineCoreEditor)
};

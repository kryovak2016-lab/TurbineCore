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

        // Calibrated tick collar
        for (int t = 0; t <= 10; ++t)
        {
            const float norm = static_cast<float>(t) / 10.0f;
            const float ta = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const float r1 = radius + 2.0f;
            const float r2 = radius + 5.5f;
            g.setColour(norm <= sliderPosProportional ? accent.withAlpha(0.9f) : juce::Colour(0xff1f2937));
            g.drawLine(cx + std::cos(ta) * r1, cy + std::sin(ta) * r1,
                       cx + std::cos(ta) * r2, cy + std::sin(ta) * r2, 1.3f);
        }

        // Recessed dark LED channel
        juce::Path trackArc;
        trackArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff050a07));
        g.strokePath(trackArc, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Glowing active phosphor arc
        if (sliderPosProportional > 0.002f)
        {
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
            g.setColour(accent.withAlpha(0.28f));
            g.strokePath(valArc, juce::PathStrokeType(6.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(accent);
            g.strokePath(valArc, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Knurled dark hardware rotor cap
        const float capR = radius * 0.75f;
        juce::ColourGradient capGrad(
            juce::Colour(0xff374151), cx - capR * 0.4f, cy - capR * 0.5f,
            juce::Colour(0xff050806), cx + capR * 0.5f, cy + capR * 0.6f, true);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        g.setColour(juce::Colour(0xff64748b).withAlpha(0.45f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.1f);

        // Glowing pointer notch
        const float pa = angle - juce::MathConstants<float>::halfPi;
        g.setColour(slider.isMouseOverOrDragging() ? juce::Colours::white : accent);
        g.drawLine(cx + std::cos(pa) * (capR * 0.25f),
                   cy + std::sin(pa) * (capR * 0.25f),
                   cx + std::cos(pa) * (capR - 2.0f),
                   cy + std::sin(pa) * (capR - 2.0f), 2.3f);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& btn, const juce::Colour&,
                              bool isMouseOver, bool isButtonDown) override
    {
        auto bounds = btn.getLocalBounds().toFloat().reduced(0.5f);
        const bool toggled = btn.getToggleState();
        const auto accent = getAccentColour();

        juce::Colour fill = toggled ? accent.withAlpha(0.24f) : juce::Colour(0xff0b130d);
        if (isButtonDown) fill = fill.brighter(0.2f);
        else if (isMouseOver) fill = fill.brighter(0.1f);

        g.setColour(fill);
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(toggled ? accent : juce::Colour(0xff29352d));
        g.drawRoundedRectangle(bounds, 4.0f, 1.1f);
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

        // Military Tactical Hull Background
        const juce::Colour bgTop = (activeSkin == 1) ? juce::Colour(0xff0b140d)
                                 : (activeSkin == 2) ? juce::Colour(0xff180d07)
                                                     : juce::Colour(0xff091324);
        const juce::Colour bgBot = (activeSkin == 1) ? juce::Colour(0xff020503)
                                 : (activeSkin == 2) ? juce::Colour(0xff080402)
                                                     : juce::Colour(0xff030710);
        g.setGradientFill(juce::ColourGradient(bgTop, 0.0f, 0.0f, bgBot, 0.0f, static_cast<float>(getHeight()), false));
        g.fillAll();

        // Outer Machined Bezel + Corner Bolts
        g.setColour(accent.withAlpha(0.42f));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(6.0f), 10.0f, 1.5f);
        drawRackScrew(g, 18.0f, 18.0f);
        drawRackScrew(g, static_cast<float>(getWidth()) - 18.0f, 18.0f);
        drawRackScrew(g, 18.0f, static_cast<float>(getHeight()) - 18.0f);
        drawRackScrew(g, static_cast<float>(getWidth()) - 18.0f, static_cast<float>(getHeight()) - 18.0f);

        // Top Title Plate
        g.setColour(accent);
        g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
        g.drawText("TURBINE", 32, 16, 150, 26, juce::Justification::centredLeft);
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText("BY DR.KRYOVAK", 32, 40, 150, 16, juce::Justification::centredLeft);

        // 2-Column Green Phosphor LCD Preset Matrix (Top Left-Center)
        paintLcdPresetMatrix(g);

        // Top-Right SKIN LOAD 3-Thumbnail Picker
        paintSkinLoadCards(g);

        // Personality & Audition Area
        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("PERSONALITY MORPH", 844, 108, 170, 14, juce::Justification::centredLeft);

        // Left Console: 14 Wind Instruments + 6 Fan Modes
        drawPanelBox(g, 16.0f, 146.0f, 344.0f, 412.0f, accent);
        g.setColour(accent);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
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
            g.setColour(sel ? accent.withAlpha(0.24f) : juce::Colour(0xff0b120d).withAlpha(0.90f));
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(sel ? accent : juce::Colour(0xff1e2923));
            g.drawRoundedRectangle(r, 4.0f, sel ? 1.4f : 1.0f);
            g.setColour(sel ? juce::Colours::white : juce::Colour(0xffcbd5e1));
            g.setFont(juce::FontOptions(11.0f, sel ? juce::Font::bold : juce::Font::plain));
            g.drawText(instNames[i], r.toNearestInt(), juce::Justification::centred);
        }

        g.setColour(juce::Colour(0xffcbd5e1));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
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
            g.setColour(sel ? amber.withAlpha(0.24f) : juce::Colour(0xff0b120d).withAlpha(0.90f));
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(sel ? amber : juce::Colour(0xff1e2923));
            g.drawRoundedRectangle(r, 4.0f, sel ? 1.4f : 1.0f);
            g.setColour(sel ? juce::Colour(0xfffef3c7) : juce::Colour(0xff94a3b8));
            g.setFont(juce::FontOptions(10.5f, sel ? juce::Font::bold : juce::Font::plain));
            g.drawText(fanNames[i], r.toNearestInt(), juce::Justification::centred);
        }

        // Center-Right Top HUD: Bolted Hazard Turbine + Scope + Tall Dual 0dB LED Meters
        drawPanelBox(g, 370.0f, 146.0f, 754.0f, 198.0f, accent);
        paintVisualizerHud(g, accent, secondary, instNames[juce::jlimit(0, 13, curInst)]);

        // Center-Right Bottom: Dual Machined Knob Bank
        drawPanelBox(g, 370.0f, 352.0f, 608.0f, 206.0f, accent);
        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("TURBINE & AIRFLOW CONTROLS", 384, 358, 260, 14, juce::Justification::centredLeft);
        g.drawText("SPATIAL, SUB & MODULATION", 384, 456, 260, 14, juce::Justification::centredLeft);

        // Far-Right Capsule Module: Iconic Glossy Blue & Red Hardware Switches
        drawPanelBox(g, 986.0f, 352.0f, 138.0f, 206.0f, accent);
        paintBlueRedCapsules(g);

        // Bottom-Upper Strip: Clickable 16-Step Airflow Sequencer
        drawPanelBox(g, 16.0f, 566.0f, 1108.0f, 84.0f, accent);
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

        // 15 Rotary Knobs inside Center-Right Bank (width 608 -> 8 knobs * 74px)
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
        blueCapsuleRect = juce::Rectangle<float>(1002.0f, 396.0f, 106.0f, 44.0f);
        redCapsuleRect  = juce::Rectangle<float>(1002.0f, 468.0f, 106.0f, 44.0f);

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

    void drawRackScrew(juce::Graphics& g, float cx, float cy)
    {
        g.setColour(juce::Colour(0xff334155));
        g.fillEllipse(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);
        g.setColour(juce::Colour(0xff090d16));
        g.drawEllipse(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f, 1.0f);
        g.drawLine(cx - 3.0f, cy - 2.0f, cx + 3.0f, cy + 2.0f, 1.2f);
    }

    void drawPanelBox(juce::Graphics& g, float x, float y, float w, float h, juce::Colour accent)
    {
        const juce::Colour panelBg = (activeSkin == 1) ? juce::Colour(0xff050c07)
                                   : (activeSkin == 2) ? juce::Colour(0xff140a06)
                                                       : juce::Colour(0xff060e1c);
        g.setColour(panelBg.withAlpha(0.94f));
        g.fillRoundedRectangle(x, y, w, h, 8.0f);
        g.setColour(accent.withAlpha(0.26f));
        g.drawRoundedRectangle(x, y, w, h, 8.0f, 1.1f);
    }

    void paintLcdPresetMatrix(juce::Graphics& g)
    {
        const juce::Rectangle<float> lcdFrame(186.0f, 14.0f, 374.0f, 124.0f);
        g.setColour(juce::Colour(0xff021106));
        g.fillRoundedRectangle(lcdFrame, 6.0f);
        g.setColour(juce::Colour(0xff22c55e).withAlpha(0.50f));
        g.drawRoundedRectangle(lcdFrame, 6.0f, 1.3f);

        // Category column divider
        g.setColour(juce::Colour(0xff22c55e).withAlpha(0.22f));
        g.drawLine(284.0f, 18.0f, 284.0f, 110.0f, 1.0f);
        g.drawLine(190.0f, 111.0f, 554.0f, 111.0f, 1.0f);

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
            g.setColour(sel ? juce::Colour(0xff86efac) : juce::Colour(0xff22c55e).withAlpha(0.70f));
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
                g.setColour(juce::Colour(0xff4ade80));
                g.fillRoundedRectangle(rowRect, 3.0f);
            }
            g.setColour(isCur ? juce::Colour(0xff021006) : juce::Colour(0xff4ade80).withAlpha(0.88f));
            g.setFont(juce::FontOptions(11.0f, isCur ? juce::Font::bold : juce::Font::plain));
            g.drawText(allPresets[static_cast<size_t>(pIdx)].name,
                       rowRect.toNearestInt().reduced(5, 0),
                       juce::Justification::centredLeft, true);
        }

        // Bold Active Preset Readout Footer inside LCD
        const int safeIdx = juce::jlimit(0, static_cast<int>(allPresets.size()) - 1, curIdx);
        g.setColour(juce::Colour(0xff86efac));
        g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
        g.drawText(juce::String(allPresets[static_cast<size_t>(safeIdx)].name).toUpperCase(),
                   194, 113, 310, 22, juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xff22c55e).withAlpha(0.80f));
        g.setFont(juce::FontOptions(10.0f));
        g.drawText(juce::String(safeIdx + 1) + "/19", 506, 114, 48, 20, juce::Justification::centredRight);
    }

    void paintSkinLoadCards(juce::Graphics& g)
    {
        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("SKIN LOAD", 574, 14, 160, 14, juce::Justification::centredLeft);

        static const char* skinNames[3] = { "P43 NVG", "AMBER", "RADAR BLUE" };
        static const juce::uint32 skinCols[3] = { 0xff4ade80, 0xfff59e0b, 0xff38bdf8 };
        static const juce::uint32 skinBgs[3]  = { 0xff061509, 0xff1c0e05, 0xff061324 };

        for (int i = 0; i < 3; ++i)
        {
            const auto r = skinCardRects[static_cast<size_t>(i)];
            const bool sel = (activeSkin == i + 1);
            const juce::Colour sc(skinCols[i]);

            g.setColour(juce::Colour(skinBgs[i]));
            g.fillRoundedRectangle(r, 5.0f);
            g.setColour(sel ? sc : juce::Colour(0xff334155));
            g.drawRoundedRectangle(r, 5.0f, sel ? 1.8f : 1.0f);

            // Miniature stylized turbine artwork inside thumbnail
            const float mcx = r.getCentreX();
            const float mcy = r.getY() + 36.0f;
            g.setColour(sc.withAlpha(0.32f));
            g.fillEllipse(mcx - 20.0f, mcy - 20.0f, 40.0f, 40.0f);
            g.setColour(sc);
            g.drawEllipse(mcx - 20.0f, mcy - 20.0f, 40.0f, 40.0f, 1.4f);
            for (int b = 0; b < 6; ++b)
            {
                const float ba = static_cast<float>(b) * (juce::MathConstants<float>::twoPi / 6.0f);
                g.drawLine(mcx, mcy, mcx + std::cos(ba) * 18.0f, mcy + std::sin(ba) * 18.0f, 1.5f);
            }

            g.setColour(sel ? sc : juce::Colour(0xff94a3b8));
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText(skinNames[i], r.toNearestInt().withTrimmedTop(74), juce::Justification::centred);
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

        // Heavy Bolted Metal Turbine Housing + Hazard Ring
        const float cx = 472.0f;
        const float cy = 246.0f;
        const float radius = 66.0f;
        const float boxHalf = 82.0f;

        g.setColour(juce::Colour(0xff0b110d));
        g.fillRoundedRectangle(cx - boxHalf, cy - boxHalf, boxHalf * 2.0f, boxHalf * 2.0f, 8.0f);
        g.setColour(juce::Colour(0xff334155));
        g.drawRoundedRectangle(cx - boxHalf, cy - boxHalf, boxHalf * 2.0f, boxHalf * 2.0f, 8.0f, 1.4f);

        drawRackScrew(g, cx - boxHalf + 9.0f, cy - boxHalf + 9.0f);
        drawRackScrew(g, cx + boxHalf - 9.0f, cy - boxHalf + 9.0f);
        drawRackScrew(g, cx - boxHalf + 9.0f, cy + boxHalf - 9.0f);
        drawRackScrew(g, cx + boxHalf - 9.0f, cy + boxHalf - 9.0f);

        // Hazard Stripe Collar Ring
        const juce::Colour hazardCol = (activeSkin == 3) ? juce::Colour(0xff0284c7) : juce::Colour(0xffca8a04);
        for (int seg = 0; seg < 24; ++seg)
        {
            const float a1 = static_cast<float>(seg) * (juce::MathConstants<float>::twoPi / 24.0f);
            const float a2 = a1 + 0.14f;
            juce::Path arcSeg;
            arcSeg.addCentredArc(cx, cy, radius + 6.0f, radius + 6.0f, 0.0f, a1, a2, true);
            g.setColour((seg % 2 == 0) ? hazardCol.withAlpha(0.75f) : juce::Colour(0xff090d0a));
            g.strokePath(arcSeg, juce::PathStrokeType(6.0f));
        }

        // CARRIER / MODULATOR Engraved Arc Labels
        g.setColour(juce::Colour(0xffcbd5e1).withAlpha(0.75f));
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText("CARRIER", static_cast<int>(cx - boxHalf), static_cast<int>(cy - radius - 14.0f), 74, 12, juce::Justification::centred);
        g.drawText("MODULATOR", static_cast<int>(cx + 8.0f), static_cast<int>(cy - radius - 14.0f), 74, 12, juce::Justification::centred);

        // Luminous Phosphor Rotor Aura
        juce::ColourGradient glow(accent.withAlpha(0.30f + env * 0.30f), cx, cy,
                                  secondary.withAlpha(0.03f), cx + radius, cy + radius, true);
        g.setGradientFill(glow);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        // Curved Blades + Motion Blur Ghost Trail
        const int bladeCount = 9;
        for (int i = 0; i < bladeCount; ++i)
        {
            const float a = rotorAngle + static_cast<float>(i) * (juce::MathConstants<float>::twoPi / static_cast<float>(bladeCount));
            const float a2 = a + 0.28f;
            juce::Path blade;
            blade.startNewSubPath(cx + std::cos(a) * (radius * 0.25f), cy + std::sin(a) * (radius * 0.25f));
            blade.quadraticTo(cx + std::cos(a + 0.16f) * (radius * 0.62f), cy + std::sin(a + 0.16f) * (radius * 0.62f),
                              cx + std::cos(a2) * (radius * 0.92f), cy + std::sin(a2) * (radius * 0.92f));
            blade.lineTo(cx + std::cos(a2 + 0.16f) * (radius * 0.92f), cy + std::sin(a2 + 0.16f) * (radius * 0.92f));
            blade.quadraticTo(cx + std::cos(a + 0.22f) * (radius * 0.56f), cy + std::sin(a + 0.22f) * (radius * 0.56f),
                              cx + std::cos(a + 0.13f) * (radius * 0.25f), cy + std::sin(a + 0.13f) * (radius * 0.25f));
            blade.closeSubPath();

            g.setColour(accent.withAlpha(0.28f));
            g.fillPath(blade);
            g.setColour(accent);
            g.strokePath(blade, juce::PathStrokeType(1.3f));
        }

        // Center Hub Cap
        g.setColour(juce::Colour(0xff060a08));
        g.fillEllipse(cx - 17.0f, cy - 17.0f, 34.0f, 34.0f);
        g.setColour(accent);
        g.drawEllipse(cx - 17.0f, cy - 17.0f, 34.0f, 34.0f, 1.8f);
        g.fillEllipse(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);

        // Live Oscilloscope + Spectrum Display
        const float sx = 572.0f;
        const float sy = 172.0f;
        const float sw = 476.0f;
        const float sh = 158.0f;

        g.setColour(juce::Colour(0xff020905));
        g.fillRoundedRectangle(sx, sy, sw, sh, 6.0f);
        g.setColour(accent.withAlpha(0.28f));
        g.drawRoundedRectangle(sx, sy, sw, sh, 6.0f, 1.0f);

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

            g.setColour(accent.withAlpha(0.35f + mag * 0.55f));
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
        g.setColour(accent);
        g.strokePath(wave, juce::PathStrokeType(1.9f));

        // Vertical 0 dB / -3 dB Dual Stereo LED VU Meter Column
        const float vuL = processor.getPeakL();
        const float vuR = processor.getPeakR();
        g.setColour(juce::Colour(0xff020905));
        g.fillRoundedRectangle(1056.0f, sy, 58.0f, sh, 4.0f);
        g.setColour(accent.withAlpha(0.28f));
        g.drawRoundedRectangle(1056.0f, sy, 58.0f, sh, 4.0f, 1.0f);

        for (int seg = 0; seg < 14; ++seg)
        {
            const float thresh = static_cast<float>(seg + 1) / 14.0f;
            const float ly = sy + sh - 14.0f - static_cast<float>(seg) * 10.4f;
            const juce::Colour ledCol = (seg >= 12) ? juce::Colour(0xffef4444) : (seg >= 9) ? juce::Colour(0xfffacc15) : accent;

            g.setColour(vuL >= thresh * 0.7f ? ledCol : juce::Colour(0xff142018));
            g.fillRect(1062.0f, ly, 12.0f, 8.0f);

            g.setColour(vuR >= thresh * 0.7f ? ledCol : juce::Colour(0xff142018));
            g.fillRect(1077.0f, ly, 12.0f, 8.0f);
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

        // Blue Parallel Capsule
        {
            const auto r = blueCapsuleRect;
            juce::ColourGradient grad(
                isParallel ? juce::Colour(0xff93c5fd) : juce::Colour(0xff1e3a8a), r.getCentreX(), r.getY(),
                isParallel ? juce::Colour(0xff1d4ed8) : juce::Colour(0xff0f172a), r.getCentreX(), r.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(r, 22.0f);
            g.setColour(isParallel ? juce::Colour(0xffbfdbfe) : juce::Colour(0xff1e40af));
            g.drawRoundedRectangle(r, 22.0f, isParallel ? 2.0f : 1.0f);
            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
            g.drawText("PARALLEL", r.toNearestInt(), juce::Justification::centred);
        }

        // Red Serial Capsule
        {
            const auto r = redCapsuleRect;
            juce::ColourGradient grad(
                !isParallel ? juce::Colour(0xfffca5a5) : juce::Colour(0xff7f1d1d), r.getCentreX(), r.getY(),
                !isParallel ? juce::Colour(0xffb91c1c) : juce::Colour(0xff1f0909), r.getCentreX(), r.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(r, 22.0f);
            g.setColour(!isParallel ? juce::Colour(0xfffecaca) : juce::Colour(0xff991b1b));
            g.drawRoundedRectangle(r, 22.0f, !isParallel ? 2.0f : 1.0f);
            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
            g.drawText("SERIAL", r.toNearestInt(), juce::Justification::centred);
        }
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

            g.setColour(col.withAlpha(isHead ? 0.55f : 0.25f));
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(isHead ? juce::Colours::white : col.withAlpha(0.85f));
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

        static const int whiteSemis[7] = { 0, 2, 4, 5, 7, 9, 11 };
        static const int blackSemis[5] = { 1, 3, 6, 8, 10 };
        static const int blackAfterWhite[5] = { 0, 1, 3, 4, 5 };

        for (int i = 0; i < 14; ++i)
        {
            const int midi = 48 + (i / 7) * 12 + whiteSemis[i % 7];
            const bool pressed = processor.getKeyboardState().isNoteOn(1, midi);
            const juce::Rectangle<float> wr(kbX + static_cast<float>(i) * whiteW, kbY, whiteW - 2.0f, kbH);

            g.setColour(pressed ? accent.interpolatedWith(juce::Colours::white, 0.35f) : juce::Colour(0xffe2e8f0));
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

                g.setColour(pressed ? accent : juce::Colour(0xff0b110d));
                g.fillRoundedRectangle(br, 3.0f);
                g.setColour(juce::Colour(0xff334155));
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

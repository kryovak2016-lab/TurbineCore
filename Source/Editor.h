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
        if (currentSkin == 2) return juce::Colour(0xffff6a00); // THERMAL PREDATOR white-hot core
        return juce::Colour(0xff38bdf8);                       // Radar Blue
    }

    juce::Colour getSecondaryColour() const noexcept
    {
        if (currentSkin == 1) return juce::Colour(0xff10b981); // Deep NVG Emerald
        if (currentSkin == 2) return juce::Colour(0xffd9480c); // THERMAL PREDATOR ember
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
    int currentSkin = 2;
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

        // ===== PREDATOR THERMAL VISION OVERLAY (skin 2 only) =====
        if (activeSkin == 2)
        {
            const int w = getWidth(), h = getHeight();
            // horizontal scanlines across the whole viewport (the "glasses")
            g.setColour(juce::Colours::black.withAlpha(0.16f));
            for (int y = 0; y < h; y += 3) g.fillRect(0, y, w, 1);
            // moving bright sweep band
            const float sweep = std::fmod(static_cast<float>(juce::Time::getMillisecondCounterHiRes() * 0.04f), static_cast<float>(h));
            g.setColour(juce::Colour(0xff4ade80).withAlpha(0.05f));
            g.fillRect(0, sweep - 40.0f, w, 40.0f);
            // corner vignette
            juce::ColourGradient vig(juce::Colours::transparentBlack, w * 0.5f, h * 0.5f,
                                     juce::Colours::black.withAlpha(0.55f), w * 0.5f, h, true);
            g.setGradientFill(vig);
            g.fillRect(0, 0, w, h);
            // faint green tint over everything = night-vision cast
            g.setColour(juce::Colour(0xff1f8a3a).withAlpha(0.04f));
            g.fillRect(0, 0, w, h);
        }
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

        if (activeSkin == 2)
        {
            // ============ PREDATOR THERMAL COCKPIT CHASSIS ============
            // charred hull gradient
            juce::ColourGradient hullGrad(juce::Colour(0xff0a0605), 0.0f, 0.0f,
                                          juce::Colour(0xff020101), 0.0f, static_cast<float>(h), false);
            hullGrad.addColour(0.45, juce::Colour(0xff060302));
            g.setGradientFill(hullGrad);
            g.fillAll();

            // faint space canopy glow across the top header band
            const float canopyH = 150.0f;
            juce::ColourGradient sky(juce::Colour(0xff071018), 0.0f, 0.0f,
                                     juce::Colour(0xff020101), 0.0f, canopyH, false);
            g.setGradientFill(sky);
            g.fillRect(0, 0, w, canopyH);

            // stars + nebula blooms in thermal palette
            juce::Random crnd(2027);
            for (int i = 0; i < 160; ++i)
            {
                g.setColour((crnd.nextBool() ? juce::Colour(0xff4ade80) : juce::Colours::white)
                            .withAlpha(crnd.nextFloat() * 0.7f));
                g.fillEllipse(crnd.nextFloat() * w, crnd.nextFloat() * canopyH, 1.4f, 1.4f);
            }
            for (int i = 0; i < 4; ++i)
            {
                const float nx = crnd.nextFloat() * w, ny = crnd.nextFloat() * canopyH, nr = 70.f + crnd.nextFloat() * 90.f;
                juce::ColourGradient nb(accent.withAlpha(0.10f), nx, ny, juce::Colours::transparentBlack, nx + nr, ny, true);
                g.setGradientFill(nb);
                g.fillEllipse(nx - nr, ny - nr, nr * 2, nr * 2);
            }
            // thermal planet limb (orange heat disc) top-right behind skin cards
            {
                const float px = w * 0.74f, py = 30.f, pr = 70.f;
                juce::ColourGradient pg(accent.withAlpha(0.55f), px - pr * 0.4f, py - pr * 0.4f,
                                        juce::Colour(0xff020101), px + pr * 0.6f, py + pr * 0.6f, true);
                g.setGradientFill(pg);
                g.fillEllipse(px - pr, py - pr, pr * 2, pr * 2);
            }

            // scorch / burn blooms over the console body
            for (int i = 0; i < 16; ++i)
            {
                const float cx = crnd.nextFloat() * w, cy = canopyH + crnd.nextFloat() * (h - canopyH), r = 40.f + crnd.nextFloat() * 110.f;
                juce::ColourGradient burn(juce::Colours::black.withAlpha(0.7f), cx, cy, juce::Colours::transparentBlack, cx + r, cy, true);
                g.setGradientFill(burn);
                g.fillEllipse(cx - r, cy - r, r * 2, r * 2);
            }
            // rust / heat staining (orange)
            for (int i = 0; i < 10; ++i)
            {
                const float cx = crnd.nextFloat() * w, cy = canopyH + crnd.nextFloat() * (h - canopyH), r = 25.f + crnd.nextFloat() * 70.f;
                juce::ColourGradient rust(accent.withAlpha(0.07f), cx, cy, juce::Colours::transparentBlack, cx + r, cy, true);
                g.setGradientFill(rust);
                g.fillEllipse(cx - r, cy - r, r * 2, r * 2);
            }
            // etched alien glyph traces
            g.setColour(juce::Colour(0xff4ade80).withAlpha(0.16f));
            for (int i = 0; i < 60; ++i)
            {
                const float x = crnd.nextFloat() * w, y = canopyH + crnd.nextFloat() * (h - canopyH);
                g.drawLine(x, y, x + crnd.nextFloat() * 18.f - 9.f, y + crnd.nextFloat() * 18.f - 9.f, 1.f);
            }
        }
        else
        {
            const juce::Colour bgTop = (activeSkin == 1) ? juce::Colour(0xff132016) : juce::Colour(0xff0f1c33);
            const juce::Colour bgMid = (activeSkin == 1) ? juce::Colour(0xff09110b) : juce::Colour(0xff070f1d);
            const juce::Colour bgBot = (activeSkin == 1) ? juce::Colour(0xff030604) : juce::Colour(0xff030710);

            juce::ColourGradient hullGrad(bgTop, 0.0f, 0.0f, bgBot, 0.0f, static_cast<float>(h), false);
            hullGrad.addColour(0.45, bgMid);
            g.setGradientFill(hullGrad);
            g.fillAll();
        }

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
                                 : (activeSkin == 2) ? juce::Colour(0xff160a06)   // charred brown-black
                                                     : juce::Colour(0xff091324);
        const juce::Colour botBg = (activeSkin == 1) ? juce::Colour(0xff030704)
                                 : (activeSkin == 2) ? juce::Colour(0xff050201)   // near black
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

        static const char* skinNames[3] = { "P43 NVG", "THERMAL", "RADAR BLUE" };
        static const juce::uint32 skinCols[3] = { 0xff4ade80, 0xffff6a00, 0xff38bdf8 };
        static const juce::uint32 skinBgsTop[3] = { 0xff0d2213, 0xff2a0e04, 0xff0c1e36 };
        static const juce::uint32 skinBgsBot[3] = { 0xff030905, 0xff0a0301, 0xff030914 };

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

            const juce::Colour hazardCol = (activeSkin == 3) ? juce::Colour(0xff0284c7)
                                       : (activeSkin == 2) ? juce::Colour(0xffeab308)   // THERMAL yellow-black
                                                           : juce::Colour(0xffd9980c);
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
                const float

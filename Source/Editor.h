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
        if (currentSkin == 2) return juce::Colour(0xffff6a00); // THERMAL PREDATOR white-hot
        return juce::Colour(0xff38bdf8);                       // Radar Blue
    }

    juce::Colour getSecondaryColour() const noexcept
    {
        if (currentSkin == 1) return juce::Colour(0xff10b981);
        if (currentSkin == 2) return juce::Colour(0xffd9480c);
        return juce::Colour(0xff0ea5e9);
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

        // contact shadow so the knob sits ON the panel
        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.fillEllipse(cx - radius, cy - radius + 3.0f, radius * 2.0f, radius * 2.0f);

        // 1. Calibrated 16-tick outer ring (lit portion glows)
        for (int t = 0; t <= 16; ++t)
        {
            const float norm = static_cast<float>(t) / 16.0f;
            const float ta = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const float r1 = radius + 2.0f;
            const float r2 = (t % 4 == 0) ? (radius + 6.0f) : (radius + 4.4f);
            const bool lit = norm <= sliderPosProportional;
            g.setColour(lit ? accent.withAlpha(0.95f) : juce::Colour(0xff1e293b));
            g.drawLine(cx + std::cos(ta) * r1, cy + std::sin(ta) * r1,
                       cx + std::cos(ta) * r2, cy + std::sin(ta) * r2, (t % 4 == 0) ? 1.5f : 1.0f);
        }

        // 2. Recessed dark LED channel
        juce::Path trackArc;
        trackArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff030705));
        g.strokePath(trackArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // 3. Dual-pass glowing active phosphor arc + outer bloom
        if (sliderPosProportional > 0.002f)
        {
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
            g.setColour(accent.withAlpha(0.14f));
            g.strokePath(valArc, juce::PathStrokeType(11.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(accent.withAlpha(0.28f));
            g.strokePath(valArc, juce::PathStrokeType(7.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(accent);
            g.strokePath(valArc, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 4. Skirt with top-down light
        const float skirtR = radius * 0.78f;
        juce::ColourGradient skirtGrad(
            juce::Colour(0xff5b6b7d), cx - skirtR * 0.4f, cy - skirtR * 0.7f,
            juce::Colour(0xff070b09), cx + skirtR * 0.5f, cy + skirtR * 0.7f, true);
        g.setGradientFill(skirtGrad);
        g.fillEllipse(cx - skirtR, cy - skirtR, skirtR * 2.0f, skirtR * 2.0f);

        // knurl teeth
        const float knurlIn = skirtR * 0.76f;
        const float knurlOut = skirtR * 0.96f;
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        for (int k = 0; k < 24; ++k)
        {
            const float ka = angle + static_cast<float>(k) * (juce::MathConstants<float>::twoPi / 24.0f);
            g.drawLine(cx + std::cos(ka) * knurlIn, cy + std::sin(ka) * knurlIn,
                       cx + std::cos(ka) * knurlOut, cy + std::sin(ka) * knurlOut, 0.9f);
        }
        g.setColour(juce::Colours::black.withAlpha(0.4f));
        g.drawEllipse(cx - skirtR, cy - skirtR, skirtR * 2.0f, skirtR * 2.0f, 1.0f);

        // 5. Inner cap with specular arc
        const float capR = skirtR * 0.76f;
        juce::ColourGradient capGrad(
            juce::Colour(0xff3a4a5c), cx - capR * 0.45f, cy - capR * 0.5f,
            juce::Colour(0xff040605), cx + capR * 0.55f, cy + capR * 0.6f, true);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.22f));
        g.drawArc(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 3.5f, 5.9f, false, 1.4f);

        // 6. Glowing pointer + halo
        const float pa = angle - juce::MathConstants<float>::halfPi;
        const float px1 = cx + std::cos(pa) * (capR * 0.20f);
        const float py1 = cy + std::sin(pa) * (capR * 0.20f);
        const float px2 = cx + std::cos(pa) * (skirtR - 1.5f);
        const float py2 = cy + std::sin(pa) * (skirtR - 1.5f);
        g.setColour(accent.withAlpha(0.34f));
        g.drawLine(px1, py1, px2, py2, 5.0f);
        g.setColour(slider.isMouseOverOrDragging() ? juce::Colours::white : accent);
        g.drawLine(px1, py1, px2, py2, 2.2f);
        g.setColour(accent);
        g.fillEllipse(px2 - 2.0f, py2 - 2.0f, 4.0f, 4.0f);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& btn, const juce::Colour&,
                              bool isMouseOver, bool isButtonDown) override
    {
        auto bounds = btn.getLocalBounds().toFloat().reduced(0.5f);
        const bool toggled = btn.getToggleState();
        const auto accent = getAccentColour();

        if (toggled)
        {
            g.setColour(accent.withAlpha(0.22f));
            g.fillRoundedRectangle(bounds.expanded(2.5f), 6.0f);
        }

        juce::Colour topCol = toggled ? accent.withAlpha(0.30f) : juce::Colour(0xff141f17);
        juce::Colour botCol = toggled ? accent.withAlpha(0.12f) : juce::Colour(0xff080d0a);
        if (isButtonDown) topCol = topCol.brighter(0.22f);
        else if (isMouseOver) topCol = topCol.brighter(0.10f);

        g.setGradientFill(juce::ColourGradient(topCol, bounds.getCentreX(), bounds.getY(),
                                               botCol, bounds.getCentreX(), bounds.getBottom(), false));
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(toggled ? accent : juce::Colour(0xff334155));
        g.drawRoundedRectangle(bounds, 4.0f, toggled ? 1.3f : 1.0f);
        g.setColour(juce::Colours::white.withAlpha(toggled ? 0.24f : 0.08f));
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

        setupTopButton(persBeautifulBtn, "BEAUTIFUL", [this] { applyPersonalityUi(0); });
        setupTopButton(persFuturisticBtn, "FUTURISTIC", [this] { applyPersonalityUi(1); });
        setupTopButton(persAggressiveBtn, "AGGRESSIVE", [this] { applyPersonalityUi(2); });
        syncPersonalityButtons();

        testLoopBtn.setButtonText("PLAY TEST LOOP");
        testLoopBtn.setClickingTogglesState(true);
        testLoopBtn.onClick = [this] { setTestLoop(testLoopBtn.getToggleState()); };
        addAndMakeVisible(testLoopBtn);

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

        if (!chassisCache.isValid() || chassisCache.getWidth() != getWidth() || chassisCache.getHeight() != getHeight() || cachedSkinId != activeSkin)
            rebuildChassisCache();
        g.drawImageAt(chassisCache, 0, 0);

        // Title plate with bloom
        g.setColour(accent.withAlpha(0.30f));
        g.setFont(juce::FontOptions(21.5f, juce::Font::bold));
        g.drawText("TURBINE", 33, 17, 200, 26, juce::Justification::centredLeft);
        g.setColour(accent);
        g.drawText("TURBINE", 32, 16, 200, 26, juce::Justification::centredLeft);
        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText("BY DR.KRYOVAK", 32, 40, 200, 16, juce::Justification::centredLeft);

        paintLcdPresetMatrix(g);
        paintSkinLoadCards(g);

        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("PERSONALITY MORPH", 844, 108, 170, 14, juce::Justification::centredLeft);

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
            const juce::Colour topC = sel ? accent.withAlpha(0.34f) : juce::Colour(0xff141e17);
            const juce::Colour botC = sel ? accent.withAlpha(0.14f) : juce::Colour(0xff080d0a);
            g.setGradientFill(juce::ColourGradient(topC, r.getCentreX(), r.getY(), botC, r.getCentreX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(sel ? accent : juce::Colour(0xff27352c));
            g.drawRoundedRectangle(r, 4.0f, sel ? 1.4f : 1.0f);
            g.setColour(juce::Colours::white.withAlpha(sel ? 0.26f : 0.06f));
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
            const juce::Colour topC = sel ? amber.withAlpha(0.34f) : juce::Colour(0xff141e17);
            const juce::Colour botC = sel ? amber.withAlpha(0.14f) : juce::Colour(0xff080d0a);
            g.setGradientFill(juce::ColourGradient(topC, r.getCentreX(), r.getY(), botC, r.getCentreX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(sel ? amber : juce::Colour(0xff27352c));
            g.drawRoundedRectangle(r, 4.0f, sel ? 1.4f : 1.0f);
            g.setColour(sel ? juce::Colour(0xfffef3c7) : juce::Colour(0xff94a3b8));
            g.setFont(juce::FontOptions(10.5f, sel ? juce::Font::bold : juce::Font::plain));
            g.drawText(fanNames[i], r.toNearestInt(), juce::Justification::centred);
        }

        paintVisualizerHud(g, accent, secondary, instNames[juce::jlimit(0, 13, curInst)]);

        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("TURBINE & AIRFLOW CONTROLS", 384, 358, 260, 14, juce::Justification::centredLeft);
        g.drawText("SPATIAL, SUB & MODULATION", 384, 456, 260, 14, juce::Justification::centredLeft);

        paintBlueRedCapsules(g);
        paintSequencerStrip(g);
        paintKeybed(g, accent);

        // ===== CINEMATIC OVERLAY (the "glasses") =====
        paintHudChrome(g);
        paintGrainOverlay(g);
    }

    void resized() override
    {
        presetPrevBtn.setBounds(504, 18, 22, 22);
        presetNextBtn.setBounds(530, 18, 22, 22);

        for (int i = 0; i < 3; ++i)
            skinCardRects[static_cast<size_t>(i)] = juce::Rectangle<float>(574.0f + static_cast<float>(i) * 84.0f, 30.0f, 78.0f, 96.0f);

        persBeautifulBtn.setBounds(844, 18, 88, 26);
        persFuturisticBtn.setBounds(936, 18, 92, 26);
        persAggressiveBtn.setBounds(1032, 18, 92, 26);
        testLoopBtn.setBounds(844, 52, 280, 42);

        for (int c = 0; c < 5; ++c)
            lcdCatRects[static_cast<size_t>(c)] = juce::Rectangle<float>(194.0f, 19.0f + static_cast<float>(c) * 18.0f, 88.0f, 17.0f);
        for (int r = 0; r < 5; ++r)
            lcdRowRects[static_cast<size_t>(r)] = juce::Rectangle<float>(288.0f, 19.0f + static_cast<float>(r) * 18.0f, 210.0f, 17.0f);

        for (int i = 0; i < 14; ++i)
        {
            const int col = i % 2, row = i / 2;
            instrumentRects[static_cast<size_t>(i)] = juce::Rectangle<float>(28.0f + static_cast<float>(col) * 162.0f, 174.0f + static_cast<float>(row) * 35.0f, 156.0f, 30.0f);
        }
        for (int i = 0; i < 6; ++i)
        {
            const int col = i % 2, row = i / 2;
            fanModeRects[static_cast<size_t>(i)] = juce::Rectangle<float>(28.0f + static_cast<float>(col) * 162.0f, 442.0f + static_cast<float>(row) * 36.0f, 156.0f, 32.0f);
        }

        const int kx = 378, kw = 74, kh = 84;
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

        blueCapsuleRect = juce::Rectangle<float>(1000.0f, 392.0f, 110.0f, 46.0f);
        redCapsuleRect  = juce::Rectangle<float>(1000.0f, 470.0f, 110.0f, 46.0f);

        seqToggleBtn.setBounds(28, 574, 96, 24);
        bpmSlider.setBounds(132, 574, 175, 24);
        for (int s = 0; s < 16; ++s)
            stepRects[static_cast<size_t>(s)] = juce::Rectangle<float>(28.0f + static_cast<float>(s) * 68.2f, 604.0f, 63.0f, 38.0f);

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
            AudioProcessorEditor::mouseWheelMove(e, wheel);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto pos = e.position;
        for (int i = 0; i < 3; ++i)
            if (skinCardRects[static_cast<size_t>(i)].contains(pos)) { setSkin(i + 1); return; }
        for (int c = 0; c < 5; ++c)
            if (lcdCatRects[static_cast<size_t>(c)].contains(pos)) { activeCategoryFilter = c; lcdScrollOffset = 0; repaint(); return; }
        const auto visible = filteredIndices();
        for (int r = 0; r < 5; ++r)
        {
            const int listIdx = lcdScrollOffset + r;
            if (listIdx < static_cast<int>(visible.size()) && lcdRowRects[static_cast<size_t>(r)].contains(pos)) { selectPreset(visible[static_cast<size_t>(listIdx)]); return; }
        }
        if (blueCapsuleRect.contains(pos))
        {
            if (auto* param = processor.apvts.getParameter("routingMode"))
            { param->beginChangeGesture(); param->setValueNotifyingHost(0.0f); param->endChangeGesture(); }
            repaint(); return;
        }
        if (redCapsuleRect.contains(pos))
        {
            if (auto* param = processor.apvts.getParameter("routingMode"))
            { param->beginChangeGesture(); param->setValueNotifyingHost(1.0f); param->endChangeGesture(); }
            repaint(); return;
        }
        for (int i = 0; i < 14; ++i)
            if (instrumentRects[static_cast<size_t>(i)].contains(pos))
            {
                if (auto* param = processor.apvts.getParameter("instrument"))
                { param->beginChangeGesture(); param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(i))); param->endChangeGesture(); }
                repaint(); return;
            }
        for (int i = 0; i < 6; ++i)
            if (fanModeRects[static_cast<size_t>(i)].contains(pos))
            {
                if (auto* param = processor.apvts.getParameter("fanMode"))
                { param->beginChangeGesture(); param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(i))); param->endChangeGesture(); }
                repaint(); return;
            }
        for (int s = 0; s < 16; ++s)
            if (stepRects[static_cast<size_t>(s)].contains(pos))
            {
                const juce::String paramId = "step_" + juce::String(s);
                if (auto* param = processor.apvts.getParameter(paramId))
                {
                    const int cur = static_cast<int>(processor.apvts.getRawParameterValue(paramId)->load());
                    const int next = (cur + 1) % 7;
                    param->beginChangeGesture(); param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(next))); param->endChangeGesture();
                }
                repaint(); return;
            }
        handleKeyboardPointer(pos);
    }

    void mouseDrag(const juce::MouseEvent& e) override { if (e.position.y >= 656.0f) handleKeyboardPointer(e.position); }
    void mouseUp(const juce::MouseEvent&) override { releaseMouseNote(); }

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

    // ---- shared lighting helpers ----
    static void drawRadialGlow(juce::Graphics& g, float cx, float cy, float r, juce::Colour col)
    {
        if (r <= 0.f) return;
        juce::ColourGradient rg(col, cx, cy, col.withAlpha(0.0f), cx + r, cy, true);
        g.setGradientFill(rg);
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
    }

    static void drawBevel(juce::Graphics& g, const juce::Rectangle<float>& r, float radius, juce::Colour edge)
    {
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawRoundedRectangle(r.translated(0.0f, 1.5f), radius, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawRoundedRectangle(r.translated(0.0f, -0.5f), radius, 1.0f);
        g.setColour(edge.withAlpha(0.25f));
        g.drawRoundedRectangle(r, radius, 1.0f);
    }

    void rebuildChassisCache()
    {
        const int w = std::max(1, getWidth());
        const int h = std::max(1, getHeight());
        chassisCache = juce::Image(juce::Image::ARGB, w, h, true);
        cachedSkinId = activeSkin;
        juce::Graphics g(chassisCache);
        const auto accent = lookAndFeel.getAccentColour();
        const auto secondary = lookAndFeel.getSecondaryColour();

        juce::Colour bgTop, bgMid, bgBot;
        if (activeSkin == 2) { bgTop = juce::Colour(0xff0a0605); bgMid = juce::Colour(0xff060302); bgBot = juce::Colour(0xff020101); }
        else if (activeSkin == 1) { bgTop = juce::Colour(0xff132016); bgMid = juce::Colour(0xff09110b); bgBot = juce::Colour(0xff030604); }
        else { bgTop = juce::Colour(0xff0f1c33); bgMid = juce::Colour(0xff070f1d); bgBot = juce::Colour(0xff030710); }

        juce::ColourGradient hullGrad(bgTop, 0.0f, 0.0f, bgBot, 0.0f, static_cast<float>(h), false);
        hullGrad.addColour(0.45, bgMid);
        g.setGradientFill(hullGrad);
        g.fillAll();

        // canopy / space band
        const float canopyH = 150.0f;
        juce::ColourGradient sky(activeSkin == 2 ? juce::Colour(0xff071018) : bgTop.brighter(0.1f), 0.0f, 0.0f, bgBot, 0.0f, canopyH, false);
        g.setGradientFill(sky);
        g.fillRect(0, 0, w, canopyH);

        juce::Random crnd(2027);
        for (int i = 0; i < 170; ++i)
        {
            g.setColour((crnd.nextBool() ? accent : juce::Colours::white).withAlpha(crnd.nextFloat() * 0.75f));
            g.fillEllipse(crnd.nextFloat() * w, crnd.nextFloat() * canopyH, 1.4f, 1.4f);
        }
        for (int i = 0; i < 5; ++i)
        {
            const float nx = crnd.nextFloat() * w, ny = crnd.nextFloat() * canopyH, nr = 70.f + crnd.nextFloat() * 100.f;
            drawRadialGlow(g, nx, ny, nr, (activeSkin == 2 ? accent : secondary).withAlpha(0.10f));
        }
        // planet limb (thermal = hot disc, others = cool disc)
        {
            const float px = w * 0.74f, py = 26.f, pr = 72.f;
            juce::ColourGradient pg(accent.withAlpha(0.55f), px - pr * 0.4f, py - pr * 0.4f, bgBot, px + pr * 0.6f, py + pr * 0.6f, true);
            g.setGradientFill(pg);
            g.fillEllipse(px - pr, py - pr, pr * 2, pr * 2);
            g.setColour(juce::Colours::white.withAlpha(0.10f));
            g.drawArc(px - pr, py - pr, pr * 2, pr * 2, 3.6f, 5.8f, false, 1.2f);
        }

        // top light pool
        drawRadialGlow(g, w * 0.5f, canopyH * 0.4f, w * 0.6f, juce::Colours::white.withAlpha(0.05f));

        // scorch + rust (skin 2 heavy, others light)
        const int burns = (activeSkin == 2) ? 18 : 8;
        for (int i = 0; i < burns; ++i)
        {
            const float cx = crnd.nextFloat() * w, cy = canopyH + crnd.nextFloat() * (h - canopyH), r = 40.f + crnd.nextFloat() * 120.f;
            drawRadialGlow(g, cx, cy, r, juce::Colours::black.withAlpha(activeSkin == 2 ? 0.7f : 0.4f));
        }
        if (activeSkin == 2)
            for (int i = 0; i < 12; ++i)
            {
                const float cx = crnd.nextFloat() * w, cy = canopyH + crnd.nextFloat() * (h - canopyH), r = 25.f + crnd.nextFloat() * 80.f;
                drawRadialGlow(g, cx, cy, r, secondary.withAlpha(0.08f));
            }

        // brushed micro-grain
        for (int y = 0; y < h; y += 2)
        {
            g.setColour((y % 4 == 0) ? juce::Colours::white.withAlpha(0.014f) : juce::Colours::black.withAlpha(0.06f));
            g.drawHorizontalLine(y, 0.0f, static_cast<float>(w));
        }
        juce::Random grainRng(1987);
        for (int n = 0; n < 2600; ++n)
        {
            g.setColour(grainRng.nextBool() ? juce::Colours::white.withAlpha(0.02f) : juce::Colours::black.withAlpha(0.055f));
            g.fillRect(grainRng.nextFloat() * w, grainRng.nextFloat() * h, 2.0f + grainRng.nextFloat() * 6.0f, 1.0f);
        }

        // alien glyph traces
        g.setColour((activeSkin == 2 ? accent : secondary).withAlpha(0.16f));
        for (int i = 0; i < 70; ++i)
        {
            const float x = crnd.nextFloat() * w, y = canopyH + crnd.nextFloat() * (h - canopyH);
            g.drawLine(x, y, x + crnd.nextFloat() * 18.f - 9.f, y + crnd.nextFloat() * 18.f - 9.f, 1.f);
        }

        // outer armor + rivets
        const auto outerRect = juce::Rectangle<float>(6.0f, 6.0f, static_cast<float>(w) - 12.0f, static_cast<float>(h) - 12.0f);
        g.setColour(juce::Colours::white.withAlpha(0.12f));
        g.drawRoundedRectangle(outerRect, 10.0f, 1.5f);
        g.setColour(accent.withAlpha(0.32f));
        g.drawRoundedRectangle(outerRect.reduced(1.5f), 9.0f, 1.0f);
        for (float rx = 40.0f; rx < w - 30.0f; rx += 64.0f) { drawRackScrew(g, rx, 12.0f, 3.4f); drawRackScrew(g, rx, h - 12.0f, 3.4f); }
        drawRackScrew(g, 18.0f, 18.0f, 5.5f);
        drawRackScrew(g, static_cast<float>(w) - 18.0f, 18.0f, 5.5f);
        drawRackScrew(g, 18.0f, static_cast<float>(h) - 18.0f, 5.5f);
        drawRackScrew(g, static_cast<float>(w) - 18.0f, static_cast<float>(h) - 18.0f, 5.5f);

        // recessed bays with AO
        drawPanelBox(g, 16.0f, 146.0f, 344.0f, 412.0f, accent);
        drawPanelBox(g, 370.0f, 146.0f, 754.0f, 198.0f, accent);
        drawPanelBox(g, 370.0f, 352.0f, 608.0f, 206.0f, accent);
        drawPanelBox(g, 986.0f, 352.0f, 138.0f, 206.0f, accent);
        drawPanelBox(g, 16.0f, 566.0f, 1108.0f, 84.0f, accent);
    }

    std::vector<int> filteredIndices() const
    {
        const auto& all = TurbineParams::getFactoryPresets();
        static const char* catNames[5] = { "ALL", "BEAUTIFUL", "FUTURISTIC", "AGGRESSIVE", "VOX ALIEN" };
        std::vector<int> out;
        for (int i = 0; i < static_cast<int>(all.size()); ++i)
            if (activeCategoryFilter == 0 || std::strcmp(all[static_cast<size_t>(i)].category, catNames[activeCategoryFilter]) == 0)
                out.push_back(i);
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
        unit.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.apvts, paramId, unit.slider);
    }

    void setSkin(int skinId) { activeSkin = skinId; lookAndFeel.setSkin(skinId); chassisCache = juce::Image(); repaint(); }
    void selectPreset(int idx) { processor.loadFactoryPreset(idx); syncPersonalityButtons(); repaint(); }
    void applyPersonalityUi(int mode) { processor.applyPersonality(mode); syncPersonalityButtons(); repaint(); }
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
            if (testLeadMidi >= 0) { processor.getKeyboardState().noteOff(1, testLeadMidi, 0.0f); testLeadMidi = -1; }
            if (testDroneActive) { processor.getKeyboardState().noteOff(1, 50, 0.0f); testDroneActive = false; }
        }
        else { testNoteStep = 0; testTickCounter = 99; processor.getKeyboardState().noteOn(1, 50, 0.65f); testDroneActive = true; }
    }

    void handleKeyboardPointer(juce::Point<float> pos)
    {
        if (pos.y < 658.0f || pos.y > 728.0f || pos.x < 16.0f || pos.x > 1124.0f) { releaseMouseNote(); return; }
        int hitMidi = -1;
        static const int blackSemis[5] = { 1, 3, 6, 8, 10 };
        static const int blackAfterWhite[5] = { 0, 1, 3, 4, 5 };
        static const int whiteSemis[7] = { 0, 2, 4, 5, 7, 9, 11 };
        const float kbX = 16.0f, kbY = 658.0f, kbW = 1108.0f, kbH = 70.0f, whiteW = kbW / 14.0f;
        if (pos.y < kbY + kbH * 0.60f)
        {
            for (int oct = 0; oct < 2 && hitMidi < 0; ++oct)
                for (int b = 0; b < 5; ++b)
                {
                    const int whiteIdx = oct * 7 + blackAfterWhite[b];
                    const float bx = kbX + (static_cast<float>(whiteIdx) + 0.68f) * whiteW;
                    if (juce::Rectangle<float>(bx, kbY, whiteW * 0.64f, kbH * 0.58f).contains(pos)) { hitMidi = 48 + oct * 12 + blackSemis[b]; break; }
                }
        }
        if (hitMidi < 0)
        {
            const int whiteIdx = juce::jlimit(0, 13, static_cast<int>((pos.x - kbX) / whiteW));
            hitMidi = 48 + (whiteIdx / 7) * 12 + whiteSemis[whiteIdx % 7];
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
        { processor.getKeyboardState().noteOff(1, activeMouseMidiNote, 0.0f); activeMouseMidiNote = -1; repaint(); }
    }

    static void drawRackScrew(juce::Graphics& g, float cx, float cy, float r = 4.6f)
    {
        g.setColour(juce::Colours::black.withAlpha(0.85f));
        g.fillEllipse(cx - r, cy - r + 1.0f, r * 2.0f, r * 2.0f);
        juce::ColourGradient sg(juce::Colour(0xff94a3b8), cx - r * 0.35f, cy - r * 0.4f, juce::Colour(0xff0f172a), cx + r * 0.5f, cy + r * 0.5f, true);
        g.setGradientFill(sg);
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xff05080b));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
        g.drawLine(cx - r * 0.55f, cy - r * 0.32f, cx + r * 0.55f, cy + r * 0.32f, 1.2f);
    }

    void drawPanelBox(juce::Graphics& g, float x, float y, float w, float h, juce::Colour accent) const
    {
        const juce::Rectangle<float> r(x, y, w, h);
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(r.translated(1.0f, 2.0f), 8.0f);
        const juce::Colour topBg = (activeSkin == 2) ? juce::Colour(0xff160a06) : (activeSkin == 1) ? juce::Colour(0xff0a150d) : juce::Colour(0xff091324);
        const juce::Colour botBg = (activeSkin == 2) ? juce::Colour(0xff050201) : (activeSkin == 1) ? juce::Colour(0xff030704) : juce::Colour(0xff040811);
        g.setGradientFill(juce::ColourGradient(topBg, x, y, botBg, x, y + h, false));
        g.fillRoundedRectangle(r, 8.0f);
        // inner ambient occlusion at the top recess edge
        juce::ColourGradient ao(juce::Colours::black.withAlpha(0.5f), x, y, juce::Colours::transparentBlack, x, y + 18.0f, false);
        g.setGradientFill(ao);
        g.fillRoundedRectangle(r, 8.0f);
        drawBevel(g, r, 8.0f, accent);
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        g.drawLine(x + 8.0f, y + 1.0f, x + w - 8.0f, y + 1.0f, 1.0f);
    }

    void drawArcText(juce::Graphics& g, const char* text, float cx, float cy, float textRadius, float startAngleRad, float stepRad, juce::Colour col) const
    {
        g.setColour(col);
        g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
        const int len = static_cast<int>(std::strlen(text));
        for (int i = 0; i < len; ++i)
        {
            const float ca = startAngleRad + static_cast<float>(i) * stepRad;
            juce::Graphics::ScopedSaveState ss(g);
            g.addTransform(juce::AffineTransform::rotation(ca, cx, cy));
            g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>(text[i])), static_cast<int>(cx - 6.0f), static_cast<int>(cy - textRadius - 6.0f), 12, 12, juce::Justification::centred);
        }
    }

    void paintLcdPresetMatrix(juce::Graphics& g)
    {
        const juce::Rectangle<float> bezel(182.0f, 12.0f, 382.0f, 128.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1e2922), 182.0f, 12.0f, juce::Colour(0xff070b08), 182.0f, 140.0f, false));
        g.fillRoundedRectangle(bezel, 7.0f);
        drawBevel(g, bezel, 7.0f, juce::Colour(0xff4ade80));
        const juce::Rectangle<float> lcdFrame(188.0f, 16.0f, 370.0f, 120.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff04190a), 188.0f, 16.0f, juce::Colour(0xff010a04), 188.0f, 136.0f, false));
        g.fillRoundedRectangle(lcdFrame, 5.0f);
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(lcdFrame.toNearestInt());
            g.setColour(juce::Colour(0xff4ade80).withAlpha(0.05f));
            for (int sy = static_cast<int>(lcdFrame.getY()); sy < static_cast<int>(lcdFrame.getBottom()); sy += 3)
                g.drawHorizontalLine(sy, lcdFrame.getX(), lcdFrame.getRight());
            // rolling HUD refresh band
            const float band = lcdFrame.getY() + std::fmod(hudSweep, lcdFrame.getHeight());
            g.setColour(juce::Colour(0xff4ade80).withAlpha(0.07f));
            g.fillRect(lcdFrame.getX(), band - 20.0f, lcdFrame.getWidth(), 20.0f);
            juce::Path glassGlint;
            glassGlint.startNewSubPath(lcdFrame.getX(), lcdFrame.getY());
            glassGlint.lineTo(lcdFrame.getX() + 180.0f, lcdFrame.getY());
            glassGlint.lineTo(lcdFrame.getX() + 60.0f, lcdFrame.getBottom());
            glassGlint.lineTo(lcdFrame.getX(), lcdFrame.getBottom());
            glassGlint.closeSubPath();
            g.setColour(juce::Colours::white.withAlpha(0.04f));
            g.fillPath(glassGlint);
        }
        g.setColour(juce::Colour(0xff22c55e).withAlpha(0.5f));
        g.drawRoundedRectangle(lcdFrame, 5.0f, 1.2f);
        drawRackScrew(g, 187.0f, 17.0f, 3.0f);
        drawRackScrew(g, 559.0f, 17.0f, 3.0f);
        drawRackScrew(g, 187.0f, 135.0f, 3.0f);
        drawRackScrew(g, 559.0f, 135.0f, 3.0f);
        g.setColour(juce::Colour(0xff22c55e).withAlpha(0.24f));
        g.drawLine(284.0f, 20.0f, 284.0f, 110.0f, 1.0f);
        g.drawLine(192.0f, 111.0f, 552.0f, 111.0f, 1.0f);

        static const char* catLabels[5] = { "ALL", "BEAUTIFUL", "FUTURISTIC", "AGGRESSIVE", "VOX ALIEN" };
        for (int c = 0; c < 5; ++c)
        {
            const auto r = lcdCatRects[static_cast<size_t>(c)];
            const bool sel = (c == activeCategoryFilter);
            if (sel) { g.setColour(juce::Colour(0xff4ade80).withAlpha(0.22f)); g.fillRoundedRectangle(r, 3.0f); }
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
            if (isCur) { g.setColour(juce::Colour(0xff4ade80).withAlpha(0.25f)); g.fillRoundedRectangle(rowRect.expanded(2.0f, 1.0f), 4.0f); g.setColour(juce::Colour(0xff4ade80)); g.fillRoundedRectangle(rowRect, 3.0f); }
            g.setColour(isCur ? juce::Colour(0xff021006) : juce::Colour(0xff4ade80).withAlpha(0.90f));
            g.setFont(juce::FontOptions(11.0f, isCur ? juce::Font::bold : juce::Font::plain));
            g.drawText(allPresets[static_cast<size_t>(pIdx)].name, rowRect.toNearestInt().reduced(5, 0), juce::Justification::centredLeft, true);
        }
        const int safeIdx = juce::jlimit(0, static_cast<int>(allPresets.size()) - 1, curIdx);
        const juce::String activeTitle = juce::String(allPresets[static_cast<size_t>(safeIdx)].name).toUpperCase();
        g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
        g.setColour(juce::Colour(0xff4ade80).withAlpha(0.35f));
        g.drawText(activeTitle, 195, 114, 310, 22, juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xffbbf7d0));
        g.drawText(activeTitle, 194, 113, 310, 22, juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xff22c55e).withAlpha(0.85f));
        g.setFont(juce::FontOptions(10.0f));
        g.drawText(juce::String(safeIdx + 1) + "/" + juce::String(static_cast<int>(allPresets.size())), 470, 114, 82, 20, juce::Justification::centredRight);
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
            g.setGradientFill(juce::ColourGradient(juce::Colour(skinBgsTop[i]), r.getCentreX(), r.getY(), juce::Colour(skinBgsBot[i]), r.getCentreX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, 6.0f);
            if (sel) { g.setColour(sc.withAlpha(0.22f)); g.drawRoundedRectangle(r.expanded(1.5f), 7.0f, 3.0f); }
            g.setColour(sel ? sc : juce::Colour(0xff334155));
            g.drawRoundedRectangle(r, 6.0f, sel ? 1.8f : 1.0f);
            const float mcx = r.getCentreX(), mcy = r.getY() + 34.0f;
            g.setColour(juce::Colour(0xff090e0b));
            g.fillRoundedRectangle(mcx - 23.0f, mcy - 23.0f, 46.0f, 46.0f, 4.0f);
            g.setColour(sc.withAlpha(0.45f));
            g.drawRoundedRectangle(mcx - 23.0f, mcy - 23.0f, 46.0f, 46.0f, 4.0f, 1.0f);
            g.setColour((i == 2) ? juce::Colour(0xff0ea5e9).withAlpha(0.6f) : juce::Colour(0xffca8a04).withAlpha(0.7f));
            g.drawEllipse(mcx - 19.0f, mcy - 19.0f, 38.0f, 38.0f, 2.2f);
            g.setGradientFill(juce::ColourGradient(sc.withAlpha(0.45f), mcx, mcy, sc.withAlpha(0.02f), mcx + 17.0f, mcy + 17.0f, true));
            g.fillEllipse(mcx - 16.0f, mcy - 16.0f, 32.0f, 32.0f);
            g.setColour(sc);
            for (int b = 0; b < 7; ++b)
            {
                const float ba = static_cast<float>(b) * (juce::MathConstants<float>::twoPi / 7.0f);
                g.drawLine(mcx + std::cos(ba) * 4.0f, mcy + std::sin(ba) * 4.0f, mcx + std::cos(ba + 0.3f) * 15.0f, mcy + std::sin(ba + 0.3f) * 15.0f, 1.6f);
            }
            g.fillEllipse(mcx - 3.5f, mcy - 3.5f, 7.0f, 7.0f);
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
        g.drawText("AIRFLOW " + juce::String(juce::roundToInt(press * 100.0f)) + "% | TURB " + juce::String(juce::roundToInt(turb * 100.0f)) + "%", 850, 152, 260, 14, juce::Justification::centredRight);

        const float cx = 472.0f, cy = 247.0f, radius = 66.0f, boxHalf = 82.0f;
        g.setColour(juce::Colours::black.withAlpha(0.7f));
        g.fillRoundedRectangle(cx - boxHalf + 1.5f, cy - boxHalf + 2.5f, boxHalf * 2.0f, boxHalf * 2.0f, 9.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff19231c), cx - boxHalf, cy - boxHalf, juce::Colour(0xff060a07), cx + boxHalf, cy + boxHalf, false));
        g.fillRoundedRectangle(cx - boxHalf, cy - boxHalf, boxHalf * 2.0f, boxHalf * 2.0f, 9.0f);
        drawBevel(g, juce::Rectangle<float>(cx - boxHalf, cy - boxHalf, boxHalf * 2, boxHalf * 2), 9.0f, accent);
        drawRackScrew(g, cx - boxHalf + 9.5f, cy - boxHalf + 9.5f, 4.2f);
        drawRackScrew(g, cx + boxHalf - 9.5f, cy - boxHalf + 9.5f, 4.2f);
        drawRackScrew(g, cx - boxHalf + 9.5f, cy + boxHalf - 9.5f, 4.2f);
        drawRackScrew(g, cx + boxHalf - 9.5f, cy + boxHalf - 9.5f, 4.2f);

        const float outerCollar = radius + 11.5f, innerCollar = radius + 1.5f;
        {
            juce::Graphics::ScopedSaveState ss(g);
            juce::Path ringClip;
            ringClip.setUsingNonZeroWinding(false);
            ringClip.addEllipse(cx - outerCollar, cy - outerCollar, outerCollar * 2.0f, outerCollar * 2.0f);
            ringClip.addEllipse(cx - innerCollar, cy - innerCollar, innerCollar * 2.0f, innerCollar * 2.0f);
            g.reduceClipRegion(ringClip);
            g.setColour(juce::Colour(0xff0b0e0c));
            g.fillRect(cx - boxHalf, cy - boxHalf, boxHalf * 2.0f, boxHalf * 2.0f);
            const juce::Colour hazardCol = (activeSkin == 3) ? juce::Colour(0xff0284c7) : (activeSkin == 2) ? juce::Colour(0xffeab308) : juce::Colour(0xffd9980c);
            g.setColour(hazardCol.withAlpha(0.86f));
            for (float s = -boxHalf * 2.0f; s < boxHalf * 2.0f; s += 13.0f)
                g.drawLine(cx + s, cy - boxHalf, cx + s + boxHalf * 2.0f, cy + boxHalf, 6.2f);
        }
        g.setColour(juce::Colour(0xff64748b).withAlpha(0.42f));
        g.drawEllipse(cx - outerCollar, cy - outerCollar, outerCollar * 2.0f, outerCollar * 2.0f, 1.3f);
        drawArcText(g, "CARRIER", cx, cy, radius + 6.5f, -0.96f, 0.115f, juce::Colour(0xffe2e8f0).withAlpha(0.76f));
        drawArcText(g, "MODULATOR", cx, cy, radius + 6.5f, 0.14f, 0.105f, juce::Colour(0xffe2e8f0).withAlpha(0.76f));

        // intake bloom
        drawRadialGlow(g, cx, cy, radius * 1.15f, accent.withAlpha(0.18f + env * 0.22f));
        juce::ColourGradient pit(accent.withAlpha(0.30f + env * 0.4f), cx, cy, juce::Colour(0xff010402), cx + radius, cy + radius, true);
        pit.addColour(0.55, secondary.withAlpha(0.16f));
        g.setGradientFill(pit);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        g.setColour(accent.withAlpha(0.14f));
        for (int st = 0; st < 12; ++st)
        {
            const float sa = static_cast<float>(st) * (juce::MathConstants<float>::twoPi / 12.0f);
            g.drawLine(cx + std::cos(sa) * (radius * 0.28f), cy + std::sin(sa) * (radius * 0.28f), cx + std::cos(sa + 0.24f) * (radius * 0.96f), cy + std::sin(sa + 0.24f) * (radius * 0.96f), 1.0f);
        }

        const int bladeCount = 9;
        const int curFan = static_cast<int>(processor.apvts.getRawParameterValue("fanMode")->load());
        const float dir = (curFan == 4) ? -1.0f : 1.0f;
        for (int i = 0; i < bladeCount; ++i)
        {
            const float baseA = rotorAngle + static_cast<float>(i) * (juce::MathConstants<float>::twoPi / static_cast<float>(bladeCount));
            for (int trail = 0; trail < 2; ++trail)
            {
                const float lag = (trail == 0 ? 0.22f : 0.11f) * dir;
                const float a = baseA - lag, a2 = a + 0.28f;
                juce::Path ghost;
                ghost.startNewSubPath(cx + std::cos(a) * (radius * 0.25f), cy + std::sin(a) * (radius * 0.25f));
                ghost.quadraticTo(cx + std::cos(a + 0.16f) * (radius * 0.62f), cy + std::sin(a + 0.16f) * (radius * 0.62f), cx + std::cos(a2) * (radius * 0.92f), cy + std::sin(a2) * (radius * 0.92f));
                ghost.lineTo(cx + std::cos(a2 + 0.16f) * (radius * 0.92f), cy + std::sin(a2 + 0.16f) * (radius * 0.92f));
                ghost.quadraticTo(cx + std::cos(a + 0.22f) * (radius * 0.56f), cy + std::sin(a + 0.22f) * (radius * 0.56f), cx + std::cos(a + 0.13f) * (radius * 0.25f), cy + std::sin(a + 0.13f) * (radius * 0.25f));
                ghost.closeSubPath();
                g.setColour(accent.withAlpha(trail == 0 ? 0.08f : 0.16f));
                g.fillPath(ghost);
            }
            const float a2 = baseA + 0.28f;
            juce::Path blade;
            blade.startNewSubPath(cx + std::cos(baseA) * (radius * 0.25f), cy + std::sin(baseA) * (radius * 0.25f));
            blade.quadraticTo(cx + std::cos(baseA + 0.16f) * (radius * 0.62f), cy + std::sin(baseA + 0.16f) * (radius * 0.62f), cx + std::cos(a2) * (radius * 0.93f), cy + std::sin(a2) * (radius * 0.93f));
            blade.lineTo(cx + std::cos(a2 + 0.16f) * (radius * 0.93f), cy + std::sin(a2 + 0.16f) * (radius * 0.93f));
            blade.quadraticTo(cx + std::cos(baseA + 0.22f) * (radius * 0.56f), cy + std::sin(baseA + 0.22f) * (radius * 0.56f), cx + std::cos(baseA + 0.13f) * (radius * 0.25f), cy + std::sin(baseA + 0.13f) * (radius * 0.25f));
            blade.closeSubPath();
            // per-blade radial shading: bright leading edge -> dark trailing
            juce::ColourGradient bg(
                accent.brighter(0.4f).withAlpha(0.55f), cx + std::cos(baseA) * radius, cy + std::sin(baseA) * radius,
                accent.darker(0.7f).withAlpha(0.35f), cx + std::cos(a2 + 0.16f) * radius, cy + std::sin(a2 + 0.16f) * radius, false);
            g.setGradientFill(bg);
            g.fillPath(blade);
            g.setColour(accent.withAlpha(0.85f));
            g.strokePath(blade, juce::PathStrokeType(1.1f));
        }

        juce::ColourGradient hubGrad(juce::Colour(0xff5b6b7d), cx - 6.0f, cy - 6.0f, juce::Colour(0xff040705), cx + 14.0f, cy + 14.0f, true);
        g.setGradientFill(hubGrad);
        g.fillEllipse(cx - 17.5f, cy - 17.5f, 35.0f, 35.0f);
        g.setColour(accent);
        g.drawEllipse(cx - 17.5f, cy - 17.5f, 35.0f, 35.0f, 1.8f);
        g.setColour(juce::Colour(0xffcbd5e1).withAlpha(0.6f));
        for (int b = 0; b < 6; ++b)
        {
            const float ba = rotorAngle + static_cast<float>(b) * (juce::MathConstants<float>::twoPi / 6.0f);
            g.fillEllipse(cx + std::cos(ba) * 11.0f - 1.3f, cy + std::sin(ba) * 11.0f - 1.3f, 2.6f, 2.6f);
        }
        // heat core + anamorphic streak
        drawRadialGlow(g, cx, cy, 14.0f + env * 14.0f, juce::Colours::white.withAlpha(0.5f + env * 0.4f));
        g.setColour(accent);
        g.fillEllipse(cx - 5.5f, cy - 5.5f, 11.0f, 11.0f);
        juce::ColourGradient streak(juce::Colours::white.withAlpha(0.0f), cx - radius, cy, juce::Colours::white.withAlpha(0.30f + env * 0.3f), cx, cy, false);
        streak.addColour(1.0f, juce::Colours::white.withAlpha(0.0f));
        g.setGradientFill(streak);
        g.fillRect(cx - radius, cy - 1.2f, radius * 2.0f, 2.4f);

        if (activeSkin == 2)
        {
            const juce::Colour ret = juce::Colour(0xff4ade80);
            g.setColour(ret.withAlpha(0.85f));
            g.drawLine(cx - radius - 26.f, cy, cx - radius - 6.f, cy, 1.4f);
            g.drawLine(cx + radius + 6.f, cy, cx + radius + 26.f, cy, 1.4f);
            g.drawLine(cx, cy - radius - 26.f, cx, cy - radius - 6.f, 1.4f);
            g.drawLine(cx, cy + radius + 6.f, cx, cy + radius + 26.f, 1.4f);
            const float br = radius + 18.f, bl = 14.f;
            g.drawLine(cx - br, cy - br, cx - br + bl, cy - br, 1.6f); g.drawLine(cx - br, cy - br, cx - br, cy - br + bl, 1.6f);
            g.drawLine(cx + br, cy - br, cx + br - bl, cy - br, 1.6f); g.drawLine(cx + br, cy - br, cx + br, cy - br + bl, 1.6f);
            g.drawLine(cx - br, cy + br, cx - br + bl, cy + br, 1.6f); g.drawLine(cx - br, cy + br, cx - br, cy + br - bl, 1.6f);
            g.drawLine(cx + br, cy + br, cx + br - bl, cy + br, 1.6f); g.drawLine(cx + br, cy + br, cx + br, cy + br - bl, 1.6f);
            g.setFont(juce::FontOptions(8.0f, juce::Font::bold));
            g.setColour(ret.withAlpha(0.8f));
            g.drawText("LOCK", cx + radius + 8.f, cy - radius - 26.f, 40, 12, juce::Justification::left);
        }

        const float sx = 572.0f, sy = 172.0f, sw = 476.0f, sh = 158.0f;
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff041209), sx, sy, juce::Colour(0xff010603), sx, sy + sh, false));
        g.fillRoundedRectangle(sx, sy, sw, sh, 6.0f);
        g.setColour(accent.withAlpha(0.12f));
        for (int hg = 1; hg < 4; ++hg) g.drawHorizontalLine(static_cast<int>(sy + sh * (static_cast<float>(hg) / 4.0f)), sx + 4.0f, sx + sw - 4.0f);
        for (int vg = 1; vg < 8; ++vg) g.drawVerticalLine(static_cast<int>(sx + sw * (static_cast<float>(vg) / 8.0f)), sy + 4.0f, sy + sh - 4.0f);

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
            g.setColour(accent.withAlpha(0.18f));
            g.fillRect(bx, by - 2.0f, std::max(4.0f, barW - 2.0f), bh + 2.0f);
            g.setColour(accent.withAlpha(0.34f + mag * 0.56f));
            g.fillRect(bx + 1.5f, by, std::max(3.0f, barW - 3.0f), bh);
        }
        juce::Path wave;
        for (int i = 0; i < 64; ++i)
        {
            const float px = sx + 8.0f + (static_cast<float>(i) / 63.0f) * (sw - 16.0f);
            const float py = sy + sh * 0.45f - juce::jlimit(-0.95f, 0.95f, scope[static_cast<size_t>(i)]) * (sh * 0.36f);
            if (i == 0) wave.startNewSubPath(px, py); else wave.lineTo(px, py);
        }
        g.setColour(accent.withAlpha(0.18f));
        g.strokePath(wave, juce::PathStrokeType(6.0f));
        g.setColour(accent.withAlpha(0.40f));
        g.strokePath(wave, juce::PathStrokeType(3.0f));
        g.setColour(accent);
        g.strokePath(wave, juce::PathStrokeType(1.6f));
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(juce::Rectangle<float>(sx, sy, sw, sh).toNearestInt());
            juce::Path glass;
            glass.startNewSubPath(sx, sy);
            glass.lineTo(sx + sw * 0.46f, sy);
            glass.lineTo(sx + sw * 0.14f, sy + sh);
            glass.lineTo(sx, sy + sh);
            glass.closeSubPath();
            g.setColour(juce::Colours::white.withAlpha(0.035f));
            g.fillPath(glass);
        }
        g.setColour(accent.withAlpha(0.32f));
        g.drawRoundedRectangle(sx, sy, sw, sh, 6.0f, 1.1f);

        const float vuL = processor.getPeakL(), vuR = processor.getPeakR();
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
                if (lit) { g.setColour(ledCol.withAlpha(0.30f)); g.fillRect(lx - 2.0f, ly - 2.0f, 16.0f, 12.0f); }
                g.setColour(lit ? ledCol : juce::Colour(0xff142018));
                g.fillRect(lx, ly, 12.0f, 8.0f);
                g.setColour(juce::Colours::white.withAlpha(lit ? 0.32f : 0.04f));
                g.fillRect(lx, ly, 12.0f, 2.0f);
            };
            drawLed(1062.0f, vuL >= thresh * 0.7f);
            drawLed(1077.0f, vuR >= thresh * 0.7f);
        }
        // peak-hold ticks
        auto holdY = [&](float pk) { return sy + sh - 14.0f - (pk * 13.0f) * 10.4f; };
        g.setColour(juce::Colours::white.withAlpha(0.8f));
        g.fillRect(1062.0f, holdY(peakHoldL), 12.0f, 1.5f);
        g.fillRect(1077.0f, holdY(peakHoldR), 12.0f, 1.5f);
        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText("0dB", 1091, static_cast<int>(sy + 12.0f), 22, 12, juce::Justification::centredLeft);
        g.drawText("-3", 1091, static_cast<int>(sy + sh * 0.45f), 22, 12, juce::Justification::centredLeft);
    }

    void paintBlueRedCapsules(juce::Graphics& g)
    {
        const int routeMode = static_cast<int>(processor.apvts.getRawParameterValue("routingMode")->load());
        const bool isParallel = (routeMode == 0);
        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("SIGNAL CAPSULES", 994, 362, 122, 14, juce::Justification::centred);
        auto drawGlassCapsule = [&](const juce::Rectangle<float>& r, bool lit, juce::Colour glowCol, juce::Colour topCol, juce::Colour midCol, juce::Colour botCol, const char* label)
        {
            if (lit)
            {
                juce::ColourGradient bounce(glowCol.withAlpha(0.5f), r.getCentreX(), r.getBottom() + 4.0f, glowCol.withAlpha(0.0f), r.getCentreX(), r.getBottom() + 28.0f, true);
                g.setGradientFill(bounce);
                g.fillEllipse(r.getX() - 10.0f, r.getBottom() - 6.0f, r.getWidth() + 20.0f, 30.0f);
            }
            const auto cradle = r.expanded(3.5f, 3.5f);
            g.setColour(juce::Colours::black.withAlpha(0.85f));
            g.fillRoundedRectangle(cradle.translated(0.0f, 2.0f), 25.0f);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff334155), cradle.getCentreX(), cradle.getY(), juce::Colour(0xff090d11), cradle.getCentreX(), cradle.getBottom(), false));
            g.fillRoundedRectangle(cradle, 25.0f);
            if (lit) { g.setColour(glowCol.withAlpha(0.34f)); g.drawRoundedRectangle(r.expanded(2.0f), 24.0f, 4.0f); }
            juce::ColourGradient dome(topCol, r.getCentreX(), r.getY(), botCol, r.getCentreX(), r.getBottom(), false);
            dome.addColour(0.38, midCol);
            g.setGradientFill(dome);
            g.fillRoundedRectangle(r, 23.0f);
            const juce::Rectangle<float> glint(r.getX() + 12.0f, r.getY() + 4.0f, r.getWidth() - 24.0f, 9.0f);
            g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(lit ? 0.66f : 0.26f), glint.getCentreX(), glint.getY(), juce::Colours::white.withAlpha(0.0f), glint.getCentreX(), glint.getBottom(), false));
            g.fillRoundedRectangle(glint, 4.5f);
            g.setColour(lit ? topCol.brighter(0.35f) : midCol.darker(0.35f));
            g.drawRoundedRectangle(r, 23.0f, lit ? 1.8f : 1.0f);
            g.setColour(juce::Colours::white.withAlpha(lit ? 1.0f : 0.58f));
            g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
            g.drawText(label, r.toNearestInt(), juce::Justification::centred);
        };
        drawGlassCapsule(blueCapsuleRect, isParallel, juce::Colour(0xff3b82f6), isParallel ? juce::Colour(0xff93c5fd) : juce::Colour(0xff1e3a8a), isParallel ? juce::Colour(0xff2563eb) : juce::Colour(0xff172554), isParallel ? juce::Colour(0xff0f2557) : juce::Colour(0xff091126), "PARALLEL");
        drawGlassCapsule(redCapsuleRect, !isParallel, juce::Colour(0xffef4444), !isParallel ? juce::Colour(0xfffca5a5) : juce::Colour(0xff7f1d1d), !isParallel ? juce::Colour(0xffdc2626) : juce::Colour(0xff450a0a), !isParallel ? juce::Colour(0xff5c1010) : juce::Colour(0xff1c0505), "SERIAL");
    }

    void paintSequencerStrip(juce::Graphics& g)
    {
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText("16-STEP AIRFLOW SEQUENCER (CLICK STEPS TO CYCLE MODES)", 320, 578, 520, 16, juce::Justification::centredLeft);
        static const char* stepShort[7] = { "OFF", "SOFT", "HARD", "HARD+", "STOP", "REV", "TURBO" };
        static const juce::uint32 stepColors[7] = { 0xff334155, 0xff0ea5e9, 0xff22c55e, 0xfff59e0b, 0xff1e293b, 0xffa855f7, 0xffef4444 };
        const int curStep = processor.getAirflowEngine().getCurrentStepIndex();
        const bool seqOn = processor.apvts.getRawParameterValue("seqEnabled")->load() > 0.5f;
        for (int s = 0; s < 16; ++s)
        {
            const auto r = stepRects[static_cast<size_t>(s)];
            const int stVal = juce::jlimit(0, 6, static_cast<int>(processor.apvts.getRawParameterValue("step_" + juce::String(s))->load()));
            const bool isHead = seqOn && (s == curStep);
            const juce::Colour col(stepColors[stVal]);
            if (isHead) drawRadialGlow(g, r.getCentreX(), r.getCentreY(), r.getWidth() * 0.9f, col.withAlpha(0.30f));
            g.setGradientFill(juce::ColourGradient(col.withAlpha(isHead ? 0.66f : 0.30f), r.getCentreX(), r.getY(), col.withAlpha(isHead ? 0.36f : 0.14f), r.getCentreX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, 4.0f);
            drawBevel(g, r, 4.0f, col);
            g.setColour(isHead ? juce::Colours::white : col.withAlpha(0.88f));
            g.drawRoundedRectangle(r, 4.0f, isHead ? 1.8f : 1.0f);
            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText("S" + juce::String(s + 1), r.toNearestInt().withTrimmedBottom(18), juce::Justification::centred);
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText(stepShort[stVal], r.toNearestInt().withTrimmedTop(15), juce::Justification::centred);
        }
        // travelling playhead light
        if (seqOn)
        {
            const float target = stepRects[static_cast<size_t>(curStep)].getCentreX();
            playheadX = (playheadX <= 0.0f) ? target : (playheadX + (target - playheadX) * 0.35f);
            g.setColour(juce::Colours::white.withAlpha(0.85f));
            g.fillRoundedRectangle(playheadX - 1.5f, 600.0f, 3.0f, 46.0f, 1.5f);
            drawRadialGlow(g, playheadX, 623.0f, 26.0f, juce::Colours::white.withAlpha(0.18f));
        }
    }

    void paintKeybed(juce::Graphics& g, juce::Colour accent)
    {
        const float kbX = 16.0f, kbY = 658.0f, kbW = 1108.0f, kbH = 70.0f, whiteW = kbW / 14.0f;
        g.setColour(accent.withAlpha(0.5f));
        g.fillRect(kbX, kbY - 2.0f, kbW, 2.0f);
        static const int whiteSemis[7] = { 0, 2, 4, 5, 7, 9, 11 };
        static const int blackSemis[5] = { 1, 3, 6, 8, 10 };
        static const int blackAfterWhite[5] = { 0, 1, 3, 4, 5 };
        for (int i = 0; i < 14; ++i)
        {
            const int midi = 48 + (i / 7) * 12 + whiteSemis[i % 7];
            const bool pressed = processor.getKeyboardState().isNoteOn(1, midi);
            const juce::Rectangle<float> wr(kbX + static_cast<float>(i) * whiteW, kbY, whiteW - 2.0f, kbH);
            if (pressed) drawRadialGlow(g, wr.getCentreX(), wr.getBottom(), wr.getWidth(), accent.withAlpha(0.30f));
            const juce::Colour keyTop = pressed ? accent.interpolatedWith(juce::Colours::white, 0.45f) : juce::Colour(0xfff1f5f9);
            const juce::Colour keyBot = pressed ? accent : juce::Colour(0xffb8c2cc);
            g.setGradientFill(juce::ColourGradient(keyTop, wr.getCentreX(), wr.getY(), keyBot, wr.getCentreX(), wr.getBottom(), false));
            g.fillRoundedRectangle(wr, 4.0f);
            g.setColour(juce::Colour(0xff090d0a));
            g.drawRoundedRectangle(wr, 4.0f, 1.0f);
            g.setColour(juce::Colours::white.withAlpha(0.5f));
            g.drawLine(wr.getX() + 2.0f, wr.getY() + 1.5f, wr.getRight() - 2.0f, wr.getY() + 1.5f, 1.0f);
            if (i % 7 == 0) { g.setColour(juce::Colour(0xff475569)); g.setFont(juce::FontOptions(9.5f, juce::Font::bold)); g.drawText("C" + juce::String(3 + i / 7), wr.toNearestInt().withTrimmedTop(48), juce::Justification::centred); }
        }
        for (int oct = 0; oct < 2; ++oct)
            for (int b = 0; b < 5; ++b)
            {
                const int midi = 48 + oct * 12 + blackSemis[b];
                const bool pressed = processor.getKeyboardState().isNoteOn(1, midi);
                const int whiteIdx = oct * 7 + blackAfterWhite[b];
                const float bx = kbX + (static_cast<float>(whiteIdx) + 0.68f) * whiteW;
                const juce::Rectangle<float> br(bx, kbY, whiteW * 0.64f, kbH * 0.58f);
                g.setColour(juce::Colours::black.withAlpha(0.6f));
                g.fillRoundedRectangle(br.translated(1.5f, 2.5f), 3.0f);
                g.setGradientFill(juce::ColourGradient(pressed ? accent.brighter(0.2f) : juce::Colour(0xff334155), br.getCentreX(), br.getY(), pressed ? accent.darker(0.3f) : juce::Colour(0xff070b08), br.getCentreX(), br.getBottom(), false));
                g.fillRoundedRectangle(br, 3.0f);
                g.setColour(juce::Colours::white.withAlpha(0.20f));
                g.fillRect(br.getX() + 3.0f, br.getY() + 2.0f, br.getWidth() - 6.0f, 2.0f);
                g.setColour(juce::Colour(0xff1e293b));
                g.drawRoundedRectangle(br, 3.0f, 1.0f);
            }
    }

    void paintHudChrome(juce::Graphics& g)
    {
        if (activeSkin != 2) return;
        const int w = getWidth(), h = getHeight();
        const juce::Colour ret = juce::Colour(0xff4ade80);
        g.setColour(ret.withAlpha(0.7f));
        auto brk = [&](float x, float y, float dx, float dy) { g.drawLine(x, y, x + dx, y, 2.f); g.drawLine(x, y, x, y + dy, 2.f); };
        brk(14, 14, 26, 26); brk(w - 14, 14, -26, 26); brk(14, h - 14, 26, -26); brk(w - 14, h - 14, -26, -26);
        g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
        g.setColour(ret.withAlpha(0.6f));
        g.drawText("VISOR MODE: IR", 16, h - 30, 160, 14, juce::Justification::left);
        g.drawText("THERMAL SIG: MAX", w - 176, h - 30, 160, 14, juce::Justification::right);
        // alien glyph columns on the rails
        juce::Random gr(31);
        g.setColour(ret.withAlpha(0.22f));
        for (int y = 170; y < h - 40; y += 22) { g.drawLine(8, y, 8 + gr.nextFloat() * 6.f, y + gr.nextFloat() * 10.f, 1.f); g.drawLine(w - 8, y, w - 8 - gr.nextFloat() * 6.f, y + gr.nextFloat() * 10.f, 1.f); }
    }

    void paintGrainOverlay(juce::Graphics& g)
    {
        const int w = getWidth(), h = getHeight();
        // scanlines
        g.setColour(juce::Colours::black.withAlpha(activeSkin == 2 ? 0.18f : 0.10f));
        for (int y = 0; y < h; y += 3) g.fillRect(0, y, w, 1);
        // moving sweep band
        const float band = std::fmod(hudSweep, static_cast<float>(h));
        g.setColour(juce::Colour(0xff4ade80).withAlpha(0.045f));
        g.fillRect(0, band - 60.0f, w, 60.0f);
        // NVG grain (tiled)
        if (grainCache.isNull())
        {
            grainCache = juce::Image(juce::Image::ARGB, 256, 256, true);
            juce::Image::BitmapData bd(grainCache, juce::Image::BitmapData::readWrite);
            juce::Random r(9);
            for (int y = 0; y < 256; ++y)
                for (int x = 0; x < 256; ++x)
                {
                    const auto v = static_cast<juce::uint8>(r.nextInt(40));
                    bd.setPixelColour(x, y, juce::Colour(v, v + 4, v).withAlpha(activeSkin == 2 ? 26 : 14));
                }
        }
        for (int ty = 0; ty < h; ty += 256)
            for (int tx = 0; tx < w; tx += 256)
                g.drawImageAt(grainCache, tx, ty);
        // green tint + vignette
        g.setColour(juce::Colour(0xff1f8a3a).withAlpha(activeSkin == 2 ? 0.05f : 0.025f));
        g.fillRect(0, 0, w, h);
        juce::ColourGradient vig(juce::Colours::transparentBlack, w * 0.5f, h * 0.5f, juce::Colours::black.withAlpha(0.6f), w * 0.5f, h, true);
        g.setGradientFill(vig);
        g.fillRect(0, 0, w, h);
    }

    void timerCallback() override
    {
        const float env = processor.getAirflowEngine().getCurrentPressureEnvelope();
        const int curFan = static_cast<int>(processor.apvts.getRawParameterValue("fanMode")->load());
        const float dir = (curFan == 4) ? -1.0f : 1.0f;
        rotorAngle += (0.14f + env * 0.24f) * dir;
        hudSweep += 2.2f;

        // peak-hold decay for meters
        const float l = processor.getPeakL(), rr = processor.getPeakR();
        peakHoldL = std::max(l, peakHoldL * 0.94f);
        peakHoldR = std::max(rr, peakHoldR * 0.94f);

        if (testLoopActive)
        {
            ++testTickCounter;
            const float bpm = processor.apvts.getRawParameterValue("seqBpm")->load();
            const int ticksPerNote = std::max(5, static_cast<int>(std::round((60.0f / bpm) * 30.0f)));
            if (testTickCounter >= ticksPerNote)
            {
                testTickCounter = 0;
                static const int melody[8] = { 62, 65, 69, 67, 64, 60, 62, 74 };
                if (testLeadMidi >= 0) processor.getKeyboardState().noteOff(1, testLeadMidi, 0.0f);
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
    juce::Image grainCache;
    int cachedSkinId = -1;

    int activeSkin = 2;
    int activeCategoryFilter = 0;
    int lcdScrollOffset = 0;
    float rotorAngle = 0.0f;
    float hudSweep = 0.0f;
    float playheadX = 0.0f;
    float peakHoldL = 0.0f;
    float peakHoldR = 0.0f;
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

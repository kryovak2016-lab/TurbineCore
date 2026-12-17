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
        if (currentSkin == 1) return juce::Colour(0xff4ade80);
        if (currentSkin == 2) return juce::Colour(0xffff6a00);
        return juce::Colour(0xff38bdf8);
    }
    juce::Colour getSecondaryColour() const noexcept
    {
        if (currentSkin == 1) return juce::Colour(0xff10b981);
        if (currentSkin == 2) return juce::Colour(0xffd9480c);
        return juce::Colour(0xff0ea5e9);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const float diameter = static_cast<float>(std::min(width, height)) - 10.0f;
        const float radius = std::max(14.0f, diameter * 0.5f);
        const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        const auto accent = getAccentColour();

        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.fillEllipse(cx - radius, cy - radius + 3.0f, radius * 2.0f, radius * 2.0f);

        for (int t = 0; t <= 16; ++t)
        {
            const float norm = static_cast<float>(t) / 16.0f;
            const float ta = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const float r1 = radius + 2.0f;
            const float r2 = (t % 4 == 0) ? (radius + 6.0f) : (radius + 4.4f);
            g.setColour(norm <= sliderPosProportional ? accent.withAlpha(0.95f) : juce::Colour(0xff1e293b));
            g.drawLine(cx + std::cos(ta) * r1, cy + std::sin(ta) * r1,
                       cx + std::cos(ta) * r2, cy + std::sin(ta) * r2, (t % 4 == 0) ? 1.5f : 1.0f);
        }

        juce::Path trackArc;
        trackArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff030705));
        g.strokePath(trackArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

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

        const float skirtR = radius * 0.78f;
        juce::ColourGradient skirtGrad(juce::Colour(0xff5b6b7d), cx - skirtR * 0.4f, cy - skirtR * 0.7f,
                                       juce::Colour(0xff070b09), cx + skirtR * 0.5f, cy + skirtR * 0.7f, true);
        g.setGradientFill(skirtGrad);
        g.fillEllipse(cx - skirtR, cy - skirtR, skirtR * 2.0f, skirtR * 2.0f);
        const float knurlIn = skirtR * 0.76f, knurlOut = skirtR * 0.96f;
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        for (int k = 0; k < 24; ++k)
        {
            const float ka = angle + static_cast<float>(k) * (juce::MathConstants<float>::twoPi / 24.0f);
            g.drawLine(cx + std::cos(ka) * knurlIn, cy + std::sin(ka) * knurlIn,
                       cx + std::cos(ka) * knurlOut, cy + std::sin(ka) * knurlOut, 0.9f);
        }
        g.setColour(juce::Colours::black.withAlpha(0.4f));
        g.drawEllipse(cx - skirtR, cy - skirtR, skirtR * 2.0f, skirtR * 2.0f, 1.0f);

        const float capR = skirtR * 0.76f;
        juce::ColourGradient capGrad(juce::Colour(0xff3a4a5c), cx - capR * 0.45f, cy - capR * 0.5f,
                                     juce::Colour(0xff040605), cx + capR * 0.55f, cy + capR * 0.6f, true);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.22f));
        juce::Path specArc;
        specArc.addCentredArc(cx, cy, capR, capR, 0.0f, 3.5f, 5.9f, false);
        g.strokePath(specArc, juce::PathStrokeType(1.4f));

        const float pa = angle - juce::MathConstants<float>::halfPi;
        const float px1 = cx + std::cos(pa) * (capR * 0.20f), py1 = cy + std::sin(pa) * (capR * 0.20f);
        const float px2 = cx + std::cos(pa) * (skirtR - 1.5f), py2 = cy + std::sin(pa) * (skirtR - 1.5f);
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
        if (toggled) { g.setColour(accent.withAlpha(0.22f)); g.fillRoundedRectangle(bounds.expanded(2.5f), 6.0f); }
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
        presetPrevBtn.onClick = [this] {
            const int total = static_cast<int>(TurbineParams::getFactoryPresets().size());
            selectPreset((processor.getCurrentPresetIndex() - 1 + total) % total);
        };
        addAndMakeVisible(presetPrevBtn);
        presetNextBtn.setButtonText(">");
        presetNextBtn.onClick = [this] {
            const int total = static_cast<int>(TurbineParams::getFactoryPresets().size());
            selectPreset((processor.getCurrentPresetIndex() + 1) % total);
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

    ~TurbineCoreEditor() override { setTestLoop(false); releaseMouseNote(); stopTimer(); setLookAndFeel(nullptr); }

    void paint(juce::Graphics& g) override
    {
        const auto accent = lookAndFeel.getAccentColour();
        const auto secondary = lookAndFeel.getSecondaryColour();

        if (!chassisCache.isValid() || chassisCache.getWidth() != getWidth() || chassisCache.getHeight() != getHeight() || cachedSkinId != activeSkin)
            rebuildChassisCache();
        g.drawImageAt(chassisCache, 0, 0);

        drawModule(g, modPresets, "PRESETS", accent);
        drawModule(g, modSkin, "SKIN", accent);
        drawModule(g, modMorph, "PERSONALITY", accent);
        drawModule(g, modVoices, "VOICE SELECT", accent);
        drawModule(g, modTurbine, "TURBINE", accent);
        drawModule(g, modMonitor, "MONITOR", accent);
        drawModule(g, modCapsules, "SIGNAL", accent);
        drawModule(g, modAirflow, "AIRFLOW & BREATH", accent);
        drawModule(g, modFilter, "FILTER & FAN", accent);
        drawModule(g, modFx, "MUTATION", accent);
        drawModule(g, modSpace, "SPACE & OUTPUT", accent);
        drawModule(g, modSeq, "STEP SEQUENCER", accent);
        drawModule(g, modKeys, "KEYBOARD", accent);

        g.setColour(accent.withAlpha(0.30f));
        g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
        g.drawText("TURBINE", 18, 18, 240, 26, juce::Justification::centredLeft);
        g.setColour(accent);
        g.drawText("TURBINE", 17, 17, 240, 26, juce::Justification::centredLeft);
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText("BY DR.KRYOVAK", 17, 42, 240, 16, juce::Justification::centredLeft);

        paintPresets(g);
        paintSkinCards(g);
        paintVoices(g, accent);
        paintTurbine(g, accent, secondary);
        paintMonitor(g, accent);
        paintCapsules(g);
        paintSequencer(g, accent);
        paintKeybed(g, accent);

        paintHudChrome(g);
        paintGrainOverlay(g);
    }

    void resized() override
    {
        modPresets  = { 274, 16, 430, 118 };
        modSkin     = { 712, 16, 180, 118 };
        modMorph    = { 900, 16, 224, 118 };
        modVoices   = { 16, 146, 250, 300 };
        modTurbine  = { 274, 146, 300, 300 };
        modMonitor  = { 582, 146, 300, 300 };
        modCapsules = { 890, 146, 234, 300 };
        modAirflow  = { 16, 458, 270, 150 };
        modFilter   = { 294, 458, 200, 150 };
        modFx       = { 502, 458, 270, 150 };
        modSpace    = { 780, 458, 344, 150 };
        modSeq      = { 16, 616, 700, 108 };
        modKeys     = { 724, 616, 400, 108 };

        presetPrevBtn.setBounds(664, 22, 22, 22);
        presetNextBtn.setBounds(690, 22, 22, 22);

        for (int i = 0; i < 3; ++i)
            skinCardRects[static_cast<size_t>(i)] = juce::Rectangle<float>(
                modSkin.getX() + 12.0f + static_cast<float>(i) * ((modSkin.getWidth() - 24.0f) / 3.0f),
                modSkin.getY() + 26.0f,
                (modSkin.getWidth() - 24.0f) / 3.0f,
                modSkin.getHeight() - 46.0f);

        persBeautifulBtn.setBounds(modMorph.getX() + 12, modMorph.getY() + 30, (modMorph.getWidth() - 24) / 3, 22);
        persFuturisticBtn.setBounds(modMorph.getX() + 12 + (modMorph.getWidth() - 24) / 3 + 2, modMorph.getY() + 30, (modMorph.getWidth() - 24) / 3, 22);
        persAggressiveBtn.setBounds(modMorph.getX() + 12 + ((modMorph.getWidth() - 24) / 3 + 2) * 2, modMorph.getY() + 30, (modMorph.getWidth() - 24) / 3, 22);
        testLoopBtn.setBounds(modMorph.getX() + 12, modMorph.getY() + 60, modMorph.getWidth() - 24, 44);

        for (int c = 0; c < 5; ++c)
            lcdCatRects[static_cast<size_t>(c)] = juce::Rectangle<float>(modPresets.getX() + 12.0f, modPresets.getY() + 30.0f + static_cast<float>(c) * 18.0f, 80.0f, 17.0f);
        for (int r = 0; r < 5; ++r)
            lcdRowRects[static_cast<size_t>(r)] = juce::Rectangle<float>(modPresets.getX() + 100.0f, modPresets.getY() + 30.0f + static_cast<float>(r) * 18.0f, modPresets.getWidth() - 120.0f, 17.0f);

        auto vbody = modVoices.withTrimmedTop(26);
        const float vcolW = (vbody.getWidth() - 24.0f - 6.0f) / 2.0f;
        const float vrowH = (vbody.getHeight() - 16.0f - 6.0f * 6.0f) / 7.0f;
        for (int i = 0; i < 14; ++i)
        {
            const int col = i % 2, row = i / 2;
            instrumentRects[static_cast<size_t>(i)] = juce::Rectangle<float>(
                vbody.getX() + 12.0f + static_cast<float>(col) * (vcolW + 6.0f),
                vbody.getY() + 8.0f + static_cast<float>(row) * (vrowH + 6.0f), vcolW, vrowH);
        }

        turbineRect = modTurbine.withTrimmedTop(26).reduced(14.0f);
        scopeRect   = modMonitor.withTrimmedTop(26).reduced(12.0f).withTrimmedLeft(modMonitor.getWidth() * 0.62f);
        vuRect      = modMonitor.withTrimmedTop(26).reduced(12.0f).withTrimmedRight(modMonitor.getWidth() * 0.30f);

        blueCapsuleRect = modCapsules.withTrimmedTop(26).reduced(14.0f).withTrimmedTop(modCapsules.getHeight() * 0.34f);
        redCapsuleRect  = modCapsules.withTrimmedTop(26).reduced(14.0f).withTrimmedBottom(modCapsules.getHeight() * 0.30f).withTrimmedTop(modCapsules.getHeight() * 0.18f);

        placeKnobs(modAirflow, { &pressureKnob, &turbulenceKnob, &breathKnob, &driftKnob });
        placeKnobs(modFilter,  { &cutoffKnob, &resKnob, &rpmKnob });
        placeKnobs(modFx,      { &driveKnob, &crystalKnob, &subKnob, &cycloneKnob });
        placeKnobs(modSpace,   { &delayKnob, &reverbKnob, &voxKnob, &masterKnob });

        auto sbody = modSeq.withTrimmedTop(26);
        seqToggleBtn.setBounds(static_cast<int>(sbody.getX() + 10), static_cast<int>(sbody.getY() + 6), 92, 22);
        bpmSlider.setBounds(static_cast<int>(sbody.getX() + 108), static_cast<int>(sbody.getY() + 6), 150, 22);
        const float stepW = (sbody.getWidth() - 20.0f - 15.0f * 4.0f) / 16.0f;
        for (int s = 0; s < 16; ++s)
            stepRects[static_cast<size_t>(s)] = juce::Rectangle<float>(
                sbody.getX() + 10.0f + static_cast<float>(s) * (stepW + 4.0f),
                sbody.getY() + 34.0f, stepW, sbody.getHeight() - 42.0f);

        chassisCache = juce::Image();
    }

    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        if (modPresets.contains(e.position))
        {
            const int total = static_cast<int>(filteredIndices().size());
            const int maxOff = std::max(0, total - 5);
            lcdScrollOffset = juce::jlimit(0, maxOff, lcdScrollOffset + (wheel.deltaY < 0.0f ? 1 : -1));
            repaint();
        }
        else AudioProcessorEditor::mouseWheelMove(e, wheel);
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
        { if (auto* pr = processor.apvts.getParameter("routingMode")) { pr->beginChangeGesture(); pr->setValueNotifyingHost(0.0f); pr->endChangeGesture(); } repaint(); return; }
        if (redCapsuleRect.contains(pos))
        { if (auto* pr = processor.apvts.getParameter("routingMode")) { pr->beginChangeGesture(); pr->setValueNotifyingHost(1.0f); pr->endChangeGesture(); } repaint(); return; }
        for (int i = 0; i < 14; ++i)
            if (instrumentRects[static_cast<size_t>(i)].contains(pos))
            { if (auto* pr = processor.apvts.getParameter("instrument")) { pr->beginChangeGesture(); pr->setValueNotifyingHost(pr->convertTo0to1(static_cast<float>(i))); pr->endChangeGesture(); } repaint(); return; }
        for (int i = 0; i < 6; ++i)
            if (fanModeRects[static_cast<size_t>(i)].contains(pos))
            { if (auto* pr = processor.apvts.getParameter("fanMode")) { pr->beginChangeGesture(); pr->setValueNotifyingHost(pr->convertTo0to1(static_cast<float>(i))); pr->endChangeGesture(); } repaint(); return; }
        for (int s = 0; s < 16; ++s)
            if (stepRects[static_cast<size_t>(s)].contains(pos))
            {
                const juce::String id = "step_" + juce::String(s);
                if (auto* pr = processor.apvts.getParameter(id))
                { const int cur = static_cast<int>(processor.apvts.getRawParameterValue(id)->load()); pr->beginChangeGesture(); pr->setValueNotifyingHost(pr->convertTo0to1(static_cast<float>((cur + 1) % 7))); pr->endChangeGesture(); }
                repaint(); return;
            }
        if (modKeys.contains(pos)) handleKeyboardPointer(pos);
    }

    void mouseDrag(const juce::MouseEvent& e) override { if (modKeys.contains(e.position)) handleKeyboardPointer(e.position); }
    void mouseUp(const juce::MouseEvent&) override { releaseMouseNote(); }

private:
    struct KnobUnit final : public juce::Component
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        void resized() override { label.setBounds(0, 0, getWidth(), 13); slider.setBounds(2, 13, getWidth() - 4, getHeight() - 13); }
    };

    static void drawRadialGlow(juce::Graphics& g, float cx, float cy,

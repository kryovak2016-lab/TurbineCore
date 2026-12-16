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

        // ===== MODULES (Arturia-style titled cards) =====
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

        // Brand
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
        const int M = 16, G = 8;
        // Row A
        modPresets  = { 274, 16, 430, 118 };
        modSkin     = { 712, 16, 180, 118 };
        modMorph    = { 900, 16, 224, 118 };
        // Row B
        modVoices   = { M, 146, 250, 300 };
        modTurbine  = { 274, 146, 300, 300 };
        modMonitor  = { 582, 146, 300, 300 };
        modCapsules = { 890, 146, 234, 300 };
        // Row C
        modAirflow  = { M, 458, 270, 150 };
        modFilter   = { 294, 458, 200, 150 };
        modFx       = { 502, 458, 270, 150 };
        modSpace    = { 780, 458, 344, 150 };
        // Row D
        modSeq      = { M, 616, 700, 108 };
        modKeys     = { 724, 616, 400, 108 };
        juce::ignoreUnused(G);

        presetPrevBtn.setBounds(664, 22, 22, 22);
        presetNextBtn.setBounds(690, 22, 22, 22);

        for (int i = 0; i < 3; ++i)
            skinCardRects[static_cast<size_t>(i)] = modSkin.withTrimmedTop(26).withTrimmedBottom(20)
                .withWidth((modSkin.getWidth() - 24.0f) / 3.0f).withX(modSkin.getX() + 12.0f + static_cast<float>(i) * ((modSkin.getWidth() - 24.0f) / 3.0f));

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
        scopeRect   = modMonitor.withTrimmedTop(26).reduced(12.0f).removeLeftWidth(modMonitor.getWidth() * 0.62f);
        vuRect      = modMonitor.withTrimmedTop(26).reduced(12.0f).removeRightWidth(modMonitor.getWidth() * 0.30f);

        blueCapsuleRect = modCapsules.withTrimmedTop(26).reduced(14.0f).removeTopWidth(modCapsules.getHeight() * 0.34f);
        redCapsuleRect  = modCapsules.withTrimmedTop(26).reduced(14.0f).withTrimmedBottom(modCapsules.getHeight() * 0.30f).removeTopWidth(modCapsules.getHeight() * 0.18f);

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

    static void drawRadialGlow(juce::Graphics& g, float cx, float cy, float r, juce::Colour col)
    {
        if (r <= 0.f) return;
        juce::ColourGradient rg(col, cx, cy, col.withAlpha(0.0f), cx + r, cy, true);
        g.setGradientFill(rg); g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
    }
    static void drawBevel(juce::Graphics& g, const juce::Rectangle<float>& r, float rad, juce::Colour edge)
    {
        g.setColour(juce::Colours::black.withAlpha(0.55f)); g.drawRoundedRectangle(r.translated(0.0f, 1.5f), rad, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.10f)); g.drawRoundedRectangle(r.translated(0.0f, -0.5f), rad, 1.0f);
        g.setColour(edge.withAlpha(0.25f)); g.drawRoundedRectangle(r, rad, 1.0f);
    }
    static void drawRackScrew(juce::Graphics& g, float cx, float cy, float r = 4.6f)
    {
        g.setColour(juce::Colours::black.withAlpha(0.85f)); g.fillEllipse(cx - r, cy - r + 1.0f, r * 2.0f, r * 2.0f);
        juce::ColourGradient sg(juce::Colour(0xff94a3b8), cx - r * 0.35f, cy - r * 0.4f, juce::Colour(0xff0f172a), cx + r * 0.5f, cy + r * 0.5f, true);
        g.setGradientFill(sg); g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xff05080b)); g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
        g.drawLine(cx - r * 0.55f, cy - r * 0.32f, cx + r * 0.55f, cy + r * 0.32f, 1.2f);
    }

    void drawModule(juce::Graphics& g, const juce::Rectangle<float>& r, const juce::String& title, juce::Colour accent) const
    {
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(r.translated(1.0f, 2.0f), 8.0f);
        const juce::Colour topBg = (activeSkin == 2) ? juce::Colour(0xff160a06) : (activeSkin == 1) ? juce::Colour(0xff0a150d) : juce::Colour(0xff091324);
        const juce::Colour botBg = (activeSkin == 2) ? juce::Colour(0xff050201) : (activeSkin == 1) ? juce::Colour(0xff030704) : juce::Colour(0xff040811);
        g.setGradientFill(juce::ColourGradient(topBg, r.getX(), r.getY(), botBg, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, 8.0f);
        // header strip
        juce::Rectangle<float> head = r.removeFromTop(26.0f);
        g.setGradientFill(juce::ColourGradient(accent.withAlpha(0.18f), head.getX(), head.getY(), juce::Colours::transparentBlack, head.getX(), head.getBottom(), false));
        g.fillRoundedRectangle(head, 8.0f);
        g.setColour(accent.withAlpha(0.5f));
        g.drawLine(head.getX() + 10.0f, head.getBottom() - 0.5f, head.getRight() - 10.0f, head.getBottom() - 0.5f, 1.0f);
        g.setColour(accent);
        g.fillRect(juce::Rectangle<float>(head.getX() + 10.0f, head.getY() + 8.0f, 3.0f, head.getHeight() - 16.0f));
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.setColour(accent.brighter(0.2f));
        g.drawText(title, head.reduced(18.0f, 0.0f), juce::Justification::centredLeft);
        drawBevel(g, r, 8.0f, accent);
    }

    void placeKnobs(const juce::Rectangle<float>& mod, std::initializer_list<KnobUnit*> knobs)
    {
        auto body = mod.withTrimmedTop(26).reduced(10.0f);
        const int n = static_cast<int>(knobs.size());
        const float gap = 6.0f;
        const float kw = (body.getWidth() - gap * static_cast<float>(n - 1)) / static_cast<float>(n);
        const float kh = body.getHeight();
        int i = 0;
        for (auto* k : knobs) { k->setBounds(static_cast<int>(body.getX() + static_cast<float>(i) * (kw + gap)), static_cast<int>(body.getY()), static_cast<int>(kw), static_cast<int>(kh)); ++i; }
    }

    std::vector<int> filteredIndices() const
    {
        const auto& all = TurbineParams::getFactoryPresets();
        static const char* catNames[5] = { "ALL", "BEAUTIFUL", "FUTURISTIC", "AGGRESSIVE", "VOX ALIEN" };
        std::vector<int> out;
        for (int i = 0; i < static_cast<int>(all.size()); ++i)
            if (activeCategoryFilter == 0 || std::strcmp(all[static_cast<size_t>(i)].category, catNames[activeCategoryFilter]) == 0) out.push_back(i);
        return out;
    }

    void setupTopButton(juce::TextButton& btn, const juce::String& text, std::function<void()> fn) { btn.setButtonText(text); btn.onClick = std::move(fn); addAndMakeVisible(btn); }
    void setupKnob(KnobUnit& u, const juce::String& title, const juce::String& paramId)
    {
        addAndMakeVisible(u); u.addAndMakeVisible(u.label); u.addAndMakeVisible(u.slider);
        u.label.setText(title, juce::dontSendNotification); u.label.setJustificationType(juce::Justification::centred);
        u.label.setFont(juce::FontOptions(9.0f, juce::Font::bold)); u.label.setColour(juce::Label::textColourId, juce::Colour(0xffcbd5e1));
        u.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); u.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 54, 14);
        u.slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xff94a3b8)); u.slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        u.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.apvts, paramId, u.slider);
    }
    void setSkin(int id) { activeSkin = id; lookAndFeel.setSkin(id); chassisCache = juce::Image(); repaint(); }
    void selectPreset(int idx) { processor.loadFactoryPreset(idx); syncPersonalityButtons(); repaint(); }
    void applyPersonalityUi(int m) { processor.applyPersonality(m); syncPersonalityButtons(); repaint(); }
    void syncPersonalityButtons()
    {
        const int pm = static_cast<int>(processor.apvts.getRawParameterValue("personality")->load());
        persBeautifulBtn.setToggleState(pm == 0, juce::dontSendNotification);
        persFuturisticBtn.setToggleState(pm == 1, juce::dontSendNotification);
        persAggressiveBtn.setToggleState(pm == 2, juce::dontSendNotification);
    }
    void setTestLoop(bool active)
    {
        testLoopActive = active; testLoopBtn.setToggleState(active, juce::dontSendNotification);
        testLoopBtn.setButtonText(active ? "STOP TEST LOOP" : "PLAY TEST LOOP");
        if (!active) { if (testLeadMidi >= 0) { processor.getKeyboardState().noteOff(1, testLeadMidi, 0.0f); testLeadMidi = -1; } if (testDroneActive) { processor.getKeyboardState().noteOff(1, 50, 0.0f); testDroneActive = false; } }
        else { testNoteStep = 0; testTickCounter = 99; processor.getKeyboardState().noteOn(1, 50, 0.65f); testDroneActive = true; }
    }
    void handleKeyboardPointer(juce::Point<float> pos)
    {
        const auto kb = modKeys.withTrimmedTop(26).reduced(8.0f);
        if (!kb.contains(pos)) { releaseMouseNote(); return; }
        int hitMidi = -1;
        static const int blackSemis[5] = { 1, 3, 6, 8, 10 }, blackAfterWhite[5] = { 0, 1, 3, 4, 5 }, whiteSemis[7] = { 0, 2, 4, 5, 7, 9, 11 };
        const float whiteW = kb.getWidth() / 14.0f;
        if (pos.y < kb.getY() + kb.getHeight() * 0.60f)
            for (int oct = 0; oct < 2 && hitMidi < 0; ++oct)
                for (int b = 0; b < 5; ++b)
                {
                    const int whiteIdx = oct * 7 + blackAfterWhite[b];
                    const float bx = kb.getX() + (static_cast<float>(whiteIdx) + 0.68f) * whiteW;
                    if (juce::Rectangle<float>(bx, kb.getY(), whiteW * 0.64f, kb.getHeight() * 0.58f).contains(pos)) { hitMidi = 48 + oct * 12 + blackSemis[b]; break; }
                }
        if (hitMidi < 0) { const int whiteIdx = juce::jlimit(0, 13, static_cast<int>((pos.x - kb.getX()) / whiteW)); hitMidi = 48 + (whiteIdx / 7) * 12 + whiteSemis[whiteIdx % 7]; }
        if (hitMidi != activeMouseMidiNote) { releaseMouseNote(); activeMouseMidiNote = hitMidi; processor.getKeyboardState().noteOn(1, activeMouseMidiNote, 0.92f); repaint(); }
    }
    void releaseMouseNote() { if (activeMouseMidiNote >= 0) { processor.getKeyboardState().noteOff(1, activeMouseMidiNote, 0.0f); activeMouseMidiNote = -1; repaint(); } }

    void rebuildChassisCache()
    {
        const int w = std::max(1, getWidth()), h = std::max(1, getHeight());
        chassisCache = juce::Image(juce::Image::ARGB, w, h, true);
        cachedSkinId = activeSkin;
        juce::Graphics g(chassisCache);
        const auto accent = lookAndFeel.getAccentColour();
        const auto secondary = lookAndFeel.getSecondaryColour();
        juce::Colour bgTop, bgMid, bgBot;
        if (activeSkin == 2) { bgTop = juce::Colour(0xff0a0605); bgMid = juce::Colour(0xff060302); bgBot = juce::Colour(0xff020101); }
        else if (activeSkin == 1) { bgTop = juce::Colour(0xff132016); bgMid = juce::Colour(0xff09110b); bgBot = juce::Colour(0xff030604); }
        else { bgTop = juce::Colour(0xff0f1c33); bgMid = juce::Colour(0xff070f1d); bgBot = juce::Colour(0xff030710); }
        juce::ColourGradient hull(bgTop, 0.0f, 0.0f, bgBot, 0.0f, static_cast<float>(h), false); hull.addColour(0.45, bgMid);
        g.setGradientFill(hull); g.fillAll();
        const float canopyH = 150.0f;
        juce::ColourGradient sky(activeSkin == 2 ? juce::Colour(0xff071018) : bgTop.brighter(0.1f), 0.0f, 0.0f, bgBot, 0.0f, canopyH, false);
        g.setGradientFill(sky); g.fillRect(juce::Rectangle<int>(0, 0, w, static_cast<int>(canopyH)));
        juce::Random crnd(2027);
        for (int i = 0; i < 170; ++i) { g.setColour((crnd.nextBool() ? accent : juce::Colours::white).withAlpha(crnd.nextFloat() * 0.75f)); g.fillEllipse(crnd.nextFloat() * (float)w, crnd.nextFloat() * canopyH, 1.4f, 1.4f); }
        for (int i = 0; i < 5; ++i) { const float nx = crnd.nextFloat() * (float)w, ny = crnd.nextFloat() * canopyH, nr = 70.f + crnd.nextFloat() * 100.f; drawRadialGlow(g, nx, ny, nr, (activeSkin == 2 ? accent : secondary).withAlpha(0.10f)); }
        { const float px = (float)w * 0.74f, py = 26.f, pr = 72.f; juce::ColourGradient pg(accent.withAlpha(0.55f), px - pr * 0.4f, py - pr * 0.4f, bgBot, px + pr * 0.6f, py + pr * 0.6f, true); g.setGradientFill(pg); g.fillEllipse(px - pr, py - pr, pr * 2, pr * 2); }
        drawRadialGlow(g, (float)w * 0.5f, canopyH * 0.4f, (float)w * 0.6f, juce::Colours::white.withAlpha(0.05f));
        for (int i = 0; i < (activeSkin == 2 ? 18 : 8); ++i) { const float cx = crnd.nextFloat() * (float)w, cy = canopyH + crnd.nextFloat() * ((float)h - canopyH), r = 40.f + crnd.nextFloat() * 120.f; drawRadialGlow(g, cx, cy, r, juce::Colours::black.withAlpha(activeSkin == 2 ? 0.7f : 0.4f)); }
        if (activeSkin == 2) for (int i = 0; i < 12; ++i) { const float cx = crnd.nextFloat() * (float)w, cy = canopyH + crnd.nextFloat() * ((float)h - canopyH), r = 25.f + crnd.nextFloat() * 80.f; drawRadialGlow(g, cx, cy, r, secondary.withAlpha(0.08f)); }
        for (int y = 0; y < h; y += 2) { g.setColour((y % 4 == 0) ? juce::Colours::white.withAlpha(0.014f) : juce::Colours::black.withAlpha(0.06f)); g.drawHorizontalLine(y, 0.0f, static_cast<float>(w)); }
        juce::Random grainRng(1987);
        for (int n = 0; n < 2600; ++n) { g.setColour(grainRng.nextBool() ? juce::Colours::white.withAlpha(0.02f) : juce::Colours::black.withAlpha(0.055f)); g.fillRect(grainRng.nextFloat() * (float)w, grainRng.nextFloat() * (float)h, 2.0f + grainRng.nextFloat() * 6.0f, 1.0f); }
        g.setColour((activeSkin == 2 ? accent : secondary).withAlpha(0.16f));
        for (int i = 0; i < 70; ++i) { const float x = crnd.nextFloat() * (float)w, y = canopyH + crnd.nextFloat() * ((float)h - canopyH); g.drawLine(x, y, x + crnd.nextFloat() * 18.f - 9.f, y + crnd.nextFloat() * 18.f - 9.f, 1.f); }
        const auto outer = juce::Rectangle<float>(6.0f, 6.0f, static_cast<float>(w) - 12.0f, static_cast<float>(h) - 12.0f);
        g.setColour(juce::Colours::white.withAlpha(0.12f)); g.drawRoundedRectangle(outer, 10.0f, 1.5f);
        g.setColour(accent.withAlpha(0.32f)); g.drawRoundedRectangle(outer.reduced(1.5f), 9.0f, 1.0f);
        for (float rx = 40.0f; rx < w - 30.0f; rx += 64.0f) { drawRackScrew(g, rx, 12.0f, 3.4f); drawRackScrew(g, rx, (float)h - 12.0f, 3.4f); }
        drawRackScrew(g, 18.0f, 18.0f, 5.5f); drawRackScrew(g, (float)w - 18.0f, 18.0f, 5.5f); drawRackScrew(g, 18.0f, (float)h - 18.0f, 5.5f); drawRackScrew(g, (float)w - 18.0f, (float)h - 18.0f, 5.5f);
    }

    void drawArcText(juce::Graphics& g, const char* text, float cx, float cy, float tr, float sa, float step, juce::Colour col) const
    {
        g.setColour(col); g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
        const int len = static_cast<int>(std::strlen(text));
        for (int i = 0; i < len; ++i) { const float ca = sa + static_cast<float>(i) * step; juce::Graphics::ScopedSaveState ss(g); g.addTransform(juce::AffineTransform::rotation(ca, cx, cy)); g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>(text[i])), static_cast<int>(cx - 6.0f), static_cast<int>(cy - tr - 6.0f), 12, 12, juce::Justification::centred); }
    }

    void paintPresets(juce::Graphics& g)
    {
        const auto accent = lookAndFeel.getAccentColour();
        const juce::Rectangle<float> lcd = modPresets.withTrimmedTop(26).reduced(8.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff04190a), lcd.getX(), lcd.getY(), juce::Colour(0xff010a04), lcd.getX(), lcd.getBottom(), false));
        g.fillRoundedRectangle(lcd, 5.0f);
        juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(lcd.toNearestInt());
        g.setColour(juce::Colour(0xff4ade80).withAlpha(0.05f));
        for (int sy = static_cast<int>(lcd.getY()); sy < static_cast<int>(lcd.getBottom()); sy += 3) g.drawHorizontalLine(sy, lcd.getX(), lcd.getRight());
        const float band = lcd.getY() + std::fmod(hudSweep, lcd.getHeight());
        g.setColour(juce::Colour(0xff4ade80).withAlpha(0.07f)); g.fillRect(juce::Rectangle<float>(lcd.getX(), band - 20.0f, lcd.getWidth(), 20.0f));
        g.setColour(juce::Colour(0xff22c55e).withAlpha(0.5f)); g.drawRoundedRectangle(lcd, 5.0f, 1.2f);
        g.setColour(juce::Colour(0xff22c55e).withAlpha(0.24f)); g.drawLine(lcd.getX() + 88.0f, lcd.getY() + 4.0f, lcd.getX() + 88.0f, lcd.getBottom() - 4.0f, 1.0f);
        static const char* catLabels[5] = { "ALL", "BEAUTIFUL", "FUTURISTIC", "AGGRESSIVE", "VOX ALIEN" };
        for (int c = 0; c < 5; ++c)
        {
            const auto r = lcdCatRects[static_cast<size_t>(c)]; const bool sel = (c == activeCategoryFilter);
            if (sel) { g.setColour(juce::Colour(0xff4ade80).withAlpha(0.22f)); g.fillRoundedRectangle(r, 3.0f); }
            g.setColour(sel ? juce::Colour(0xffbbf7d0) : juce::Colour(0xff22c55e).withAlpha(0.75f)); g.setFont(juce::FontOptions(10.0f, sel ? juce::Font::bold : juce::Font::plain)); g.drawText(catLabels[c], r.toNearestInt().reduced(4, 0), juce::Justification::centredLeft);
        }
        const auto& all = TurbineParams::getFactoryPresets(); const auto visible = filteredIndices(); const int curIdx = processor.getCurrentPresetIndex();
        const int maxOff = std::max(0, static_cast<int>(visible.size()) - 5); lcdScrollOffset = juce::jlimit(0, maxOff, lcdScrollOffset);
        for (int r = 0; r < 5; ++r)
        {
            const int listIdx = lcdScrollOffset + r; if (listIdx >= static_cast<int>(visible.size())) break;
            const int pIdx = visible[static_cast<size_t>(listIdx)]; const bool isCur = (pIdx == curIdx); const auto rowRect = lcdRowRects[static_cast<size_t>(r)];
            if (isCur) { g.setColour(juce::Colour(0xff4ade80).withAlpha(0.25f)); g.fillRoundedRectangle(rowRect.expanded(2.0f, 1.0f), 4.0f); g.setColour(juce::Colour(0xff4ade80)); g.fillRoundedRectangle(rowRect, 3.0f); }
            g.setColour(isCur ? juce::Colour(0xff021006) : juce::Colour(0xff4ade80).withAlpha(0.90f)); g.setFont(juce::FontOptions(11.0f, isCur ? juce::Font::bold : juce::Font::plain)); g.drawText(all[static_cast<size_t>(pIdx)].name, rowRect.toNearestInt().reduced(5, 0), juce::Justification::centredLeft, true);
        }
        const int safeIdx = juce::jlimit(0, static_cast<int>(all.size()) - 1, curIdx);
        g.setColour(juce::Colour(0xff22c55e).withAlpha(0.85f)); g.setFont(juce::FontOptions(10.0f)); g.drawText(juce::String(safeIdx + 1) + "/" + juce::String(static_cast<int>(all.size())), static_cast<int>(lcd.getRight()) - 60, static_cast<int>(lcd.getBottom()) - 18, 50, 16, juce::Justification::centredRight);
    }

    void paintSkinCards(juce::Graphics& g)
    {
        static const juce::uint32 skinCols[3] = { 0xff4ade80, 0xffff6a00, 0xff38bdf8 };
        for (int i = 0; i < 3; ++i)
        {
            const auto r = skinCardRects[static_cast<size_t>(i)]; const bool sel = (activeSkin == i + 1); const juce::Colour sc(skinCols[i]);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff0d2213), r.getCentreX(), r.getY(), juce::Colour(0xff030905), r.getCentreX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, 5.0f);
            if (sel) { g.setColour(sc.withAlpha(0.22f)); g.drawRoundedRectangle(r.expanded(1.5f), 6.0f, 3.0f); }
            g.setColour(sel ? sc : juce::Colour(0xff334155)); g.drawRoundedRectangle(r, 5.0f, sel ? 1.8f : 1.0f);
            const float mcx = r.getCentreX(), mcy = r.getY() + r.getHeight() * 0.42f;
            g.setColour(sc.withAlpha(0.5f)); g.drawEllipse(mcx - 14.0f, mcy - 14.0f, 28.0f, 28.0f, 1.8f);
            g.setColour(sc); for (int b = 0; b < 7; ++b) { const float ba = static_cast<float>(b) * (juce::MathConstants<float>::twoPi / 7.0f); g.drawLine(mcx + std::cos(ba) * 3.0f, mcy + std::sin(ba) * 3.0f, mcx + std::cos(ba + 0.3f) * 11.0f, mcy + std::sin(ba + 0.3f) * 11.0f, 1.2f); }
            g.setColour(sel ? sc : juce::Colour(0xff94a3b8)); g.setFont(juce::FontOptions(8.0f, juce::Font::bold));
            g.drawText(i == 0 ? "NVG" : (i == 1 ? "THERM" : "BLUE"), r.toNearestInt().withTrimmedTop(static_cast<int>(r.getHeight() * 0.74f)), juce::Justification::centred);
        }
    }

    void paintVoices(juce::Graphics& g, juce::Colour accent)
    {
        const int curInst = static_cast<int>(processor.apvts.getRawParameterValue("instrument")->load());
        static const char* instNames[14] = { "Bamboo Flute", "Pan Flute", "Clay Ocarina", "Wooden Flute", "Shell Horn", "Cryo-Pipe", "Bansuri Flute", "Armenian Duduk", "Balkan Kaval", "Glass Flute", "Bone Whistle", "Didgeridoo", "Chinese Dizi", "Chinese Xiao" };
        for (int i = 0; i < 14; ++i)
        {
            const auto r = instrumentRects[static_cast<size_t>(i)]; const bool sel = (i == curInst);
            const juce::Colour topC = sel ? accent.withAlpha(0.34f) : juce::Colour(0xff141e17), botC = sel ? accent.withAlpha(0.14f) : juce::Colour(0xff080d0a);
            g.setGradientFill(juce::ColourGradient(topC, r.getCentreX(), r.getY(), botC, r.getCentreX(), r.getBottom(), false)); g.fillRoundedRectangle(r, 4.0f);
            g.setColour(sel ? accent : juce::Colour(0xff27352c)); g.drawRoundedRectangle(r, 4.0f, sel ? 1.4f : 1.0f);
            g.setColour(sel ? juce::Colours::white : juce::Colour(0xffcbd5e1)); g.setFont(juce::FontOptions(10.0f, sel ? juce::Font::bold : juce::Font::plain)); g.drawText(instNames[i], r.toNearestInt(), juce::Justification::centred);
        }
        // fan modes share the voices module bottom area? No - separate. Draw them inside modVoices lower half is too tight; keep fan modes inside modVoices is wrong. We'll draw fan modes inside modVoices? Actually we removed fanMode module. Put fan modes inside modVoices bottom? Height 300 fits 14 voices (7 rows*~32=224)+header26 = 250, leaves ~50. Not enough for 6 buttons. So fan modes go into modTurbine bottom strip.
    }

    void paintTurbine(juce::Graphics& g, juce::Colour accent, juce::Colour secondary)
    {
        const int curInst = static_cast<int>(processor.apvts.getRawParameterValue("instrument")->load());
        static const char* instNames[14] = { "Bamboo Flute", "Pan Flute", "Clay Ocarina", "Wooden Flute", "Shell Horn", "Cryo-Pipe", "Bansuri Flute", "Armenian Duduk", "Balkan Kaval", "Glass Flute", "Bone Whistle", "Didgeridoo", "Chinese Dizi", "Chinese Xiao" };
        const float env = processor.getAirflowEngine().getCurrentPressureEnvelope();
        const float cx = turbineRect.getCentreX(), cy = turbineRect.getY() + turbineRect.getHeight() * 0.42f;
        const float radius = juce::jmin(turbineRect.getWidth(), turbineRect.getHeight() * 0.74f) * 0.5f;
        g.setColour(juce::Colours::black.withAlpha(0.7f)); g.fillEllipse(cx - radius - 8.0f, cy - radius - 6.0f, (radius + 8.0f) * 2.0f, (radius + 8.0f) * 2.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff19231c), cx - radius - 8.0f, cy - radius - 8.0f, juce::Colour(0xff060a07), cx + radius + 8.0f, cy + radius + 8.0f, false)); g.fillEllipse(cx - radius - 8.0f, cy - radius - 8.0f, (radius + 8.0f) * 2.0f, (radius + 8.0f) * 2.0f);
        const float oc = radius + 6.0f, ic = radius + 1.0f;
        { juce::Graphics::ScopedSaveState ss(g); juce::Path clip; clip.setUsingNonZeroWinding(false); clip.addEllipse(cx - oc, cy - oc, oc * 2, oc * 2); clip.addEllipse(cx - ic, cy - ic, ic * 2, ic * 2); g.reduceClipRegion(clip); g.setColour(juce::Colour(0xff0b0e0c)); g.fillEllipse(cx - oc, cy - oc, oc * 2, oc * 2); const juce::Colour hz = (activeSkin == 3) ? juce::Colour(0xff0284c7) : (activeSkin == 2) ? juce::Colour(0xffeab308) : juce::Colour(0xffd9980c); g.setColour(hz.withAlpha(0.86f)); for (float s = -oc * 2; s < oc * 2; s += 12.0f) g.drawLine(cx + s, cy - oc, cx + s + oc * 2, cy + oc, 5.5f); }
        g.setColour(juce::Colour(0xff64748b).withAlpha(0.42f)); g.drawEllipse(cx - oc, cy - oc, oc * 2, oc * 2, 1.3f);
        drawRadialGlow(g, cx, cy, radius * 1.15f, accent.withAlpha(0.18f + env * 0.22f));
        juce::ColourGradient pit(accent.withAlpha(0.30f + env * 0.4f), cx, cy, juce::Colour(0xff010402), cx + radius, cy + radius, true); pit.addColour(0.55, secondary.withAlpha(0.16f)); g.setGradientFill(pit); g.fillEllipse(cx - radius, cy - radius, radius * 2, radius * 2);
        g.setColour(accent.withAlpha(0.14f)); for (int st = 0; st < 12; ++st) { const float sa = static_cast<float>(st) * (juce::MathConstants<float>::twoPi / 12.0f); g.drawLine(cx + std::cos(sa) * radius * 0.28f, cy + std::sin(sa) * radius * 0.28f, cx + std::cos(sa + 0.24f) * radius * 0.96f, cy + std::sin(sa + 0.24f) * radius * 0.96f, 1.0f); }
        const int curFan = static_cast<int>(processor.apvts.getRawParameterValue("fanMode")->load()); const float dir = (curFan == 4) ? -1.0f : 1.0f; const int bc = 9;
        for (int i = 0; i < bc; ++i)
        {
            const float baseA = rotorAngle + static_cast<float>(i) * (juce::MathConstants<float>::twoPi / static_cast<float>(bc));
            for (int tr = 0; tr < 2; ++tr) { const float lag = (tr == 0 ? 0.22f : 0.11f) * dir; const float a = baseA - lag, a2 = a + 0.28f; juce::Path gh; gh.startNewSubPath(cx + std::cos(a) * radius * 0.25f, cy + std::sin(a) * radius * 0.25f); gh.quadraticTo(cx + std::cos(a + 0.16f) * radius * 0.62f, cy + std::sin(a + 0.16f) * radius * 0.62f, cx + std::cos(a2) * radius * 0.92f, cy + std::sin(a2) * radius * 0.92f); gh.lineTo(cx + std::cos(a2 + 0.16f) * radius * 0.92f, cy + std::sin(a2 + 0.16f) * radius * 0.92f); gh.quadraticTo(cx + std::cos(a + 0.22f) * radius * 0.56f, cy + std::sin(a + 0.22f) * radius * 0.56f, cx + std::cos(a + 0.13f) * radius * 0.25f, cy + std::sin(a + 0.13f) * radius * 0.25f); gh.closeSubPath(); g.setColour(accent.withAlpha(tr == 0 ? 0.08f : 0.16f)); g.fillPath(gh); }
            const float a2 = baseA + 0.28f; juce::Path bl; bl.startNewSubPath(cx + std::cos(baseA) * radius * 0.25f, cy + std::sin(baseA) * radius * 0.25f); bl.quadraticTo(cx + std::cos(baseA + 0.16f) * radius * 0.62f, cy + std::sin(baseA + 0.16f) * radius * 0.62f, cx + std::cos(a2) * radius * 0.93f, cy + std::sin(a2) * radius * 0.93f); bl.lineTo(cx + std::cos(a2 + 0.16f) * radius * 0.93f, cy + std::sin(a2 + 0.16f) * radius * 0.93f); bl.quadraticTo(cx + std::cos(baseA + 0.22f) * radius * 0.56f, cy + std::sin(baseA + 0.22f) * radius * 0.56f, cx + std::cos(baseA + 0.13f) * radius * 0.25f, cy + std::sin(baseA + 0.13f) * radius * 0.25f); bl.closeSubPath(); juce::ColourGradient bg(accent.brighter(0.4f).withAlpha(0.55f), cx + std::cos(baseA) * radius, cy + std::sin(baseA) * radius, accent.darker(0.7f).withAlpha(0.35f), cx + std::cos(a2 + 0.16f) * radius, cy + std::sin(a2 + 0.16f) * radius, false); g.setGradientFill(bg); g.fillPath(bl); g.setColour(accent.withAlpha(0.85f)); g.strokePath(bl, juce::PathStrokeType(1.1f));
        }
        juce::ColourGradient hg(juce::Colour(0xff5b6b7d), cx - 6.0f, cy - 6.0f, juce::Colour(0xff040705), cx + 14.0f, cy + 14.0f, true); g.setGradientFill(hg); g.fillEllipse(cx - radius * 0.26f, cy - radius * 0.26f, radius * 0.52f, radius * 0.52f); g.setColour(accent); g.drawEllipse(cx - radius * 0.26f, cy - radius * 0.26f, radius * 0.52f, radius * 0.52f, 1.8f);
        g.setColour(juce::Colour(0xffcbd5e1).withAlpha(0.6f)); for (int b = 0; b < 6; ++b) { const float ba = rotorAngle + static_cast<float>(b) * (juce::MathConstants<float>::twoPi / 6.0f); g.fillEllipse(cx + std::cos(ba) * radius * 0.16f - 1.3f, cy + std::sin(ba) * radius * 0.16f - 1.3f, 2.6f, 2.6f); }
        drawRadialGlow(g, cx, cy, radius * 0.2f + env * radius * 0.2f, juce::Colours::white.withAlpha(0.5f + env * 0.4f)); g.setColour(accent); g.fillEllipse(cx - radius * 0.08f, cy - radius * 0.08f, radius * 0.16f, radius * 0.16f);
        if (activeSkin == 2) { const juce::Colour ret = juce::Colour(0xff4ade80); g.setColour(ret.withAlpha(0.85f)); g.drawLine(cx - oc - 14.f, cy, cx - oc - 2.f, cy, 1.4f); g.drawLine(cx + oc + 2.f, cy, cx + oc + 14.f, cy, 1.4f); g.drawLine(cx, cy - oc - 14.f, cx, cy - oc - 2.f, 1.4f); g.drawLine(cx, cy + oc + 2.f, cx, cy + oc + 14.f, 1.4f); g.setFont(juce::FontOptions(8.0f, juce::Font::bold)); g.setColour(ret.withAlpha(0.8f)); g.drawText("LOCK", cx + oc + 4.f, cy - oc - 14.f, 40, 12, juce::Justification::left); }
        // engine label + fan modes strip at bottom of turbine module
        g.setColour(juce::Colour(0xff94a3b8)); g.setFont(juce::FontOptions(10.0f, juce::Font::bold)); g.drawText("ENGINE: " + juce::String(instNames[juce::jlimit(0, 13, curInst)]).toUpperCase(), modTurbine.getX() + 12, modTurbine.getY() + 28, modTurbine.getWidth() - 24, 14, juce::Justification::centredLeft);
        static const char* fanNames[6] = { "CONT", "INT", "TURBO", "PULSE", "REV", "STALL" };
        const int curFan2 = static_cast<int>(processor.apvts.getRawParameterValue("fanMode")->load());
        auto fbody = modTurbine.withTrimmedTop(26); const float fy = fbody.getBottom() - 44.0f; const float fw = (fbody.getWidth() - 24.0f - 5.0f * 4.0f) / 6.0f;
        for (int i = 0; i < 6; ++i) { const auto r = juce::Rectangle<float>(fbody.getX() + 12.0f + static_cast<float>(i) * (fw + 4.0f), fy, fw, 34.0f); fanModeRects[static_cast<size_t>(i)] = r; const bool sel = (i == curFan2); const auto amber = juce::Colour(0xfff59e0b); const juce::Colour topC = sel ? amber.withAlpha(0.34f) : juce::Colour(0xff141e17), botC = sel ? amber.withAlpha(0.14f) : juce::Colour(0xff080d0a); g.setGradientFill(juce::ColourGradient(topC, r.getCentreX(), r.getY(), botC, r.getCentreX(), r.getBottom(), false)); g.fillRoundedRectangle(r, 4.0f); g.setColour(sel ? amber : juce::Colour(0xff27352c)); g.drawRoundedRectangle(r, 4.0f, sel ? 1.4f : 1.0f); g.setColour(sel ? juce::Colour(0xfffef3c7) : juce::Colour(0xff94a3b8)); g.setFont(juce::FontOptions(9.0f, sel ? juce::Font::bold : juce::Font::plain)); g.drawText(fanNames[i], r.toNearestInt(), juce::Justification::centred); }
    }

    void paintMonitor(juce::Graphics& g, juce::Colour accent)
    {
        const float env = processor.getAirflowEngine().getCurrentPressureEnvelope();
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff041209), scopeRect.getX(), scopeRect.getY(), juce::Colour(0xff010603), scopeRect.getX(), scopeRect.getBottom(), false)); g.fillRoundedRectangle(scopeRect, 6.0f);
        g.setColour(accent.withAlpha(0.12f)); for (int hg = 1; hg < 4; ++hg) g.drawHorizontalLine(static_cast<int>(scopeRect.getY() + scopeRect.getHeight() * (static_cast<float>(hg) / 4.0f)), scopeRect.getX() + 4.0f, scopeRect.getRight() - 4.0f); for (int vg = 1; vg < 8; ++vg) g.drawVerticalLine(static_cast<int>(scopeRect.getX() + scopeRect.getWidth() * (static_cast<float>(vg) / 8.0f)), scopeRect.getY() + 4.0f, scopeRect.getBottom() - 4.0f);
        std::array<float, 64> scope {}; processor.copyScopeSamples(scope);
        const int bars = 32; const float barW = (scopeRect.getWidth() - 16.0f) / static_cast<float>(bars);
        for (int b = 0; b < bars; ++b) { const float sVal = std::fabs(scope[static_cast<size_t>(b * 2)]) * 1.4f + env * 0.12f; const float mag = juce::jlimit(0.04f, 0.90f, sVal); const float bh = mag * (scopeRect.getHeight() - 20.0f); const float bx = scopeRect.getX() + 8.0f + static_cast<float>(b) * barW; const float by = scopeRect.getBottom() - 6.0f - bh; g.setColour(accent.withAlpha(0.18f)); g.fillRect(juce::Rectangle<float>(bx, by - 2.0f, std::max(4.0f, barW - 2.0f), bh + 2.0f)); g.setColour(accent.withAlpha(0.34f + mag * 0.56f)); g.fillRect(juce::Rectangle<float>(bx + 1.5f, by, std::max(3.0f, barW - 3.0f), bh)); }
        juce::Path wave; for (int i = 0; i < 64; ++i) { const float px = scopeRect.getX() + 8.0f + (static_cast<float>(i) / 63.0f) * (scopeRect.getWidth() - 16.0f); const float py = scopeRect.getY() + scopeRect.getHeight() * 0.45f - juce::jlimit(-0.95f, 0.95f, scope[static_cast<size_t>(i)]) * (scopeRect.getHeight() * 0.36f); if (i == 0) wave.startNewSubPath(px, py); else wave.lineTo(px, py); }
        g.setColour(accent.withAlpha(0.18f)); g.strokePath(wave, juce::PathStrokeType(6.0f)); g.setColour(accent.withAlpha(0.40f)); g.strokePath(wave, juce::PathStrokeType(3.0f)); g.setColour(accent); g.strokePath(wave, juce::PathStrokeType(1.6f));
        g.setColour(accent.withAlpha(0.32f)); g.drawRoundedRectangle(scopeRect, 6.0f, 1.1f);
        // VU
        const float vuL = processor.getPeakL(), vuR = processor.getPeakR();
        g.setColour(juce::Colour(0xff020905)); g.fillRoundedRectangle(vuRect, 4.0f); g.setColour(accent.withAlpha(0.30f)); g.drawRoundedRectangle(vuRect, 4.0f, 1.1f);
        const float segH = (vuRect.getHeight() - 16.0f) / 14.0f; const float colW = (vuRect.getWidth() - 10.0f) / 2.0f - 2.0f;
        for (int seg = 0; seg < 14; ++seg) { const float thresh = static_cast<float>(seg + 1) / 14.0f; const float ly = vuRect.getBottom() - 8.0f - static_cast<float>(seg) * segH; const juce::Colour ledCol = (seg >= 12) ? juce::Colour(0xffef4444) : (seg >= 9) ? juce::Colour(0xfffacc15) : accent; auto led = [&](float lx, bool lit) { if (lit) { g.setColour(ledCol.withAlpha(0.30f)); g.fillRect(juce::Rectangle<float>(lx - 2.0f, ly - 2.0f, colW + 4.0f, segH + 1.0f)); } g.setColour(lit ? ledCol : juce::Colour(0xff142018)); g.fillRect(juce::Rectangle<float>(lx, ly, colW, segH - 2.0f)); g.setColour(juce::Colours::white.withAlpha(lit ? 0.32f : 0.04f)); g.fillRect(juce::Rectangle<float>(lx, ly, colW, 2.0f)); }; led(vuRect.getX() + 6.0f, vuL >= thresh * 0.7f); led(vuRect.getX() + 8.0f + colW, vuR >= thresh * 0.7f); }
        g.setColour(juce::Colours::white.withAlpha(0.8f)); g.fillRect(juce::Rectangle<float>(vuRect.getX() + 6.0f, vuRect.getBottom() - 8.0f - peakHoldL * (vuRect.getHeight() - 16.0f), colW, 1.5f)); g.fillRect(juce::Rectangle<float>(vuRect.getX() + 8.0f + colW, vuRect.getBottom() - 8.0f - peakHoldR * (vuRect.getHeight() - 16.0f), colW, 1.5f));
        g.setColour(juce::Colour(0xff94a3b8)); g.setFont(juce::FontOptions(8.0f, juce::Font::bold)); g.drawText("0dB", static_cast<int>(vuRect.getX()), static_cast<int>(vuRect.getY()) - 12, 40, 12, juce::Justification::left);
    }

    void paintCapsules(juce::Graphics& g)
    {
        const int routeMode = static_cast<int>(processor.apvts.getRawParameterValue("routingMode")->load()); const bool isParallel = (routeMode == 0);
        auto capsule = [&](const juce::Rectangle<float>& r, bool lit, juce::Colour glow, juce::Colour top, juce::Colour mid, juce::Colour bot, const char* label)
        {
            if (lit) { juce::ColourGradient bounce(glow.withAlpha(0.5f), r.getCentreX(), r.getBottom() + 4.0f, glow.withAlpha(0.0f), r.getCentreX(), r.getBottom() + 28.0f, true); g.setGradientFill(bounce); g.fillEllipse(r.getX() - 10.0f, r.getBottom() - 6.0f, r.getWidth() + 20.0f, 30.0f); }
            const auto cradle = r.expanded(3.5f, 3.5f); g.setColour(juce::Colours::black.withAlpha(0.85f)); g.fillRoundedRectangle(cradle.translated(0.0f, 2.0f), 25.0f); g.setGradientFill(juce::ColourGradient(juce::Colour(0xff334155), cradle.getCentreX(), cradle.getY(), juce::Colour(0xff090d11), cradle.getCentreX(), cradle.getBottom(), false)); g.fillRoundedRectangle(cradle, 25.0f);
            if (lit) { g.setColour(glow.withAlpha(0.34f)); g.drawRoundedRectangle(r.expanded(2.0f), 24.0f, 4.0f); }
            juce::ColourGradient dome(top, r.getCentreX(), r.getY(), bot, r.getCentreX(), r.getBottom(), false); dome.addColour(0.38, mid); g.setGradientFill(dome); g.fillRoundedRectangle(r, 23.0f);
            const juce::Rectangle<float> glint(r.getX() + 12.0f, r.getY() + 4.0f, r.getWidth() - 24.0f, 9.0f); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(lit ? 0.66f : 0.26f), glint.getCentreX(), glint.getY(), juce::Colours::white.withAlpha(0.0f), glint.getCentreX(), glint.getBottom(), false)); g.fillRoundedRectangle(glint, 4.5f);
            g.setColour(lit ? top.brighter(0.35f) : mid.darker(0.35f)); g.drawRoundedRectangle(r, 23.0f, lit ? 1.8f : 1.0f);
            g.setColour(juce::Colours::white.withAlpha(lit ? 1.0f : 0.58f)); g.setFont(juce::FontOptions(11.5f, juce::Font::bold)); g.drawText(label, r.toNearestInt(), juce::Justification::centred);
        };
        capsule(blueCapsuleRect, isParallel, juce::Colour(0xff3b82f6), isParallel ? juce::Colour(0xff93c5fd) : juce::Colour(0xff1e3a8a), isParallel ? juce::Colour(0xff2563eb) : juce::Colour(0xff172554), isParallel ? juce::Colour(0xff0f2557) : juce::Colour(0xff091126), "PARALLEL");
        capsule(redCapsuleRect, !isParallel, juce::Colour(0xffef4444), !isParallel ? juce::Colour(0xfffca5a5) : juce::Colour(0xff7f1d1d), !isParallel ? juce::Colour(0xffdc2626) : juce::Colour(0xff450a0a), !isParallel ? juce::Colour(0xff5c1010) : juce::Colour(0xff1c0505), "SERIAL");
    }

    void paintSequencer(juce::Graphics& g, juce::Colour accent)
    {
        static const char* stepShort[7] = { "OFF", "SOFT", "HARD", "HARD+", "STOP", "REV", "TURBO" };
        static const juce::uint32 stepColors[7] = { 0xff334155, 0xff0ea5e9, 0xff22c55e, 0xfff59e0b, 0xff1e293b, 0xffa855f7, 0xffef4444 };
        const int curStep = processor.getAirflowEngine().getCurrentStepIndex(); const bool seqOn = processor.apvts.getRawParameterValue("seqEnabled")->load() > 0.5f;
        for (int s = 0; s < 16; ++s)
        {
            const auto r = stepRects[static_cast<size_t>(s)]; const int stVal = juce::jlimit(0, 6, static_cast<int>(processor.apvts.getRawParameterValue("step_" + juce::String(s))->load())); const bool isHead = seqOn && (s == curStep); const juce::Colour col(stepColors[stVal]);
            if (isHead) drawRadialGlow(g, r.getCentreX(), r.getCentreY(), r.getWidth(), col.withAlpha(0.30f));
            g.setGradientFill(juce::ColourGradient(col.withAlpha(isHead ? 0.66f : 0.30f), r.getCentreX(), r.getY(), col.withAlpha(isHead ? 0.36f : 0.14f), r.getCentreX(), r.getBottom(), false)); g.fillRoundedRectangle(r, 4.0f); drawBevel(g, r, 4.0f, col); g.setColour(isHead ? juce::Colours::white : col.withAlpha(0.88f)); g.drawRoundedRectangle(r, 4.0f, isHead ? 1.8f : 1.0f);
            g.setColour(juce::Colours::white); g.setFont(juce::FontOptions(8.5f, juce::Font::bold)); g.drawText("S" + juce::String(s + 1), r.toNearestInt().withTrimmedBottom(14), juce::Justification::centred); g.setFont(juce::FontOptions(9.0f, juce::Font::bold)); g.drawText(stepShort[stVal], r.toNearestInt().withTrimmedTop(12), juce::Justification::centred);
        }
        if (seqOn) { const float target = stepRects[static_cast<size_t>(curStep)].getCentreX(); playheadX = (playheadX <= 0.0f) ? target : (playheadX + (target - playheadX) * 0.35f); g.setColour(juce::Colours::white.withAlpha(0.85f)); g.fillRoundedRectangle(playheadX - 1.5f, stepRects[0].getY() - 4.0f, 3.0f, stepRects[0].getHeight() + 8.0f, 1.5f); drawRadialGlow(g, playheadX, stepRects[0].getCentreY(), 26.0f, juce::Colours::white.withAlpha(0.18f)); }
    }

    void paintKeybed(juce::Graphics& g, juce::Colour accent) {     const auto kb = modKeys.withTrimmedTop(26).reduced(8.0f);          // Subtle felt strip above keys     g.setColour(accent.withAlpha(0.3f));     g.fillRect(juce::Rectangle<float>(kb.getX(), kb.getY() - 2.0f, kb.getWidth(), 2.0f));          const float whiteW = kb.getWidth() / 14.0f;          // All keys are now black with subtle gradient     for (int i = 0; i < 14; ++i)     {         // CORRECTED: Proper chromatic MIDI note mapping         const int midi = 48 + (i / 7) * 12 + (i % 7 == 0 ? 0 : i % 7 == 1 ? 2 : i % 7 == 2 ? 4 : i % 7 == 3 ? 5 : i % 7 == 4 ? 7 : i % 7 == 5 ? 9 : 11);         const bool pressed = processor.getKeyboardState().isNoteOn(1, midi);         const juce::Rectangle<float> wr(kb.getX() + static_cast<float>(i) * whiteW, kb.getY(), whiteW - 2.0f, kb.getHeight());                  // Glow when pressed         if (pressed) drawRadialGlow(g, wr.getCentreX(), wr.getBottom(), wr.getWidth() * 0.8f, accent.withAlpha(0.4f));                  // All-black gradient (top slightly lighter, bottom darker)         const juce::Colour keyTop = pressed ? accent.interpolatedWith(juce::Colour(0xff2a2a2a), 0.3f) : juce::Colour(0xff1a1a1a);         const juce::Colour keyBot = pressed ? accent.interpolatedWith(juce::Colour(0xff0a0a0a), 0.5f) : juce::Colour(0xff050505);         g.setGradientFill(juce::ColourGradient(keyTop, wr.getCentreX(), wr.getY(), keyBot, wr.getCentreX(), wr.getBottom(), false));         g.fillRoundedRectangle(wr, 4.0f);                  // Subtle edge highlight         g.setColour(juce::Colours::white.withAlpha(pressed ? 0.15f : 0.08f));         g.drawLine(wr.getX() + 2.0f, wr.getY() + 1.0f, wr.getRight() - 2.0f, wr.getY() + 1.0f, 1.0f);                  // Dark border         g.setColour(juce::Colour(0xff000000));         g.drawRoundedRectangle(wr, 4.0f, 1.0f);                  // Octave labels         if (i % 7 == 0)         {             g.setColour(juce::Colour(0xff666666));             g.setFont(juce::FontOptions(8.5f, juce::Font::bold));             g.drawText("C" + juce::String(3 + i / 7), wr.toNearestInt().withTrimmedTop(38), juce::Justification::centred);         }     } }
    {
        const auto kb = modKeys.withTrimmedTop(26).reduced(8.0f);
        g.setColour(accent.withAlpha(0.5f)); g.fillRect(juce::Rectangle<float>(kb.getX(), kb.getY() - 2.0f, kb.getWidth(), 2.0f));
        static const int whiteSemis[7] = { 0, 2, 4, 5, 7, 9, 11 }, blackSemis[5] = { 1, 3, 6, 8, 10 }, blackAfterWhite[5] = { 0, 1, 3, 4, 5 };
        const float whiteW = kb.getWidth() / 14.0f;
        for (int i = 0; i < 14; ++i)
        {
            const int midi = 48 + (i / 7) * 12 + whiteSemis[i % 7]; const bool pressed = processor.getKeyboardState().isNoteOn(1, midi); const juce::Rectangle<float> wr(kb.getX() + static_cast<float>(i) * whiteW, kb.getY(), whiteW - 2.0f, kb.getHeight());
            if (pressed) drawRadialGlow(g, wr.getCentreX(), wr.getBottom(), wr.getWidth(), accent.withAlpha(0.30f));
            const juce::Colour keyTop = pressed ? accent.interpolatedWith(juce::Colours::white, 0.45f) : juce::Colour(0xfff1f5f9), keyBot = pressed ? accent : juce::Colour(0xffb8c2cc);
            g.setGradientFill(juce::ColourGradient(keyTop, wr.getCentreX(), wr.getY(), keyBot, wr.getCentreX(), wr.getBottom(), false)); g.fillRoundedRectangle(wr, 4.0f); g.setColour(juce::Colour(0xff090d0a)); g.drawRoundedRectangle(wr, 4.0f, 1.0f); g.setColour(juce::Colours::white.withAlpha(0.5f)); g.drawLine(wr.getX() + 2.0f, wr.getY() + 1.5f, wr.getRight() - 2.0f, wr.getY() + 1.5f, 1.0f);
            if (i % 7 == 0) { g.setColour(juce::Colour(0xff475569)); g.setFont(juce::FontOptions(9.0f, juce::Font::bold)); g.drawText("C" + juce::String(3 + i / 7), wr.toNearestInt().withTrimmedTop(40), juce::Justification::centred); }
        }
        for (int oct = 0; oct < 2; ++oct) for (int b = 0; b < 5; ++b)
        {
            const int midi = 48 + oct * 12 + blackSemis[b]; const bool pressed = processor.getKeyboardState().isNoteOn(1, midi); const int whiteIdx = oct * 7 + blackAfterWhite[b]; const float bx = kb.getX() + (static_cast<float>(whiteIdx) + 0.68f) * whiteW; const juce::Rectangle<float> br(bx, kb.getY(), whiteW * 0.64f, kb.getHeight() * 0.58f);
            g.setColour(juce::Colours::black.withAlpha(0.6f)); g.fillRoundedRectangle(br.translated(1.5f, 2.5f), 3.0f); g.setGradientFill(juce::ColourGradient(pressed ? accent.brighter(0.2f) : juce::Colour(0xff334155), br.getCentreX(), br.getY(), pressed ? accent.darker(0.3f) : juce::Colour(0xff070b08), br.getCentreX(), br.getBottom(), false)); g.fillRoundedRectangle(br, 3.0f); g.setColour(juce::Colours::white.withAlpha(0.20f)); g.fillRect(juce::Rectangle<float>(br.getX() + 3.0f, br.getY() + 2.0f, br.getWidth() - 6.0f, 2.0f)); g.setColour(juce::Colour(0xff1e293b)); g.drawRoundedRectangle(br, 3.0f, 1.0f);
        }
    }

    void paintHudChrome(juce::Graphics& g)
    {
        if (activeSkin != 2) return;
        const int w = getWidth(), h = getHeight(); const juce::Colour ret = juce::Colour(0xff4ade80); g.setColour(ret.withAlpha(0.7f));
        auto brk = [&](float x, float y, float dx, float dy) { g.drawLine(x, y, x + dx, y, 2.f); g.drawLine(x, y, x, y + dy, 2.f); };
        brk(14, 14, 26, 26); brk((float)w - 14, 14, -26, 26); brk(14, (float)h - 14, 26, -26); brk((float)w - 14, (float)h - 14, -26, -26);
        g.setFont(juce::FontOptions(9.0f, juce::Font::bold)); g.setColour(ret.withAlpha(0.6f)); g.drawText("VISOR MODE: IR", 16, h - 30, 160, 14, juce::Justification::left); g.drawText("THERMAL SIG: MAX", w - 176, h - 30, 160, 14, juce::Justification::right);
    }

    void paintGrainOverlay(juce::Graphics& g)
    {
        const int w = getWidth(), h = getHeight(); g.setColour(juce::Colours::black.withAlpha(activeSkin == 2 ? 0.18f : 0.10f)); for (int y = 0; y < h; y += 3) g.fillRect(juce::Rectangle<int>(0, y, w, 1));
        const float band = std::fmod(hudSweep, static_cast<float>(h)); g.setColour(juce::Colour(0xff4ade80).withAlpha(0.045f)); g.fillRect(juce::Rectangle<float>(0, band - 60.0f, (float)w, 60.0f));
        if (grainCache.isNull()) { grainCache = juce::Image(juce::Image::ARGB, 256, 256, true); juce::Image::BitmapData bd(grainCache, juce::Image::BitmapData::readWrite); juce::Random r(9); for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) { const auto v = static_cast<juce::uint8>(r.nextInt(40)); bd.setPixelColour(x, y, juce::Colour(v, v + 4, v).withAlpha(activeSkin == 2 ? 0.10f : 0.05f)); } }
        for (int ty = 0; ty < h; ty += 256) for (int tx = 0; tx < w; tx += 256) g.drawImageAt(grainCache, tx, ty);
        g.setColour(juce::Colour(0xff1f8a3a).withAlpha(activeSkin == 2 ? 0.05f : 0.025f)); g.fillRect(juce::Rectangle<int>(0, 0, w, h));
        juce::ColourGradient vig(juce::Colours::transparentBlack, (float)w * 0.5f, (float)h * 0.5f, juce::Colours::black.withAlpha(0.6f), (float)w * 0.5f, (float)h, true); g.setGradientFill(vig); g.fillRect(juce::Rectangle<int>(0, 0, w, h));
    }

    void timerCallback() override
    {
        const float env = processor.getAirflowEngine().getCurrentPressureEnvelope(); const int curFan = static_cast<int>(processor.apvts.getRawParameterValue("fanMode")->load()); const float dir = (curFan == 4) ? -1.0f : 1.0f; rotorAngle += (0.14f + env * 0.24f) * dir; hudSweep += 2.2f;
        const float l = processor.getPeakL(), rr = processor.getPeakR(); peakHoldL = std::max(l, peakHoldL * 0.94f); peakHoldR = std::max(rr, peakHoldR * 0.94f);
        if (testLoopActive) { ++testTickCounter; const float bpm = processor.apvts.getRawParameterValue("seqBpm")->load(); const int ticksPerNote = std::max(5, static_cast<int>(std::round((60.0f / bpm) * 30.0f))); if (testTickCounter >= ticksPerNote) { testTickCounter = 0; static const int melody[8] = { 62, 65, 69, 67, 64, 60, 62, 74 }; if (testLeadMidi >= 0) processor.getKeyboardState().noteOff(1, testLeadMidi, 0.0f); testLeadMidi = melody[testNoteStep % 8]; ++testNoteStep; processor.getKeyboardState().noteOn(1, testLeadMidi, 0.85f); } }
        repaint();
    }

    TurbineCoreAudioProcessor& processor;
    TurbineLookAndFeel lookAndFeel;
    juce::Image chassisCache, grainCache;
    int cachedSkinId = -1;
    int activeSkin = 2, activeCategoryFilter = 0, lcdScrollOffset = 0;
    float rotorAngle = 0.0f, hudSweep = 0.0f, playheadX = 0.0f, peakHoldL = 0.0f, peakHoldR = 0.0f;
    int activeMouseMidiNote = -1, testLeadMidi = -1, testNoteStep = 0, testTickCounter = 0;
    bool testLoopActive = false, testDroneActive = false;

    juce::Rectangle<float> modPresets, modSkin, modMorph, modVoices, modTurbine, modMonitor, modCapsules, modAirflow, modFilter, modFx, modSpace, modSeq, modKeys;
    juce::Rectangle<float> turbineRect, scopeRect, vuRect, blueCapsuleRect, redCapsuleRect;
    std::array<juce::Rectangle<float>, 3> skinCardRects {};
    std::array<juce::Rectangle<float>, 5> lcdCatRects {};
    std::array<juce::Rectangle<float>, 5> lcdRowRects {};
    std::array<juce::Rectangle<float>, 14> instrumentRects {};
    std::array<juce::Rectangle<float>, 6> fanModeRects {};
    std::array<juce::Rectangle<float>, 16> stepRects {};

    juce::TextButton presetPrevBtn, presetNextBtn, persBeautifulBtn, persFuturisticBtn, persAggressiveBtn, testLoopBtn, seqToggleBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> seqToggleAttachment;
    juce::Slider bpmSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bpmAttachment;
    KnobUnit pressureKnob, turbulenceKnob, breathKnob, driftKnob, cutoffKnob, resKnob, rpmKnob, masterKnob, driveKnob, crystalKnob, subKnob, cycloneKnob, delayKnob, reverbKnob, voxKnob;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineCoreEditor)
};

#pragma once
#include "TurbineCoreSkin.h"

namespace turbinecore
{
struct TurbineCoreLookAndFeel : public juce::LookAndFeel_V4
{
    Skin skin;
    explicit TurbineCoreLookAndFeel (Skin s) : skin (s) {}

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                           float value, float start, float end,
                           juce::Slider&) override
    {
        auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (2.0f);
        auto c = bounds.getCentre();
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto arcR = radius - 4.0f;

        juce::Path track;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, start, end, true);
        g.setColour (skin.knobEdge);
        g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path live;
        live.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, start, start + (end - start) * value, true);
        g.setColour (skin.accent);
        g.strokePath (live, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        auto knobR = radius * 0.65f;
        g.setColour (skin.knobBody);
        g.fillEllipse (c.x - knobR, c.y - knobR, knobR * 2.0f, knobR * 2.0f);
        
        g.setColour (skin.knobHighlight); 
        g.fillEllipse (c.x - knobR + 2, c.y - knobR + 2, knobR * 2.0f - 4, knobR * 1.0f);
        
        g.setColour (skin.knobEdge); 
        g.drawEllipse (c.x - knobR, c.y - knobR, knobR * 2.0f, knobR * 2.0f, 1.5f);

        auto angle = start + (end - start) * value;
        g.setColour (skin.text);
        g.drawLine ({ c.getPointAtDistance (knobR * 0.3f, angle),
                      c.getPointAtDistance (knobR * 0.85f, angle) }, 3.0f);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b,
                               const juce::Colour&, bool highlight, bool) override
    {
        auto on = b.getToggleState();
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        
        if (on)
        {
            g.setColour (skin.lit);
            g.fillRoundedRectangle (r, 4.0f);
            g.setColour (skin.accentGlow);
            g.drawRoundedRectangle (r, 4.0f, 2.0f);
        }
        else
        {
            g.setColour (skin.unlit);
            g.fillRoundedRectangle (r, 4.0f);
            g.setColour (skin.unlitInner); 
            g.fillRoundedRectangle (r.reduced (2.0f), 3.0f);
            g.setColour (skin.unlitEdge);
            g.drawRoundedRectangle (r, 4.0f, 1.0f);
        }
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setColour (b.getToggleState() ? skin.bg : skin.textDim); 
        g.setFont (juce::Font (juce::FontOptions(10.0f)).withStyle ("bold"));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 2),
                          juce::Justification::centred, 1);
    }
};
} // namespace turbinecore

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_graphics/juce_graphics.h>
#include <array>
#include <functional>

namespace TurbineUI
{
    class AlienLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        AlienLookAndFeel()
        {
            setColour (juce::Slider::backgroundColourId, juce::Colour (0xff0a0c0a));
            setColour (juce::Slider::trackColourId, juce::Colour (0xff39ff5a));
            setColour (juce::Slider::thumbColourId, juce::Colour (0xff54ff7a));
            setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff39ff5a));
            setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xff54ff7a));
            setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff101410));
            setColour (juce::ComboBox::textColourId, juce::Colour (0xff39ff5a));
            setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff2a332a));
            setColour (juce::ComboBox::arrowColourId, juce::Colour (0xff39ff5a));
            setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1d7a30));
            setColour (juce::TextButton::textColourOffId, juce::Colours::white);
            setColour (juce::TextButton::textColourOnId, juce::Colours::black);
            setColour (juce::Label::textColourId, juce::Colour (0xff54ff7a));
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                               juce::Slider& slider) override
        {
            auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
            auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
            auto cx = bounds.getCentreX(), cy = bounds.getCentreY();
            auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

            g.setColour (juce::Colour (0xff1a1c1a));
            g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
            g.setColour (juce::Colour (0xff2a332a));
            g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 2.0f);

            juce::Path valueArc;
            valueArc.addCentredArc (cx, cy, radius * 0.8f, radius * 0.8f, 0.0f,
                                    rotaryStartAngle, angle, true);
            g.setColour (juce::Colour (0x4439ff5a));
            g.strokePath (valueArc, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (juce::Colour (0xff39ff5a));
            g.strokePath (valueArc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            g.setColour (juce::Colour (0xff0a0c0a));
            g.fillEllipse (cx - radius * 0.7f, cy - radius * 0.7f, radius * 1.4f, radius * 1.4f);

            juce::Path pointer;
            pointer.addRectangle (-1.5f, -radius * 0.8f, 3.0f, radius * 0.6f);
            pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
            g.setColour (juce::Colour (0xff54ff7a));
            g.fillPath (pointer);

            g.setFont (juce::Font (10.0f));
            g.setColour (juce::Colour (0xff54ff7a));
            g.drawText (slider.getName(), x, y + height - 14, width, 12, juce::Justification::centred);
        }

        void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float minSliderPos, float maxSliderPos,
                               const juce::Slider::SliderStyle style, juce::Slider& slider) override
        {
            juce::ignoreUnused (minSliderPos, maxSliderPos, style, slider);
            auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
            const float trackWidth = 8.0f;
            juce::Rectangle<float> track (bounds.getCentreX() - trackWidth / 2.0f,
                                          bounds.getY() + 8.0f, trackWidth, bounds.getHeight() - 16.0f);
            g.setColour (juce::Colour (0xff0a0c0a));
            g.fillRoundedRectangle (track, 4.0f);
            g.setColour (juce::Colour (0xff2a332a));
            g.drawRoundedRectangle (track, 4.0f, 1.0f);

            juce::Rectangle<float> fill (track.getX(), sliderPos, track.getWidth(), track.getBottom() - sliderPos);
            g.setColour (juce::Colour (0xff39ff5a));
            g.fillRoundedRectangle (fill, 4.0f);

            juce::Rectangle<float> thumb (bounds.getCentreX() - 12.0f, sliderPos - 6.0f, 24.0f, 12.0f);
            g.setColour (juce::Colour (0xff3a4038));
            g.fillRoundedRectangle (thumb, 3.0f);
            g.setColour (juce::Colour (0xff54ff7a));
            g.fillRect (thumb.getCentreX() - 4.0f, thumb.getY() + 4.0f, 8.0f, 4.0f);
        }

        void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& backgroundColour,
                                   bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
        {
            juce::ignoreUnused (backgroundColour, shouldDrawButtonAsHighlighted);
            auto bounds = b.getLocalBounds().toFloat().reduced (2.0f);
            const bool isOn = b.getToggleState() || shouldDrawButtonAsDown;

            if (isOn)
            {
                g.setColour (juce::Colour (0x6639ff5a));
                g.fillRoundedRectangle (bounds.expanded (4.0f), 8.0f);
            }
            g.setColour (isOn ? juce::Colour (0xff39ff5a) : juce::Colour (0xff1d7a30));
            g.fillRoundedRectangle (bounds, 6.0f);
            g.setColour (juce::Colour (0xff54ff7a));
            g.drawRoundedRectangle (bounds, 6.0f, 1.5f);
        }

        void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
        {
            g.setColour (b.getToggleState() ? juce::Colours::black : juce::Colours::white);
            g.setFont (juce::Font (14.0f, juce::Font::bold));
            g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
        }
    };

    class CockpitBackground : public juce::Component
    {
    public:
        void resized() override { build(); }
        void paint (juce::Graphics& g) override
        {
            if (cache.isNull()) build();
            if (! cache.isNull()) g.drawImageAt (cache, 0, 0);
        }

    private:
        juce::Image cache;
        void build()
        {
            const int w = getWidth(), h = getHeight();
            if (w < 10 || h < 10) return;
            cache = juce::Image (juce::Image::ARGB, w, h, true);
            juce::Graphics g (cache);
            g.fillAll (juce::Colour (0xff040704));

            juce::Random rnd (7);
            for (int i = 0; i < 150; ++i)
            {
                g.setColour (juce::Colour (0xff54ff7a).withAlpha (rnd.nextFloat() * 0.8f));
                g.fillEllipse (rnd.nextFloat() * (float) w, rnd.nextFloat() * 140.0f, 1.5f, 1.5f);
            }

            auto cons = juce::Rectangle<float> (10.0f, 140.0f, (float) w - 20.0f, (float) h - 150.0f);
            juce::ColourGradient slab (juce::Colour (0xff101410), 0.0f, cons.getY(),
                                       juce::Colour (0xff0a0c0a), 0.0f, cons.getBottom(), false);
            g.setGradientFill (slab);
            g.fillRoundedRectangle (cons, 12.0f);

            for (int i = 0; i < 8; ++i)
            {
                auto cx = cons.getX() + rnd.nextFloat() * cons.getWidth();
                auto cy = cons.getY() + rnd.nextFloat() * cons.getHeight();
                juce::ColourGradient burn (juce::Colours::black.withAlpha (0.6f), cx, cy,
                                           juce::Colours::transparentBlack, cx + 80.0f, cy, true);
                g.setGradientFill (burn);
                g.fillEllipse (cx - 80.0f, cy - 80.0f, 160.0f, 160.0f);
            }

            g.setColour (juce::Colour (0xff2a332a));
            g.drawRoundedRectangle (cons, 12.0f, 3.0f);

            g.setColour (juce::Colours::black.withAlpha (0.2f));
            for (int y = 0; y < h; y += 3) g.fillRect (0, y, w, 1);

            juce::ColourGradient vig (juce::Colours::transparentBlack, (float) w / 2.0f, (float) h / 2.0f,
                                      juce::Colours::black.withAlpha (0.7f), (float) w / 2.0f, (float) h, true);
            g.setGradientFill (vig);
            g.fillRect (0, 0, w, h);
        }
    };

    class AirflowFan : public juce::Component, private juce::Timer
    {
    public:
        AirflowFan() { startTimerHz (60); }
        ~AirflowFan() override { stopTimer(); }
        void setPressure (float p) { pressure = juce::jlimit (0.0f, 1.0f, p); }

        void paint (juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced (10.0f);
            auto c = b.getCentre();
            auto r = b.getWidth() * 0.5f;

            g.setColour (juce::Colour (0xff1a1c1a)); g.fillEllipse (b);
            g.setColour (juce::Colour (0xff2a332a)); g.drawEllipse (b, 4.0f);
            g.setColour (juce::Colours::black);      g.fillEllipse (b.reduced (12.0f));

            g.saveState();
            g.addTransform (juce::AffineTransform::rotation (angle, c.x, c.y));
            g.setColour (juce::Colour (0xff3a4038));
            for (int i = 0; i < 12; ++i)
            {
                const float a = (float) i * juce::MathConstants<float>::twoPi / 12.0f;
                juce::Path blade;
                blade.addCentredArc (c.x, c.y, r * 0.2f, r * 0.2f, 0.0f, a - 0.2f, a + 0.2f, true);
                blade.addCentredArc (c.x, c.y, r * 0.9f, r * 0.9f, 0.0f, a + 0.1f, a - 0.1f, true);
                blade.closeSubPath();
                g.fillPath (blade);
            }
            g.restoreState();

            const float hubR = r * 0.25f;
            g.setColour (juce::Colour (0xff39ff5a).withAlpha (0.2f + pressure * 0.8f));
            g.fillEllipse (c.x - hubR, c.y - hubR, hubR * 2.0f, hubR * 2.0f);
            g.setColour (juce::Colour (0xff1a1c1a));
            g.fillEllipse (c.x - hubR * 0.5f, c.y - hubR * 0.5f, hubR, hubR);
        }

    private:
        void timerCallback() override
        {
            angle += (0.02f + pressure * 0.4f);
            if (angle > juce::MathConstants<float>::twoPi)
                angle -= juce::MathConstants<float>::twoPi;
            repaint();
        }
        float pressure = 0.0f;
        float angle = 0.0f;
    };

    class StepSeqGrid : public juce::Component
    {
    public:
        std::array<int, 16> steps {};
        std::function<void (int, int)> onChange;

        void paint (juce::Graphics& g) override
        {
            auto cell = getLocalBounds().toFloat().reduced (4.0f);
            const float cw = cell.getWidth() / 8.0f, ch = cell.getHeight() / 2.0f;
            for (int i = 0; i < 16; ++i)
            {
                auto r = juce::Rectangle<float> (cell.getX() + (float) (i % 8) * cw,
                                                 cell.getY() + (float) (i / 8) * ch, cw, ch).reduced (3.0f);
                g.setColour (juce::Colour (0xff101410)); g.fillRoundedRectangle (r, 4.0f);
                g.setColour (juce::Colour (0xff2a332a)); g.drawRoundedRectangle (r, 4.0f, 1.0f);

                const int val = steps[(size_t) i];
                if (val > 0)
                {
                    g.setColour (juce::Colour (0xff39ff5a).withAlpha (0.3f + ((float) val / 4.0f) * 0.7f));
                    g.fillRoundedRectangle (r.reduced (4.0f), 3.0f);
                }
            }
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            auto cell = getLocalBounds().toFloat().reduced (4.0f);
            const int col = (int) ((e.x - cell.getX()) / (cell.getWidth() / 8.0f));
            const int row = (int) ((e.y - cell.getY()) / (cell.getHeight() / 2.0f));
            const int idx = row * 8 + col;
            if (idx >= 0 && idx < 16)
            {
                steps[(size_t) idx] = (steps[(size_t) idx] + 1) % 5;
                repaint();
                if (onChange) onChange (idx, steps[(size_t) idx]);
            }
        }
    };
}

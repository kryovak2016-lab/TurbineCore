#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// CHANGE THIS TO 0 FOR GREEN NVG COCKPIT
#define THERMAL_COCKPIT 1 

namespace TurbineAlien
{
    // Color Palettes
    namespace Colors
    {
#if THERMAL_COCKPIT
        const juce::Colour bg = juce::Colour(0xff050202); // Deep charred black
        const juce::Colour panel = juce::Colour(0xff1a0f0a); // Burnt rust/brown
        const juce::Colour accent = juce::Colour(0xffff5500); // White-hot orange
        const juce::Colour accentDim = juce::Colour(0xff8a2a00);
        const juce::Colour screen = juce::Colour(0xff0a140a); // Dark green CRT
        const juce::Colour screenText = juce::Colour(0xff55ff55); // Phosphor green
        const juce::Colour metal = juce::Colour(0xff3a3028); // Rusted metal
#else
        const juce::Colour bg = juce::Colour(0xff020502); // Deep black
        const juce::Colour panel = juce::Colour(0xff0a140a); // Dark green metal
        const juce::Colour accent = juce::Colour(0xff39ff5a); // NVG Green
        const juce::Colour accentDim = juce::Colour(0xff1d7a30);
        const juce::Colour screen = juce::Colour(0xff03140a);
        const juce::Colour screenText = juce::Colour(0xff54ff7a);
        const juce::Colour metal = juce::Colour(0xff2a332a);
#endif
    }

    // 1. The Background Component
    class CockpitBackground : public juce::Component
    {
    public:
        void resized() override { build(); }
        void paint(juce::Graphics& g) override { if (!cache.isNull()) g.drawImageAt(cache, 0, 0); }
    private:
        juce::Image cache;
        void build()
        {
            int w = getWidth(), h = getHeight();
            if (w < 10 || h < 10) return;
            cache = juce::Image(juce::Image::ARGB, w, h, true);
            juce::Graphics g(cache);
            g.fillAll(Colors::bg);

            // Space Canopy (Top 20%)
            juce::Random rnd(7);
            for (int i = 0; i < 150; ++i) {
                g.setColour(Colors::accent.withAlpha(rnd.nextFloat() * 0.8f));
                g.fillEllipse(rnd.nextFloat() * w, rnd.nextFloat() * (h * 0.2f), 1.5f, 1.5f);
            }

            // Burned Console Slab
            auto cons = juce::Rectangle<float>(10.f, h * 0.2f, (float)w - 20.f, (float)h * 0.8f - 10.f);
            juce::ColourGradient slab(Colors::panel, 0, cons.getY(), juce::Colour(0xff000000), 0, cons.getBottom(), false);
            g.setGradientFill(slab);
            g.fillRoundedRectangle(cons, 12.f);
            
            // Scorch marks
            for (int i = 0; i < 12; ++i) {
                auto cx = cons.getX() + rnd.nextFloat() * cons.getWidth();
                auto cy = cons.getY() + rnd.nextFloat() * cons.getHeight();
                juce::ColourGradient burn(juce::Colours::black.withAlpha(0.7f), cx, cy, juce::Colours::transparentBlack, cx + 100.f, cy, true);
                g.setGradientFill(burn);
                g.fillEllipse(cx - 100, cy - 100, 200, 200);
            }

            // Alien Glyphs / Circuit traces
            g.setColour(Colors::accentDim.withAlpha(0.3f));
            for (int i = 0; i < 40; ++i) {
                auto x = cons.getX() + rnd.nextFloat() * cons.getWidth();
                auto y = cons.getY() + rnd.nextFloat() * cons.getHeight();
                g.drawLine(x, y, x + rnd.nextFloat() * 20.f - 10.f, y + rnd.nextFloat() * 20.f - 10.f, 1.f);
            }

            // Predator Scanlines & Vignette
            g.setColour(juce::Colours::black.withAlpha(0.25f));
            for (int y = 0; y < h; y += 3) g.fillRect(0, y, w, 1);
            juce::ColourGradient vig(juce::Colours::transparentBlack, (float)w / 2, (float)h / 2, juce::Colours::black.withAlpha(0.8f), (float)w / 2, (float)h, true);
            g.setGradientFill(vig);
            g.fillRect(0, 0, w, h);
        }
    };

    // 2. The Alien LookAndFeel
    class AlienLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                              float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider) override
        {
            auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(4.0f);
            auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
            auto cx = bounds.getCentreX(), cy = bounds.getCentreY();
            auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

            // Metallic housing
            g.setColour(Colors::metal);
            g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
            g.setColour(Colors::bg);
            g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 2.0f);

            // Glowing value arc
            juce::Path valueArc;
            valueArc.addCentredArc(cx, cy, radius * 0.8f, radius * 0.8f, 0.0f, rotaryStartAngle, angle, true);
            g.setColour(Colors::accent.withAlpha(0.4f));
            g.strokePath(valueArc, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(Colors::accent);
            g.strokePath(valueArc, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            // Inner dial
            g.setColour(Colors::bg);
            g.fillEllipse(cx - radius * 0.7f, cy - radius * 0.7f, radius * 1.4f, radius * 1.4f);

            // Pointer
            juce::Path pointer;
            pointer.addRectangle(-1.5f, -radius * 0.8f, 3.0f, radius * 0.6f);
            pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
            g.setColour(Colors::screenText);
            g.fillPath(pointer);
        }

        void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                              float sliderPos, float minSliderPos, float maxSliderPos,
                              const juce::Slider::SliderStyle style, juce::Slider& slider) override
        {
            auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat();
            const float trackWidth = 8.0f;
            juce::Rectangle<float> track(bounds.getCentreX() - trackWidth / 2.0f, bounds.getY() + 8.0f, trackWidth, bounds.getHeight() - 16.0f);
            
            g.setColour(Colors::bg);
            g.fillRoundedRectangle(track, 4.0f);
            g.setColour(Colors::metal);
            g.drawRoundedRectangle(track, 4.0f, 1.0f);

            juce::Rectangle<float> fill(track.getX(), sliderPos, track.getWidth(), track.getBottom() - sliderPos);
            g.setColour(Colors::accent);
            g.fillRoundedRectangle(fill, 4.0f);

            juce::Rectangle<float> thumb(bounds.getCentreX() - 12.0f, sliderPos - 6.0f, 24.0f, 12.0f);
            g.setColour(Colors::metal);
            g.fillRoundedRectangle(thumb, 3.0f);
            g.setColour(Colors::screenText);
            g.fillRect(thumb.getCentreX() - 4.0f, thumb.getY() + 4.0f, 8.0f, 4.0f);
        }

        void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour& backgroundColour,
                                  bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
        {
            auto bounds = b.getLocalBounds().toFloat().reduced(2.0f);
            const bool isOn = b.getToggleState() || shouldDrawButtonAsDown;

            if (isOn) {
                g.setColour(Colors::accent.withAlpha(0.3f));
                g.fillRoundedRectangle(bounds.expanded(4.0f), 8.0f);
            }
            g.setColour(isOn ? Colors::accent : Colors::metal);
            g.fillRoundedRectangle(bounds, 6.0f);
            g.setColour(Colors::screenText);
            g.drawRoundedRectangle(bounds, 6.0f, 1.5f);
        }

        void drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool) override
        {
            g.setColour(b.getToggleState() ? Colors::bg : Colors::screenText);
            g.setFont(juce::Font(14.0f, juce::Font::bold));
            g.drawText(b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
        }
    };
}

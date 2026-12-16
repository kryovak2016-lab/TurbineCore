#include <juce_gui_basics/juce_gui_basics.h>

namespace TurbineUI 
{
    // --- 1. The NVG Cockpit Background ---
    class CockpitBackground : public juce::Component
    {
    public:
        void resized() override { build(); }
        void paint(juce::Graphics& g) override
        {
            if (cache.isNull()) build();
            g.drawImageAt(cache, 0, 0);
        }
    private:
        juce::Image cache;
        void build()
        {
            int w = getWidth(), h = getHeight();
            if (w < 10 || h < 10) return;
            cache = juce::Image(juce::Image::ARGB, w, h, true);
            juce::Graphics g(cache);
            
            // NVG Green Palette
            auto bg = juce::Colour(0xff040704);
            auto panel = juce::Colour(0xff101410);
            auto accent = juce::Colour(0xff39ff5a);
            auto accentDim = juce::Colour(0xff1d7a30);

            g.fillAll(bg);

            // Space canopy (top)
            juce::Random rnd(7);
            g.setColour(accent.withAlpha(0.6f));
            for (int i = 0; i < 120; ++i)
                g.fillEllipse(rnd.nextFloat() * w, rnd.nextFloat() * 120.f, 1.5f, 1.5f);

            // Console slab
            auto cons = juce::Rectangle<float>(8.f, 120.f, (float)w - 16.f, (float)h - 128.f);
            g.setColour(panel);
            g.fillRoundedRectangle(cons, 10.f);
            g.setColour(accentDim);
            g.drawRoundedRectangle(cons, 10.f, 2.f);

            // Scanlines (The Predator Vision look)
            g.setColour(juce::Colours::black.withAlpha(0.18f));
            for (int y = 0; y < h; y += 3) g.fillRect(0, y, w, 1);

            // Vignette
            juce::ColourGradient vig(juce::Colours::transparentBlack, (float)w / 2, (float)h / 2,
                juce::Colours::black.withAlpha(0.6f), (float)w / 2, (float)h, true);
            g.setGradientFill(vig);
            g.fillRect(0, 0, w, h);
        }
    };

    // --- 2. Pressure-Reactive Airflow Fan ---
    class AirflowFan : public juce::Component, private juce::Timer
    {
    public:
        AirflowFan() { startTimerHz(30); }
        void setPressure(float p) { pressure = juce::jlimit(0.0f, 1.0f, p); } // 0.0 to 1.0

        void paint(juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced(6.f);
            auto c = b.getCentre(); auto r = b.getWidth() * 0.5f;
            auto accent = juce::Colour(0xff39ff5a);
            auto metal = juce::Colour(0xff3a4038);

            // Housing
            g.setColour(metal); g.fillEllipse(b);
            g.setColour(juce::Colours::black); g.fillEllipse(b.reduced(6.f));

            // Blades
            g.saveState();
            g.addTransform(juce::AffineTransform::rotation(angle, c.x, c.y));
            g.setColour(accent.withAlpha(0.5f + pressure * 0.5f));
            for (int i = 0; i < 12; ++i) {
                float a = i * juce::MathConstants<float>::twoPi / 12.f;
                g.drawLine(c.x, c.y, c.x + std::cos(a) * r * 0.85f, c.y + std::sin(a) * r * 0.85f, 2.5f);
            }
            g.restoreState();

            // Hub
            g.setColour(metal.brighter(0.2f)); g.fillEllipse(c.x - r * 0.2f, c.y - r * 0.2f, r * 0.4f, r * 0.4f);
        }

        void timerCallback() override
        {
            // Spin speed scales with air pressure
            angle += (0.05f + pressure * 0.6f);
            repaint();
        }

        float pressure = 0.f;
        float angle = 0.f;
    };

    // --- 3. 16-Step Airflow Sequencer Grid ---
    class StepSeqGrid : public juce::Component
    {
    public:
        std::array<int, 16> steps {}; // 0=Off, 1=Soft, 2=Med, 3=Hard, 4=Burst
        std::function<void(int, int)> onChange;

        void paint(juce::Graphics& g) override
        {
            auto cell = getLocalBounds().toFloat().reduced(4.f);
            auto accent = juce::Colour(0xff39ff5a);
            auto panelEdge = juce::Colour(0xff2a332a);
            
            const float cw = cell.getWidth() / 8.f, ch = cell.getHeight() / 2.f;
            for (int i = 0; i < 16; ++i) {
                auto r = juce::Rectangle<float>(cell.getX() + (i % 8) * cw, cell.getY() + (i / 8) * ch, cw, ch).reduced(2.f);
                g.setColour(panelEdge); g.fillRoundedRectangle(r, 3.f);
                
                int val = steps[i];
                if (val > 0) {
                    float alpha = 0.2f + (val / 4.f) * 0.8f;
                    g.setColour(accent.withAlpha(alpha));
                    g.fillRoundedRectangle(r.reduced(2.f), 2.f);
                }
            }
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            auto cell = getLocalBounds().toFloat().reduced(4.f);
            int col = (int)((e.x - cell.getX()) / (cell.getWidth() / 8.f));
            int row = (int)((e.y - cell.getY()) / (cell.getHeight() / 2.f));
            int idx = row * 8 + col;

            if (idx >= 0 && idx < 16) {
                steps[idx] = (steps[idx] + 1) % 5; // Cycle Off -> Burst
                repaint();
                if (onChange) onChange(idx, steps[idx]);
            }
        }
    };
}

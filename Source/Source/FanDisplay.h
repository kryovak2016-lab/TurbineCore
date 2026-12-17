#pragma once
#include <JuceHeader.h>

class FanDisplay : public juce::Component, public juce::Timer
{
public:
    FanDisplay()
    {
        // This makes the fan spin 60 times a second
        startTimerHz(60); 
    }

    void timerCallback() override
    {
        // This is the speed. We will link this to the knob later.
        float speed = 0.05f; 
        angle += speed;
        repaint(); // This tells the screen to update
    }

    void paint(juce::Graphics& g) override
    {
        // For now, this just draws a spinning line so we know it works
        auto bounds = getLocalBounds().toFloat();
        auto centre = bounds.getCentre();
        auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.4f;

        g.setColour(juce::Colours::cyan);
        g.drawLine({ centre, centre.getPointAtDistance(radius, angle) }, 4.0f);
    }

private:
    float angle = 0.0f;
};

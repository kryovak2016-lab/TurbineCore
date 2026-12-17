#pragma once
#include <JuceHeader.h>

class FanDisplay : public juce::Component, public juce::Timer
{
public:
    FanDisplay()
    {
        // Spin at 60 frames per second
        startTimerHz(60); 
    }

    ~FanDisplay() override
    {
        stopTimer();
    }

    void timerCallback() override
    {
        // Speed of rotation. We will link this to the knob later.
        float speed = 0.05f; 
        angle += speed;
        repaint(); 
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        auto centre = bounds.getCentre();
        auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.4f;

        // Draw a 4-blade fan (a simple cross) so it looks like it's spinning
        g.setColour(juce::Colours::cyan);
        
        for (int i = 0; i < 4; ++i)
        {
            float bladeAngle = angle + (juce::MathConstants<float>::pi * 0.5f * i);
            g.drawLine({ centre, centre.getPointAtDistance(radius, bladeAngle) }, 6.0f);
        }

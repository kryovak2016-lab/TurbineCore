#pragma once
#include "../JuceLibraryCode/JuceHeader.h"
#include "../Skin/TurbineCoreLookAndFeel.h"
#include "../TurbineCoreProcessor.h" 
#include "../FanDisplay.h" 

class TurbineCoreEditor : public juce::AudioProcessorEditor
{
public:
    explicit TurbineCoreEditor (TurbineCoreProcessor& p);
    ~TurbineCoreEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    TurbineCoreProcessor& processor;
    std::unique_ptr<turbinecore::TurbineCoreLookAndFeel> lnf;

    struct Card : public juce::Component
    {
        juce::String title;
        void paint (juce::Graphics& g) override
        {
            auto* myLnf = dynamic_cast<turbinecore::TurbineCoreLookAndFeel*> (&getLookAndFeel());
            if (myLnf) 
            {
                auto r = getLocalBounds().toFloat().reduced (0.5f);
                g.setColour (myLnf->skin.cardBg);
                g.fillRoundedRectangle (r, 8.0f);
                g.setColour (myLnf->skin.cardInnerShadow.withAlpha (0.5f));
                g.fillRoundedRectangle (r.reduced (2.0f), 7.0f);
                g.setColour (myLnf->skin.cardEdge);
                g.drawRoundedRectangle (r, 8.0f, 1.0f);
                
                g.setColour (myLnf->skin.accent);
                g.setFont (juce::Font (juce::FontOptions(11.0f)).withStyle ("bold"));
                g.drawText (title, getLocalBounds().removeFromTop (20).reduced (10, 0),
                            juce::Justification::centredLeft, false);
            }
        }
    };

    Card voiceCard, fanCard, shapeCard;
    juce::TextButton voiceButtons[14];
    FanDisplay fan; 

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TurbineCoreEditor)
};

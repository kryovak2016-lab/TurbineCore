#include "TurbineCoreEditor.h"

TurbineCoreEditor::TurbineCoreEditor (TurbineCoreProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    lnf = std::make_unique<turbinecore::TurbineCoreLookAndFeel> (turbinecore::Skin::thermal());
    setLookAndFeel (lnf.get());

    voiceCard.title = "VOICE";
    fanCard.title   = "FAN / AIRFLOW";
    shapeCard.title = "SHAPE";
    
    addAndMakeVisible (voiceCard);
    addAndMakeVisible (fanCard);
    addAndMakeVisible (shapeCard);
    addAndMakeVisible (fan); 

    for (int i = 0; i < 14; ++i)
    {
        voiceButtons[i].setButtonText ("Voice " + juce::String (i + 1)); 
        voiceButtons[i].setClickingTogglesState (true);
        addAndMakeVisible (voiceButtons[i]);
    }

    setSize (1000, 600); 
}

TurbineCoreEditor::~TurbineCoreEditor()
{
    setLookAndFeel (nullptr); 
}

void TurbineCoreEditor::paint (juce::Graphics& g)
{
    g.fillAll (lnf->skin.bg);
}

void TurbineCoreEditor::resized()
{
    auto area = getLocalBounds();

    auto header = area.removeFromTop (area.getHeight() * 0.12);
    auto modules = area.removeFromTop (area.getHeight() * 0.54);
    auto moduleWidth = modules.getWidth();
    
    voiceCard.setBounds (modules.removeFromLeft (moduleWidth * 0.318).reduced (8));
    fanCard.setBounds   (modules.removeFromLeft (moduleWidth * 0.378).reduced (8));
    shapeCard.setBounds (modules.reduced (8));

    auto strip = area; 

    auto voiceArea = voiceCard.getLocalBounds().withTrimmedTop (24).reduced (8);
    auto cellW = (voiceArea.getWidth() - 8) / 2;
    auto cellH = (voiceArea.getHeight() - (6 * 4)) / 7;
    
    for (int i = 0; i < 14; ++i)
    {
        int col = i % 2;
        int row = i / 2;
        voiceButtons[i].setBounds (voiceArea.getX() + col * (cellW + 8),
                                   voiceArea.getY() + row * (cellH + 4), 
                                   cellW, cellH);
    }

    fan.setBounds (getLocalBounds().removeFromCentre (200, 200));
}

#pragma once
#include <JuceHeader.h>
#include "Processor.h"

class TurbineCoreEditor : public juce::AudioProcessorEditor, public juce::Timer,
                          public juce::ListBoxModel
{
public:
    TurbineCoreEditor(TurbineCoreAudioProcessor& p)
        : AudioProcessorEditor(&p), proc(p)
    {
        setSize(1280,720);
        
        // --- Layout Setup ---
        title.setText("TURBINE CORE", juce::dontSendNotification);
        title.setFont(juce::Font(32.0f, juce::Font::bold));
        title.setColour(juce::Label::textColourId, juce::Colour(0xffe0f0ff)); // Pale blue-white text
        addAndMakeVisible(title);

        // Knobs setup
        auto mk=[&](juce::Slider& s,const char* id){
            s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); // Better feel than vertical only
            s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,90,18);
            s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffaaccff));
            s.setColour(juce::Slider::trackColourId, juce::Colour(0xff00ffff)); // Cyan track base
            addAndMakeVisible(s);
            att.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,id,s));
        };
        
        mk(kAir,"airflowPressure"); mk(kTurb,"turbulence"); mk(kBre,"breathNoise");
        mk(kCut,"filterCutoff"); mk(kDrift,"pitchInstability"); mk(kRpm,"fanRpm"); mk(kMas,"masterGain");
        
        const char* names[7]={"AIRFLOW","TURBULENCE","BREATH","CUTOFF","DRIFT","FAN RPM","MASTER"};
        for(int i=0;i<7;++i){
            kLbl[i].setText(names[i],juce::dontSendNotification);
            kLbl[i].setColour(juce::Label::textColourId, juce::Colour(0xff6699cc));
            kLbl[i].setFont(juce::Font(10.0f, juce::Font::bold));
            addAndMakeVisible(kLbl[i]);
        }

        // Mode Buttons
        modeBtn[0].setButtonText("STEALTH"); modeBtn[1].setButtonText("NEON");
        for(auto& b : modeBtn) { 
            b.setClickingTogglesState(true); b.setRadioGroupId(99); 
            b.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff0a1530));
            b.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffffaa00)); // Hot orange when active
            b.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff446688));
            b.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
            addAndMakeVisible(b); 
        }
        modeBtn[1].setToggleState(true, juce::dontSendNotification); 
        
        presetList.setModel(this);
        presetList.setRowHeight(32);
        presetList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0x00000000));
        addAndMakeVisible(presetList);
        
        startTimerHz(60); 
    }
    
    ~TurbineCoreEditor() override {}

    void timerCallback() override { 
        fanAngle += 0.8f + (float)kRpm.getValue() * 3.0f; 
        if(fanAngle > 360.f) fanAngle -= 360.f;
        repaint(); 
    }

    void paint(juce::Graphics& g) override
    {
        // 1. Background & Chassis (Deep Cobalt)
        g.fillAll(juce::Colour(0xff020510));
        
        // Draw Panels with Hard Shadows first
        drawPanelShadow(g, 30, 80, getWidth()-60, getHeight()-180); // Main inner area
        
        // 2. Components
        drawPresetBrowser(g);
        drawHeatTurbine(g); // Centerpiece
        drawSpectrumHUD(g);
        drawReticle(g);     // On top of turbine
        
        // 3. Controls Area Background
        drawControlDeck(g);
        
        // 4. Global Overlays
        drawScanlines(g);
        drawVignette(g); // Darkens edges slightly for focus
    }

    void resized() override
    {
        title.setBounds(40, 20, 400, 40);
        for(int i=0; i<2; ++i) modeBtn[i].setBounds(getWidth()-250+i*80, 25, 70, 30);
        
        presetList.setBounds(40, 100, 280, getHeight()-280);
        
        float y = (float)(getHeight()-140);
        float step = (float)(getWidth()-100)/7.0f;
        juce::Slider* ks[]={&kAir,&kTurb,&kBre,&kCut,&kDrift,&kRpm,&kMas};
        for (int i=0;i<7;++i){
            ks[i]->setBounds(50+(int)(i*step),(int)y,(int)(step-20),120);
            kLbl[i].setBounds(50+(int)(i*step),(int)y-18,(int)(step-20),18); 
        }
    }

private:
    // --- DRAWING HELPERS ---

    void drawPanelShadow(juce::Graphics& g, int x, int y, int w, int h)
    {
        // Offset shadow
        g.setColour(juce::Colour(0x88000000));
        g.fillRect(x+4, y+4, w, h);
        // Panel face
        g.setColour(juce::Colour(0xff0a1530));
        g.fillRect(x, y, w, h);
        // Highlight edge (Top/Left)
        g.setColour(juce::Colour(0x44ffffff));
        g.drawLine(x, y, x+w, y, 1.0f);
        g.drawLine(x, y, x, y+h, 1.0f);
        // Shadow edge (Bottom/Right)
        g.setColour(juce::Colour(0x88000000));
        g.drawLine(x, y+h, x+w, y+h, 1.0f);
        g.drawLine(x+w, y, x+w, y+h, 1.0f);
    }

    void drawHeatTurbine(juce::Graphics& g)
    {
        float cx = (float)getWidth() * 0.5f;
        float cy = (float)getHeight() * 0.45f;
        float radius = 150.0f;

        // Housing Ring (Dark Metal)
        g.setColour(juce::Colour(0xff050a15));
        g.fillEllipse(cx-radius-25, cy-radius-25, (radius+25)*2, (radius+25)*2);
        
        // Inner Bezel Highlight
        g.setColour(juce::Colour(0xff1a2b4c));
        g.drawEllipse(cx-radius-25, cy-radius-25, (radius+25)*2, (radius+25)*2, 2.0f);
        g.setColour(juce::Colour(0x44ffffff));
        g.drawArc(cx-radius-25, cy-radius-25, (radius+25)*2, (radius+25)*2, 0, MathConstants<float>::pi, false, 1.0f);

        // Fan Blades - Solid Colors for Speed & Clarity
        int numBlades = 12;
        float bladeWidthDeg = 25.0f;
        
        for (int i=0; i<numBlades; ++i) {
            float angleStart = fanAngle + (360.0f / numBlades) * i;
            
            // Color Mapping based on index to simulate heat distribution statically? 
            // No, let's make ALL blades hot in center, cool at tip using segments.
            
            // Segment 1: Core (Hot Red/Orange)
            drawBladeSegment(g, cx, cy, 0, radius*0.4f, angleStart-bladeWidthDeg/2, angleStart+bladeWidthDeg/2, juce::Colour(0xffff3300));
            // Segment 2: Mid (Yellow/Green)
            drawBladeSegment(g, cx, cy, radius*0.4f, radius*0.75f, angleStart-bladeWidthDeg/2, angleStart+bladeWidthDeg/2, juce::Colour(0xffffff00));
            // Segment 3: Tip (Cool Cyan)
            drawBladeSegment(g, cx, cy, radius*0.75f, radius, angleStart-bladeWidthDeg/2, angleStart+bladeWidthDeg/2, juce::Colour(0xff00ffff));
        }
        
        // Central Hub Glow (Simple Circle Stack)
        g.setColour(juce::Colour(0xffffaa00).withAlpha(0.8f));
        g.fillEllipse(cx-15, cy-15, 30, 30);
        g.setColour(juce::Colour(0xffffffff));
        g.fillEllipse(cx-5, cy-5, 10, 10);
    }

    void drawBladeSegment(juce::Graphics& g, float cx, float cy, float rIn, float rOut, float degStart, float degEnd, juce::Colour col)
    {
        g.setColour(col);
        g.fillPie(cx-rOut, cy-rOut, rOut*2, rOut*2, juce::degreesToRadians(degStart), juce::degreesToRadians(degEnd-degStart));
        // Cut out inner circle to make it a ring segment
        g.setColour(juce::Colour(0xff050a15)); // Match housing bg
        g.fillEllipse(cx-rIn, cy-rIn, rIn*2, rIn*2);
    }

    void drawReticle(juce::Graphics& g)
    {
        float cx = (float)getWidth() * 0.5f;
        float cy = (float)getHeight() * 0.45f;
        
        g.setColour(juce::Colours::red.withAlpha(0.9f));
        g.drawLine(cx-170, cy, cx-20, cy, 1.5f); 
        g.drawLine(cx+20, cy, cx+170, cy, 1.5f); 
        g.drawLine(cx, cy-170, cx, cy-20, 1.5f); 
        g.drawLine(cx, cy+20, cx, cy+170, 1.5f); 
        
        // Tri-dot target
        g.setColour(juce::Colours::red);
        g.fillEllipse(cx-3, cy-3, 6, 6);
        g.fillEllipse(cx-12, cy+8, 3, 3);
        g.fillEllipse(cx+12, cy+8, 3, 3);
    }

    void drawSpectrumHUD(juce::Graphics& g)
    {
        juce::Rectangle<float> box((float)getWidth()-350, 100, 300, 150);
        drawPanelShadow(g, (int)box.getX(), (int)box.getY(), (int)box.getWidth(), (int)box.getHeight());
        
        g.setColour(juce::Colour(0xff88ccff));
        g.setFont(10.0f);
        g.drawText("THERMAL READOUT", box.getX()+10, box.getY()+5, 200, 20, juce::Justification::left);
        
        // Waveform
        juce::Path wave;
        wave.startNewSubPath(box.getX()+10, box.getCentreY());
        for(int x=0; x<(int)box.getWidth()-20; x+=4) {
            float h = std::sin(x*0.15f + Time::getCurrentTime().secondsSinceEpoch) * 20.0f;
            wave.lineTo(box.getX()+10+x, box.getCentreY()+h);
        }
        g.strokePath(wave, juce::PathStrokeType(2.0f), juce::Colour(0xffff4400));
    }
    
    void drawPresetBrowser(juce::Graphics& g)
    {
         juce::Rectangle<float> box(40, 100, 280, (float)getHeight()-280);
         drawPanelShadow(g, (int)box.getX(), (int)box.getY(), (int)box.getWidth(), (int)box.getHeight());
    }

    void drawControlDeck(juce::Graphics& g)
    {
        // Bottom strip background
        g.setColour(juce::Colour(0xff0a1530));
        g.fillRect(0, getHeight()-160, getWidth(), 160);
        // Top highlight line
        g.setColour(juce::Colour(0x44ffffff));
        g.drawLine(0, (float)getHeight()-160, (float)getWidth(), (float)getHeight()-160, 1.0f);
    }

    void drawScanlines(juce::Graphics& g)
    {
        g.setColour(juce::Colour(0x08ffffff)); // Extremely faint
        for (int y = 0; y < getHeight(); y += 3) {
            g.drawLine(0, (float)y, (float)getWidth(), (float)y, 1.0f);
        }
    }
    
    void drawVignette(juce::Graphics& g)
    {
        // Simple corner darkening using rectangles
        g.setColour(juce::Colour(0x44000000));
        g.fillRect(0,0, 50, getHeight());
        g.fillRect(getWidth()-50,0, 50, getHeight());
        g.fillRect(0,0, getWidth(), 50);
        g.fillRect(0,getHeight()-50, getWidth(), 50);
    }

    // ListBox Model Implementation
    int getNumRows() override { return (int)TurbineParams::getFactoryPresets().size(); }
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override
    {
        const auto& ps=TurbineParams::getFactoryPresets();
        if (row<0||row>=(int)ps.size()) return;
        
        if(sel) {
            g.setColour(juce::Colour(0xccffff00)); 
            g.fillRect(0,0,w,h);
            g.setColour(juce::Colours::black);
        } else {
            g.setColour(juce::Colour(0xffaaddff));
        }
        
        g.setFont(juce::Font(12.0f, juce::Font::bold));
        g.drawText(juce::String(row+1).padded('0',3) + ": " + ps[row].name, 10, 0, w-20, h, juce::Justification::left);
    }
    void listBoxItemClicked(int row, const juce::MouseEvent&) override { proc.loadFactoryPreset(row); }

    TurbineCoreAudioProcessor& proc;
    float fanAngle = 0.0f;
    
    juce::Label title;
    juce::TextButton modeBtn[2];
    juce::ListBox presetList;
    
    juce::Slider kAir,kTurb,kBre,kCut,kDrift,kRpm,kMas;
    juce::Label kLbl[7];
    
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> att;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineCoreEditor)
};

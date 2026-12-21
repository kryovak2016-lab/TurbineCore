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
        title.setColour(juce::Label::textColourId, juce::Colours::white);
        addAndMakeVisible(title);

        // Knobs setup (Same IDs as before, just visual update)
        auto mk=[&](juce::Slider& s,const char* id){
            s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
            s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,90,18);
            s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffaaccff));
            addAndMakeVisible(s);
            att.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,id,s));
        };
        
        mk(kAir,"airflowPressure"); mk(kTurb,"turbulence"); mk(kBre,"breathNoise");
        mk(kCut,"filterCutoff"); mk(kDrift,"pitchInstability"); mk(kRpm,"fanRpm"); mk(kMas,"masterGain");
        
        const char* names[7]={"AIRFLOW","TURBULENCE","BREATH","CUTOFF","DRIFT","FAN RPM","MASTER"};
        for(int i=0;i<7;++i){
            kLbl[i].setText(names[i],juce::dontSendNotification);
            kLbl[i].setColour(juce::Label::textColourId, juce::Colour(0xff88bbff));
            kLbl[i].setFont(juce::Font(11.0f, juce::Font::bold));
            addAndMakeVisible(kLbl[i]);
        }

        // Mode Buttons
        modeBtn[0].setButtonText("STEALTH"); modeBtn[1].setButtonText("NEON");
        for(auto& b : modeBtn) { 
            b.setClickingTogglesState(true); b.setRadioGroupId(99); 
            addAndMakeVisible(b); 
        }
        modeBtn[1].setToggleState(true, juce::dontSendNotification); // Default to Neon/Thermal
        
        presetList.setModel(this);
        presetList.setRowHeight(36);
        presetList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0x00000000));
        addAndMakeVisible(presetList);
        
        startTimerHz(60); // High framerate for smooth fan spin
    }
    
    ~TurbineCoreEditor() override {}

    void timerCallback() override { 
        fanAngle += 0.5f + (float)kRpm.getValue() * 2.0f; 
        if(fanAngle > 360.f) fanAngle -= 360.f;
        repaint(); 
    }

    void paint(juce::Graphics& g) override
    {
        // 1. Background & Chassis
        drawThermalChassis(g);
        
        // 2. Main Components
        drawPresetBrowser(g);
        drawHeatTurbine(g);
        drawSpectrumHUD(g);
        drawReticle(g);
        
        // 3. Overlays
        drawScanlines(g);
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

    void drawThermalChassis(juce::Graphics& g)
    {
        // Deep Cobalt Gradient Background
        juce::Rectangle<float> r(0,0,(float)getWidth(),(float)getHeight());
        g.fillLinearGradient({0,0}, {0,(float)getHeight()}, 
                             juce::Colour(0xff020510), juce::Colour(0xff0a1530), true);
        
        // Outer Bezel Frame
        g.setColour(juce::Colour(0xff1a2b4c));
        g.drawRect(r.reduced(10), 4);
        
        // Inner Panel Shadow Simulation
        g.setColour(juce::Colour(0x44000000));
        g.fillRect(30, 80, (float)getWidth()-60, (float)getHeight()-180);
    }

    void drawHeatTurbine(juce::Graphics& g)
    {
        float cx = (float)getWidth() * 0.5f;
        float cy = (float)getHeight() * 0.45f;
        float radius = 160.0f;

        // Housing Ring (Metallic Dark Blue)
        g.setColour(juce::Colour(0xff0f182b));
        g.fillEllipse(cx-radius-20, cy-radius-20, (radius+20)*2, (radius+20)*2);
        g.setColour(juce::Colour(0xff2a4066));
        g.drawEllipse(cx-radius-20, cy-radius-20, (radius+20)*2, (radius+20)*2, 3.0f);

        // Fan Blades with Heat Map
        int numBlades = 12;
        for (int i=0; i<numBlades; ++i) {
            float angle = fanAngle + (360.0f / numBlades) * i;
            float rad = juce::degreesToRadians(angle);
            
            // Create Path for Blade
            juce::Path blade;
            blade.startNewSubPath(cx, cy);
            blade.lineTo(cx + std::cos(rad - 0.1f) * radius, cy + std::sin(rad - 0.1f) * radius);
            blade.lineTo(cx + std::cos(rad + 0.1f) * radius, cy + std::sin(rad + 0.1f) * radius);
            blade.closeSubPath();

            // Heat Color Logic: Center is Red/White, Edge is Cyan/Green
            // We approximate this by filling with a radial gradient centered at hub
            juce::Colour centreCol = juce::Colour(0xffffaa00); // Orange/Yellow hot
            juce::Colour edgeCol = juce::Colour(0xff00ffff);   // Cyan cool
            
            g.setGradientFill(juce::RadialGradient(centreCol, cx, cy, edgeCol, cx, cy, radius));
            g.fillPath(blade);
            
            // Motion Blur Ghosting (Draw previous positions faintly)
            g.setOpacity(0.3f);
            g.setColour(edgeCol.withAlpha(0.5f));
            g.strokePath(blade, juce::PathStrokeType(1.0f));
            g.setOpacity(1.0f);
        }
        
        // Central Hub Glow
        g.setColour(juce::Colour(0xffffffff));
        g.fillEllipse(cx-10, cy-10, 20, 20);
        g.setColour(juce::Colour(0xffff4400).withAlpha(0.6f));
        g.fillEllipse(cx-25, cy-25, 50, 50);
    }

    void drawReticle(juce::Graphics& g)
    {
        float cx = (float)getWidth() * 0.5f;
        float cy = (float)getHeight() * 0.45f;
        
        g.setColour(juce::Colours::red.withAlpha(0.8f));
        g.drawLine(cx-180, cy, cx-20, cy, 1.5f); // Left line
        g.drawLine(cx+20, cy, cx+180, cy, 1.5f); // Right line
        g.drawLine(cx, cy-180, cx, cy-20, 1.5f); // Top line
        g.drawLine(cx, cy+20, cx, cy+180, 1.5f); // Bottom line
        
        // Tri-dot target
        g.setColour(juce::Colours::red);
        g.fillEllipse(cx-3, cy-3, 6, 6);
        g.fillEllipse(cx-15, cy+10, 4, 4);
        g.fillEllipse(cx+15, cy+10, 4, 4);
    }

    void drawSpectrumHUD(juce::Graphics& g)
    {
        // Placeholder for the top-right spectrum area
        juce::Rectangle<float> box((float)getWidth()-350, 100, 300, 150);
        g.setColour(juce::Colour(0xff050a15));
        g.fillRoundedRectangle(box, 8);
        g.setColour(juce::Colour(0xff3366aa));
        g.drawRoundedRectangle(box, 8, 1.0f);
        
        g.setColour(juce::Colour(0xff88ccff));
        g.setFont(12.0f);
        g.drawText("THERMAL READOUT", box.getX()+10, box.getY()+5, 200, 20, juce::Justification::left);
        
        // Simulated waveform
        juce::Path wave;
        wave.startNewSubPath(box.getX()+10, box.getCentreY());
        for(int x=0; x<(int)box.getWidth()-20; x+=5) {
            float h = std::sin(x*0.1f + Time::getCurrentTime().secondsSinceEpoch) * 30.0f;
            wave.lineTo(box.getX()+10+x, box.getCentreY()+h);
        }
        g.strokePath(wave, juce::PathStrokeType(2.0f), juce::Colour(0xffff4400));
    }
    
    void drawPresetBrowser(juce::Graphics& g)
    {
         juce::Rectangle<float> box(40, 100, 280, (float)getHeight()-280);
         g.setColour(juce::Colour(0x44000000));
         g.fillRoundedRectangle(box, 8);
    }

    void drawScanlines(juce::Graphics& g)
    {
        g.setColour(juce::Colour(0x11ffffff)); // Very faint white/blue
        for (int y = 0; y < getHeight(); y += 4) {
            g.drawLine(0, (float)y, (float)getWidth(), (float)y, 1.0f);
        }
    }

    // ListBox Model Implementation
    int getNumRows() override { return (int)TurbineParams::getFactoryPresets().size(); }
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override
    {
        const auto& ps=TurbineParams::getFactoryPresets();
        if (row<0||row>=(int)ps.size()) return;
        
        if(sel) {
            g.setColour(juce::Colour(0xccffff00)); // Bright Yellow-Green selection
            g.fillRect(0,0,w,h);
            g.setColour(juce::Colours::black);
        } else {
            g.setColour(juce::Colour(0xffaaddff));
        }
        
        g.setFont(juce::Font(14.0f, juce::Font::bold));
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

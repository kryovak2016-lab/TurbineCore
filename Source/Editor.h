#pragma once
#include <JuceHeader.h>
#include "Ui.h"

struct SafeLnF : public juce::LookAndFeel_V4 {
    SafeLnF() {
        setColour(juce::Slider::backgroundColourId, juce::Colour(0x00000000));
        setColour(juce::Slider::thumbColourId, juce::Colour(0xffffffff));
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xffffffff));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xff212121));
    }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                          const float sa, const float ea, juce::Slider& s) override {
        auto b = juce::Rectangle<int>(x,y,w,h).toFloat().reduced(10);
        auto c = b.getCentre(); float r = b.getWidth()/2.0f;
        float toA = sa + pos*(ea-sa);
        juce::Path arc; arc.addArc(c.x-r, c.y-r, r*2, r*2, sa, toA);
        g.setColour(juce::Colour(0xffff5722)); g.strokePath(arc, juce::PathStrokeType(4.0f));
        g.setColour(juce::Colour(0xffffffff)); g.fillEllipse(b.reduced(r*0.4f));
        g.setColour(juce::Colour(0xffcccccc)); g.drawEllipse(b.reduced(r*0.4f), 1.5f);
    }
};

class TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
public:
    TurbineEditor(TurbineProcessor& p) : AudioProcessorEditor(&p), proc(p) {
        setSize(880, 680); setLookAndFeel(&lnf);
        const char* kIds[9] = {P::fanSpeed,P::breath,P::master,P::fanDepth,P::fanTurb,P::drvAmt,P::plCut,P::fxBloom,P::fxMetal};
        for(int i=0;i<9;++i){
            auto s = std::make_unique<juce::Slider>();
            s->setSliderStyle(juce::Slider::RotaryVerticalDrag); s->setTextBoxStyle(juce::Slider::NoTextBox,true,0,0); s->setRange(0,1);
            addAndMakeVisible(*s); att.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,kIds[i],*s));
            knobs.push_back(std::move(s));
        }
        for(int i=0;i<12;++i){
            auto s = std::make_unique<juce::Slider>();
            s->setSliderStyle(juce::Slider::LinearVertical); s->setTextBoxStyle(juce::Slider::NoTextBox,true,0,0); s->setRange(-24,6); s->setValue(0);
            addAndMakeVisible(*s); att.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,P::band(i).toRawUTF8(),*s));
            faders.push_back(std::move(s));
        }
        for(int i=0;i<P::srcNames.size();++i) srcBox.addItem(P::srcNames[i], i+1);
        srcBox.setSelectedId(2, juce::dontSendNotification); addAndMakeVisible(srcBox);
        srcAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, P::L(0,"src"), srcBox);
        for(int i=0;i<P::fanModes.size();++i) modeBox.addItem(P::fanModes[i], i+1);
        modeBox.setSelectedId(4, juce::dontSendNotification); addAndMakeVisible(modeBox);
        modeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, P::fanMode, modeBox);
        startTimerHz(30);
    }
    ~TurbineEditor() override { setLookAndFeel(nullptr); }

    void timerCallback() override { phase += 0.02f + knobs[0]->getValue()*0.05f; repaint(); }

    void paint(juce::Graphics& g) override {
        auto b = getLocalBounds().toFloat();
        juce::ColourGradient bg(0xfff7f8fa, b.getCentreX(), 0, 0xffe8eaee, b.getCentreX(), b.getHeight(), false);
        g.setGradientFill(bg); g.fill(b);

        // Title
        g.setColour(0xff212121); g.setFont(juce::Font(juce::FontOptions("Helvetica Neue",16.f,juce::Font::bold)));
        g.drawText("TURBINE", 20, 12, 200, 24, juce::Justification::left);

        // Preset Browser
        auto pr = juce::Rectangle<float>(20,56,520,120);
        g.setColour(0xff1c1c1c); g.fillRoundedRectangle(pr,8);
        g.setColour(0xffff5722); g.drawRoundedRectangle(pr,8,1.0f);
        g.setColour(0xffffffff); g.setFont(juce::Font(juce::FontOptions("Helvetica Neue",22.f,juce::Font::bold)));
        g.drawText("GHOST FORMANT", pr.reduced(16,12).removeFromTop(28), juce::Justification::left);
        const char* rows[6]={"Init","Bass","Lead","Pad","FX","Vocoder"};
        g.setFont(juce::Font(juce::FontOptions("Consolas",12.f)));
        auto lr = pr.reduced(16,44); float rh = lr.getHeight()/6;
        for(int i=0;i<6;++i){
            auto row = lr.removeFromTop(rh);
            if(i==5){ g.setColour(0xffff5722.withAlpha(0.85f)); g.fillRoundedRectangle(row.reduced(0,1),3); }
            g.setColour(i==5?0xffffffff:0xffbdbdbd);
            g.drawText(rows[i], row.reduced(8,0), juce::Justification::left);
        }

        // Skin Thumbnails
        juce::Colour cols[3]={{0xff9e9e9e,0xff00e676,0xffffb300}};
        juce::Colour bgc[3]={{0xff212121,0xff0a1a0a,0xff1a1200}};
        const char* nm[3]={"MIST","PHOS","AMB"};
        for(int i=0;i<3;++i){
            auto r = thumbs[i];
            g.setColour(bgc[i]); g.fillRoundedRectangle(r,6);
            g.setColour(cols[i]); g.drawRoundedRectangle(r,6,1.5f);
            g.fillEllipse(r.reduced(r.getWidth()*0.3f));
            g.setFont(juce::Font(juce::FontOptions("Consolas",8.f)));
            g.drawText(nm[i], r, juce::Justification::centredBottom);
        }

        // Turbine Panel
        auto tr = juce::Rectangle<float>(20,190,300,300);
        g.setColour(0xffe0e0e0); g.fillRoundedRectangle(tr,14);
        g.setColour(0xffbdbdbd); g.drawRoundedRectangle(tr,14,1.0f);
        auto c = tr.getCentre(); float R = tr.getWidth()*0.36f;
        int blades=7; float rot=phase*2.0f;
        for(int i=0;i<blades;++i){
            float a=rot+juce::MathConstants<float>::twoPi*i/blades;
            juce::Path bl; bl.startNewSubPath(c.x,c.y);
            bl.lineTo(c.x+std::cos(a+0.5f)*R*0.7f, c.y+std::sin(a+0.5f)*R*0.7f);
            bl.lineTo(c.x+std::cos(a+0.2f)*R, c.y+std::sin(a+0.2f)*R);
            bl.closeSubPath();
            g.setColour(0xffb0b6bc); g.fillPath(bl);
        }
        g.setColour(0xff5a5f63); g.fillEllipse(c.x-12,c.y-12,24,24);
        g.setColour(0xffff5722); g.drawRoundedRectangle(tr.reduced(6),10,2.0f);

        // Spectrum Meter
        auto mr = juce::Rectangle<float>(820,190,40,300);
        g.setColour(0xffe0e0e0); g.fillRoundedRectangle(mr,4);
        float lvl = 0.7f;
        auto seg = mr.reduced(4); float n=24, sh=seg.getHeight()/n;
        for(int i=0;i<n;++i){
            bool on = (i/n) < lvl;
            juce::Colour col = i>18?0xffe53935:(i>12?0xffffb300:0xff43a047);
            g.setColour(on?col:0xffcfcfcf);
            g.fillRect(seg.getX(), seg.getBottom()-(i+1)*sh+1, seg.getWidth(), sh-2);
        }

        // Pills
        drawPill(g, blueRect, 0xff1565c0, 0xff0d47a1, "BLUE PILL");
        drawPill(g, redRect, 0xffc62828, 0xff8e0000, "RED PILL");
    }

    void drawPill(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour top, juce::Colour bot, const juce::String& t){
        juce::ColourGradient gr(top, r.getX(), r.getY(), bot, r.getX(), r.getBottom(), false);
        g.setGradientFill(gr); g.fillRoundedRectangle(r, r.getHeight()/2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.35f));
        g.fillRoundedRectangle(r.reduced(6,4).withHeight(r.getHeight()*0.4f), r.getHeight()/2.0f);
        g.setColour(juce::Colours::white); g.setFont(juce::Font(juce::FontOptions("Helvetica Neue",13.f,juce::Font::bold)));
        g.drawText(t, r, juce::Justification::centred);
    }

    void mouseDown(const juce::MouseEvent& e) override {
        if (blueRect.contains(e.position)) proc.apvts.getParameter(P::voxMode)->setValueNotifyingHost(0.0f);
        else if (redRect.contains(e.position)) proc.apvts.getParameter(P::voxMode)->setValueNotifyingHost(1.0f);
        for(int i=0;i<3;++i) if(thumbs[i].contains(e.position)) proc.apvts.getParameter(P::skin)->setValueNotifyingHost(i/2.0f);
    }

    void resized() override {
        int gx=350, gy=200, cell=92;
        for(int i=0;i<9;++i){ int col=i%3, row=i/3; knobs[i]->setBounds(gx+col*cell, gy+row*cell, cell-12, cell-12); }
        int fx=350, fy=470, fw=(470/12);
        for(int i=0;i<12;++i) faders[i]->setBounds(fx+i*fw+2, fy, fw-6, 110);
        srcBox.setBounds(20,615,150,32); modeBox.setBounds(180,615,150,32);
        blueRect = juce::Rectangle<float>(420,608,170,46);
        redRect  = juce::Rectangle<float>(620,608,170,46);
        for(int i=0;i<3;++i) thumbs[i] = juce::Rectangle<float>(700+i*52, 8, 44, 44);
    }

private:
    TurbineProcessor& proc; SafeLnF lnf;
    std::vector<std::unique_ptr<juce::Slider>> knobs, faders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> att;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> srcAtt, modeAtt;
    juce::ComboBox srcBox, modeBox;
    float phase=0;
    juce::Rectangle<float> blueRect, redRect, thumbs[3];
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineEditor)
};

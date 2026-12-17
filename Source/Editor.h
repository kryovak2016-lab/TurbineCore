#pragma once
#include <JuceHeader.h>
#include "Ui.h"

struct Theme { juce::Colour bg,panel,text,accent,glow; };
static Theme themeFor(int i){
    if(i==1) return { juce::Colour(0xff140d00),juce::Colour(0xff1e1400),juce::Colour(0xffffb300),juce::Colour(0xffffb300),juce::Colour(0xffffd54f) };
    if(i==0) return { juce::Colour(0xff0a0f0a),juce::Colour(0xff101810),juce::Colour(0xff00e676),juce::Colour(0xff00e676),juce::Colour(0xff69f0ae) };
    return { juce::Colour(0xfff4f5f7),juce::Colour(0xffffffff),juce::Colour(0xff212121),juce::Colour(0xffff5722),juce::Colour(0xffff8a65) };
}

struct LabLnF : public juce::LookAndFeel_V4 {
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,const float sa,const float ea,juce::Slider& s) override {
        auto ring=s.findColour(juce::Slider::trackColourId);
        auto body=s.findColour(juce::Slider::thumbColourId);
        auto b=juce::Rectangle<int>(x,y,w,h).toFloat().reduced(8);
        auto c=b.getCentre(); float r=b.getWidth()/2.f; float toA=sa+pos*(ea-sa);
        juce::Path full; full.addEllipse(c.x-r,c.y-r,r*2,r*2);
        g.setColour(ring.withAlpha(0.3f)); g.strokePath(full,juce::PathStrokeType(2.f));
        juce::Path arc; arc.addArc(c.x-r,c.y-r,r*2,r*2,sa,toA);
        g.setColour(ring); g.strokePath(arc,juce::PathStrokeType(4.f));
        g.setColour(body); g.fillEllipse(b.reduced(r*0.45f));
        g.setColour(ring.withAlpha(0.6f)); g.drawEllipse(b.reduced(r*0.45f),1.5f);
        g.setColour(ring);
        g.drawLine(c.x+std::cos(toA)*r*0.2f,c.y+std::sin(toA)*r*0.2f,c.x+std::cos(toA)*r*0.4f,c.y+std::sin(toA)*r*0.4f,2.5f);
    }
    void drawLinearSlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float,float,juce::Slider::SliderStyle,juce::Slider& s) override {
        auto tr=juce::Rectangle<float>(x+w*0.5f-1.5f,y,3,h);
        g.setColour(s.findColour(juce::Slider::backgroundColourId)); g.fillRoundedRectangle(tr,1.5f);
        g.setColour(s.findColour(juce::Slider::trackColourId));
        g.fillRoundedRectangle(juce::Rectangle<float>(tr.getX(),y+h*(1-pos),3,h*pos),1.5f);
        float ty=y+h*(1-pos);
        g.setColour(s.findColour(juce::Slider::thumbColourId));
        g.fillRoundedRectangle(juce::Rectangle<float>(x,ty-4,w,8),3.f);
    }
};

class TurbineEditor : public juce::AudioProcessorEditor, public juce::Timer {
public:
    TurbineEditor(TurbineProcessor& p):AudioProcessorEditor(&p),proc(p){
        setSize(900,640); setResizable(false,false); setLookAndFeel(&lnf);
        const char* kId[9]={P::fanSpeed,P::breath,P::master,P::fanDepth,P::fanTurb,P::drvAmt,P::plCut,P::fxBloom,P::fxMetal};
        juce::Colour kC[9]={0xffff5722,0xff00bcd4,0xff9e9e9e,0xff00bcd4,0xffff5722,0xff26a69a,0xffff5722,0xff00bcd4,0xff9e9e9e};
        for(int i=0;i<9;++i){ auto s=std::make_unique<juce::Slider>();
            s->setSliderStyle(juce::Slider::RotaryVerticalDrag); s->setTextBoxStyle(juce::Slider::NoTextBox,true,0,0);
            s->setColour(juce::Slider::trackColourId,kC[i]); addAndMakeVisible(*s);
            att.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,kId[i],*s));
            knobs.push_back(std::move(s)); }
        for(int i=0;i<12;++i){ auto s=std::make_unique<juce::Slider>();
            s->setSliderStyle(juce::Slider::LinearVertical); s->setTextBoxStyle(juce::Slider::NoTextBox,true,0,0);
            addAndMakeVisible(*s);
            att.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,P::band(i).toRawUTF8(),*s));
            faders.push_back(std::move(s)); }
        const char* sId[8]={P::seq1,P::seq2,P::seq3,P::seq4,P::seq5,P::seq6,P::seq7,P::seq8};
        for(int i=0;i<8;++i){ auto b=std::make_unique<juce::TextButton>();
            b->setClickingTogglesState(true); b->setButtonText(juce::String(i+1));
            b->onClick=[this,i]{ proc.apvts.getParameter(sId[i])->setValueNotifyingHost(proc.apvts.getRawParameterValue(sId[i])->load()>0.5f?0.f:1.f); };
            addAndMakeVisible(*b); seq.push_back(std::move(b));
            proc.apvts.getParameter(sId[i])->setValueNotifyingHost(1.f); } // all ON = continuous sound
        for(int i=0;i<P::srcNames.size();++i) srcBox.addItem(P::srcNames[i],i+1);
        srcBox.setSelectedId(2,juce::dontSendNotification); addAndMakeVisible(srcBox);
        srcAtt=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts,P::L(0,"src"),srcBox);
        for(int i=0;i<P::fanModes.size();++i) modeBox.addItem(P::fanModes[i],i+1);
        modeBox.setSelectedId(4,juce::dontSendNotification); addAndMakeVisible(modeBox);
        modeAtt=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts,P::fanMode,modeBox);
        const char* skN[3]={"NIGHT","THERM","WHITE"};
        for(int i=0;i<3;++i){ auto b=std::make_unique<juce::TextButton>(skN[i]);
            b->onClick=[this,i]{ proc.apvts.getParameter(P::skin)->setValueNotifyingHost(i/2.f); };
            addAndMakeVisible(*b); skinBtn.push_back(std::move(b)); }
        proc.apvts.getParameter(P::skin)->setValueNotifyingHost(1.f); // force WHITE on load
        startTimerHz(30);
    }
    ~TurbineEditor() override { setLookAndFeel(nullptr); }

    void timerCallback() override {
        th=themeFor((int)proc.apvts.getRawParameterValue(P::skin)->load());
        for(auto& k:knobs) k->setColour(juce::Slider::thumbColourId,th.panel);
        for(auto& f:faders){ f->setColour(juce::Slider::thumbColourId,th.panel);
            f->setColour(juce::Slider::trackColourId,th.accent); f->setColour(juce::Slider::backgroundColourId,th.text.withAlpha(0.2f)); }
        const char* sId[8]={P::seq1,P::seq2,P::seq3,P::seq4,P::seq5,P::seq6,P::seq7,P::seq8};
        for(int i=0;i<8;++i) seq[i]->setToggleState(proc.apvts.getRawParameterValue(sId[i])->load()>0.5f,juce::dontSendNotification);
        lnf.setColour(juce::TextButton::buttonColourId,th.panel);
        lnf.setColour(juce::TextButton::buttonOnColourId,th.accent);
        lnf.setColour(juce::TextButton::textColourOffId,th.text);
        lnf.setColour(juce::TextButton::textColourOnId,th.bg);
        lnf.setColour(juce::ComboBox::backgroundColourId,th.panel);
        lnf.setColour(juce::ComboBox::textColourId,th.text);
        phase+=0.02f+knobs[0]->getValue()*0.08f;
        lvl=juce::jmax(proc.meterL.load(std::memory_order_relaxed),proc.meterR.load(std::memory_order_relaxed));
        repaint();
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(th.bg);
        g.setColour(th.text); g.setFont(juce::Font(juce::FontOptions("Helvetica Neue",18.f,juce::Font::bold)));
        g.drawText("TURBINES",20,12,300,26,juce::Justification::left);
        g.setColour(th.accent); g.setFont(juce::Font(juce::FontOptions("Consolas",11.f)));
        g.drawText("AIRFLOW ENGINE // WHITE LAB",20,36,300,16,juce::Justification::left);
        // browser
        auto pr=juce::Rectangle<float>(20,50,430,120);
        g.setColour(th.panel); g.fillRoundedRectangle(pr,8);
        g.setColour(th.accent); g.drawRoundedRectangle(pr,8,1.f);
        g.setColour(th.text); g.setFont(juce::Font(juce::FontOptions("Helvetica Neue",20.f,juce::Font::bold)));
        g.drawText("GHOST FORMANT",pr.reduced(14,10).removeFromTop(26),juce::Justification::left);
        const char* rows[6]={"Init","Bass","Lead","Pad","FX","Vocoder"};
        g.setFont(juce::Font(juce::FontOptions("Consolas",12.f)));
        auto lr=pr.reduced(14,40); float rh=lr.getHeight()/6;
        for(int i=0;i<6;++i){ auto row=lr.removeFromTop(rh);
            if(i==5){ g.setColour(th.accent); g.fillRoundedRectangle(row.reduced(0,1),3); }
            g.setColour(i==5?th.bg:th.text.withAlpha(0.7f));
            g.drawText(rows[i],row.reduced(8,0),juce::Justification::left); }
        // turbine
        auto tr=juce::Rectangle<float>(20,190,280,280);
        g.setColour(th.panel); g.fillRoundedRectangle(tr,14);
        g.setColour(th.accent.withAlpha(0.6f)); g.drawRoundedRectangle(tr,14,2.f);
        auto c=tr.getCentre(); float R=tr.getWidth()*0.36f;
        g.setColour(th.glow.withAlpha(0.25f)); g.fillEllipse(c.x-R*1.15f,c.y-R*1.15f,R*2.3f,R*2.3f);
        for(int i=0;i<7;++i){ float a=phase*2.f+juce::MathConstants<float>::twoPi*i/7;
            juce::Path bl; bl.startNewSubPath(c.x,c.y);
            bl.lineTo(c.x+std::cos(a+0.5f)*R*0.7f,c.y+std::sin(a+0.5f)*R*0.7f);
            bl.lineTo(c.x+std::cos(a+0.2f)*R,c.y+std::sin(a+0.2f)*R); bl.closeSubPath();
            g.setColour(th.text.withAlpha(0.35f)); g.fillPath(bl);
            g.setColour(th.accent.withAlpha(0.8f)); g.strokePath(bl,juce::PathStrokeType(1.f)); }
        g.setColour(th.glow); g.fillEllipse(c.x-14,c.y-14,28,28);
        // meter (REAL levels)
        auto mr=juce::Rectangle<float>(850,50,30,430);
        g.setColour(th.panel); g.fillRoundedRectangle(mr,4);
        auto seg=mr.reduced(4); float n=28,sh=seg.getHeight()/n;
        for(int i=0;i<n;++i){ bool on=(i/n)<juce::jlimit(0.f,1.f,lvl*1.4f);
            juce::Colour cc=i>22?juce::Colour(0xffe53935):(i>15?juce::Colour(0xffffb300):th.accent);
            g.setColour(on?cc:th.text.withAlpha(0.12f));
            g.fillRect(seg.getX(),seg.getBottom()-(i+1)*sh+1,seg.getWidth(),sh-2); }
        // pills
        pill(g,blueR,juce::Colour(0xff1565c0),juce::Colour(0xff0d47a1),"BLUE PILL");
        pill(g,redR,juce::Colour(0xffc62828),juce::Colour(0xff8e0000),"RED PILL");
        g.setColour(th.text.withAlpha(0.6f)); g.setFont(juce::Font(juce::FontOptions("Consolas",10.f)));
        g.drawText("STEP SEQ",620,332,224,14,juce::Justification::left);
        g.drawText("VOC BANDS",620,176,224,14,juce::Justification::left);
    }
    void pill(juce::Graphics& g,juce::Rectangle<float> r,juce::Colour t,juce::Colour b,const juce::String& s){
        juce::ColourGradient gr(t,r.getX(),r.getY(),b,r.getX(),r.getBottom(),false);
        g.setGradientFill(gr); g.fillRoundedRectangle(r,r.getHeight()/2);
        g.setColour(juce::Colours::white.withAlpha(0.3f));
        g.fillRoundedRectangle(r.reduced(6,4).withHeight(r.getHeight()*0.4f),r.getHeight()/2);
        g.setColour(juce::Colours::white); g.setFont(juce::Font(juce::FontOptions("Helvetica Neue",13.f,juce::Font::bold)));
        g.drawText(s,r,juce::Justification::centred);
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if(blueR.contains(e.position)) proc.apvts.getParameter(P::voxMode)->setValueNotifyingHost(0.f);
        else if(redR.contains(e.position)) proc.apvts.getParameter(P::voxMode)->setValueNotifyingHost(1.f);
    }
    void resized() override {
        for(int i=0;i<9;++i){ int col=i%3,row=i/3; knobs[i]->setBounds(320+col*95,190+row*95,80,80); }
        for(int i=0;i<12;++i) faders[i]->setBounds(620+i*19,192,15,130);
        for(int i=0;i<8;++i) seq[i]->setBounds(620+i*28,350,24,40);
        srcBox.setBounds(20,560,140,32); modeBox.setBounds(170,560,140,32);
        blueR=juce::Rectangle<float>(320,560,180,46); redR=juce::Rectangle<float>(520,560,180,46);
        for(int i=0;i<3;++i) skinBtn[i]->setBounds(700+i*65,10,60,30);
    }
private:
    TurbineProcessor& proc; LabLnF lnf; Theme th=themeFor(2);
    std::vector<std::unique_ptr<juce::Slider>> knobs,faders;
    std::vector<std::unique_ptr<juce::TextButton>> seq,skinBtn;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> att;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> srcAtt,modeAtt;
    juce::ComboBox srcBox,modeBox;
    float phase=0,lvl=0;
    juce::Rectangle<float> blueR,redR;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineEditor)
};

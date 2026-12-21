#pragma once
#include <JuceHeader.h>
#include "Processor.h"

struct Palette {
    juce::Colour accent, halo, lcd, lcdText, fanCore, fanEdge, specA, specB;
};

class TurbineCoreEditor : public juce::AudioProcessorEditor, public juce::Timer,
                          public juce::ListBoxModel
{
public:
    TurbineCoreEditor(TurbineCoreAudioProcessor& p)
        : AudioProcessorEditor(&p), proc(p)
    {
        setSize(1280,720);
        setPalette(0);

        title.setText("TURBINE CORE", juce::dontSendNotification);
        title.setFont(juce::Font(30.0f,juce::Font::bold));
        addAndMakeVisible(title);

        auto mk=[&](juce::Slider& s,const char* id){
            s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
            s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,90,18);
            s.setColour(juce::Slider::textBoxTextColourId,juce::Colours::white.withAlpha(0.85f));
            addAndMakeVisible(s);
            att.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,id,s));
        };
        mk(kAir,"airflowPressure"); mk(kTurb,"turbulence"); mk(kBre,"breathNoise");
        mk(kCut,"filterCutoff"); mk(kRes,"filterRes"); mk(kRpm,"fanRpm"); mk(kMas,"masterGain");

        const char* names[7]={"AIRFLOW","TURBULENCE","BREATH","CUTOFF","RESONANCE","FAN RPM","MASTER"};
        for(int i=0;i<7;++i){
            kLbl[i].setText(names[i],juce::dontSendNotification);
            kLbl[i].setColour(juce::Label::textColourId,juce::Colours::white.withAlpha(0.85f));
            kLbl[i].setFont(juce::Font(12.0f,juce::Font::bold));
            addAndMakeVisible(kLbl[i]);
        }

        for (int i=0;i<3;++i){
            skinBtn[i].setButtonText(i==0?"COCKPIT":i==1?"STEALTH":"NEON");
            skinBtn[i].setClickingTogglesState(true); skinBtn[i].setRadioGroupId(77);
            addAndMakeVisible(skinBtn[i]);
        }
        skinBtn[0].setToggleState(true,juce::dontSendNotification);
        skinBtn[0].onClick=[this]{ setPalette(0); };
        skinBtn[1].onClick=[this]{ setPalette(1); };
        skinBtn[2].onClick=[this]{ setPalette(2); };

        presetList.setModel(this);
        presetList.setRowHeight(46);
        presetList.setColour(juce::ListBox::backgroundColourId,juce::Colour(0x00000000));
        presetList.setColour(juce::ListBox::outlineColourId,juce::Colour(0x00000000));
        addAndMakeVisible(presetList);

        startTimerHz(30);
    }
    ~TurbineCoreEditor() override {}

    int getNumRows() override { return (int)TurbineParams::getFactoryPresets().size(); }
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override
    {
        const auto& ps=TurbineParams::getFactoryPresets();
        if (row<0||row>=(int)ps.size()) return;
        g.setColour(sel?pal.lcd.withAlpha(0.9f):juce::Colour(0xff0a0a0a));
        g.fillRect(4,2,w-8,h-4);
        g.setColour(sel?juce::Colours::black:pal.lcdText);
        g.setFont(juce::Font(15.0f,juce::Font::bold));
        g.drawText(juce::String(ps[row].category),14,0,150,h,juce::Justification::left);
        g.drawText(ps[row].name,170,0,w-180,h,juce::Justification::left);
    }
    void listBoxItemClicked(int row, const juce::MouseEvent&) override
    { proc.loadFactoryPreset(row); }

    void timerCallback() override { fanPhase+=0.02f+(float)kRpm.getValue()*0.06f; repaint(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff06070a));
        for (int i=0;i<40;++i){
            float x=(float)((i*97)%getWidth()), y=(float)((i*53)%getHeight());
            g.setColour(juce::Colour(0xff0c0d10).withAlpha(0.6f));
            g.fillRoundedRectangle(x,y,120,40,18);
        }
        for (int i=0;i<24;++i){
            g.setColour(juce::Colour(0xff3a1404).withAlpha(0.5f));
            g.drawLine((float)((i*131)%getWidth()),(float)((i*71)%getHeight()),
                       (float)(((i*131)+60)%getWidth()),(float)(((i*71)+90)%getHeight()),1.2f);
        }
        for (int i=0;i<18;++i){
            g.setColour(pal.halo.withAlpha(0.10f));
            g.drawLine((float)((i*211)%getWidth()),(float)((i*97)%getHeight()),
                       (float)(((i*211)+140)%getWidth()),(float)((i*97)%getHeight()),1.0f);
        }
        drawTopBar(g); drawFan(g); drawRightPanel(g); drawKnobPanel(g);
    }

    void drawTopBar(juce::Graphics& g)
    {
        g.setColour(juce::Colour(0xff0a0b0e));
        g.fillRoundedRectangle(20.0f,16.0f,(float)(getWidth()-40),64.0f,10.0f);
        title.setColour(juce::Label::textColourId,pal.accent);
        for (int i=0;i<3;++i){
            float cx=300.0f+i*46.0f, cy=48.0f, r=14.0f;
            g.setColour(pal.halo); g.drawEllipse(cx-r,cy-r,r*2,r*2,2.0f);
            g.setColour(pal.accent);
            for (int b=0;b<4;++b){ float a=fanPhase*2.0f+juce::MathConstants<float>::twoPi*(float)b/4.0f;
                g.drawLine(cx,cy,cx+std::cos(a)*(r-3),cy+std::sin(a)*(r-3),2.0f); }
        }
    }

    void drawFan(juce::Graphics& g)
    {
        const float cx=(float)getWidth()*0.5f, cy=330.0f, R=180.0f;
        g.setColour(pal.halo.withAlpha(0.55f));
        g.drawEllipse(cx-R-14,cy-R-14,(R+14)*2,(R+14)*2,3.0f);
        for (int i=0;i<28;++i){ float a=juce::MathConstants<float>::twoPi*(float)i/28.0f;
            g.setColour(i%2?juce::Colour(0xff141414):juce::Colour(0xffd9a020));
            g.drawLine(cx+std::cos(a)*(R-6),cy+std::sin(a)*(R-6),
                       cx+std::cos(a)*(R+10),cy+std::sin(a)*(R+10),10.0f); }
        g.setColour(juce::Colour(0xff05060a)); g.fillEllipse(cx-R,cy-R,R*2,R*2);
        g.setColour(juce::Colour(0xff1a1d24)); g.drawEllipse(cx-R,cy-R,R*2,R*2,4.0f);
        g.setColour(pal.fanCore);
        for (int i=0;i<12;++i){ float a=fanPhase+juce::MathConstants<float>::twoPi*(float)i/12.0f;
            g.drawLine(cx,cy,cx+std::cos(a)*(R-26),cy+std::sin(a)*(R-26),7.0f); }
        g.setColour(pal.fanCore.withAlpha(0.4f)); g.fillEllipse(cx-46,cy-46,92,92);
        g.setColour(pal.fanCore); g.fillEllipse(cx-22,cy-22,44,44);
        g.setColour(juce::Colours::white); g.fillEllipse(cx-9,cy-9,18,18);
        g.setColour(pal.halo.withAlpha(0.7f));
        g.drawLine(cx-R+20,cy,cx-R+50,cy,2.0f); g.drawLine(cx+R-50,cy,cx+R-20,cy,2.0f);
        g.drawLine(cx,cy-R+20,cx,cy-R+50,2.0f); g.drawLine(cx,cy+R-50,cx,cy+R-20,2.0f);
        g.setColour(pal.halo); g.setFont(juce::Font(13.0f,juce::Font::bold));
        g.drawText("RPM: "+juce::String((int)(kRpm.getValue()*18000+2000)),cx+R-150,cy-R+10,150,18,juce::Justification::right);
        g.drawText("TEMP: NOMINAL",cx+R-150,cy-R+30,150,18,juce::Justification::right);
        g.drawText("SYNC: LOCKED",cx+R-150,cy-R+50,150,18,juce::Justification::right);
    }

    void drawRightPanel(juce::Graphics& g)
    {
        auto sp=juce::Rectangle<float>((float)(getWidth()-360),120,300,150);
        g.setColour(juce::Colour(0xff05060a)); g.fillRoundedRectangle(sp,8);
        g.setColour(pal.halo.withAlpha(0.4f)); g.drawRoundedRectangle(sp,8,1.5f);
        std::array<float,64> sc{}; proc.copyScopeSamples(sc);
        int bars=24; float bw=sp.getWidth()/(float)bars;
        for (int i=0;i<bars;++i){
            float m=0; for (int j=0;j<64;++j) m+=std::abs(sc[j]); m/=64.0f;
            float hgt=juce::jlimit(2.0f,sp.getHeight()-10,m*300.0f);
            float t=(float)i/(float)bars;
            juce::Colour c = juce::Colour(
                (int)(pal.specA.getRed()*(1.0f-t)+pal.specB.getRed()*t),
                (int)(pal.specA.getGreen()*(1.0f-t)+pal.specB.getGreen()*t),
                (int)(pal.specA.getBlue()*(1.0f-t)+pal.specB.getBlue()*t));
            g.setColour(c);
            g.fillRect((int)(sp.getX()+i*bw+1),(int)(sp.getBottom()-hgt),(int)(bw-2),(int)hgt);
        }
        auto vu=juce::Rectangle<float>((float)(getWidth()-360),290,40,180);
        g.setColour(juce::Colour(0xff05060a)); g.fillRoundedRectangle(vu,6);
        float pk=proc.getPeakL(); int segs=14;
        for (int i=0;i<segs;++i){ float t=(float)i/(float)segs;
            bool on=pk>t*0.9f;
            juce::Colour c = t<0.6f?juce::Colour(0xff33cc44):t<0.85f?juce::Colour(0xffe0c020):juce::Colour(0xffe03030);
            g.setColour(on?c:c.withAlpha(0.12f));
            g.fillRect((int)(vu.getX()+4),(int)(vu.getBottom()-(i+1)*12),(int)(vu.getWidth()-8),10); }
    }

    void drawKnobPanel(juce::Graphics& g)
    {
        auto p=juce::Rectangle<float>(20.0f,(float)(getHeight()-150),(float)(getWidth()-40),130.0f);
        g.setColour(juce::Colour(0xff0a0b0e)); g.fillRoundedRectangle(p,12);
        g.setColour(pal.halo.withAlpha(0.25f)); g.drawRoundedRectangle(p,12,1.5f);
    }

    void resized() override
    {
        title.setBounds(40,28,300,40);
        for (int i=0;i<3;++i) skinBtn[i].setBounds(getWidth()-300+i*80,32,74,36);
        presetList.setBounds(40,120,300,getHeight()-300);
        float y=(float)(getHeight()-130), step=(float)(getWidth()-80)/7.0f;
        juce::Slider* ks[]={&kAir,&kTurb,&kBre,&kCut,&kRes,&kRpm,&kMas};
        for (int i=0;i<7;++i){
            ks[i]->setBounds(60+(int)(i*step),(int)y,(int)(step-20),110);
            kLbl[i].setBounds(60+(int)(i*step),(int)y-16,(int)(step-20),16);
        }
    }

private:
    void setPalette(int i)
    {
        if (i==0) pal={juce::Colour(0xffe89020),juce::Colour(0xff20a0e0),juce::Colour(0xff0a2a10),
                       juce::Colour(0xff40e060),juce::Colour(0xffd97a18),juce::Colour(0xff6a2a08),
                       juce::Colour(0xff20c0e0),juce::Colour(0xffe040c0)};
        else if (i==1) pal={juce::Colour(0xffcfe6ff),juce::Colour(0xff60b0ff),juce::Colour(0xff06121c),
                       juce::Colour(0xff80d0ff),juce::Colour(0xffe0f0ff),juce::Colour(0xff406080),
                       juce::Colour(0xff80c0ff),juce::Colour(0xffe0f0ff)};
        else pal={juce::Colour(0xffe040c0),juce::Colour(0xffc040ff),juce::Colour(0xff1a0620),
                       juce::Colour(0xffe080ff),juce::Colour(0xffd030a0),juce::Colour(0xff601060),
                       juce::Colour(0xff40e0ff),juce::Colour(0xffe040ff)};
        for (int i2=0;i2<3;++i2){
            skinBtn[i2].setColour(juce::TextButton::buttonOnColourId,pal.accent);
            skinBtn[i2].setColour(juce::TextButton::textColourOnId,juce::Colours::black);
            skinBtn[i2].setColour(juce::TextButton::textColourOffId,pal.accent);
            skinBtn[i2].setColour(juce::TextButton::buttonColourId,juce::Colour(0xff0a0b0e));
        }
        repaint();
    }
    TurbineCoreAudioProcessor& proc;
    Palette pal;
    float fanPhase=0.0f;
    juce::Label title;
    juce::Slider kAir,kTurb,kBre,kCut,kRes,kRpm,kMas;
    juce::Label kLbl[7];
    juce::TextButton skinBtn[3];
    juce::ListBox presetList;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> att;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineCoreEditor)
};

#pragma once
#include <JuceHeader.h>
#include "Processor.h"

struct Palette {
    juce::Colour accent, halo, lcd, lcdText, fanCore, fanEdge, specA, specB;
};

class TurbineCoreEditor : public juce::AudioProcessorEditor, public juce::Timer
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
            s.setColour(juce::Slider::textBoxTextColourId,juce::Colours.white.withAlpha(0.85f));
            addAndMakeVisible(s);
            att.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,id,s));
        };
        mk(kAir,"airflowPressure"); mk(kTurb,"turbulence"); mk(kBre,"breathNoise");
        mk(kCut,"filterCutoff"); mk(kRes,"filterRes"); mk(kRpm,"fanRpm"); mk(kMas,"masterGain");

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
        presetList.setColour(juce::ListBox::backgroundColourId,juce::Colours.transparent);
        presetList.setColour(juce::ListBox::outlineColourId,juce::Colours.transparent);
        addAndMakeVisible(presetList);

        startTimerHz(30);
    }
    ~TurbineCoreEditor() override {}

    // ---- ListBoxModel: real presets from Params.h ----
    int getNumRows() override { return (int)TurbineParams::getFactoryPresets().size(); }
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override
    {
        const auto& ps=TurbineParams::getFactoryPresets();
        if (row<0||row>=(int)ps.size()) return;
        if (sel){ g.setColour(pal.lcd.withAlpha(0.9f)); g.fillRect(4,2,w-8,h-4); }
        else { g.setColour(juce::Colours.black.withAlpha(0.35f)); g.fillRect(4,2,w-8,h-4); }
        g.setColour(sel?juce::Colours.black:pal.lcdText);
        g.setFont(juce::Font(15.0f,juce::Font::bold));
        g.drawText(juce::String(ps[row].category),14,0,150,h,juce::Justification::left);
        g.drawText(ps[row].name,170,0,w-180,h,juce::Justification::left);
    }
    void listBoxItemClicked(int row, const juce::MouseEvent&) override
    { proc.loadFactoryPreset(row); }

    void timerCallback() override { fanPhase+=0.02f+(float)kRpm.getValue()*0.06f; repaint(); }

    void paint(juce::Graphics& g) override
    {
        // burned-black scorched chassis
        g.fillAll(juce::Colour(0xff06070a));
        for (int i=0;i<40;++i){ // charred ridges
            float x=(i*97)%getWidth(), y=(i*53)%getHeight();
            g.setColour(juce::Colour(0xff0c0d10).withAlpha(0.6f));
            g.fillRoundedRectangle(x,y,120,40,18);
        }
        for (int i=0;i<24;++i){ // cooled-magma cracks
            g.setColour(juce::Colour(0xff3a1404).withAlpha(0.5f));
            g.drawLine((i*131)%getWidth(),(i*71)%getHeight(),
                       ((i*131)+60)%getWidth(),((i*71)+90)%getHeight(),1.2f);
        }
        for (int i=0;i<18;++i){ // circuit veins
            g.setColour(pal.halo.withAlpha(0.10f));
            g.drawLine((i*211)%getWidth(),(i*97)%getHeight(),
                       ((i*211)+140)%getWidth(),(i*97)%getHeight(),1.0f);
        }

        drawTopBar(g);
        drawFan(g);
        drawRightPanel(g);
        drawKnobPanel(g);
    }

    void drawTopBar(juce::Graphics& g)
    {
        g.setColour(juce::Colour(0xff0a0b0e));
        g.fillRoundedRectangle(20,16,getWidth()-40,64,10);
        g.setColour(pal.accent);
        title.setColour(juce::Label::textColourId,pal.accent);
        for (int i=0;i<3;++i){
            float cx=300.0f+i*46.0f, cy=48.0f, r=14.0f;
            g.setColour(pal.halo); g.drawEllipse(cx-r,cy-r,r*2,r*2,2.0f);
            g.setColour(pal.accent);
            for (int b=0;b<4;++b){ float a=fanPhase*2.0f+juce::MathConstants<float>::twoPi*b/4.0f;
                g.drawLine(cx,cy,cx+std::cos(a)*(r-3),cy+std::sin(a)*(r-3),2.0f); }
        }
        g.setColour(pal.accent.withAlpha(0.2f));
        g.fillRoundedRectangle(getWidth()-300,28,260,40,8); // skin buttons live here (resized)
    }

    void drawFan(juce::Graphics& g)
    {
        const float cx=getWidth()*0.5f, cy=330.0f, R=180.0f;
        // cyan halo
        g.setColour(pal.halo.withAlpha(0.55f));
        g.drawEllipse(cx-R-14,cy-R-14,(R+14)*2,(R+14)*2,3.0f);
        // hazard ring
        for (int i=0;i<28;++i){ float a=juce::MathConstants<float>::twoPi*i/28.0f;
            g.setColour(i%2?juce::Colour(0xff141414):juce::Colour(0xffd9a020));
            g.drawLine(cx+std::cos(a)*(R-6),cy+std::sin(a)*(R-6),
                       cx+std::cos(a)*(R+10),cy+std::sin(a)*(R+10),10.0f); }
        // housing
        g.setColour(juce::Colour(0xff05060a)); g.fillEllipse(cx-R,cy-R,R*2,R*2);
        g.setColour(juce::Colour(0xff1a1d24)); g.drawEllipse(cx-R,cy-R,R*2,R*2,4.0f);
        // blades
        for (int i=0;i<12;++i){ float a=fanPhase+juce::MathConstants<float>::twoPi*i/12.0f;
            auto grad=juce::ColourGradient(pal.fanCore,cx,cy,pal.fanEdge,cx+std::cos(a)*R,cy+std::sin(a)*R,false);
            g.setGradientFill(grad);
            g.drawLine(cx,cy,cx+std::cos(a)*(R-26),cy+std::sin(a)*(R-26),7.0f); }
        // hub glow
        g.setColour(pal.fanCore.withAlpha(0.4f)); g.fillEllipse(cx-46,cy-46,92,92);
        g.setColour(pal.fanCore); g.fillEllipse(cx-22,cy-22,44,44);
        g.setColour(juce::Colours.white); g.fillEllipse(cx-9,cy-9,18,18);
        // HUD reticle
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
        auto sp=juce::Rectangle<float>(getWidth()-360,120,300,150);
        g.setColour(juce::Colour(0xff05060a)); g.fillRoundedRectangle(sp,8);
        g.setColour(pal.halo.withAlpha(0.4f)); g.drawRoundedRectangle(sp,8,1.5f);
        std::array<float,64> sc{}; proc.copyScopeSamples(sc);
        int bars=24; float bw=sp.getWidth()/bars;
        for (int i=0;i<bars;++i){
            float m=0; for (int j=0;j<64;++j) m+=std::abs(sc[j]); m/=64;
            float hgt=clampF(m*300.0f,2.0f,sp.getHeight()-10);
            float t=(float)i/bars;
            auto c=juce::Colour::interpolatingWith(pal.specA,pal.specB,t);
            g.setColour(c); g.fillRect(sp.getX()+i*bw+1,sp.getBottom()-hgt,bw-2,hgt);
        }
        // VU
        auto vu=juce::Rectangle<float>(getWidth()-360,290,40,180);
        g.setColour(juce::Colour(0xff05060a)); g.fillRoundedRectangle(vu,6);
        float pk=proc.getPeakL(); int segs=14;
        for (int i=0;i<segs;++i){ float t=(float)i/segs;
            bool on=pk>t*0.9f; auto c=t<0.6?juce::Colour(0xff33cc44):t<0.85?juce::Colour(0xffe0c020):juce::Colour(0xffe03030);
            g.setColour(on?c:c.withAlpha(0.12f));
            g.fillRect(vu.getX()+4,vu.getBottom()-(i+1)*12,vu.getWidth()-8,10); }
    }

    void drawKnobPanel(juce::Graphics& g)
    {
        auto p=juce::Rectangle<float>(20,getHeight()-150,getWidth()-40,130);
        g.setColour(juce::Colour(0xff0a0b0e)); g.fillRoundedRectangle(p,12);
        g.setColour(pal.halo.withAlpha(0.25f)); g.drawRoundedRectangle(p,12,1.5f);
    }

    void resized() override
    {
        title.setBounds(40,28,300,40);
        for (int i=0;i<3;++i) skinBtn[i].setBounds(getWidth()-300+i*80,32,74,36);
        presetList.setBounds(40,120,300,getHeight()-300);
        float y=getHeight()-130, step=(getWidth()-80)/7.0f;
        juce::Slider* ks[]={&kAir,&kTurb,&kBre,&kCut,&kRes,&kRpm,&kMas};
        for (int i=0;i<7;++i) ks[i]->setBounds(60+i*step,y,step-20,110);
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
            skinBtn[i2].setColour(juce::TextButton::textColourOnId,juce::Colours.black);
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
    juce::TextButton skinBtn[3];
    juce::ListBox presetList;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> att;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineCoreEditor)
};

#pragma once
#include <JuceHeader.h>
#include "Processor.h"
struct Skin{
    juce::String name,tag;
    juce::Colour bg,panel,well,line,accent,accent2,text,lcd,glow,knobCap,knobEdge,hazardA,hazardB;
    bool thermal=false,lab=false;float grain=0.07f,scan=0.10f;};
inline Skin makeSkin(int i){
    if(i==1)return{"THERMAL HUNTER","PREDATOR THERMAL OPTICS",
        juce::Colour(0xff03050a),juce::Colour(0xff0a0f18),juce::Colour(0xff041022),
        juce::Colour(0xff14304a),juce::Colour(0xffffb020),juce::Colour(0xffff3b1f),
        juce::Colour(0xffd8f0ff),juce::Colour(0xffa8ff40),juce::Colour(0xffff5a2a),
        juce::Colour(0xff20262e),juce::Colour(0xff0a0d12),juce::Colour(0xffffd020),juce::Colour(0xff141414),
        true,false,0.09f,0.12f};
    if(i==2)return{"WHITE LAB","WHITE PHOSPHOR / VOX LABORATORY",
        juce::Colour(0xffd8dcdf),juce::Colour(0xfff0f2f4),juce::Colour(0xff14181c),
        juce::Colour(0xff9aa4ac),juce::Colour(0xffff6a13),juce::Colour(0xff20b8a0),
        juce::Colour(0xff1a2026),juce::Colour(0xffc8ffd8),juce::Colour(0xffff8a3a),
        juce::Colour(0xffe8ebed),juce::Colour(0xffb0b8be),juce::Colour(0xff3a4148),juce::Colour(0xffffb020),
        false,true,0.03f,0.05f};
    return{"NIGHT OPS","P43 GREEN PHOSPHOR NVG",
        juce::Colour(0xff041006),juce::Colour(0xff0a1a0c),juce::Colour(0xff03150a),
        juce::Colour(0xff1d4423),juce::Colour(0xff4dff6a),juce::Colour(0xffb8ff3a),
        juce::Colour(0xffc8ffd0),juce::Colour(0xff54ff7a),juce::Colour(0xff4dff6a),
        juce::Colour(0xff10240f),juce::Colour(0xff081406),juce::Colour(0xffffc820),juce::Colour(0xff141414),
        false,false,0.07f,0.12f};}
inline juce::Colour thermalRamp(float t){
    t=juce::jlimit(0.f,1.f,t);
    if(t<0.33f)return juce::Colour(0xff1040ff).interpolatedWith(juce::Colour(0xff20e060),t/0.33f);
    if(t<0.66f)return juce::Colour(0xff20e060).interpolatedWith(juce::Colour(0xffffe020),(t-0.33f)/0.33f);
    return juce::Colour(0xffffe020).interpolatedWith(juce::Colour(0xffff2010),(t-0.66f)/0.34f);}
inline juce::Point<float> knobPoint(juce::Point<float> c,float r,float frac){
    return c.getPointOnCircumference(r,juce::degreesToRadians(-135.f+270.f*frac));}
inline void paintNV(juce::Graphics& g,juce::Rectangle<int> b,const Skin& sk,juce::uint32 frame){
    g.setColour(juce::Colours::black.withAlpha(sk.scan));
    for(int y=b.getY();y<b.getBottom();y+=3)g.fillRect(b.getX(),y,b.getWidth(),1);
    if(sk.grain>0.001f){juce::Random r((juce::int64)(frame*2654435761u+7));
        int dots=b.getWidth()*b.getHeight()/9000;
        for(int i=0;i<dots;++i){int x=b.getX()+r.nextInt(b.getWidth()),y=b.getY()+r.nextInt(b.getHeight());
            g.setColour((r.nextBool()?juce::Colours::white:juce::Colours::black).withAlpha(sk.grain*r.nextFloat()));
            g.fillRect(x,y,1,1);}}
    auto c=b.getCentre().toFloat();auto e=b.getBottomRight().toFloat();
    g.setGradientFill(juce::ColourGradient(juce::Colours::transparentBlack,c.x,c.y,
        sk.lab?juce::Colour(0x28000000):juce::Colour(0x42000a02),e.x,e.y,true));
    g.fillRect(b);
    g.setColour(sk.accent.withAlpha(0.75f));const int L=18,T=2,in=6;
    g.fillRect(b.getX()+in,b.getY()+in,L,T);g.fillRect(b.getX()+in,b.getY()+in,T,L);
    g.fillRect(b.getRight()-in-L,b.getY()+in,L,T);g.fillRect(b.getRight()-in-T,b.getY()+in,T,L);
    g.fillRect(b.getX()+in,b.getBottom()-in-T,L,T);g.fillRect(b.getX()+in,b.getBottom()-in-L,T,L);
    g.fillRect(b.getRight()-in-L,b.getBottom()-in-T,L,T);g.fillRect(b.getRight()-in-T,b.getBottom()-in-L,T,L);}
struct TurbineLnF:juce::LookAndFeel_V4{
    Skin* skin=nullptr;
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float,float,juce::Slider&)override{
        auto r=juce::Rectangle<float>(x,y,w,h).reduced(4);auto c=r.getCentre();float rad=r.getWidth()/2;
        g.setColour(skin->line.withAlpha(0.8f));g.drawEllipse(r.reduced(rad*0.28f),1.5f);
        for(int i=0;i<=10;++i){float f=i/10.f;
            auto p1=knobPoint(c,rad-1,f),p2=knobPoint(c,rad+3,f);
            g.setColour(f<=pos?skin->accent:skin->line.withAlpha(0.5f));g.drawLine({p1,p2},1.5f);}
        juce::Path arc;int steps=jmax(2,(int)(pos*24));
        for(int i=0;i<=steps;++i){auto p=knobPoint(c,rad-0.5f,pos*i/steps);
            if(i==0)arc.startNewSubPath(p);else arc.lineTo(p);}
        g.setColour(skin->glow.withAlpha(0.85f));g.strokePath(arc,juce::PathStrokeType(2.5f));
        auto cap=r.reduced(8);
        g.setGradientFill(juce::ColourGradient(skin->knobCap.brighter(0.5f),cap.getTopLeft(),
            skin->knobCap.darker(0.7f),cap.getBottomRight(),false));g.fillEllipse(cap);
        g.setColour(skin->knobEdge);g.drawEllipse(cap,1.2f);
        auto tip=knobPoint(c,cap.getWidth()/2-3,pos);
        g.setColour(skin->glow);g.drawLine({c,tip},2.5f);
        g.setColour(skin->glow.withAlpha(0.9f));g.fillEllipse(tip.x-2,tip.y-2,4,4);}
    void drawLinearSlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float,float,juce::Slider::SliderStyle,juce::Slider&)override{
        auto t=juce::Rectangle<float>(x+w*0.40f,y,w*0.20f,h);
        g.setColour(skin->well);g.fillRoundedRectangle(t,3);
        g.setColour(skin->line);g.drawRoundedRectangle(t,3,1);
        float fh=t.getHeight()*pos;auto fill=t.removeFromBottom(fh);
        g.setColour(skin->accent);g.fillRoundedRectangle(fill,2);
        g.setColour(skin->knobCap.brighter(0.6f));
        g.fillRoundedRectangle(juce::Rectangle<float>(x+w*0.2f,y+h*(1-pos)-4,w*0.6f,8),3);
        g.setColour(skin->knobEdge);g.drawRoundedRectangle(juce::Rectangle<float>(x+w*0.2f,y+h*(1-pos)-4,w*0.6f,8),3,1);}
    void drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour&,bool over,bool down)override{
        auto r=b.getLocalBounds().toFloat().reduced(1);
        g.setColour(down?skin->accent.withAlpha(0.5f):skin->panel.brighter(over?0.15f:0.f));g.fillRoundedRectangle(r,3);
        g.setColour(skin->accent.withAlpha(over?0.9f:0.5f));g.drawRoundedRectangle(r,3,1.2f);}
    void drawButtonText(juce::Graphics& g,juce::TextButton& b,bool,bool)override{
        g.setColour(skin->lcd);g.setFont(juce::Font(juce::FontOptions("Consolas",12.f,juce::Font::bold)));
        g.drawText(b.getButtonText(),b.getLocalBounds(),juce::Justification::centred);}
    juce::Font getLabelFont(juce::Label&)override{return juce::Font(juce::FontOptions("Consolas",11.f,juce::Font::plain));}
    void drawComboBox(juce::Graphics& g,int w,int h,bool,int,int,int,int,juce::ComboBox& cb)override{
        g.setColour(skin->well);g.fillRoundedRectangle(0,0,w,h,3);
        g.setColour(skin->accent.withAlpha(0.6f));g.drawRoundedRectangle(0,0,w,h,3,1);
        g.setColour(skin->lcd);g.setFont(juce::Font(juce::FontOptions("Consolas",12.f,juce::Font::plain)));
        g.drawText(cb.getText(),4,0,w-20,h,juce::Justification::centredLeft);
        g.drawText("+",w-16,0,12,h,juce::Justification::centred);}
    void drawPopupMenuBackground(juce::Graphics& g,int w,int h)override{
        g.setColour(skin->well);g.fillRect(0,0,w,h);g.setColour(skin->accent);g.drawRect(0,0,w,h,1);}
};
struct FanComponent:juce::Component,juce::Timer{
    TurbineProcessor& proc;Skin* skin;
    FanComponent(TurbineProcessor& p,Skin* s):proc(p),skin(s){startTimerHz(30);}
    void timerCallback()override{repaint();}
    void paint(juce::Graphics& g)override{
        auto b=getLocalBounds().toFloat();float side=jmin(b.getWidth(),b.getHeight()*1.05f);
        auto plate=b.withSizeKeepingCentre(side,side*0.94f);
        g.setColour(skin->panel);g.fillRoundedRectangle(plate,6);
        g.setColour(skin->line);g.drawRoundedRectangle(plate,6,2);
        for(auto& p:{plate.getTopLeft(),plate.getTopRight(),plate.getBottomLeft(),plate.getBottomRight()}){
            g.setColour(skin->knobEdge);g.fillEllipse(p.x+6,p.y+6,12,12);
            g.setColour(skin->line);g.drawEllipse(p.x+8,p.y+8,8,8,1.5f);}
        auto hz=[&](juce::Rectangle<float> r){for(float x=r.getX();x<r.getRight();x+=10){
            juce::Path s;s.addQuadrilateral(x,r.getY(),x+5,r.getY(),x+5-8,r.getBottom(),x-8,r.getBottom());
            g.setColour(((int)(x/10))%2?skin->hazardA:skin->hazardB);g.fillPath(s);}};
        hz(plate.removeFromLeft(16).reduced(0,40));hz

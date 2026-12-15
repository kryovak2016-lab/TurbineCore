#pragma once
#include <JuceHeader.h>
#include "Ui.h"
struct KnobCell:juce::Component{
    juce::Slider s;juce::Label l;
    KnobCell(const juce::String& name){
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,52,14);addAndMakeVisible(s);
        l.setText(name,juce::dontSendNotification);l.setJustificationType(juce::Justification::centred);
        l.setFont(juce::Font(juce::FontOptions("Consolas",10.f,juce::Font::plain)));addAndMakeVisible(l);}
    void resized()override{auto b=getLocalBounds();l.setBounds(b.removeFromTop(14));s.setBounds(b);}
};
struct KnobGrid:juce::Component{
    std::vector<std::unique_ptr<KnobCell>> cells;
    std::vector<std::unique_ptr<P::APVTS::SliderAttachment>> att;
    void add(P::APVTS& a,const juce::String& id,const juce::String& name){
        auto c=std::make_unique<KnobCell>(name);
        att.push_back(std::make_unique<P::APVTS::SliderAttachment>(a,id.toRawUTF8(),c->s));
        cells.push_back(std::move(c));addAndMakeVisible(cells.back().get());}
    void resized()override{auto b=getLocalBounds();int cols=juce::jmax(1,b.getWidth()/78);
        int cw=b.getWidth()/cols,chh=86;
        for(size_t i=0;i<cells.size();++i)cells[i]->setBounds((int)i%cols*cw,(int)i/cols*chh,cw,chh);}
};
struct TurbineEditor:juce::AudioProcessorEditor,juce::Timer{
    TurbineProcessor& proc;Skin skin;TurbineLnF lnf;
    juce::TabbedComponent tabs{juce::TabbedButtonBar::TabsAtTop};
    std::unique_ptr<FanComponent> fan;std::unique_ptr<Meters> meters;
    std::unique_ptr<PresetBrowser> browser;std::unique_ptr<SkinLoader> loader;
    std::unique_ptr<PillButton> bluePill,redPill;std::unique_ptr<BandDisplay> bands;std::unique_ptr<Waveform> wave;
    KnobGrid fanGrid,breathGrid,fxGrid,dlyGrid,gateGrid,revGrid,voxGrid,blueGrid,redGrid,layerGrid;
    juce::ComboBox layerSel,modeSel,srcSel;
    std::unique_ptr<P::APVTS::ComboBoxAttachment> modeAtt,srcAtt;
    juce::TextButton loadInst{"LOAD SFZ >"},loadVox{"LOAD VOCAL >"},hybrid{"HYBRID"};
    juce::Label title,tagline,layerName;
    int curLayer=0;juce::uint32 nvFrame=0;
    std::vector<std::unique_ptr<P::APVTS::ButtonAttachment>> btnAtt;
    std::vector<std::unique_ptr<juce::TextButton>> toggles;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Component coreTab,voxTab,fxTab;
    TurbineEditor(TurbineProcessor& p):AudioProcessorEditor(&p),proc(p){
        setSize(1280,780);setResizable(false,false);
        skin=makeSkin((int)proc.apvts.getRawParameterValue(P::skin)->load());
        lnf.skin=&skin;setLookAndFeel(&lnf);
        title.setText("T U R B I N E",juce::dontSendNotification);
        title.setFont(juce::Font(juce::FontOptions("Consolas",26.f,juce::Font::bold)));
        title.setJustificationType(juce::Justification::centredLeft);addAndMakeVisible(title);
        tagline.setText("Two engines. One seriously twisted instrument.",juce::dontSendNotification);
        tagline.setFont(juce::Font(juce::FontOptions("Consolas",11.f,juce::Font::italic)));addAndMakeVisible(tagline);
        fan=std::make_unique<FanComponent>(proc,&skin);meters=std::make_unique<Meters>(proc,&skin);
        bands=std::make_unique<BandDisplay>(proc,&skin);wave=std::make_unique<Waveform>(proc,&skin);
        coreTab.addAndMakeVisible(fan.get());
        for(auto[id,n]:std::initializer_list<std::pair<const char*,const char*>>{
            {P::fanSpeed,"FAN SPEED"},{P::rotSpeed,"ROTATION"},{P::fanIntensity,"AIRFLOW"},{P::fanPressure,"AIR PRESS"},
            {P::fanTurb,"

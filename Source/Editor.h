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
            {P::fanTurb,"TURBULENCE"},{P::fanPulse,"PULSE"},{P::fanDepth,"DEPTH"},{P::fanMix,"MIX"},
            {P::fanSwing,"SWING"},{P::fanToFilter,"FAN>FILT"}})fanGrid.add(proc.apvts,id,n);
        coreTab.addAndMakeVisible(fanGrid);
        modeSel.addItemList(P::fanModes,1);
        modeAtt=std::make_unique<P::APVTS::ComboBoxAttachment>(proc.apvts,P::fanMode,modeSel);
        coreTab.addAndMakeVisible(modeSel);
        for(auto[id,n]:std::initializer_list<std::pair<const char*,const char*>>{
            {P::breath,"BREATH"},{P::breathAmp,"B>AMP"},{P::breathFilt,"B>FILT"}})breathGrid.add(proc.apvts,id,n);
        coreTab.addAndMakeVisible(breathGrid);
        layerSel.addItem("LAYER A",1);layerSel.addItem("LAYER B",2);layerSel.addItem("LAYER C",3);layerSel.addItem("LAYER D",4);
        layerSel.setSelectedId(1);layerSel.onChange=[this]{curLayer=layerSel.getSelectedId()-1;rebuildLayer();};
        coreTab.addAndMakeVisible(layerSel);coreTab.addAndMakeVisible(loadInst);
        srcSel.addItemList(P::srcNames,1);coreTab.addAndMakeVisible(srcSel);
        loadInst.onClick=[this]{chooser=std::make_unique<juce::FileChooser>("Load SFZ instrument",juce::File(),"*.sfz");
            chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
                [this](const juce::FileChooser& fc){auto f=fc.getResult();
                    if(f.existsAsFile()){proc.loadLayerInstrument(curLayer,f);layerName.setText(f.getFileNameWithoutExtension(),juce::dontSendNotification);}});};
        layerName.setText("(no instrument loaded)",juce::dontSendNotification);coreTab.addAndMakeVisible(layerName);
        coreTab.addAndMakeVisible(layerGrid);rebuildLayer();
        bluePill=std::make_unique<PillButton>(true,&skin,[this]{int m=(int)proc.apvts.getRawParameterValue(P::voxMode)->load();return m==0||m==2;});
        redPill=std::make_unique<PillButton>(false,&skin,[this]{int m=(int)proc.apvts.getRawParameterValue(P::voxMode)->load();return m==1||m==2;});
        bluePill->onClick=[this]{setMode(0);};redPill->onClick=[this]{setMode(1);};hybrid.onClick=[this]{setMode(2);};
        voxTab.addAndMakeVisible(bluePill.get());voxTab.addAndMakeVisible(redPill.get());voxTab.addAndMakeVisible(hybrid);
        voxTab.addAndMakeVisible(wave.get());voxTab.addAndMakeVisible(bands.get());voxTab.addAndMakeVisible(loadVox);
        loadVox.onClick=[this]{chooser=std::make_unique<juce::FileChooser>("Load vocal sample",juce::File(),"*.wav;*.aiff;*.aif");
            chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
                [this](const juce::FileChooser& fc){auto f=fc.getResult();if(f.existsAsFile())proc.loadVocalSample(f);});};
        for(auto[id,n]:std::initializer_list<std::pair<const char*,const char*>>{
            {P::voxGain,"VOLUME"},{P::voxPitch,"PITCH"},{P::voxSpeed,"SPEED"},{P::voxStart,"START"},
            {P::voxEnd,"END"},{P::voxAtk,"ATK"},{P::voxDec,"DEC"},{P::voxSus,"SUS"},{P::voxRel,"REL"},
            {P::voxFanAmt,"FAN AMT"}})voxGrid.add(proc.apvts,id,n);
        voxTab.addAndMakeVisible(voxGrid);
        for(auto[id,n]:std::initializer_list<std::pair<const char*,const char*>>{
            {P::vocFormant,"FORMANT"},{P::vocMix,"VOC MIX"},{P::vocRel,"RESPONSE"},{P::voxFanBands,"FAN>BANDS"}})blueGrid.add(proc.apvts,id,n);
        for(int i=0;i<12;++i)blueGrid.add(proc.apvts,P::band(i),"B"+juce::String(i+1));
        voxTab.addAndMakeVisible(blueGrid);
        for(auto[id,n]:std::initializer_list<std::pair<const char*,const char*>>{
            {P::retuneSpeed,"RETUNE"},{P::retuneAmt,"AMOUNT"},{P::humanize,"HUMAN"},{P::formComp,"FORMANT"},
            {P::rangeLo,"RANGE LO"},{P::rangeHi,"RANGE HI"}})redGrid.add(proc.apvts,id,n);
        voxTab.addAndMakeVisible(redGrid);
        for(auto[id,n]:std::initializer_list<std::pair<const char*,const char*>>{
            {P::drvAmt,"PLASMA DRIVE"},{P::plCut,"BANDPASS"},{P::plRes,"RES"},{P::master,"MASTER"}})fxGrid.add(proc.apvts,id,n);
        for(auto[id,n]:std::initializer_list<std::pair<const char*,const char*>>{
            {P::dlyTime,"TIME"},{P::dlyFb,"FEEDBACK"},{P::dlyMix,"MIX"}})dlyGrid.add(proc.apvts,id,n);
        for(auto[id,n]:std::initializer_list<std::pair<const char*,const char*>>{
            {P::gateDepth,"GATE"},{P::gateSwing,"SWING"}})gateGrid.add(proc.apvts,id,n);
        for(auto[id,n]:std::initializer_list<std::pair<const char*,const char*>>{
            {P::revSize,"SIZE"},{P::revDamp,"DAMP"},{P::revMix,"MIX"}})revGrid.add(proc.apvts,id,n);
        fxTab.addAndMakeVisible(fxGrid);fxTab.addAndMakeVisible(dlyGrid);fxTab.addAndMakeVisible(gateGrid);fxTab.addAndMakeVisible(revGrid);
        addToggle(fxTab,P::dlyPing,"PING PONG");addToggle(fxTab,P::dlySync,"DLY SYNC");
        addToggle(fxTab,P::gateOn,"GATE ON");addToggle(coreTab,P::fanSync,"FAN SYNC");
        addToggle(voxTab,P::voxLoop,"LOOP");addToggle(voxTab,P::voxPlay,"PLAY");
        browser=std::make_unique<PresetBrowser>(proc,&skin);
        loader=std::make_unique<SkinLoader>(proc,[this]{applySkin();});
        tabs.addTab("TURBINE CORE",skin.bg,&coreTab,false);
        tabs.addTab("VOX MATRIX",skin.bg,&voxTab,false);
        tabs.addTab("FX RACK",skin.bg,&fxTab,false);
        tabs.addTab("BROWSER",skin.bg,browser.get(),false);
        tabs.addTab("SKINS",skin.bg,loader.get(),false);
        addAndMakeVisible(tabs);addAndMakeVisible(meters.get());startTimerHz(10);}
    ~TurbineEditor()override{setLookAndFeel(nullptr);}
    void addToggle(juce::Component& parent,const juce::String& id,const juce::String& name){
        auto b=std::make_unique<juce::TextButton>(name);b->setClickingTogglesState(true);
        btnAtt.push_back(std::make_unique<P::APVTS::ButtonAttachment>(proc.apvts,id.toRawUTF8(),*b));
        parent.addAndMakeVisible(b.get());b->setName(id);toggles.push_back(std::move(b));}
    void setMode(int m){if(auto* par=dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter(P::voxMode)))
        par->setValueNotifyingHost(m/2.f);repaint();}
    void rebuildLayer(){
        layerGrid.cells.clear();layerGrid.att.clear();
        for(auto[k,n]:std::initializer_list<std::pair<const char*,const char*>>{
            {"vol","VOL"},{"pan","PAN"},{"pitch","PITCH"},{"atk","ATK"},{"dec","DEC"},{"sus","SUS"},{"rel","REL"},
            {"cut","CUTOFF"},{"res","RES"},{"eqLo","EQ LO"},{"eqMid","EQ MID"},{"eqHi","EQ HI"},
            {"lfoRate","LFO RATE"},{"lfoDepth","LFO DEPTH"},{"fanAmt","FAN AMT"},{"breathAmt","BREATH"},
            {"sendDly","SEND DLY"},{"sendRev","SEND REV"}})layerGrid.add(proc.apvts,P::L(curLayer,k),n);
        srcAtt=std::make_unique<P::APVTS::ComboBoxAttachment>(proc.apvts,P::L(curLayer,"src").toRawUTF8(),srcSel);
        layerGrid.resized();layerGrid.repaint();}
    void applySkin(){
        skin=makeSkin((int)proc.apvts.getRawParameterValue(P::skin)->load());
        fan->skin=&skin;meters->skin=&skin;bands->skin=&skin;wave->skin=&skin;
        browser->skin=&skin;bluePill->skin=&skin;redPill->skin=&skin;
        for(int i=0;i<tabs.getNumTabs();++i)tabs.setTabBackgroundColour(i,skin.bg);
        repaint();}
    void timerCallback()override{
        nvFrame++;
        int s=(int)proc.apvts.getRawParameterValue(P::skin)->load();
        if(skin.name!=makeSkin(s).name)applySkin();
        bluePill->repaint();redPill->repaint();repaint();}
    void paint(juce::Graphics& g)override{
        g.fillAll(skin.bg);g.setColour(skin.panel);g.fillRect(0,0,getWidth(),54);
        g.setColour(skin.accent.withAlpha(0.5f));g.fillRect(0,53,getWidth(),1);
        g.setColour(skin.line.withAlpha(0.15f));for(int x=0;x<getWidth();x+=6)g.drawVerticalLine(x,0,54);
        title.setColour(juce::Label::textColourId,skin.accent);
        tagline.setColour(juce::Label::textColourId,skin.text.withAlpha(0.6f));}
    void paintOverChildren(juce::Graphics& g)override{paintNV(g,getLocalBounds(),skin,nvFrame);}
    void resized()override{
        title.setBounds(16,6,340,28);tagline.setBounds(16,32,500,16);meters->setBounds(getWidth()-70,8,50,40);
        tabs.setBounds(0,54,getWidth(),getHeight()-54);
        auto core=coreTab.getLocalBounds().reduced(10);
        fan->setBounds(core.removeFromLeft(380).removeFromTop(380));
        breathGrid.setBounds(core.removeFromBottom(96).removeFromLeft(300));
        modeSel.setBounds(core.getX()+390,core.getY(),160,24);
        fanGrid.setBounds(core.getX()+390,core.getY()+30,core.getWidth()-390,180);
        layerSel.setBounds(core.getX()+390,core.getY()+220,110,24);
        loadInst.setBounds(core.getX()+510,core.getY()+220,110,24);
        layerName.setBounds(core.getX()+630,core.getY()+220,220,24);
        srcSel.setBounds(core.getX()+390,core.getY()+250,160,24);
        layerGrid.setBounds(core.getX()+390,core.getY()+280,core.getWidth()-390,core.getHeight()-290);
        auto vox=voxTab.getLocalBounds().reduced(10);
        bluePill->setBounds(vox.getX()+vox.getWidth()/2-260,vox.getY(),240,64);
        redPill->setBounds(vox.getX()+vox.getWidth()/2+20,vox.getY

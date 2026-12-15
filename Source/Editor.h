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
            {P::retuneSpeed,"RETUNE

#pragma once
#include <JuceHeader.h>
#include "Dsp.h"
#include "ModelFlute.h"
using turbine_dsp::clampf;
struct Region{int loKey=0,hiKey=127,loVel=0,hiVel=127,root=60;float tune=0,gain=1;
    bool loop=false;int loopStart=0,loopEnd=0,bufIndex=0;};
struct Instrument{std::vector<juce::AudioBuffer<float>> buffers;std::vector<Region> regions;juce::String name;};
inline std::shared_ptr<Instrument> loadSfz(const juce::File& sfz,juce::AudioFormatManager& fm,double hostSR){
    auto inst=std::make_shared<Instrument>();inst->name=sfz.getFileNameWithoutExtension();
    juce::String text=sfz.loadFileAsString();std::map<juce::String,int> bufMap;
    auto getBuf=[&](const juce::String& rel)->int{
        auto file=sfz.getParentDirectory().getChildFile(rel.replace("\\","/"));
        if(bufMap.count(rel))return bufMap[rel];
        std::unique_ptr<juce::AudioFormatReader> rd(fm.createReaderFor(file));if(!rd)return -1;
        int n=(int)rd->lengthInSamples;juce::AudioBuffer<float> tmp((int)rd->numChannels,n);
        rd->read(&tmp,0,n,0,true,true);
        juce::AudioBuffer<float> mono(1,n);mono.copyFrom(0,0,tmp,0,0,n);
        for(int c=1;c<tmp.getNumChannels();++c)mono.addFrom(0,0,tmp,c,0,n,1.f);
        double ratio=rd->sampleRate/hostSR;int dn=(int)(n/ratio)+8;
        juce::AudioBuffer<float> out(1,dn);juce::LagrangeInterpolator li;
        li.process(ratio,mono.getReadPointer(0),out.getWritePointer(0),dn);
        int idx=(int)inst->buffers.size();inst->buffers.push_back(std::move(out));bufMap[rel]=idx;return idx;};
    Region reg;bool inRegion=false;
    auto flush=[&](){if(inRegion&&reg.bufIndex>=0)inst->regions.push_back(reg);};
    for(auto tok:juce::StringArray::fromTokens(text.replace("\n"," ")," \t","")){
        if(tok=="<region>"){flush();reg=Region();inRegion=true;continue;}
        if(tok.startsWith("<")&&tok.endsWith(">")){flush();inRegion=false;continue;}
        if(!inRegion)continue;
        auto k=tok.upToFirstOccurrenceOf("=",false,false),v=tok.fromFirstOccurrenceOf("=",false,false);
        auto noteNum=[](const juce::String& s){
            if(s.containsOnly("0123456789"))return s.getIntValue();
            static const char* n[]={"c","c#","d","d#","e","f","f#","g","g#","a","a#","b"};
            for(int i=0;i<12;++i)if(s.toLowerCase().startsWith(n[i]))
                return (s.substring(juce::String(n[i]).length()).getIntValue()+1)*12+i;
            return 60;};
        if(k=="sample")reg.bufIndex=getBuf(v);
        else if(k=="lokey")reg.loKey=noteNum(v);else if(k=="hikey")reg.hiKey=noteNum(v);
        else if(k=="key"){reg.loKey=reg.hiKey=reg.root=noteNum(v);}
        else if(k=="pitch_keycenter")reg.root=noteNum(v);
        else if(k=="lovel")reg.loVel=v.getIntValue();else if(k=="hivel")reg.hiVel=v.getIntValue();
        else if(k=="tune")reg.tune=v.getFloatValue()/100.f;
        else if(k=="volume")reg.gain=turbine_dsp::db2gain(v.getFloatValue());
        else if(k=="loop_mode")reg.loop=(v=="loop_continuous"||v=="loop_sustain");
        else if(k=="loop_start")reg.loopStart=v.getIntValue();
        else if(k=="loop_end")reg.loopEnd=v.getIntValue();}
    flush();
    if(inst->regions.empty())return nullptr;
    return inst;}
struct Voice{
    std::shared_ptr<const Instrument> inst;const Region* reg=nullptr;
    double pos=0,rate=1;int note=0;float vel=1;turbine_dsp::Adsr env;bool playing=false;
    bool isModel=false;int family=0;ModelFlute mf;
    void start(std::shared_ptr<const Instrument> i,const Region* r,int n,float v,
               float pitchSt,float sr,float A,float D,float S,float R,float velBoost){
        isModel=false;inst=std::move(i);reg=r;note=n;vel=v*velBoost;
        rate=std::pow(2.0,(n-r->root+r->tune+pitchSt)/12.0);pos=0;
        env.set(A,D,S,R,sr);env.on();playing=true;}
    void startModel(int n,float v,float pitchSt,float sr,int fam,float A,float D,float S,float R){
        isModel=true;family=fam;note=n;vel=v;reg=nullptr;inst=nullptr;
        mf.setNote(440.f*std::pow(2.f,(n-69+pitchSt)/12.f),sr,fam);
        env.set(A,D,S,R,sr);env.on();playing=true;}
    inline float tick(float pitchSt,float breath,float fanMod){
        if(!playing)return 0;
        if(isModel){float e=env.tick();if(!env.active()){playing=false;return 0;}return mf.tick(breath,e)*vel;}
        if(!reg)return 0;
        auto& b=inst->buffers[(size_t)reg->bufIndex];int len=b.getNumSamples();
        float r=(float)(rate*std::pow(2.0,pitchSt/12.0));
        int i0=(int)pos;
        if(i0>=len-1){if(reg->loop)pos=reg->loopStart;else{env.off();if(!env.active()){playing=false;return 0;}}}
        if(reg->loop&&pos>=reg->loopEnd&&reg->loopEnd>reg->loopStart)pos=reg->loopStart+(pos-reg->loopEnd);
        i0=(int)pos;float f=(float)(pos-i0);auto* d=b.getReadPointer(0);
        float s=d[jmin(i0,len-1)]+(d[jmin(i0+1,len-1)]-d[jmin(i0,len-1)])*f;
        pos+=r;return s*env.tick()*vel*reg->gain;}
};
struct Layer{
    static constexpr int maxVoices=16;Voice voices[maxVoices];
    juce::SpinLock lock;std::shared_ptr<const Instrument> inst;juce::String instPath;
    std::map<juce::String,std::atomic<float>*> rp;
    turbine_dsp::SVF filter;turbine_dsp::Biquad eqLo,eqMid,eqHi;turbine_dsp::Lfo lfo;float sr=44100;
    void bind(P::APVTS& a,int i){
        for(auto* k:{"on","src","vol","pan","pitch","atk","dec","sus","rel","cut","res","ftype",
                     "eqLo","eqMid","eqHi","lfoRate","lfoSync","lfoDiv","lfoWave","lfoDepth",
                     "lfoTarget","fanAmt","breathAmt","sendDly","sendRev"})
            rp[k]=a.getRawParameterValue(P::L(i,k).toRawUTF8());}
    float par(const char* k)const{auto it=rp.find(k);return it!=rp.end()?it->second->load():0.f;}
    void setInstrument(std::shared_ptr<const Instrument> i,juce::String path){
        juce::SpinLock::ScopedLockType sl(lock);inst=std::move(i);instPath=path;}
    void noteOn(int n,int v,float breath,float sr){
        float ev=clampf(v*(0.6f+0.8f*breath*par("breathAmt")),1.f,127.f);
        int src=(int)par("src");
        Voice* slot=nullptr;for(auto& vo:voices)if(!vo.playing){slot=&vo;break;}
        if(!slot)slot=&voices[0];
        if(src>0){slot->startModel(n,ev/127.f,par("pitch"),sr,src-1,par("atk"),par("dec"),par("sus"),par("rel"));return;}
        std::shared_ptr<const Instrument> cur;
        {juce::SpinLock::ScopedTryLockType tl(lock);if(tl.isLocked())cur=inst;}
        if(!cur)return;
        const Region* best=nullptr;
        for(auto& r:cur->regions)if(n>=r.loKey&&n<=r.hiKey&&(int)ev>=r.loVel&&(int)ev<=r.hiVel){best=&r;break;}
        if(!best)return;
        slot->start(cur,best,n,ev/127.f,par("pitch"),sr,par("atk"),par("dec"),par("sus"),par("rel"),1.f);}
    void noteOff(int n){for(auto& v:voices)if(v.playing&&v.note==n)v.env.off();}
    void allOff(){for(auto& v:voices)v.env.off();}
    void render(float* out,int n,float breath,const float* fanMod,float bpm,float fanDepth,float fanToFilter){
        if(par("on")<0.5f){std::fill(out,out+n,0.f);return;}
        for(int i=0;i<n;++i){
            float s=0;float mb=breath*(1.f-par("fanAmt")*fanDepth*(1.f-fanMod[i]));
            for(auto& v:voices)if(v.playing)s+=v.tick(0,mb,fanMod[i]);
            out[i]=s;}
        float lfoHz=par("lfoSync")>0.5f?(bpm/60.f)/P::divBeats[(int)par("lfoDiv")]:par("lfoRate");
        float depth=par("lfoDepth");int wave=(int)par("lfoWave"),tgt=(int)par("lfoTarget");
        float ampBase=turbine_dsp::db2gain(par("vol"));
        float breathGain=1.f-par("breathAmt")*(1.f-breath)*0.8f;
        for(int i=0;i<n;++i){
            float l=lfo.tick(lfoHz/sr,wave)*depth;
            float fanGain=1.f-par("fanAmt")*fanDepth*(1.f-fanMod[i]);
            float g=ampBase*breathGain*fanGain;
            if(tgt==0)g*=1.f+0.5f*l;
            out[i]*=g;}
        float cut=par("cut");
        cut*=std::pow(2.f,par("breathAmt")*breath*0.75f);
        cut*=std::pow(2.f,(fanMod[n/2]-0.5f)*2.f*fanToFilter*par("fanAmt")*fanDepth);
        if(tgt==1)cut*=std::pow(2.f,depth*0.5f);
        filter.set(sr,cut,par("res"));int ft=(int)par("ftype");
        for(int i=0;i<n;++i){float lp,bp,hp;filter.tick(out[i],lp,bp,hp);out[i]=ft==0?lp:ft==1?bp:hp;}
        eqLo.shelf(sr,200,par("eqLo"),false);eqMid.peak(sr,1200,1.f,par("eqMid"));eqHi.shelf(sr,5000,par("eqHi"),true);
        for(int i=0;i<n;++i)out[i]=eqHi.tick(eqMid.tick(eqLo.tick(out[i])));}
};

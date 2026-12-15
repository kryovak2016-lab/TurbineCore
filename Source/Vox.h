#pragma once
#include <JuceHeader.h>
#include "Dsp.h"
struct VoxSample{juce::AudioBuffer<float> buf;std::vector<float> peaks;juce::String name;};
inline std::shared_ptr<VoxSample> loadVocal(const juce::File& f,juce::AudioFormatManager& fm,double hostSR){
    std::unique_ptr<juce::AudioFormatReader> rd(fm.createReaderFor(f));if(!rd)return nullptr;
    auto s=std::make_shared<VoxSample>();s->name=f.getFileNameWithoutExtension();
    int n=(int)rd->lengthInSamples;juce::AudioBuffer<float> tmp((int)rd->numChannels,n);rd->read(&tmp,0,n,0,true,true);
    juce::AudioBuffer<float> mono(1,n);mono.copyFrom(0,0,tmp,0,0,n);
    for(int c=1;c<tmp.getNumChannels();++c)mono.addFrom(0,0,tmp,c,0,n,1.f);
    double ratio=rd->sampleRate/hostSR;int dn=(int)(n/ratio)+8;s->buf.setSize(1,dn);
    juce::LagrangeInterpolator li;li.process(ratio,mono.getReadPointer(0),s->buf.getWritePointer(0),dn);
    int pp=1024;s->peaks.resize(pp);
    for(int i=0;i<pp;++i){int a=i*dn/pp,b=(i+1)*dn/pp;float m=0;
        for(int j=a;j<b;j+=16)m=jmax(m,std::abs(s->buf.getSample(0,j)));s->peaks[(size_t)i]=m;}
    return s;}
struct Vocoder{
    static constexpr int NB=12;
    const float freqs[NB]={120,200,320,450,630,850,1150,1600,2200,3000,4200,6000};
    turbine_dsp::Biquad modF[NB],carF[NB],mouth[3];float env[NB]={0};
    std::array<std::atomic<float>,NB> uiEnv{};
    float sr=44100;juce::Random rnd;
    struct CN{int note=0;bool on=false;float ph=0;};CN notes[8];
    void noteOn(int n){for(auto& x:notes)if(!x.on){x.note=n;x.on=true;x.ph=0;return;}notes[0]={n,true,0};}
    void noteOff(int n){for(auto& x:notes)if(x.on&&x.note==n)x.on=false;}
    void prepare(double s){sr=(float)s;for(int i=0;i<NB;++i){modF[i].reset();carF[i].reset();}}
    void setFormantFilters(bool talkbox){const float ff[3]={700,1220,2600};
        for(int i=0;i<3;++i)mouth[i].peak(sr,ff[i],2.f,talkbox?7.f:0.f);}
    inline float carrier(int wave){
        float s=0;int cnt=0;
        for(auto& x:notes)if(x.on){
            float inc=440.f*std::pow(2.f,(x.note-69)/12.f)/sr;x.ph+=inc;if(x.ph>=1)x.ph-=1;
            float v=wave==0?2.f*x.ph-1.f:wave==1?(x.ph<0.3f?1.f:-1.f):rnd.nextFloat()*2-1.f;
            s+=v;++cnt;}
        return cnt?s/cnt:0;}
    inline float tick(float vocal,float formantShift,float relCoef,float fanMod,float fanBands,
                      const float* bandGains,bool talkbox,int wave){
        float c=carrier(wave);
        if(talkbox)c=mouth[2].tick(mouth[1].tick(mouth[0].tick(c)));
        float out=0;
        for(int i=0;i<NB;++i){
            float fi=turbine_dsp::clampf((float)i+formantShift,0.f,(float)NB-1);
            int i0=(int)fi,i1=jmin(i0+1,NB-1);float f=fi-i0;
            float mE=std::abs(modF[i0].tick(vocal))*(1-f)+std::abs(modF[i1].tick(vocal))*f;
            env[i]+=(mE-env[i])*(mE>env[i]?0.35f:relCoef);
            float g=env[i]*bandGains[i]*(1.f+fanBands*(fanMod-0.5f)*2.f);
            out+=carF[i].tick(c)*g*6.f;
            uiEnv[(size_t)i].store(env[i],std::memory_order_relaxed);}
        if(talkbox)out+=vocal*0.08f;
        return out;}
    void setBandFreqs(){for(int i=0;i<NB;++i){modF[i].bp(sr,freqs[i],5.f);carF[i].bp(sr,freqs[i],5.f);}}
};
struct PitchCorrect{
    std::vector<float> ring,shiftBuf;int w=0,sw=0;float sr=44100;
    float ph1=0,ph2=0.5f,ratioSm=1,f0=0;int sinceDetect=0;juce::Random rnd;float drift=0;
    turbine_dsp::Biquad pre,post;
    void prepare(double s){sr=(float)s;ring.assign(4096,0);shiftBuf.assign(8192,0);w=sw=0;}
    float detect(){
        const int N=1024;float best=0;int bestLag=0;
        int minLag=(int)(sr/1000),maxLag=(int)(sr/70);
        for(int lag=minLag;lag<maxLag;lag+=2){
            float sum=0,e1=0,e2=0;
            for(int i=0;i<N;i+=2){
                int a=(w-1-i+ring.size()*4)%ring.size(),b=(w-1-i-lag+ring.size()*4)%ring.size();
                float x=ring[a],y=ring[b];sum+=x*y;e1+=x*x;e2+=y*y;}
            float c=sum/std::sqrt(e1*e2+1e-9f);if(c>best){best=c;bestLag=lag;}}
        return best>0.5f&&bestLag>0?sr/bestLag:0.f;}
    static float snap(float midi,int key,int scale,int lo,int hi){
        static const int maj[7]={0,2,4,5,7,9,11},min[7]={0,2,3,5,7,8,10};
        float best=midi,bd=1e9;
        for(int m=lo;m<=hi;++m){int pc=(m-key+120)%12;bool ok=scale==2;
            if(scale==0)for(int d:maj)ok|=pc==d;
            if(scale==1)for(int d:min)ok|=pc==d;
            if(ok&&std::abs(m-midi)<bd){bd=std::abs(m-midi);best=(float)m;}}
        return best;}
    inline float tick(float x,float speed,float amount,float human,float comp,int key,int scale,int lo,int hi){
        ring[(size_t)w]=x;w=(w+1)%ring.size();
        if(++sinceDetect>=512){sinceDetect=0;float d=detect();if(d>0)f0=d;}
        float ratio=1;
        if(f0>0){
            float midi=69.f+12.f*std::log2(f0/440.f);
            float target=snap(midi,key,scale,lo,hi);
            float cents=(target-midi)*100.f;
            if(std::abs(cents)<human*25.f)cents=0;
            drift+=0.0005f*(rnd.nextFloat()*2-1-drift);
            cents+=drift*human*12.f;
            ratio=std::pow(2.f,(cents/1200.f)*amount);}
        float tau=0.3f-0.295f*speed;
        ratioSm+=(ratio-ratioSm)*(1.f-std::exp(-1.f/(tau*sr)));
        pre.shelf(sr,2500,comp*5.f,true);post.shelf(sr,2500,-comp*5.f,true);
        float in=pre.tick(x);
        const float win=1024.f;float inc=(ratioSm-1.f)/win;
        ph1+=inc;if(ph1>=1)ph1-=1;if(ph1<0)ph1+=1;
        ph2=ph1+0.5f;if(ph2>=1)ph2-=1;
        shiftBuf[(size_t)sw]=in;sw=(sw+1)%shiftBuf.size();
        auto rd=[&](float ph){float d=ph*win,r=(float)sw-d;while(r<0)r+=shiftBuf.size();
            int i0=(int)r%shiftBuf.size(),i1=(i0+1)%shiftBuf.size();
            return shiftBuf[i0]+(shiftBuf[i1]-shiftBuf[i0])*(r-std::floor(r));};
        float y=rd(ph1)*std::sin(juce::MathConstants<float>::pi*ph1)+rd(ph2)*std::sin(juce::MathConstants<float>::pi*ph2);
        return post.tick(y);}
};
struct VoxEngine{
    juce::SpinLock lock;std::shared_ptr<VoxSample> sample;
    double pos=0;bool playing=false;turbine_dsp::Adsr env;
    Vocoder voc;PitchCorrect pc;float sr=44100;
    std::atomic<double> uiPos{0};
    std::map<juce::String,std::atomic<float>*> rp;
    void bind(P::APVTS& a){
        for(auto* k:{"voxGain","voxPitch","voxSpeed","voxLoop","voxStart","voxEnd","voxAtk","voxDec",
                     "voxSus","voxRel","voxMode","voxPlay","carWave","vocFormant","vocMix","vocRel",
                     "voxKey","voxScale","retuneSpeed","retuneAmt","humanize","formComp","rangeLo",
                     "rangeHi","voxFanAmt","voxFanBands"})
            rp[k]=a.getRawParameterValue(k);
        for(int i=0;i<12;++i)rp[P::band(i)]=a.getRawParameterValue(P::band(i).toRawUTF8());}
    float par(const juce::String& k)const{auto it=rp.find(k);return it!=rp.end()?it->second->load():0.f;}
    void setSample(std::shared_ptr<VoxSample> s){juce::SpinLock::ScopedLockType sl(lock);sample=std::move(s);}
    void trigger(){std::shared_ptr<VoxSample> s;{juce::SpinLock::ScopedTryLockType tl(lock);if(tl.isLocked())s=sample;}
        if(!s)return;pos=par("voxStart")*s->buf.getNumSamples();
        env.set(par("voxAtk"),par("voxDec"),par("voxSus"),par("voxRel"),sr);env.on();playing=true;}
    void release(){env.off();}
    void prepare(double s){sr=(float)s;voc.prepare(s);voc.setBandFreqs();pc.prepare(s);}
    void render(float* out,int n,const float* fanMod){
        std::shared_ptr<VoxSample> s;{juce::SpinLock::ScopedTryLockType tl(lock);if(tl.isLocked())s=sample;}
        std::fill(out,out+n,0.f);if(!s)return;
        int len=s->buf.getNumSamples();
        float st=par("voxStart")*len,en=jmax(par("voxEnd")*len,st+16);
        bool loop=par("voxLoop")>0.5f;int mode=(int)par("voxMode");
        float bandG[12];for(int i=0;i<12;++i)bandG[i]=turbine_dsp::db2gain(par(P::band(i)));
        voc.setFormantFilters(false);
        float relCoef=1.f-std::exp(-1.f/(par("vocRel")*sr));
        float mix=par("vocMix"),gain=turbine_dsp::db2gain(par("voxGain"));
        float fanAmt=par("voxFanAmt"),fanBands=par("voxFanBands");
        auto* d=s->buf.getReadPointer(0);
        for(int i=0;i<n;++i){
            float raw=0;
            if(playing&&env.active()){
                if(pos>=en||pos>=len-1){if(loop)pos=st;else env.off();}
                int i0=(int)pos;float f=(float)(pos-i0);
                raw=d[jmin(i0,len-1)]+(d[jmin(i0+1,len-1)]-d[jmin(i0,len-1)])*f;
                pos+=std::pow(2.0,par("voxPitch")/12.0)*par("voxSpeed");
                raw*=env.tick();}
            float y=raw;
            if(mode==1||mode==2)
                y=pc.tick(y,par("retuneSpeed"),par("retuneAmt"),par("humanize"),par("formComp"),
                          (int)par("voxKey"),(int)par("voxScale"),(int)par("rangeLo"),(int)par("rangeHi"));
            if(mode==0||mode==2){
                float v=voc.tick(y,par("vocFormant"),relCoef,fanMod[i],fanBands,bandG,false,(int)par("carWave"));
                y=y*(1-mix)+v*mix;}
            y*=1.f-fanAmt*(1.f-fanMod[i]);
            out[i]=y*gain;}
        uiPos.store(len?pos/len:0.0,std::memory_order_relaxed);}
};

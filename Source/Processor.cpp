#include "Processor.h"
#include "Editor.h"
TurbineProcessor::TurbineProcessor()
 : AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   apvts(*this,nullptr,"TURBINE",P::layout()){
    formats.registerBasicFormats();
    for(int i=0;i<4;++i)layers[i].bind(apvts,i);
    vox.bind(apvts);}
void TurbineProcessor::prepareToPlay(double s,int block){
    sr=s;fan.prepare(s,block);delay.prepare(s);vox.prepare(s);
    layerBuf.resize(block);voxBuf.resize(block);sendD.resize(block);sendR.resize(block);
    for(auto& l:layers){l.sr=(float)s;l.filter.reset();l.eqLo.reset();l.eqMid.reset();l.eqHi.reset();}
    reverb.reset();}
void TurbineProcessor::loadLayerInstrument(int i,const juce::File& f){
    double hostSR=sr;
    juce::Thread::launch([this,i,f,hostSR]{auto inst=loadSfz(f,formats,hostSR);
        if(inst)layers[i].setInstrument(inst,f.getFullPathName());});}
void TurbineProcessor::loadVocalSample(const juce::File& f){
    double hostSR=sr;
    juce::Thread::launch([this,f,hostSR]{auto s=loadVocal(f,formats,hostSR);if(s)vox.setSample(s);});}
void TurbineProcessor::processBlock(juce::AudioBuffer<float>& buf,juce::MidiBuffer& midi){
    juce::ScopedNoDenormals nd;int n=buf.getNumSamples();buf.clear();
    float* L=buf.getWritePointer(0);float* R=buf.getNumChannels()>1?buf.getWritePointer(1):L;
    float bpm=120,ppq=0;
    if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()){
        if(pos->getBpm())bpm=(float)*pos->getBpm();
        if(pos->getPpqPosition())ppq=(float)*pos->getPpqPosition();}
    currentBpm=bpm;
    auto pv=[&](const char* id){return apvts.getRawParameterValue(id)->load();};
    
    bool steps[8] = {pv(P::seq1)>0.5f, pv(P::seq2)>0.5f, pv(P::seq3)>0.5f, pv(P::seq4)>0.5f,
                     pv(P::seq5)>0.5f, pv(P::seq6)>0.5f, pv(P::seq7)>0.5f, pv(P::seq8)>0.5f};
    fan.setSequencer(steps);

    fan.process(n,pv(P::fanSpeed),(int)pv(P::fanMode),pv(P::fanIntensity),pv(P::fanTurb),
                pv(P::fanPulse),pv(P::fanSwing),pv(P::rotSpeed),bpm,ppq,
                pv(P::fanSync)>0.5f,(int)pv(P::fanDiv),
                pv(P::airPressure), pv(P::airReverse)>0.5f, pv(P::seqRate));
    fanVis.store(fan.visPhase,std::memory_order_relaxed);
    fanModVis.store(fan.mod[n/2],std::memory_order_relaxed);
    float breath=jmax(pv(P::breath),breathCC);
    breathVis.store(breath,std::memory_order_relaxed);
    for(auto md:midi){
        auto m=md.getMessage();int ch=m.getChannel();
        if(m.isNoteOn()){
            if(ch==16)vox.trigger();
            else{for(auto& l:layers)l.noteOn(m.getNoteNumber(),m.getVelocity(),breath,(float)sr);
                 vox.voc.noteOn(m.getNoteNumber());}}
        else if(m.isNoteOff()){
            if(ch==16)vox.release();
            else{for(auto& l:layers)l.noteOff(m.getNoteNumber());vox.voc.noteOff(m.getNoteNumber());}}
        else if(m.isController()){
            int cc=m.getControllerNumber();int target=(int)pv(P::breathCC);
            if((target==1&&cc==2)||(target==2&&cc==11)||(target==3&&cc==74))breathCC=m.getControllerValue()/127.f;}
        else if(m.isAllNotesOff()||m.isAllSoundOff()){for(auto& l:layers)l.allOff();vox.release();}}
    if(pv(P::voxPlay)>0.5f&&!vox.playing)vox.trigger();
    float depth=pv(P::fanDepth),fanMix=pv(P::fanMix),toFilt=pv(P::fanToFilter);
    std::fill(sendD.begin(),sendD.begin()+n,0.f);std::fill(sendR.begin(),sendR.begin()+n,0.f);
    for(int li=0;li<4;++li){
        auto& l=layers[li];l.render(layerBuf.data(),n,breath,fan.mod.data(),bpm,depth,toFilt);
        float pan=l.par("pan");
        float gl=std::cos((pan+1)*juce::MathConstants<float>::pi/4);
        float gr=std::sin((pan+1)*juce::MathConstants<float>::pi/4);
        float sd=l.par("sendDly"),sr2=l.par("sendRev");
        for(int i=0;i<n;++i){float s=layerBuf[i];L[i]+=s*gl;R[i]+=s*gr;sendD[i]+=s*sd;sendR[i]+=s*sr2;}}
    vox.render(voxBuf.data(),n,fan.mod.data());
    for(int i=0;i<n;++i){L[i]+=voxBuf[i];R[i]+=voxBuf[i];}
    float drive=pv(P::drvAmt)*(1.f+pv(P::fanPressure)*1.5f);
    float pc=pv(P::plCut)*std::pow(2.f,(fan.mod[n/2]-0.5f)*0.4f*depth);
    plasmaL.set((float)sr,pc,pv(P::plRes));plasmaR.set((float)sr,pc,pv(P::plRes));
    for(int i=0;i<n;++i){
        float g=1.f+drive*10.f;float dl=std::tanh(L[i]*g),dr=std::tanh(R[i]*g);
        float dryL=L[i],dryR=R[i];
        L[i]=dryL*(1-drive)+dl*drive;R[i]=dryR*(1-drive)+dr*drive;
        if(drive>0.02f){float lp,bp,hp;
            plasmaL.tick(L[i],lp,bp,hp);L[i]=L[i]*0.6f+bp*0.4f*drive;
            plasmaR.tick(R[i],lp,bp,hp);R[i]=R[i]*0.6f+bp*0.4f*drive;}}
    if(pv(P::gateOn)>0.5f){float hz=(bpm/60.f)/P::divBeats[(int)pv(P::gateDiv)];
        for(int i=0;i<n;++i)gate.tick(L[i],R[i],hz,pv(P::gateDepth),pv(P::gateSwing),(float)sr);}
    float dt=pv(P::dlySync)>0.5f?(60.f/bpm)*P::divBeats[(int)pv(P::dlyDiv)]:pv(P::dlyTime);
    for(int i=0;i<n;++i){float dl=L[i]+sendD[i],dr=R[i]+sendD[i];
        delay.tick(dl,dr,dt,pv(P::dlyFb),pv(P::dlyPing)>0.5f,pv(P::dlyMix));L[i]=dl;R[i]=dr;}
    juce::Reverb::Parameters rp;rp.roomSize=pv(P::revSize);rp.damping=pv(P::revDamp);
    rp.wetLevel=pv(P::revMix);rp.dryLevel=1.f-pv(P::revMix)*0.3f;rp.width=1.f;
    reverb.setParameters(rp);
    for(int i=0;i<n;++i){L[i]+=sendR[i]*pv(P::revMix);R[i]+=sendR[i]*pv(P::revMix);}
    reverb.processStereo(L,R,n);

    // --- NEW POST-FX CHAIN ---
    float bloom = pv(P::fxBloom);
    float doppler = pv(P::fxDoppler);
    float airNoise = pv(P::fxNoise);
    float metal = pv(P::fxMetal);

    for(int i=0;i<n;++i){
        // Sub-Bass Bloom
        if(bloom > 0.01f) {
            float sub = std::sin(2.f * juce::MathConstants<float>::pi * (float)i * 0.0005f) * bloom * 0.5f;
            L[i] += sub; R[i] += sub;
        }
        // Air-to-Noise
        if(airNoise > 0.01f) {
            float noise = (juce::Random::getSystemRandom().nextFloat() * 2.f - 1.f) * airNoise * 0.3f;
            L[i] = L[i] * (1.f - airNoise) + noise;
            R[i] = R[i] * (1.f - airNoise) + noise;
        }
        // Micro-Doppler (Simple pitch wobble via delay interpolation)
        if(doppler > 0.01f) {
            float wobble = std::sin(2.f * juce::MathConstants<float>::pi * (float)i * 0.001f) * doppler * 0.001f;
            L[i] += wobble * (L[i] - (i>0?L[i-1]:0)); 
            R[i] += wobble * (R[i] - (i>0?R[i-1]:0));
        }
        // Metallic Resonance (Simple comb filter)
        if(metal > 0.01f) {
            static float metalBufL[1024] = {0}; static float metalBufR[1024] = {0}; static int metalIdx = 0;
            int delaySamples = 256;
            int readIdx = (metalIdx - delaySamples + 1024) % 1024;
            float fbL = metalBufL[readIdx] * metal * 0.8f;
            float fbR = metalBufR[readIdx] * metal * 0.8f;
            metalBufL[metalIdx] = L[i] + fbL;
            metalBufR[metalIdx] = R[i] + fbR;
            L[i] = metalBufL[metalIdx]; R[i] = metalBufR[metalIdx];
            metalIdx = (metalIdx + 1) % 1024;
        }
    }

    float mg=turbine_dsp::db2gain(pv(P::master));float pl=0,pr=0;
    for(int i=0;i<n;++i){L[i]*=mg;R[i]*=mg;pl=jmax(pl,std::abs(L[i]));pr=jmax(pr,std::abs(R[i]));}
    meterL.store(pl,std::memory_order_relaxed);meterR.store(pr,std::memory_order_relaxed);}
void TurbineProcessor::getStateInformation(juce::MemoryBlock& dest){
    auto st=apvts.copyState();
    for(int i=0;i<4;++i){juce::ValueTree c("INST"+juce::String(i));
        c.setProperty("path",layers[i].instPath,nullptr);st.addChild(c,-1,nullptr);}
    juce::ValueTree v("VOXPATH");
    {juce::SpinLock::ScopedTryLockType tl(vox.lock);if(tl.isLocked()&&vox.sample)v.setProperty("path",vox.sample->name,nullptr);}
    st.addChild(v,-1,nullptr);
    if(auto xml=st.createXml())copyXmlToBinary(*xml,dest);}
void TurbineProcessor::setStateInformation(const void* data,int size){
    if(auto xml=getXmlFromBinary(data,size)){
        auto st=juce::ValueTree::fromXml(*xml);
        for(int i=0;i<4;++i){auto c=st.getChildWithName("INST"+juce::String(i));
            if(c.isValid()){auto p=c["path"].toString();
                if(juce::File(p).existsAsFile())loadLayerInstrument(i,juce::File(p));}
            st.removeChild(c,nullptr);}
        st.removeChild(st.getChildWithName("VOXPATH"),nullptr);
        apvts.replaceState(st);}}
juce::AudioProcessorEditor* TurbineProcessor::createEditor(){return new TurbineEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new TurbineProcessor();}
outputLevel.store (buffer.getMagnitude (0, buffer.getNumSamples()));

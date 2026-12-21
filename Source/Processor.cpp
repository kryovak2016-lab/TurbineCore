#include "Processor.h"
#include "Editor.h"

static float clampF(float x,float lo,float hi){ return x<lo?lo:(x>hi?hi:x); }

TurbineCoreAudioProcessor::TurbineCoreAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", TurbineParams::createParameterLayout()) {}

void TurbineCoreAudioProcessor::prepareToPlay(double sr, int block)
{
    currentSampleRate = sr>0?sr:44100.0;
    airflowEngine.prepare(currentSampleRate);
    juce::dsp::ProcessSpec spec{currentSampleRate,(juce::uint32)block,2};
    mainFilter.prepare(spec);
    mainFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    masterReverb.prepare(spec);
    delayBuffer.setSize(2,(int)(currentSampleRate*2.0));
    delayBuffer.clear();
    delayWritePos=0;
    for (auto& v:voices){ v.active=false; v.env=0; }
}

void TurbineCoreAudioProcessor::setParamValue(const juce::String& id, float plain)
{
    if (auto* p = apvts.getParameter(id))
        p->setValueNotifyingHost(p->convertTo0to1(plain));
}

void TurbineCoreAudioProcessor::handleMidiEvent(const juce::MidiMessage& m)
{
    if (m.isNoteOn()){
        int slot=-1;
        for (int i=0;i<kMaxVoices;++i) if (!voices[i].active){ slot=i; break; }
        if (slot<0) slot=0;
        auto& v=voices[slot];
        v.active=true; v.releasing=false; v.midiNote=m.getNoteNumber();
        v.phase1=v.phase2=v.subPhase=0.0; v.env=0.0f;
    } else if (m.isNoteOff()){
        for (auto& v:voices) if (v.active && v.midiNote==m.getNoteNumber()) v.releasing=true;
    } else if (m.isAllNotesOff()||m.isAllSoundOff()){
        for (auto& v:voices) if (v.active) v.releasing=true;
    }
}

// NEW LUSH FLUTE ENGINE
float TurbineCoreAudioProcessor::renderVoiceSample(WindVoice& v, int inst,
        float pitchCents, float breathLevel, float harmDrive, float subMix)
{
    const double f0 = 440.0 * std::pow(2.0,(v.midiNote-69)/12.0) * std::pow(2.0,(pitchCents)/1200.0);
    const double twoPi = juce::MathConstants<double>::twoPi;
    const double invSr = 1.0/currentSampleRate;
    
    v.phase1 += f0*invSr; if (v.phase1>=1.0) v.phase1-=1.0;
    v.phase2 += f0*2.0*invSr; if (v.phase2>=1.0) v.phase2-=1.0;
    v.phase3 += f0*3.0*invSr; if (v.phase3>=1.0) v.phase3-=1.0; // Added 3rd harmonic phase
    
    // Smooth Envelope (No more choking)
    const float tgt = v.releasing?0.0f:1.0f;
    const float attackRate = 0.003f; // Slower attack for breathy feel
    const float releaseRate = 0.001f;
    const float rate = v.releasing ? releaseRate : attackRate;
    v.env += (tgt-v.env)*rate;
    if (v.releasing && v.env<0.0002f){ v.env=0; v.active=false; }

    // 1. Fundamental (The Body)
    float fundamental = std::sin(twoPi*v.phase1);
    
    // 2. Harmonics (The Character) - Varies by Instrument
    float harmonic2 = std::sin(twoPi*v.phase2); // Octave up
    float harmonic3 = std::sin(twoPi*v.phase3); // Octave + 5th
    
    float bodyMix = 0.7f;
    float harmMix = 0.0f;
    float breathMix = 0.0f;
    
    // Instrument Profiles
    if (inst == 0 || inst == 3 || inst == 6 || inst == 13) { // Bamboo, Wood, Bansuri, Xiao (Warm)
        bodyMix = 0.8f; harmMix = 0.15f; breathMix = 0.4f;
    } else if (inst == 9 || inst == 10 || inst == 5) { // Glass, Bone, Cryo (Bright)
        bodyMix = 0.5f; harmMix = 0.4f; breathMix = 0.1f;
    } else if (inst == 2 || inst == 4) { // Ocarina, Shell (Pure)
        bodyMix = 0.9f; harmMix = 0.05f; breathMix = 0.15f;
    } else if (inst == 7 || inst == 11) { // Duduk, Didge (Reedy)
        bodyMix = 0.6f; harmMix = 0.5f; breathMix = 0.2f;
    } else { // Pan, Kaval, Dizi (Standard Flute)
        bodyMix = 0.7f; harmMix = 0.25f; breathMix = 0.3f;
    }

    // 3. Breath Noise (Shaped, not just static)
    float noise = (noiseRng.nextFloat()*2.0f-1.0f);
    // Simple low-pass on noise to make it sound like air, not static
    v.noiseFilter = (v.noiseFilter * 0.8f) + (noise * 0.2f); 
    
    // Combine
    float s = (fundamental * bodyMix) + (harmonic2 * harmMix * 0.5f) + (harmonic3 * harmMix * 0.25f);
    s += (v.noiseFilter * breathMix * breathLevel);
    
    // Subharmonic for depth
    s += (std::sin(twoPi*v.subPhase) * subMix * 0.2f);

    return s * v.env * 0.5f; // Safe gain
}

void TurbineCoreAudioProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n=buf.getNumSamples();
    keyboardState.processNextMidiBuffer(midi,0,n,true);
    for (const auto md : midi) handleMidiEvent(md.getMessage());
    
    // Drone logic
    bool any=false; for (auto& v:voices) if (v.active){ any=true; break; }
    if (!any){ auto& v=voices[0]; v.active=true; v.releasing=false; v.midiNote=60;
        v.phase1=v.phase2=v.phase3=v.subPhase=0.0; v.env=0.0f; v.noiseFilter=0.0f; }

    auto pv=[&](const char* id){ return apvts.getRawParameterValue(id)->load(); };
    const int inst=(int)pv("instrument"), fm=(int)pv("fanMode");
    const float press=pv("airflowPressure"), turb=pv("turbulence"), breath=pv("breathNoise");
    const float pInst=pv("pitchInstability"), cutoff=pv("filterCutoff"), res=pv("filterRes");
    const float rpm=pv("fanRpm"); const bool seqOn=pv("seqEnabled")>0.5f; const float bpm=pv("seqBpm");
    const float pDist=pv("pressureDist"), cRes=pv("crystalRes"), subH=pv("subharmonicGen");
    const float cycl=pv("stereoCyclone"), dMix=pv("delayMix"), rMix=pv("reverbMix");
    const float vMix=pv("voxMix"), master=pv("masterGain");

    for (int i=0;i<16;++i)
        airflowEngine.setStep(i,(TurbineDSP::AirflowStep)(int)pv(("step_"+juce::String(i)).toRawUTF8()));

    // Fan modulates the filter cutoff significantly
    mainFilter.setCutoffFrequency(cutoff);
    mainFilter.setResonance(clampF(res,0.0f,4.0f)); // Slightly higher resonance for "lushness"

    float* L=buf.getWritePointer(0);
    float* R=buf.getNumChannels()>1?buf.getWritePointer(1):L;
    const int dSamples=(int)(currentSampleRate*0.375);

    for (int i=0;i<n;++i){
        auto fr=airflowEngine.processSample((TurbineDSP::FanMode)fm,press,turb,breath,pInst,rpm,seqOn,bpm);
        float mono = 0.5f*(L[i]+R[i]);
        for (auto& v:voices) if (v.active)
            mono += renderVoiceSample(v,inst,fr.pitchCentsOffset,fr.breathNoiseLevel,fr.harmonicIntensity,subH);
        
        // Apply Fan Amplitude Modulation
        mono *= fr.amplitudeGain;
        
        // Soft saturation (not crushing)
        mono = std::tanh(mono * 0.5f); 

        // Apply Filter (The Fan sweeps this)
        mono  = mainFilter.processSample(0,mono);

        // Delay
        float dl = delayBuffer.getSample(0,(delayWritePos-dSamples+delayBuffer.getNumSamples())%delayBuffer.getNumSamples());
        float out = mono + dMix*dl;
        delayBuffer.setSample(0,delayWritePos,out);
        delayWritePos=(delayWritePos+1)%delayBuffer.getNumSamples();
        
        // Stereo Width
        const float w = 1.0f+cycl*0.25f;
        L[i]=out*w; R[i]=out*(2.0f-w);
    }

    // Reverb
    juce::dsp::AudioBlock<float> blk(buf);
    juce::dsp::ProcessContextReplacing<float> ctx(blk);
    auto params=masterReverb.getParameters();
    params.roomSize=0.85f; // Larger room for lushness
    params.dryLevel=1.0f; 
    params.wetLevel=rMix*0.7f; // More reverb
    masterReverb.setParameters(params);
    masterReverb.process(ctx);

    // Master Output
    float pl=0,pr=0;
    for (int i=0;i<n;++i){
        L[i]=std::tanh(L[i]*master*0.6f); 
        R[i]=std::tanh(R[i]*master*0.6f);
        pl=std::max(pl,std::abs(L[i])); pr=std::max(pr,std::abs(R[i]));
    }
    peakLevelL.store(pl); peakLevelR.store(pr);
    if (scopeDecimate++>=4){ scopeDecimate=0;
        for (int i=0;i<64;++i) if (i<n) scopeBuffer[i].store(L[i]); }
}

void TurbineCoreAudioProcessor::loadFactoryPreset(int idx)
{
    const auto& ps=TurbineParams::getFactoryPresets();
    if (idx<0||idx>=(int)ps.size()) return;
    const auto& p=ps[idx];
    setParamValue("instrument",(float)p.instrument);
    setParamValue("fanMode",(float)p.fanMode);
    setParamValue("personality",(float)p.personality);
    setParamValue("routingMode",(float)p.routingMode);
    setParamValue("airflowPressure",p.airflowPressure);
    setParamValue("turbulence",p.turbulence);
    setParamValue("breathNoise",p.breathNoise);
    setParamValue("pitchInstability",p.pitchInstability);
    setParamValue("filterCutoff",p.filterCutoff);
    setParamValue("filterRes",p.filterRes);
    setParamValue("fanRpm",p.fanRpm);
    setParamValue("seqEnabled",p.seqEnabled?1.f:0.f);
    setParamValue("seqBpm",p.seqBpm);
    setParamValue("pressureDist",p.pressureDist);
    setParamValue("crystalRes",p.crystalRes);
    setParamValue("subharmonicGen",p.subharmonicGen);
    setParamValue("stereoCyclone",p.stereoCyclone);
    setParamValue("delayMix",p.delayMix);
    setParamValue("reverbMix",p.reverbMix);
    setParamValue("voxEnabled",p.voxEnabled?1.f:0.f);
    setParamValue("voxMix",p.voxMix);
    setParamValue("masterGain",0.8f);
    currentPresetIndex.store(idx);
}

void TurbineCoreAudioProcessor::applyPersonality(int){}

void TurbineCoreAudioProcessor::getStateInformation(juce::MemoryBlock& d)
{ if (auto x=apvts.copyState().createXml()) copyXmlToBinary(*x,d); }
void TurbineCoreAudioProcessor::setStateInformation(const void* d,int s)
{ if (auto x=getXmlFromBinary(d,s)) if (x->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*x)); }

juce::AudioProcessorEditor* TurbineCoreAudioProcessor::createEditor(){ return new TurbineCoreEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new TurbineCoreAudioProcessor(); }

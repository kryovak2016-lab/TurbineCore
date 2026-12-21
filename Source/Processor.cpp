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
        if (slot<0){ slot=0; }
        auto& v=voices[slot];
        v.active=true; v.releasing=false; v.midiNote=m.getNoteNumber();
        v.phase1=v.phase2=v.subPhase=0.0; v.env=0.0f;
    } else if (m.isNoteOff()){
        for (auto& v:voices) if (v.active && v.midiNote==m.getNoteNumber()) v.releasing=true;
    } else if (m.isAllNotesOff()||m.isAllSoundOff()){
        for (auto& v:voices) if (v.active) v.releasing=true;
    }
}

float TurbineCoreAudioProcessor::renderVoiceSample(WindVoice& v, int inst,
        float pitchCents, float breathLevel, float harmDrive, float subMix)
{
    const double f0 = 440.0 * std::pow(2.0,(v.midiNote-69)/12.0)
                    * std::pow(2.0,(pitchCents)/1200.0);
    const double twoPi = juce::MathConstants<double>::twoPi;
    const double invSr = 1.0/currentSampleRate;

    v.phase1 += f0*invSr;     if (v.phase1>=1.0) v.phase1-=1.0;
    v.phase2 += f0*2.0*invSr; if (v.phase2>=1.0) v.phase2-=1.0;
    v.subPhase += f0*0.5*invSr; if (v.subPhase>=1.0) v.subPhase-=1.0;

    // env
    const float tgt = v.releasing?0.0f:1.0f;
    const float rate = v.releasing?0.0006f:0.0018f;
    v.env += (tgt-v.env)*rate;
    if (v.releasing && v.env<0.0002f){ v.env=0; v.active=false; }

    // per-instrument colour
    const float bright = 0.25f + (inst%5)*0.12f;          // 0.25..0.73
    const float reed   = (inst==7||inst==12||inst==8)?0.4f:0.0f; // duduk/dizi/kaval buzz
    const float airy   = (inst==4||inst==10||inst==1)?0.6f:0.3f; // shell/bone/pan breathy
    const float inhar  = (inst==9||inst==10)?0.004f:0.0f;  // glass/bone shimmer

    float s = std::sin(twoPi*v.phase1);
    s += (0.45f*bright*harmDrive)*std::sin(twoPi*v.phase2*(1.0+inhar));
    s += (0.25f*bright*harmDrive)*std::sin(twoPi*v.phase1*3.0);
    s += (0.12f*bright*harmDrive)*std::sin(twoPi*v.phase1*4.0);
    s += reed*0.3f*std::sin(twoPi*v.phase2*2.5);
    s += (noiseRng.nextFloat()*2.0f-1.0f)*breathLevel*airy*0.35f;
    s += subMix*0.5f*std::sin(twoPi*v.subPhase);
    return s*v.env*0.22f;
}

void TurbineCoreAudioProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    // no clear: incoming audio passes through, MIDI adds synth on top
        keyboardState.processNextMidiBuffer(midi,0,n,true);
    for (const auto md : midi) handleMidiEvent(md.getMessage());
    bool any=false; for (auto& v:voices) if (v.active){ any=true; break; }
    if (!any){ auto& v=voices[0]; v.active=true; v.releasing=false; v.midiNote=60; v.phase1=v.phase2=v.subPhase=0.0; v.env=0.0f; }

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

    mainFilter.setCutoffFrequency(cutoff);
    mainFilter.setResonance(clampF(res,0.0f,12.0f));

    float* L=buf.getWritePointer(0);
    float* R=buf.getNumChannels()>1?buf.getWritePointer(1):L;
    const int dSamples=(int)(currentSampleRate*0.375);

    for (int i=0;i<n;++i){
        auto fr=airflowEngine.processSample((TurbineDSP::FanMode)fm,press,turb,breath,pInst,rpm,seqOn,bpm);
        float mono = 0.5f*(L[i]+R[i]);  // carry incoming audio (effect mode)
        for (auto& v:voices) if (v.active)
            mono += renderVoiceSample(v,inst,fr.pitchCentsOffset,fr.breathNoiseLevel,fr.harmonicIntensity,subH);
        mono *= fr.amplitudeGain;
        mono += cRes*0.15f*std::sin(juce::MathConstants<float>::twoPi*mono*0.5f); // crystal shimmer
        mono  = mainFilter.processSample(0,mono);
        // drive
        float drive=1.0f+pDist*fr.driveAmount*4.0f;
        mono = std::tanh(mono*drive);
        // delay
        float dl = delayBuffer.getSample(0,(delayWritePos-dSamples+delayBuffer.getNumSamples())%delayBuffer.getNumSamples());
        float out = mono + dMix*dl;
        delayBuffer.setSample(0,delayWritePos,out);
        delayWritePos=(delayWritePos+1)%delayBuffer.getNumSamples();
        // stereo cyclone width
        const float w = 1.0f+cycl*0.25f;
        L[i]=out*w; R[i]=out*(2.0f-w);
    }

    // reverb (block)
    juce::dsp::AudioBlock<float> blk(buf);
    juce::dsp::ProcessContextReplacing<float> ctx(blk);
    auto params=masterReverb.getParameters();
    params.roomSize=0.7f; params.dryLevel=1.0f; params.wetLevel=rMix*0.6f;
    masterReverb.setParameters(params);
    masterReverb.process(ctx);

    float pl=0,pr=0;
    for (int i=0;i<n;++i){
        L[i]=std::tanh(L[i]*master*1.1f);
        R[i]=std::tanh(R[i]*master*1.1f);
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

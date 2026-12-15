#pragma once
#include <JuceHeader.h>
namespace P {
inline constexpr const char* master="master";
inline constexpr const char* skin="skin";
inline constexpr const char* fanSpeed="fanSpeed";
inline constexpr const char* fanSync="fanSync";
inline constexpr const char* fanDiv="fanDiv";
inline constexpr const char* fanMode="fanMode";
inline constexpr const char* fanDepth="fanDepth";
inline constexpr const char* fanMix="fanMix";
inline constexpr const char* fanPressure="fanPressure";
inline constexpr const char* fanIntensity="fanIntensity";
inline constexpr const char* fanTurb="fanTurb";
inline constexpr const char* fanPulse="fanPulse";
inline constexpr const char* fanSwing="fanSwing";
inline constexpr const char* fanToFilter="fanToFilter";
inline constexpr const char* rotSpeed="rotSpeed";
inline constexpr const char* breath="breath";
inline constexpr const char* breathCC="breathCC";
inline constexpr const char* breathAmp="breathAmp";
inline constexpr const char* breathFilt="breathFilt";
inline constexpr const char* drvAmt="drvAmt";
inline constexpr const char* plCut="plCut";
inline constexpr const char* plRes="plRes";
inline constexpr const char* dlyTime="dlyTime";
inline constexpr const char* dlySync="dlySync";
inline constexpr const char* dlyDiv="dlyDiv";
inline constexpr const char* dlyFb="dlyFb";
inline constexpr const char* dlyPing="dlyPing";
inline constexpr const char* dlyMix="dlyMix";
inline constexpr const char* gateOn="gateOn";
inline constexpr const char* gateDiv="gateDiv";
inline constexpr const char* gateDepth="gateDepth";
inline constexpr const char* gateSwing="gateSwing";
inline constexpr const char* revSize="revSize";
inline constexpr const char* revDamp="revDamp";
inline constexpr const char* revMix="revMix";
inline constexpr const char* voxGain="voxGain";
inline constexpr const char* voxPitch="voxPitch";
inline constexpr const char* voxSpeed="voxSpeed";
inline constexpr const char* voxLoop="voxLoop";
inline constexpr const char* voxStart="voxStart";
inline constexpr const char* voxEnd="voxEnd";
inline constexpr const char* voxAtk="voxAtk";
inline constexpr const char* voxDec="voxDec";
inline constexpr const char* voxSus="voxSus";
inline constexpr const char* voxRel="voxRel";
inline constexpr const char* voxMode="voxMode";
inline constexpr const char* voxPlay="voxPlay";
inline constexpr const char* carWave="carWave";
inline constexpr const char* vocFormant="vocFormant";
inline constexpr const char* vocMix="vocMix";
inline constexpr const char* vocRel="vocRel";
inline constexpr const char* voxKey="voxKey";
inline constexpr const char* voxScale="voxScale";
inline constexpr const char* retuneSpeed="retuneSpeed";
inline constexpr const char* retuneAmt="retuneAmt";
inline constexpr const char* humanize="humanize";
inline constexpr const char* formComp="formComp";
inline constexpr const char* rangeLo="rangeLo";
inline constexpr const char* rangeHi="rangeHi";
inline constexpr const char* voxFanAmt="voxFanAmt";
inline constexpr const char* voxFanBands="voxFanBands";

// AIRFLOW ENGINE PARAMS
inline constexpr const char* seq1="seq1"; inline constexpr const char* seq2="seq2";
inline constexpr const char* seq3="seq3"; inline constexpr const char* seq4="seq4";
inline constexpr const char* seq5="seq5"; inline constexpr const char* seq6="seq6";
inline constexpr const char* seq7="seq7"; inline constexpr const char* seq8="seq8";
inline constexpr const char* seqRate="seqRate";
inline constexpr const char* airPressure="airPressure";
inline constexpr const char* airReverse="airReverse";
inline constexpr const char* modPitch="modPitch";
inline constexpr const char* modFilter="modFilter";

// NEW POST-FX PARAMS
inline constexpr const char* fxBloom="fxBloom";
inline constexpr const char* fxDoppler="fxDoppler";
inline constexpr const char* fxNoise="fxNoise";
inline constexpr const char* fxMetal="fxMetal";

inline juce::String L(int i,const char* s){ return "L"+juce::String(i)+"_"+s; }
inline juce::String band(int i){ return "band"+juce::String(i); }
inline const juce::StringArray divNames{"1/32","1/16","1/8","1/8T","1/4","1/4T","1/2","1/1","2/1"};
inline const float divBeats[]{0.125f,0.25f,0.5f,1.f/3.f,1.f,2.f/3.f,2.f,4.f,8.f};
inline const juce::StringArray fanModes{"Smooth","Pulse","Burst","Flutter","Tremble","Stutter","Turbulence","Misfire","Afterburner","Pressure","Dual Rotor","Breath","Runaway"};
inline const juce::StringArray lfoWaves{"Sine","Triangle","Saw","Square","S+H"};
inline const juce::StringArray lfoTargets{"Amp","Filter","Pitch","Pan"};
inline const juce::StringArray skins{"NIGHT OPS","THERMAL HUNTER","WHITE LAB"};
inline const juce::StringArray keys{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
inline const juce::StringArray scales{"Major","Minor","Chromatic"};
inline const juce::StringArray srcNames{"SFZ Samples","Model: Bamboo","Model: Shakuhachi","Model: Pan","Model: Ocarina","Model: Shell"};
using APVTS=juce::AudioProcessorValueTreeState;
inline APVTS::ParameterLayout layout(){
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto F=[&](const char* id,const juce::String& n,float lo,float hi,float def,float sk=1.f,const juce::String& suf={}){
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},n,
            juce::NormalisableRange<float>(lo,hi,0.f,sk),def,juce::AudioParameterFloatAttributes().withLabel(suf)));};
    auto B=[&](const char* id,const juce::String& n,bool def){
        p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id,1},n,def));};
    auto C=[&](const char* id,const juce::String& n,juce::StringArray ch,int def){
        p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{id,1},n,ch,def));};
    auto I=[&](const char* id,const juce::String& n,int lo,int hi,int def){
        p.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{id,1},n,lo,hi,def));};
    F(master,"Master",-36,6,0,1,"dB"); C(skin,"Skin",skins,0);
    F(fanSpeed,"Fan Speed",0.05f,20,2,0.3f,"Hz"); B(fanSync,"Fan Sync",true); C(fanDiv,"Rhythmic Rate",divNames,4);
    C(fanMode,"Airflow Mode",fanModes,3); F(fanDepth,"Depth",0,1,0.6f); F(fanMix,"Fan Mix",0,1,1);
    F(fanPressure,"Air Pressure",0,1,0.5f); F(fanIntensity,"Airflow Intensity",0,1,0.7f);
    F(fanTurb,"Turbulence",0,1,0.2f); F(fanPulse,"Airflow Pulse",0.05f,0.95f,0.5f);
    F(fanSwing,"Fan Swing",0,0.75f,0); F(fanToFilter,"Fan > Filter",0,1,0.3f); F(rotSpeed,"Rotation Speed",0,4,1);
    F(breath,"Breath Pressure",0,1,0.6f); C(breathCC,"Breath MIDI",{"Off","CC2 Breath","CC11 Expr","CC74"},1);
    F(breathAmp,"Breath > Amp",0,1,0.7f); F(breathFilt,"Breath > Filter",0,1,0.5f);
    for(int i=0;i<4;++i){
        auto s=[&](const char* k){return L(i,k);};
        auto fs=[&](const char* k,const juce::String& n,float lo,float hi,float def,float sk=1.f,const juce::String& suf={}){
            p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{s(k).toRawUTF8(),1},n,
                juce::NormalisableRange<float>(lo,hi,0.f,sk),def,juce::AudioParameterFloatAttributes().withLabel(suf)));};
        auto cs=[&](const char* k,const juce::String& n,juce::StringArray ch,int def){
            p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{s(k).toRawUTF8(),1},n,ch,def));};
        auto bs=[&](const char* k,const juce::String& n,bool def){
            p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{s(k).toRawUTF8(),1},n,def));};
        juce::String tag="Layer "+juce::String::charToString('A'+i)+" ";
        bs("on",tag+"On",i==0);
        cs("src",tag+"Source",srcNames,i==0?1:0);
        fs("vol",tag+"Volume",-36,6,0,1,"dB"); fs("pan",tag+"Pan",-1,1,0); fs("pitch",tag+"Pitch",-24,24,0,1,"st");
        fs("atk",tag+"Attack",0.001f,4,0.05f,0.3f,"s"); fs("dec",tag+"Decay",0.001f,4,0.3f,0.3f,"s");
        fs("sus",tag+"Sustain",0,1,0.8f); fs("rel",tag+"Release",0.005f,6,0.4f,0.3f,"s");
        fs("cut",tag+"Filter Cutoff",40,18000,9000,0.25f,"Hz"); fs("res",tag+"Resonance",0.5f,8,0.7f);
        cs("ftype",tag+"Filter Type",{"LowPass","BandPass","HighPass"},0);
        fs("eqLo",tag+"EQ Low 200",-15,15,0,1,"dB"); fs("eqMid",tag+"EQ Mid 1.2k",-15,15,0,1,"dB"); fs("eqHi",tag+"EQ Hi 5k",-15,15,0,1,"dB");
        fs("lfoRate",tag+"LFO Rate",0.02f,20,1,0.3f,"Hz"); bs("lfoSync",tag+"LFO Sync",false); cs("lfoDiv",tag+"LFO Div",divNames,4);
        cs("lfoWave",tag+"LFO Wave",lfoWaves,0); fs("lfoDepth",tag+"LFO Depth",0,1,0); cs("lfoTarget",tag+"LFO Target",lfoTargets,0);
        fs("fanAmt",tag+"Fan Amount",0,1,0.5f); fs("breathAmt",tag+"Breath Sens",0,1,0.7f);
        fs("sendDly",tag+"Send Delay",0,1,0); fs("sendRev",tag+"Send Reverb",0,1,0.15f);
    }
    F(drvAmt,"Plasma Drive",0,1,0.1f); F(plCut,"Plasma Bandpass",80,8000,1400,0.3f,"Hz"); F(plRes,"Plasma Res",0.5f,6,1);
    F(dlyTime,"Delay Time",0.01f,1.5f,0.35f,0.4f,"s"); B(dlySync,"Delay Sync",true); C(dlyDiv,"Delay Div",divNames,4);
    F(dlyFb,"Feedback",0,0.95f,0.35f); B(dlyPing,"Ping Pong",true); F(dlyMix,"Delay Mix",0,1,0.2f);
    B(gateOn,"Gate On",false); C(gateDiv,"Gate Rate",divNames,3); F(gateDepth,"Gate Depth",0,1,0.8f); F(gateSwing,"Swing",0,0.75f,0);
    F(revSize,"Reverb Size",0,1,0.5f); F(revDamp,"Reverb Damp",0,1,0.4f); F(revMix,"Reverb Mix",0,1,0.2f);
    F(voxGain,"Vox Volume",-36,6,0,1,"dB"); F(voxPitch,"Vox Pitch",-24,24,0,1,"st"); F(voxSpeed,"Vox Speed",0.25f,2,1,0.5f);
    B(voxLoop,"Loop",true); F(voxStart,"Start",0,1,0); F(voxEnd,"End",0,1,1);
    F(voxAtk,"Vox Attack",0.001f,2,0.01f,0.3f,"s"); F(voxDec,"Vox Decay",0.001f,2,0.2f,0.3f,"s");
    F(voxSus,"Vox Sustain",0,1,1); F(voxRel,"Vox Release",0.005f,4,0.25f,0.3f,"s");
    C(voxMode,"Pill Mode",{"Blue Pill","Red Pill","Hybrid"},0); B(voxPlay,"Play",false);
    C(carWave,"Carrier",{"Saw","Pulse","Noise"},0); F(vocFormant,"Formant Shift",-3,3,0);
    F(vocMix,"Vocoder Mix",0,1,1); F(vocRel,"Voc Response",0.01f,0.3f,0.05f,0.4f,"s");
    for(int i=0;i<12;++i)
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{band(i).toRawUTF8(),1},
            "Voc Band "+juce::String(i+1),juce::NormalisableRange<float>(-24,6,0.f,1.f),0.f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));
    C(voxKey,"Key",keys,0); C(voxScale,"Scale",scales,2);
    F(retuneSpeed,"Retune Speed",0,1,0.7f); F(retuneAmt,"Correction",0,1,1);
    F(humanize,"Humanise",0,1,0.2f); F(formComp,"Formant Comp",0,1,0.5f);
    I(rangeLo,"Pitch Range Lo",36,96,45); I(rangeHi,"Pitch Range Hi",36,96,84);
    F(voxFanAmt,"Vox Fan Amt",0,1,0.4f); F(voxFanBands,"Fan > Bands",0,1,0.3f);

    // AIRFLOW ENGINE PARAMS
    B(seq1,"Seq 1",true); B(seq2,"Seq 2",false); B(seq3,"Seq 3",true); B(seq4,"Seq 4",false);
    B(seq5,"Seq 5",true); B(seq6,"Seq 6",true); B(seq7,"Seq 7",false); B(seq8,"Seq 8",true);
    F(seqRate,"Seq Rate",0.1f,4,1,0.5f,"x");
    F(airPressure,"Air Pressure",0,1,0.8f);
    B(airReverse,"Reverse Air",false);
    F(modPitch,"Fan > Pitch",0,1,0.3f);
    F(modFilter,"Fan > Filter",0,1,0.5f);

    // POST-FX PARAMS
    F(fxBloom,"Sub-Bass Bloom",0,1,0);
    F(fxDoppler,"Micro-Doppler",0,1,0);
    F(fxNoise,"Air-to-Noise",0,1,0);
    F(fxMetal,"Metallic Res",0,1,0);

    return {p.begin(),p.end()};
}
} // namespace P

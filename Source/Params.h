#pragma once
#include <JuceHeader.h>
namespace P {
inline constexpr const char* master="master", skin="skin";
inline constexpr const char* fanSpeed="fanSpeed", fanSync="fanSync", fanDiv="fanDiv",
    fanMode="fanMode", fanDepth="fanDepth", fanMix="fanMix", fanPressure="fanPressure",
    fanIntensity="fanIntensity", fanTurb="fanTurb", fanPulse="fanPulse", fanSwing="fanSwing",
    fanToFilter="fanToFilter", rotSpeed="rotSpeed";
inline constexpr const char* breath="breath", breathCC="breathCC", breathAmp="breathAmp", breathFilt="breathFilt";
inline constexpr const char* drvAmt="drvAmt", plCut="plCut", plRes="plRes",
    dlyTime="dlyTime", dlySync="dlySync", dlyDiv="dlyDiv", dlyFb="dlyFb", dlyPing="dlyPing", dlyMix="dlyMix",
    gateOn="gateOn", gateDiv="gateDiv", gateDepth="gateDepth", gateSwing="gateSwing",
    revSize="revSize", revDamp="revDamp", revMix="revMix";
inline constexpr const char* voxGain="voxGain", voxPitch="voxPitch", voxSpeed="voxSpeed",
    voxLoop="voxLoop", voxStart="voxStart", voxEnd="voxEnd",
    voxAtk="voxAtk", voxDec="voxDec", voxSus="voxSus", voxRel="voxRel",
    voxMode="voxMode", voxPlay="voxPlay", carWave="carWave", vocFormant="vocFormant",
    vocMix="vocMix", vocRel="vocRel", voxKey="voxKey", voxScale="voxScale",
    retuneSpeed="retuneSpeed", retuneAmt="retuneAmt", humanize="humanize", formComp="formComp",
    rangeLo="rangeLo", rangeHi="rangeHi", voxFanAmt="voxFanAmt", voxFanBands="voxFanBands";
inline juce::String L(int i,const char* s){ return "L"+juce::String(i)+"_"+s; }
inline juce::String band(int i){ return "band"+juce::String(i); }
inline const juce::StringArray divNames{"1/32","1/16","1/8","1/8T","1/4","1/4T","1/2","1/1","2/1"};
inline const float divBeats[]{0.125f,0.25f,0.5f,1.f/3.f,1.f,2.f/3.f,2.f,4.f,8.f};
inline const juce::StringArray fanModes{"Smooth","Pulse","Burst","Flutter","Tremble","Stutter","Turbulence"};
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

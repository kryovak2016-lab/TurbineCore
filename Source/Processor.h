#pragma once
#include <JuceHeader.h>
#include "Params.h"
#include "Sampler.h"
#include "Vox.h"
class TurbineProcessor : public juce::AudioProcessor{
public:
    TurbineProcessor();
    ~TurbineProcessor() override = default;
    void prepareToPlay(double sr,int block) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "TURBINE"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
    void loadLayerInstrument(int layer,const juce::File& sfz);
    void loadVocalSample(const juce::File& f);
    P::APVTS apvts;
    turbine_dsp::FanEngine fan;
    Layer layers[4];
    VoxEngine vox;
    juce::AudioFormatManager formats;
    std::atomic<float> meterL{0},meterR{0},fanVis{0},fanModVis{0},breathVis{0.6f};
    float currentBpm=120;
private:
    turbine_dsp::StereoDelay delay;
    turbine_dsp::RhythmGate gate;
    juce::Reverb reverb;
    turbine_dsp::SVF plasmaL,plasmaR;
    std::vector<float> layerBuf,voxBuf,sendD,sendR;
    float breathCC=0;double sr=44100;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineProcessor)
};

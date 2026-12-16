#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <array>
#include "Airflow.h"

class TurbineProcessor : public juce::AudioProcessor
{
public:
    TurbineProcessor();
    ~TurbineProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "TurbineCore"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& dest) override;
    void setStateInformation (const void* data, int size) override;

    std::atomic<float> outputLevel { 0.0f };
    turbine::AirflowEngine airflow;
    juce::AudioProcessorValueTreeState apvts;

private:
    struct Voice
    {
        int note = -1;
        float phase = 0.0f, phase2 = 0.0f, lp = 0.0f, bp = 0.0f, env = 0.0f, target = 0.0f, breath = 0.0f;
    };
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    std::array<Voice, 16> voices;
    juce::AudioBuffer<float> delayBuf;
    int delayPos = 0;
    double sr = 44100.0;
    juce::Random rnd;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TurbineProcessor)
};

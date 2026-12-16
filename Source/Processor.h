#pragma once

#include <JuceHeader.h>
#include "Airflow.h"
#include "Params.h"

class TurbineCoreAudioProcessor final : public juce::AudioProcessor
{
public:
    TurbineCoreAudioProcessor();
    ~TurbineCoreAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "TURBINE BY DR.KRYOVAK"; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    TurbineDSP::AirflowEngine& getAirflowEngine() noexcept { return airflowEngine; }

private:
    struct WindVoice
    {
        bool active = false;
        int midiNote = 60;
        double phase1 = 0.0;
        double phase2 = 0.0;
        double subPhase = 0.0;
        float env = 0.0f;
        bool releasing = false;
    };

    static constexpr int kMaxVoices = 8;
    std::array<WindVoice, kMaxVoices> voices {};

    TurbineDSP::AirflowEngine airflowEngine;
    juce::dsp::StateVariableTPTFilter<float> mainFilter;
    juce::dsp::Reverb masterReverb;
    juce::Random noiseRng;

    double currentSampleRate = 44100.0;
    double cyclonePhase = 0.0;

    // Stereo ping-pong delay line
    juce::AudioBuffer<float> delayBuffer;
    int delayWritePos = 0;

    void handleMidiEvent(const juce::MidiMessage& msg);
    float renderVoiceSample(WindVoice& v, int instrumentIdx, float pitchCents, float breathLevel, float harmonicDrive);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineCoreAudioProcessor)
};


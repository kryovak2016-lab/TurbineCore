#pragma once

#include <JuceHeader.h>
#include "Airflow.h"
#include "Params.h"
#include <array>
#include <atomic>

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

    int getNumPrograms() override { return static_cast<int>(TurbineParams::getFactoryPresets().size()); }
    int getCurrentProgram() override { return currentPresetIndex.load(std::memory_order_relaxed); }
    void setCurrentProgram(int index) override { loadFactoryPreset(index); }
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void loadFactoryPreset(int presetIndex);
    void applyPersonality(int mode);
    int getCurrentPresetIndex() const noexcept { return currentPresetIndex.load(std::memory_order_relaxed); }

    void copyScopeSamples(std::array<float, 64>& dest) const noexcept;
    float getPeakL() const noexcept { return peakLevelL.load(std::memory_order_relaxed); }
    float getPeakR() const noexcept { return peakLevelR.load(std::memory_order_relaxed); }

    juce::MidiKeyboardState& getKeyboardState() noexcept { return keyboardState; }
    TurbineDSP::AirflowEngine& getAirflowEngine() noexcept { return airflowEngine; }

    juce::AudioProcessorValueTreeState apvts; juce::MidiBuffer uiMidi;
    juce::CriticalSection uiMidiLock;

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
    juce::MidiKeyboardState keyboardState;
    juce::dsp::StateVariableTPTFilter<float> mainFilter;
    juce::dsp::Reverb masterReverb;
    juce::Random noiseRng;

    double currentSampleRate = 44100.0;
    double cyclonePhase = 0.0;

    juce::AudioBuffer<float> delayBuffer;
    int delayWritePos = 0;

    std::array<float, 2048> combBuffer {};
    int combWritePos = 0;

    std::atomic<int> currentPresetIndex { 0 };
    std::array<std::atomic<float>, 64> scopeBuffer {};
    int scopeWriteIdx = 0;
    int scopeDecimate = 0;
    std::atomic<float> peakLevelL { 0.0f };
    std::atomic<float> peakLevelR { 0.0f };

    void setParamValue(const juce::String& paramId, float plainValue);
    void handleMidiEvent(const juce::MidiMessage& msg);
    float renderVoiceSample(WindVoice& v, int instrumentIdx, float pitchCents,
                            float breathLevel, float harmonicDrive, float subMix);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineCoreAudioProcessor)
};

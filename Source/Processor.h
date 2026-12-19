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

    void prepareToPlay(double sr, int block) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override
    { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "TURBINE BY DR.KRYOVAK"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return (int)TurbineParams::getFactoryPresets().size(); }
    int getCurrentProgram() override { return currentPresetIndex.load(); }
    void setCurrentProgram(int i) override { loadFactoryPreset(i); }
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    void loadFactoryPreset(int idx);
    void applyPersonality(int mode);
    int getCurrentPresetIndex() const noexcept { return currentPresetIndex.load(); }
    void copyScopeSamples(std::array<float,64>& d) const noexcept
    { for (int i=0;i<64;++i) d[i]=scopeBuffer[i].load(); }
    float getPeakL() const noexcept { return peakLevelL.load(); }
    float getPeakR() const noexcept { return peakLevelR.load(); }
    juce::MidiKeyboardState& getKeyboardState() noexcept { return keyboardState; }
    TurbineDSP::AirflowEngine& getAirflowEngine() noexcept { return airflowEngine; }

    juce::AudioProcessorValueTreeState apvts;

private:
    struct WindVoice {
        bool active=false, releasing=false;
        int midiNote=60;
        double phase1=0, phase2=0, subPhase=0;
        float env=0;
    };
    static constexpr int kMaxVoices=8;
    std::array<WindVoice,kMaxVoices> voices{};

    TurbineDSP::AirflowEngine airflowEngine;
    juce::MidiKeyboardState keyboardState;
    juce::dsp::StateVariableTPTFilter<float> mainFilter;
    juce::dsp::Reverb masterReverb;
    juce::Random noiseRng;

    double currentSampleRate=44100.0, cyclonePhase=0.0;
    juce::AudioBuffer<float> delayBuffer;
    int delayWritePos=0;
    std::array<float,2048> combBuffer{};
    int combWritePos=0;
    std::atomic<int> currentPresetIndex{0};
    std::array<std::atomic<float>,64> scopeBuffer{};
    int scopeWriteIdx=0, scopeDecimate=0;
    std::atomic<float> peakLevelL{0.f}, peakLevelR{0.f};

    void setParamValue(const juce::String& id, float plain);
    void handleMidiEvent(const juce::MidiMessage& msg);
    float renderVoiceSample(WindVoice& v, int instrumentIdx, float pitchCents,
                            float breathLevel, float harmonicDrive, float subMix);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineCoreAudioProcessor)
};

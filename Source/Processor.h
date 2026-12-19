#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>
#include <atomic>

class TurbineProcessor : public juce::AudioProcessor {
public:
    TurbineProcessor();
    ~TurbineProcessor() override = default;
    void prepareToPlay(double sr, int block) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override { return true; }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "TURBINES"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> meterL{0.f}, meterR{0.f};
    juce::SpinLock scopeLock;
    std::array<float, 1024> scopeBuf{};
    int scopePos = 0;
    juce::MidiBuffer uiMidi;
    juce::CriticalSection uiMidiLock;

    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    static const juce::StringArray srcNames, fanModes;

private:
    struct Voice { int note = -1; float phase = 0.f, env = 0.f, f1 = 0.f, f2 = 0.f, nz = 0.f; bool on = false; };
    std::array<Voice, 8> voices;
    double sr = 44100.0;
    float lfoPhase = 0.f, gateSmooth = 1.f, stepClock = 0.f;
    int stepIdx = 0;
    juce::Random rnd;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurbineProcessor)
};

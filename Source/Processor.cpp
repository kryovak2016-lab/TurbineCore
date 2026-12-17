#include "Processor.h"
#include "Editor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto addFloat = [&](const juce::String& id, const juce::String& name, float min, float max, float def) {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ id, 1 }, name, min, max, def));
    };

    auto addInt = [&](const juce::String& id, const juce::String& name, int min, int max, int def) {
        params.push_back(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID{ id, 1 }, name, min, max, def));
    };

    auto addBool = [&](const juce::String& id, const juce::String& name, bool def) {
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ id, 1 }, name, def));
    };

    auto addChoice = [&](const juce::String& id, const juce::String& name, juce::StringArray choices, int def) {
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ id, 1 }, name, choices, def));
    };

    addFloat("airflowPressure", "Airflow Pressure", 0.0f, 1.0f, 0.5f);
    addFloat("turbulence", "Turbulence", 0.0f, 1.0f, 0.1f);
    addFloat("breathNoise", "Breath Noise", 0.0f, 1.0f, 0.3f);
    addFloat("pitchInstability", "Pitch Instability", 0.0f, 1.0f, 0.05f);
    addFloat("filterCutoff", "Filter Cutoff", 200.0f, 12000.0f, 4000.0f);
    addFloat("filterRes", "Filter Resonance", 0.0f, 1.0f, 0.3f);
    addFloat("fanRpm", "Fan RPM", 0.0f, 1.0f, 0.5f);
    addFloat("masterGain", "Master Gain", 0.0f, 1.0f, 0.7f);
    addFloat("pressureDist", "Pressure Distortion", 0.0f, 1.0f, 0.2f);
    addFloat("crystalRes", "Crystal Resonance", 0.0f, 1.0f, 0.4f);
    addFloat("subharmonicGen", "Subharmonic Gen", 0.0f, 1.0f, 0.3f);
    addFloat("stereoCyclone", "Stereo Cyclone", 0.0f, 1.0f, 0.2f);
    addFloat("delayMix", "Delay Mix", 0.0f, 1.0f, 0.3f);
    addFloat("reverbMix", "Reverb Mix", 0.0f, 1.0f, 0.4f);
    addFloat("voxMix", "Vox Mix", 0.0f, 1.0f, 0.5f);
    addFloat("seqBpm", "Sequencer BPM", 60.0f, 200.0f, 120.0f);

    addBool("seqEnabled", "Sequencer Enabled", true);
    addBool("routingMode", "Routing Mode", false);
    addBool("personality", "Personality", false);

    addChoice("instrument", "Instrument",
        { "Bamboo", "Pan", "Clay", "Wooden", "Shell", "Cryo", "Bansuri", "Duduk", "Kaval", "Glass", "Bone", "Didge", "Dizi", "Xiao" }, 0);
    addChoice("fanMode", "Fan Mode",
        { "Continuous", "Intermittent", "Turbo", "Pulse", "Reverse", "Stall" }, 0);

    for (int i = 0; i < 16; ++i)
        addInt("step_" + juce::String(i), "Step " + juce::String(i + 1), 0, 6, 0);

    return { params.begin(), params.end() };
}

TurbineCoreAudioProcessor::TurbineCoreAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
    ),
#endif
    apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

TurbineCoreAudioProcessor::~TurbineCoreAudioProcessor()
{
}

const juce::String TurbineCoreAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool TurbineCoreAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool TurbineCoreAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool TurbineCoreAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double TurbineCoreAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int TurbineCoreAudioProcessor::getNumPrograms()
{
    return 1;
}

int TurbineCoreAudioProcessor::getCurrentProgram()
{
    return 0;
}

void TurbineCoreAudioProcessor::setCurrentProgram(int)
{
}

const juce::String TurbineCoreAudioProcessor::getProgramName(int)
{
    return {};
}

void TurbineCoreAudioProcessor::changeProgramName(int, const juce::String&)
{
}

void TurbineCoreAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    airflow.prepare(sampleRate);
}

void TurbineCoreAudioProcessor::releaseResources()
{
}

bool TurbineCoreAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void TurbineCoreAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    keyboardState.processNextMidiBuffer(midiMessages, 0, buffer.getNumSamples(), true);

    airflow.process(buffer);

    float level = buffer.getMagnitude(0, buffer.getNumSamples());
    outputLevel.store(level);

    peakL = 0.0f;
    peakR = 0.0f;
    if (buffer.getNumChannels() > 0)
        peakL = buffer.getMagnitude(0, 0, buffer.getNumSamples());
    if (buffer.getNumChannels() > 1)
        peakR = buffer.getMagnitude(1, 0, buffer.getNumSamples());

    for (int i = 0; i < 64; ++i)
        scopeBuffer[static_cast<size_t>(i)] = (i < buffer.getNumSamples()) ? buffer.getSample(0, i) : 0.0f;
}

void TurbineCoreAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void TurbineCoreAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

void TurbineCoreAudioProcessor::loadFactoryPreset(int index)
{
    currentPresetIndex = index;
}

void TurbineCoreAudioProcessor::applyPersonality(int mode)
{
    juce::ignoreUnused(mode);
}

void TurbineCoreAudioProcessor::copyScopeSamples(std::array<float, 64>& out)
{
    out = scopeBuffer;
}

juce::AudioProcessorEditor* TurbineCoreAudioProcessor::createEditor()
{
    return new TurbineCoreEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TurbineCoreAudioProcessor();
}

#include "Processor.h"
#include "Editor.h"

TurbineCoreAudioProcessor::TurbineCoreAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true))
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
    return true;
}

bool TurbineCoreAudioProcessor::producesMidi() const
{
    return false;
}

bool TurbineCoreAudioProcessor::isMidiEffect() const
{
    return false;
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

void TurbineCoreAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);
    airflow.prepare(sampleRate);
    currentSampleRate = sampleRate;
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

    airflow.process(buffer);

    float level = buffer.getMagnitude(0, buffer.getNumSamples());
    outputLevel.store(level);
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

juce::AudioProcessorEditor* TurbineCoreAudioProcessor::createEditor()
{
    return new TurbineCoreEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TurbineCoreAudioProcessor();
}

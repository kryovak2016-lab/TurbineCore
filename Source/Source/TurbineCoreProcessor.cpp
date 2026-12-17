#include "TurbineCoreProcessor.h"
#include "UI/TurbineCoreEditor.h"

TurbineCoreProcessor::TurbineCoreProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{}

void TurbineCoreProcessor::prepareToPlay (double, int) {}
void TurbineCoreProcessor::releaseResources() {}

void TurbineCoreProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* TurbineCoreProcessor::createEditor()
{
    return new TurbineCoreEditor (*this);
}

JUCE_CREATEPLUGINDEFINE (TurbineCoreProcessor)

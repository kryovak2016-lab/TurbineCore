#include "Processor.h"
#include "Editor.h"
#include <cmath>

TurbineCoreAudioProcessor::TurbineCoreAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TURBINE_STATE", TurbineParams::createParameterLayout())
{
}

void TurbineCoreAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = (sampleRate > 1000.0) ? sampleRate : 44100.0;

    airflowEngine.prepare(currentSampleRate);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());

    mainFilter.prepare(spec);
    mainFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    mainFilter.reset();

    masterReverb.prepare(spec);
    masterReverb.reset();

    const int delaySamples = static_cast<int>(currentSampleRate * 2.0);
    delayBuffer.setSize(2, delaySamples);
    delayBuffer.clear();
    delayWritePos = 0;

    for (auto& v : voices)
        v = WindVoice{};
}

void TurbineCoreAudioProcessor::releaseResources()
{
    delayBuffer.clear();
}

bool TurbineCoreAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void TurbineCoreAudioProcessor::handleMidiEvent(const juce::MidiMessage& msg)
{
    if (msg.isNoteOn())
    {
        const int note = msg.getNoteNumber();
        // Reuse existing voice for same note or allocate free slot
        WindVoice* target = nullptr;
        for (auto& v : voices)
        {
            if (v.active && v.midiNote == note) { target = &v; break; }
            if (!v.active && target == nullptr) target = &v;
        }
        if (target == nullptr) target = &voices[0];

        target->active = true;
        target->midiNote = note;
        target->phase1 = 0.0;
        target->phase2 = 0.0;
        target->subPhase = 0.0;
        target->env = 0.001f;
        target->releasing = false;
    }
    else if (msg.isNoteOff())
    {
        const int note = msg.getNoteNumber();
        for (auto& v : voices)
        {
            if (v.active && v.midiNote == note)
                v.releasing = true;
        }
    }
    else if (msg.isAllNotesOff() || msg.isAllSoundOff())
    {
        for (auto& v : voices)
            v.releasing = true;
    }
}

float TurbineCoreAudioProcessor::renderVoiceSample(
    WindVoice& v,
    int instrumentIdx,
    float pitchCents,
    float breathLevel,
    float harmonicDrive)
{
    const float attackRate = 1.0f / static_cast<float>(currentSampleRate * 0.045);
    const float releaseRate = 1.0f / static_cast<float>(currentSampleRate * 0.28);

    if (!v.releasing)
        v.env = std::min(1.0f, v.env + attackRate);
    else
    {
        v.env -= releaseRate;
        if (v.env <= 0.0001f)
        {
            v.active = false;
            return 0.0f;
        }
    }

    const double baseFreq = 440.0 * std::pow(2.0, (static_cast<double>(v.midiNote) - 69.0 + (pitchCents / 100.0)) / 12.0);
    const double inc1 = baseFreq / currentSampleRate;

    double ratio2 = 2.0;
    if (instrumentIdx == 1) ratio2 = 3.0;       // Pan Flute
    else if (instrumentIdx == 3) ratio2 = 1.5;  // Wooden Flute
    else if (instrumentIdx == 4) ratio2 = 1.005;// Conch Shell

    v.phase1 += inc1; if (v.phase1 >= 1.0) v.phase1 -= 1.0;
    v.phase2 += inc1 * ratio2; if (v.phase2 >= 1.0) v.phase2 -= 1.0;
    v.subPhase += inc1 * 0.5; if (v.subPhase >= 1.0) v.subPhase -= 1.0;

    const float twoPi = juce::MathConstants<float>::twoPi;
    const float tri1 = 1.0f - 4.0f * std::abs(static_cast<float>(v.phase1) - 0.5f);
    const float sin1 = std::sin(static_cast<float>(v.phase1) * twoPi);
    const float sin2 = std::sin(static_cast<float>(v.phase2) * twoPi);
    const float saw1 = static_cast<float>(v.phase1) * 2.0f - 1.0f;
    const float sub = std::sin(static_cast<float>(v.subPhase) * twoPi);

    float tone = 0.0f;
    switch (instrumentIdx)
    {
        case 0: tone = tri1 * 0.65f + sin2 * 0.28f; break; // Bamboo
        case 1: tone = sin1 * 0.72f + sin2 * 0.24f; break; // Pan Flute
        case 2: tone = sin1 * 0.85f + tri1 * 0.12f; break; // Clay Ocarina
        case 3: tone = tri1 * 0.60f + saw1 * 0.22f; break; // Wooden Flute
        case 4: tone = saw1 * 0.48f + sub * 0.42f;  break; // Conch Shell
        default: tone = saw1 * 0.52f + sin2 * 0.35f + sub * 0.25f; break; // Cryo Pipe
    }

    const float breathWhite = (noiseRng.nextFloat() * 2.0f - 1.0f) * breathLevel * 0.28f;
    const float raw = (tone * (0.7f + 0.4f * harmonicDrive) + breathWhite) * v.env;
    return raw;
}

void TurbineCoreAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numOutCh = getTotalNumOutputChannels();
    for (int ch = 0; ch < numOutCh; ++ch)
        buffer.clear(ch, 0, numSamples);

    // Sync 16-step parameters into AirflowEngine
    for (int s = 0; s < TurbineDSP::AirflowEngine::kNumSteps; ++s)
    {
        const int stepChoice = static_cast<int>(apvts.getRawParameterValue("step_" + juce::String(s))->load());
        airflowEngine.setStep(s, static_cast<TurbineDSP::AirflowStep>(stepChoice));
    }

    const int instrumentIdx = static_cast<int>(apvts.getRawParameterValue("instrument")->load());
    const auto fanMode = static_cast<TurbineDSP::FanMode>(static_cast<int>(apvts.getRawParameterValue("fanMode")->load()));
    const float basePressure = apvts.getRawParameterValue("airflowPressure")->load();
    const float turbulence = apvts.getRawParameterValue("turbulence")->load();
    const float baseBreath = apvts.getRawParameterValue("breathNoise")->load();
    const float pitchInstab = apvts.getRawParameterValue("pitchInstability")->load();
    const float baseCutoff = apvts.getRawParameterValue("filterCutoff")->load();
    const float filterRes = apvts.getRawParameterValue("filterRes")->load();
    const float fanRpm = apvts.getRawParameterValue("fanRpm")->load();
    const bool seqEnabled = apvts.getRawParameterValue("seqEnabled")->load() > 0.5f;
    float seqBpm = apvts.getRawParameterValue("seqBpm")->load();

    if (auto* playHead = getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            if (pos->getBpm().hasValue() && *pos->getBpm() > 20.0)
                seqBpm = static_cast<float>(*pos->getBpm());
        }
    }

    const float userDrive = apvts.getRawParameterValue("pressureDist")->load();
    const float stereoCyclone = apvts.getRawParameterValue("stereoCyclone")->load();
    const float delayMix = apvts.getRawParameterValue("delayMix")->load();
    const float reverbMix = apvts.getRawParameterValue("reverbMix")->load();
    const float masterGain = apvts.getRawParameterValue("masterGain")->load();

    mainFilter.setResonance(filterRes);

    juce::dsp::Reverb::Parameters revParams;
    revParams.roomSize = 0.72f;
    revParams.damping = 0.42f;
    revParams.wetLevel = reverbMix;
    revParams.dryLevel = 1.0f - reverbMix * 0.4f;
    masterReverb.setParameters(revParams);

    auto midiIt = midiMessages.cbegin();
    const int delayLen = delayBuffer.getNumSamples();
    const int delayOffsetSamples = static_cast<int>(currentSampleRate * 0.34);

    float* outL = buffer.getWritePointer(0);
    float* outR = (numOutCh > 1) ? buffer.getWritePointer(1) : outL;

    for (int i = 0; i < numSamples; ++i)
    {
        while (midiIt != midiMessages.cend() && (*midiIt).samplePosition <= i)
        {
            handleMidiEvent((*midiIt).getMessage());
            ++midiIt;
        }

        // 1. Sample-accurate Airflow & Pressure Modulation
        const auto frame = airflowEngine.processSample(
            fanMode,
            basePressure,
            turbulence,
            baseBreath,
            pitchInstab,
            fanRpm,
            seqEnabled,
            static_cast<double>(seqBpm));

        // 2. Sum active polyphonic wind instrument voices
        float voiceSum = 0.0f;
        for (auto& v : voices)
        {
            if (v.active)
                voiceSum += renderVoiceSample(v, instrumentIdx, frame.pitchCentsOffset, frame.breathNoiseLevel, frame.harmonicIntensity);
        }

        // 3. Apply Airflow Volume & Dynamic Filter Cutoff
        voiceSum *= frame.amplitudeGain;
        const float modCutoff = juce::jlimit(120.0f, 16000.0f, baseCutoff * frame.cutoffMultiplier);
        mainFilter.setCutoffFrequency(modCutoff);
        float filtered = mainFilter.processSample(0, voiceSum);

        // 4. Pressure-driven Soft-Clip / Wavefolder Distortion
        const float driveAmt = 1.0f + (userDrive + frame.driveAmount) * 7.5f;
        filtered = std::tanh(filtered * driveAmt) / std::tanh(driveAmt * 0.85f);

        // 5. Stereo Cyclone Panning
        cyclonePhase += (1.2 + stereoCyclone * 4.5) / currentSampleRate;
        if (cyclonePhase >= 1.0) cyclonePhase -= 1.0;
        const float pan = 0.5f + 0.5f * stereoCyclone * std::sin(static_cast<float>(cyclonePhase) * juce::MathConstants<float>::twoPi);
        float sampleL = filtered * std::cos(pan * juce::MathConstants<float>::halfPi);
        float sampleR = filtered * std::sin(pan * juce::MathConstants<float>::halfPi);

        // 6. Ping-Pong Stereo Delay
        const int readPos = (delayWritePos - delayOffsetSamples + delayLen) % delayLen;
        const float dL = delayBuffer.getSample(0, readPos);
        const float dR = delayBuffer.getSample(1, readPos);
        delayBuffer.setSample(0, delayWritePos, sampleL + dR * 0.42f);
        delayBuffer.setSample(1, delayWritePos, sampleR + dL * 0.42f);
        delayWritePos = (delayWritePos + 1) % delayLen;

        outL[i] = (sampleL + dL * delayMix) * masterGain;
        if (numOutCh > 1)
            outR[i] = (sampleR + dR * delayMix) * masterGain;
    }

    if (reverbMix > 0.005f)
    {
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> ctx(block);
        masterReverb.process(ctx);
    }
}

void TurbineCoreAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void TurbineCoreAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* TurbineCoreAudioProcessor::createEditor()
{
    return new TurbineCoreEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TurbineCoreAudioProcessor();
}

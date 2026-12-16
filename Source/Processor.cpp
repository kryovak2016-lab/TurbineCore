#include "Processor.h"
#include "Editor.h"
#include <algorithm>
#include <cmath>

TurbineCoreAudioProcessor::TurbineCoreAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TURBINE_STATE", TurbineParams::createParameterLayout())
{
    for (auto& s : scopeBuffer)
        s.store(0.0f, std::memory_order_relaxed);
}

void TurbineCoreAudioProcessor::setParamValue(const juce::String& paramId, float plainValue)
{
    if (auto* p = apvts.getParameter(paramId))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(plainValue));
        p->endChangeGesture();
    }
}

void TurbineCoreAudioProcessor::loadFactoryPreset(int presetIndex)
{
    const auto& presets = TurbineParams::getFactoryPresets();
    const int safeIdx = juce::jlimit(0, static_cast<int>(presets.size()) - 1, presetIndex);
    currentPresetIndex.store(safeIdx, std::memory_order_relaxed);

    const auto& pr = presets[static_cast<size_t>(safeIdx)];
    setParamValue("instrument", static_cast<float>(pr.instrument));
    setParamValue("fanMode", static_cast<float>(pr.fanMode));
    setParamValue("personality", static_cast<float>(pr.personality));
    setParamValue("routingMode", static_cast<float>(pr.routingMode));
    setParamValue("airflowPressure", pr.airflowPressure);
    setParamValue("turbulence", pr.turbulence);
    setParamValue("breathNoise", pr.breathNoise);
    setParamValue("pitchInstability", pr.pitchInstability);
    setParamValue("filterCutoff", pr.filterCutoff);
    setParamValue("filterRes", pr.filterRes);
    setParamValue("fanRpm", pr.fanRpm);
    setParamValue("seqEnabled", pr.seqEnabled ? 1.0f : 0.0f);
    setParamValue("seqBpm", pr.seqBpm);
    setParamValue("pressureDist", pr.pressureDist);
    setParamValue("crystalRes", pr.crystalRes);
    setParamValue("subharmonicGen", pr.subharmonicGen);
    setParamValue("stereoCyclone", pr.stereoCyclone);
    setParamValue("delayMix", pr.delayMix);
    setParamValue("reverbMix", pr.reverbMix);
    setParamValue("voxEnabled", pr.voxEnabled ? 1.0f : 0.0f);
    setParamValue("voxMix", pr.voxMix);
}

void TurbineCoreAudioProcessor::applyPersonality(int mode)
{
    const int m = juce::jlimit(0, 2, mode);
    setParamValue("personality", static_cast<float>(m));
    if (m == 0)
    {
        setParamValue("fanMode", 0.0f);
        setParamValue("routingMode", 0.0f);
        setParamValue("turbulence", 0.12f);
        setParamValue("pitchInstability", 0.08f);
        setParamValue("filterCutoff", 6200.0f);
        setParamValue("filterRes", 1.5f);
        setParamValue("pressureDist", 0.02f);
        setParamValue("crystalRes", 0.48f);
        setParamValue("reverbMix", 0.54f);
    }
    else if (m == 1)
    {
        setParamValue("fanMode", 3.0f);
        setParamValue("routingMode", 0.0f);
        setParamValue("turbulence", 0.36f);
        setParamValue("pitchInstability", 0.20f);
        setParamValue("filterCutoff", 4100.0f);
        setParamValue("filterRes", 3.8f);
        setParamValue("pressureDist", 0.22f);
        setParamValue("stereoCyclone", 0.52f);
        setParamValue("reverbMix", 0.44f);
    }
    else
    {
        setParamValue("fanMode", 5.0f);
        setParamValue("routingMode", 1.0f);
        setParamValue("turbulence", 0.78f);
        setParamValue("pitchInstability", 0.42f);
        setParamValue("filterCutoff", 2800.0f);
        setParamValue("filterRes", 7.5f);
        setParamValue("pressureDist", 0.75f);
        setParamValue("subharmonicGen", 0.62f);
        setParamValue("reverbMix", 0.38f);
    }
}

const juce::String TurbineCoreAudioProcessor::getProgramName(int index)
{
    const auto& presets = TurbineParams::getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return "Default";
}

void TurbineCoreAudioProcessor::copyScopeSamples(std::array<float, 64>& dest) const noexcept
{
    for (size_t i = 0; i < 64; ++i)
        dest[i] = scopeBuffer[i].load(std::memory_order_relaxed);
}

void TurbineCoreAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = (sampleRate > 1000.0) ? sampleRate : 44100.0;

    airflowEngine.prepare(currentSampleRate);
    keyboardState.reset();

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(std::max(1, samplesPerBlock));
    spec.numChannels = static_cast<juce::uint32>(std::max(1, getTotalNumOutputChannels()));

    mainFilter.prepare(spec);
    mainFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    mainFilter.reset();

    masterReverb.prepare(spec);
    masterReverb.reset();

    const int delaySamples = static_cast<int>(currentSampleRate * 2.0);
    delayBuffer.setSize(2, delaySamples);
    delayBuffer.clear();
    delayWritePos = 0;

    combBuffer.fill(0.0f);
    combWritePos = 0;

    for (auto& v : voices)
        v = WindVoice{};
}

void TurbineCoreAudioProcessor::releaseResources()
{
    delayBuffer.clear();
    keyboardState.reset();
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
    float harmonicDrive,
    float subMix)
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
    switch (instrumentIdx)
    {
        case 1: ratio2 = 3.0; break;
        case 3: ratio2 = 1.5; break;
        case 4: ratio2 = 1.004; break;
        case 5: ratio2 = 1.995; break;
        case 7: ratio2 = 3.0; break;
        case 8: ratio2 = 2.5; break;
        case 9: ratio2 = 4.0; break;
        case 10: ratio2 = 2.98; break;
        case 11: ratio2 = 0.5; break;
        case 12: ratio2 = 2.008; break;
        default: ratio2 = 2.0; break;
    }

    v.phase1 += inc1; if (v.phase1 >= 1.0) v.phase1 -= 1.0;
    v.phase2 += inc1 * ratio2; if (v.phase2 >= 1.0) v.phase2 -= 1.0;
    v.subPhase += inc1 * 0.5; if (v.subPhase >= 1.0) v.subPhase -= 1.0;

    const float twoPi = juce::MathConstants<float>::twoPi;
    const float tri1 = 1.0f - 4.0f * std::fabs(static_cast<float>(v.phase1) - 0.5f);
    const float sin1 = std::sin(static_cast<float>(v.phase1) * twoPi);
    const float sin2 = std::sin(static_cast<float>(v.phase2) * twoPi);
    const float tri2 = 1.0f - 4.0f * std::fabs(static_cast<float>(v.phase2) - 0.5f);
    const float saw1 = static_cast<float>(v.phase1) * 2.0f - 1.0f;
    const float saw2 = static_cast<float>(v.phase2) * 2.0f - 1.0f;
    const float sub = 1.0f - 4.0f * std::fabs(static_cast<float>(v.subPhase) - 0.5f);

    float tone = 0.0f;
    switch (instrumentIdx)
    {
        case 0:  tone = tri1 * 0.72f + sin2 * 0.34f; break;
        case 1:  tone = sin1 * 0.78f + tri2 * 0.25f; break;
        case 2:  tone = sin1 * 0.88f + sin2 * 0.14f; break;
        case 3:  tone = tri1 * 0.68f + saw2 * 0.22f; break;
        case 4:  tone = saw1 * 0.52f + tri2 * 0.45f; break;
        case 5:  tone = saw1 * 0.48f + (sin2 > 0.0f ? 0.26f : -0.26f); break;
        case 6:  tone = sin1 * 0.82f + tri2 * 0.22f; break;
        case 7:  tone = saw1 * 0.54f + tri2 * 0.36f; break;
        case 8:  tone = tri1 * 0.66f + saw2 * 0.28f; break;
        case 9:  tone = sin1 * 0.84f + sin2 * 0.24f; break;
        case 10: tone = tri1 * 0.58f + (sin2 > 0.0f ? 0.22f : -0.22f); break;
        case 11: tone = saw1 * 0.58f + saw2 * 0.44f; break;
        case 12: tone = tri1 * 0.72f + saw2 * 0.32f; break;
        case 13: tone = sin1 * 0.84f + tri2 * 0.20f; break;
        default: tone = tri1 * 0.70f + sin2 * 0.25f; break;
    }

    const float breathWhite = (noiseRng.nextFloat() * 2.0f - 1.0f) * breathLevel * 0.26f;
    const float subContribution = sub * subMix * 0.45f;
    return (tone * (0.72f + 0.38f * harmonicDrive) + subContribution + breathWhite) * v.env;
}

void TurbineCoreAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numOutCh = getTotalNumOutputChannels();
    for (int ch = 0; ch < numOutCh; ++ch)
        buffer.clear(ch, 0, numSamples);

    keyboardState.processNextMidiBuffer(midiMessages, 0, numSamples, true);

    for (int s = 0; s < TurbineDSP::AirflowEngine::kNumSteps; ++s)
    {
        const int stepChoice = static_cast<int>(apvts.getRawParameterValue("step_" + juce::String(s))->load());
        airflowEngine.setStep(s, static_cast<TurbineDSP::AirflowStep>(stepChoice));
    }

    const int instrumentIdx = static_cast<int>(apvts.getRawParameterValue("instrument")->load());
    const auto fanMode = static_cast<TurbineDSP::FanMode>(static_cast<int>(apvts.getRawParameterValue("fanMode")->load()));
    const int routingMode = static_cast<int>(apvts.getRawParameterValue("routingMode")->load());
    const float basePressure = apvts.getRawParameterValue("airflowPressure")->load();
    const float turbulence = apvts.getRawParameterValue("turbulence")->load();
    const float baseBreath = apvts.getRawParameterValue("breathNoise")->load();
    const float pitchInstab = apvts.getRawParameterValue("pitchInstability")->load();
    const float baseCutoff = apvts.getRawParameterValue("filterCutoff")->load();
    const float filterRes = apvts.getRawParameterValue("filterRes")->load();
    const float fanRpm = apvts.getRawParameterValue("fanRpm")->load();
    const bool seqEnabled = apvts.getRawParameterValue("seqEnabled")->load() > 0.5f;
    float seqBpm = apvts.getRawParameterValue("seqBpm")->load();

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (pos->getBpm().hasValue() && *pos->getBpm() > 20.0)
                seqBpm = static_cast<float>(*pos->getBpm());
        }
    }

    const float userDrive = apvts.getRawParameterValue("pressureDist")->load();
    const float crystalRes = apvts.getRawParameterValue("crystalRes")->load();
    const float subMix = apvts.getRawParameterValue("subharmonicGen")->load();
    const float stereoCyclone = apvts.getRawParameterValue("stereoCyclone")->load();
    const float delayMix = apvts.getRawParameterValue("delayMix")->load();
    const float reverbMix = apvts.getRawParameterValue("reverbMix")->load();
    const float voxMix = apvts.getRawParameterValue("voxMix")->load();
    const float masterGain = apvts.getRawParameterValue("masterGain")->load();

    mainFilter.setResonance(filterRes);

    juce::dsp::Reverb::Parameters revParams;
    revParams.roomSize = 0.78f;
    revParams.damping = 0.36f;
    revParams.wetLevel = reverbMix;
    revParams.dryLevel = (routingMode == 1) ? (1.0f - reverbMix * 0.65f) : (1.0f - reverbMix * 0.32f);
    masterReverb.setParameters(revParams);

    auto midiIt = midiMessages.cbegin();
    const int delayLen = delayBuffer.getNumSamples();
    const int delayOffsetL = static_cast<int>(currentSampleRate * 0.36);
    const int delayOffsetR = static_cast<int>(currentSampleRate * 0.27);
    const int combDelaySamp = juce::jlimit(48, 1800, static_cast<int>(currentSampleRate * (0.004f + (1.0f - crystalRes) * 0.010f)));
    const float serialBoost = (routingMode == 1) ? 1.35f : 1.0f;

    float* outL = buffer.getWritePointer(0);
    float* outR = (numOutCh > 1) ? buffer.getWritePointer(1) : outL;

    float blockPeakL = 0.0f;
    float blockPeakR = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        while (midiIt != midiMessages.cend() && (*midiIt).samplePosition <= i)
        {
            handleMidiEvent((*midiIt).getMessage());
            ++midiIt;
        }

        const auto frame = airflowEngine.processSample(
            fanMode,
            basePressure,
            turbulence,
            baseBreath,
            pitchInstab,
            fanRpm,
            seqEnabled,
            static_cast<double>(seqBpm));

        float voiceSum = 0.0f;
        for (auto& v : voices)
        {
            if (v.active)
                voiceSum += renderVoiceSample(v, instrumentIdx, frame.pitchCentsOffset, frame.breathNoiseLevel, frame.harmonicIntensity, subMix);
        }

        voiceSum *= frame.amplitudeGain;
        const float modCutoff = juce::jlimit(120.0f, 16000.0f, baseCutoff * frame.cutoffMultiplier);
        mainFilter.setCutoffFrequency(modCutoff);
        float filtered = mainFilter.processSample(0, voiceSum);

        if (crystalRes > 0.01f)
        {
            const int combRead = (combWritePos - combDelaySamp + static_cast<int>(combBuffer.size())) % static_cast<int>(combBuffer.size());
            const float combVal = combBuffer[static_cast<size_t>(combRead)];
            const float fb = juce::jlimit(0.0f, 0.84f, crystalRes * 0.72f);
            combBuffer[static_cast<size_t>(combWritePos)] = filtered + combVal * fb;
            filtered += combVal * (crystalRes * 0.45f * serialBoost);
        }
        combWritePos = (combWritePos + 1) % static_cast<int>(combBuffer.size());

        const float driveAmt = 1.0f + (userDrive * serialBoost + frame.driveAmount * 0.6f + voxMix * 0.25f) * 6.5f;
        filtered = std::tanh(filtered * driveAmt) / std::tanh(driveAmt * 0.85f);

        cyclonePhase += (1.2 + stereoCyclone * 4.5) / currentSampleRate;
        if (cyclonePhase >= 1.0) cyclonePhase -= 1.0;
        const float pan = 0.5f + 0.5f * stereoCyclone * std::sin(static_cast<float>(cyclonePhase) * juce::MathConstants<float>::twoPi);
        const float sampleL = filtered * std::cos(pan * juce::MathConstants<float>::halfPi);
        const float sampleR = filtered * std::sin(pan * juce::MathConstants<float>::halfPi);

        const int readPosL = (delayWritePos - delayOffsetL + delayLen) % delayLen;
        const int readPosR = (delayWritePos - delayOffsetR + delayLen) % delayLen;
        const float dL = delayBuffer.getSample(0, readPosL);
        const float dR = delayBuffer.getSample(1, readPosR);
        delayBuffer.setSample(0, delayWritePos, sampleL + dR * 0.44f);
        delayBuffer.setSample(1, delayWritePos, sampleR + dL * 0.44f);
        delayWritePos = (delayWritePos + 1) % delayLen;

        const float finalL = (sampleL + dL * delayMix) * masterGain;
        const float finalR = (sampleR + dR * delayMix) * masterGain;
        outL[i] = finalL;
        if (numOutCh > 1)
            outR[i] = finalR;

        blockPeakL = std::max(blockPeakL, std::fabs(finalL));
        blockPeakR = std::max(blockPeakR, std::fabs(finalR));

        if (++scopeDecimate >= 8)
        {
            scopeDecimate = 0;
            scopeBuffer[static_cast<size_t>(scopeWriteIdx)].store((finalL + finalR) * 0.5f, std::memory_order_relaxed);
            scopeWriteIdx = (scopeWriteIdx + 1) & 63;
        }
    }

    if (reverbMix > 0.005f)
    {
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> ctx(block);
        masterReverb.process(ctx);
    }

    peakLevelL.store(blockPeakL, std::memory_order_relaxed);
    peakLevelR.store(blockPeakR, std::memory_order_relaxed);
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

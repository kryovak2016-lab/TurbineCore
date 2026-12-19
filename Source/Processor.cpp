#include "Processor.h"
#include "Editor.h"

const juce::StringArray TurbineProcessor::srcNames = { "SFZ Samples", "Model: Bamboo", "Model: Shakuhachi", "Model: Pan", "Model: Ocarina", "Model: Shell" };
const juce::StringArray TurbineProcessor::fanModes = { "Smooth", "Pulse", "Swell", "Flutter", "Afterburner", "Stutter", "Turbulence", "Misfire", "Reverse", "Chop", "Gate", "Breath" };

juce::AudioProcessorValueTreeState::ParameterLayout TurbineProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    using F = juce::AudioParameterFloat; using B = juce::AudioParameterBool; using C = juce::AudioParameterChoice;
    l.add(std::make_unique<F>("fanSpeed", "FAN", juce::NormalisableRange<float>(0.05f, 20.f, 0.01f), 2.f));
    l.add(std::make_unique<F>("airPressure", "AIRFLOW", juce::NormalisableRange<float>(0.f, 1.f, 0.001f), 0.8f));
    l.add(std::make_unique<F>("breath", "BREATH", juce::NormalisableRange<float>(0.f, 1.f, 0.001f), 0.6f));
    l.add(std::make_unique<F>("master", "MASTER", juce::NormalisableRange<float>(-36.f, 6.f, 0.1f), 0.f));
    l.add(std::make_unique<F>("fanDepth", "DEPTH", juce::NormalisableRange<float>(0.f, 1.f, 0.001f), 0.6f));
    l.add(std::make_unique<F>("fanTurb", "TURB", juce::NormalisableRange<float>(0.f, 1.f, 0.001f), 0.2f));
    l.add(std::make_unique<F>("plCut", "CUTOFF", juce::NormalisableRange<float>(200.f, 12000.f, 1.f, 0.3f), 9000.f));
    l.add(std::make_unique<F>("plRes", "RES", juce::NormalisableRange<float>(0.3f, 8.f, 0.01f), 0.7f));
    l.add(std::make_unique<F>("seqRate", "SEQ RATE", juce::NormalisableRange<float>(0.25f, 4.f, 0.01f), 1.f));
    l.add(std::make_unique<B>("fanSync", "SYNC", true));
    l.add(std::make_unique<B>("airReverse", "REV AIR", false));
    l.add(std::make_unique<C>("src", "Source", srcNames, 1));
    l.add(std::make_unique<C>("fanMode", "Fan Mode", fanModes, 3));
    const bool def[8] = { true, false, true, false, true, true, false, true };
    for (int i = 0; i < 8; ++i)
        l.add(std::make_unique<B>("seq" + juce::String(i + 1), "Step " + juce::String(i + 1), def[i]));
    return l;
}

TurbineProcessor::TurbineProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TURBINES", layout()) {}

void TurbineProcessor::prepareToPlay(double s, int) { sr = s > 0 ? s : 44100.0; lp1 = lp2 = 0.f; }

void TurbineProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) {
    juce::ScopedNoDenormals nd;
    const int n = buf.getNumSamples();
    const int ch = buf.getNumChannels();
    if (ch < 1) return;
    float* L = buf.getWritePointer(0);
    float* R = ch > 1 ? buf.getWritePointer(1) : L;

    auto pv = [&](const char* id) { return apvts.getRawParameterValue(id)->load(); };
    const float fanHz = pv("fanSpeed"), depth = pv("fanDepth"), turb = pv("fanTurb");
    const float breath = pv("breath"), air = pv("airPressure"), cut = pv("plCut"), res = pv("plRes");
    const float master = std::pow(10.f, pv("master") / 20.f);
    const int mode = (int)pv("fanMode");
    const float seqRate = pv("seqRate");
    const bool rev = pv("airReverse") > 0.5f;
    bool steps[8];
    for (int i = 0; i < 8; ++i)
        steps[i] = apvts.getRawParameterValue(("seq" + juce::String(i + 1)).toRawUTF8())->load() > 0.5f;
    const float stepDur = 0.25f / seqRate;
    const float twoPi = juce::MathConstants<float>::twoPi;
    const float coef = juce::jlimit(0.001f, 0.99f, cut / (float)sr * 2.f);

    float peak = 0.f;
    for (int i = 0; i < n; ++i) {
        lfoPhase += (rev ? -fanHz : fanHz) / (float)sr;
        if (lfoPhase > 1.f) lfoPhase -= 1.f; if (lfoPhase < 0.f) lfoPhase += 1.f;
        stepClock += 1.f / (float)sr;
        if (stepClock >= stepDur) { stepClock -= stepDur; stepIdx = (stepIdx + 1) & 7; }
        float shape;
        switch (mode) {
            case 1:  shape = (lfoPhase < 0.5f ? 1.f : 0.f); break;
            case 2:  shape = 1.f - std::abs(2.f * lfoPhase - 1.f); break;
            case 3:  shape = 0.5f + 0.5f * std::sin(lfoPhase * twoPi * 3.f); break;
            case 5:  shape = (lfoPhase < 0.25f ? 1.f : 0.f); break;
            case 6:  shape = rnd.nextFloat(); break;
            case 7:  shape = (rnd.nextFloat() < 0.2f ? 0.f : 1.f); break;
            case 11: shape = 0.5f + 0.5f * std::sin(lfoPhase * twoPi * 0.5f); break;
            default: shape = 0.5f + 0.5f * std::sin(lfoPhase * twoPi); break;
        }
        shape = shape * (1.f - turb) + rnd.nextFloat() * turb;
        const float gateTarget = steps[stepIdx] ? 1.f : 0.35f;
        gateSmooth += (gateTarget - gateSmooth) * 0.004f;
        const float mod = (1.f - depth * (1.f - shape)) * gateSmooth;

        const float in = L[i];
        lp1 += (in - lp1) * coef;
        lp2 += (lp1 - lp2) * coef;
        const float filt = lp2 * (1.f + res * 0.3f) + (lp1 - lp2) * res * 0.2f;
        const float nz = rnd.nextFloat() * 2.f - 1.f;
        float out = (filt + nz * breath * air * 0.2f) * mod * (0.35f + air * 0.75f) * master;
        const float ceil = 0.89f;
        out = ceil * std::tanh(out / ceil);
        L[i] = out; if (R != L) R[i] = out;
        peak = std::max(peak, std::abs(out));
    }
    { juce::SpinLock::ScopedLockType sl(scopeLock);
      const int count = juce::jmin(n, 1024);
      for (int i = 0; i < count; ++i) { scopeBuf[scopePos] = L[n - count + i]; scopePos = (scopePos + 1) & 1023; } }
    meterL.store(peak, std::memory_order_relaxed);
    meterR.store(peak, std::memory_order_relaxed);
}

void TurbineProcessor::getStateInformation(juce::MemoryBlock& dest) {
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, dest);
}
void TurbineProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size)) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* TurbineProcessor::createEditor() { return new TurbineEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TurbineProcessor(); }

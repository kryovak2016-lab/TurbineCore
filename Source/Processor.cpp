#include "Processor.h"
#include "Editor.h"

juce::AudioProcessorValueTreeState::ParameterLayout TurbineProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "airPressure", 1 }, "Air Pressure", 0.0f, 1.0f, 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "fanSpeed", 1 }, "Fan Speed", 0.0f, 1.0f, 0.4f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "drive", 1 }, "Drive", 0.0f, 1.0f, 0.2f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "resonance", 1 }, "Resonance", 0.0f, 1.0f, 0.3f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "reverb", 1 }, "Tunnel Reverb", 0.0f, 1.0f, 0.25f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "formant", 1 }, "Formant Shift", -1.0f, 1.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "master", 1 }, "Master", 0.0f, 1.0f, 0.8f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "model", 1 }, "Wind Model",
        juce::StringArray { "Bamboo", "Pan", "Shell", "Clay", "Wood" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "fanMode", 1 }, "Fan Mode",
        juce::StringArray { "Continuous", "Intermittent", "Turbo Burst", "Pressure Pulse", "Reverse Thrust", "Stall & Recover" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "vocoder", 1 }, "Vocoder", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "autotune", 1 }, "Auto-Tune", false));
    return { p.begin(), p.end() };
}

TurbineProcessor::TurbineProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TurbineCore", createLayout())
{
}

bool TurbineProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void TurbineProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    airflow.prepare (sampleRate);
    delayBuf.setSize (2, (int) (sampleRate * 0.25));
    delayBuf.clear();
    delayPos = 0;
    for (auto& v : voices) v = Voice();
}

void TurbineProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const float press = apvts.getRawParameterValue ("airPressure")->load();
    const float fanSpd = apvts.getRawParameterValue ("fanSpeed")->load();
    const float drive = apvts.getRawParameterValue ("drive")->load();
    const float reso = apvts.getRawParameterValue ("resonance")->load();
    const float revMix = apvts.getRawParameterValue ("reverb")->load();
    const float form = apvts.getRawParameterValue ("formant")->load();
    const float master = apvts.getRawParameterValue ("master")->load();
    const int model = (int) apvts.getRawParameterValue ("model")->load();
    const int fanMode = (int) apvts.getRawParameterValue ("fanMode")->load();
    const bool voc = apvts.getRawParameterValue ("vocoder")->load() > 0.5f;
    const bool tune = apvts.getRawParameterValue ("autotune")->load() > 0.5f;

    airflow.state.pressure.store (press);
    airflow.state.mode.store (fanMode);

    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            for (auto& v : voices)
                if (v.note < 0) { v.note = m.getNoteNumber(); v.target = 1.0f; break; }
        }
        else if (m.isNoteOff())
        {
            for (auto& v : voices)
                if (v.note == m.getNoteNumber()) v.target = 0.0f;
        }
    }

    const float h2Amt[5] = { 0.15f, 0.25f, 0.10f, 0.35f, 0.20f };
    const float breathAmt[5] = { 0.25f, 0.20f, 0.30f, 0.40f, 0.20f };
    const float baseCut[5] = { 1200.0f, 900.0f, 700.0f, 600.0f, 1000.0f };
    const int mi = juce::jlimit (0, 4, model);

    const float envAtk = 1.0f - std::exp (-1.0f / (0.010f * (float) sr));
    const float envRel = 1.0f - std::exp (-1.0f / (0.120f * (float) sr));
    const float cutoff = baseCut[mi] * (1.0f + form * 0.8f) * (0.6f + press * 1.2f);
    const float f = 2.0f * std::sin (juce::MathConstants<float>::pi * juce::jmin (cutoff, (float) sr * 0.4f) / (float) sr);
    const float q = 1.0f - reso * 0.9f;
    const float driveAmt = 1.0f + drive * 4.0f;
    const float driveNorm = std::tanh (driveAmt);

    const int n = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    const int dLen = delayBuf.getNumSamples();
    const int dOff = (int) (sr * 0.11);

    for (int i = 0; i < n; ++i)
    {
        float mix = 0.0f;
        for (auto& v : voices)
        {
            if (v.note < 0) continue;
            v.env += (v.target > v.env ? envAtk : envRel) * (v.target - v.env);
            if (v.target == 0.0f && v.env < 0.001f) { v.note = -1; continue; }

            float note = (float) v.note;
            if (! tune) note += 0.06f * std::sin ((float) i * 0.001f + (float) v.note);
            const float freq = 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f);

            v.phase += juce::MathConstants<float>::twoPi * freq / (float) sr;
            v.phase2 += juce::MathConstants<float>::twoPi * freq * 2.0f / (float) sr;
            if (v.phase > juce::MathConstants<float>::twoPi) v.phase -= juce::MathConstants<float>::twoPi;
            if (v.phase2 > juce::MathConstants<float>::twoPi) v.phase2 -= juce::MathConstants<float>::twoPi;

            const float white = rnd.nextFloat() * 2.0f - 1.0f;
            v.breath += 0.2f * (white - v.breath);

            float sig = std::sin (v.phase) + h2Amt[mi] * std::sin (v.phase2)
                      + breathAmt[mi] * v.breath * (0.4f + press);
            if (voc) sig *= 0.6f + 0.4f * std::sin (juce::MathConstants<float>::twoPi * 120.0f * (float) i / (float) sr);

            v.lp += f * v.bp;
            v.bp += f * (sig - v.lp - q * v.bp);
            mix += v.lp * v.env * 0.2f;
        }

        mix = std::tanh (mix * driveAmt) / driveNorm;

        for (int ch = 0; ch < numCh; ++ch)
            buffer.getWritePointer (ch)[i] = mix;

        // simple tunnel echo
        if (dLen > 0)
        {
            const int readPos = (delayPos + dLen - juce::jmin (dOff, dLen - 1)) % dLen;
            for (int ch = 0; ch < numCh; ++ch)
            {
                auto* d = buffer.getWritePointer (ch);
                auto* dl = delayBuf.getWritePointer (ch % 2);
                const float echoed = dl[readPos];
                dl[delayPos] = d[i] + echoed * 0.45f;
                d[i] += echoed * revMix;
            }
            delayPos = (delayPos + 1) % dLen;
        }

        for (int ch = 0; ch < numCh; ++ch)
            buffer.getWritePointer (ch)[i] *= master;
    }

    airflow.process (buffer);
    outputLevel.store (buffer.getMagnitude (0, n));
}

void TurbineProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto state = apvts.copyState().createXml())
        copyXmlToBinary (*state, dest);
}

void TurbineProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* TurbineProcessor::createEditor()
{
    auto* ed = new TurbineCoreAudioProcessorEditor (*this);
    ed->levelSource = &outputLevel;
    ed->airflowState = &airflow.state;
    return ed;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TurbineProcessor();
}

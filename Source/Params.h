#pragma once

#include <JuceHeader.h>

namespace TurbineParams
{
    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        // TURBINE CORE
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "instrument", 1 }, "Wind Instrument",
            juce::StringArray { "Bamboo Flute", "Pan Flute", "Clay Ocarina", "Wooden Flute", "Shell Horn", "Cryo Pipe" }, 0));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "fanMode", 1 }, "Fan Mode",
            juce::StringArray { "Continuous", "Intermittent", "Turbo Burst", "Pressure Pulse", "Reverse Thrust", "Stall & Recover" }, 3));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "airflowPressure", 1 }, "Airflow Pressure",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.74f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "turbulence", 1 }, "Turbulence",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.34f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "breathNoise", 1 }, "Breath Noise",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.38f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "pitchInstability", 1 }, "Pitch Instability",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.18f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "filterCutoff", 1 }, "Filter Cutoff",
            juce::NormalisableRange<float>(120.0f, 14000.0f, 1.0f, 0.35f), 3800.0f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "filterRes", 1 }, "Filter Resonance",
            juce::NormalisableRange<float>(0.5f, 12.0f, 0.01f), 2.4f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "fanRpm", 1 }, "Fan RPM Rate",
            juce::NormalisableRange<float>(0.2f, 18.0f, 0.05f), 3.2f));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { "seqEnabled", 1 }, "Airflow Sequencer", true));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "seqBpm", 1 }, "Sequencer BPM",
            juce::NormalisableRange<float>(60.0f, 190.0f, 1.0f), 118.0f));

        // 16-Step Programmable Pattern Parameters
        const std::array<int, 16> defaultSteps { 2, 4, 3, 1, 2, 5, 2, 1, 6, 2, 4, 3, 1, 5, 2, 6 };
        const juce::StringArray stepLabels { "OFF", "SOFT", "HARD", "HARDER", "STOP", "REVERSE", "TURBO" };
        for (int i = 0; i < 16; ++i)
        {
            params.push_back(std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID { "step_" + juce::String(i), 1 },
                "Step " + juce::String(i + 1),
                stepLabels,
                defaultSteps[static_cast<size_t>(i)]));
        }

        // EXPERIMENTAL EFFECTS LAB
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "pressureDist", 1 }, "Pressure Distortion",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.24f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "crystalRes", 1 }, "Crystal Resonance",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.32f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "stereoCyclone", 1 }, "Stereo Cyclone",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.35f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "delayMix", 1 }, "Delay Mix",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.30f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "reverbMix", 1 }, "Reverb Mix",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.36f));

        // VOX MATRIX & MASTER
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { "voxEnabled", 1 }, "VOX Matrix Enable", false));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "voxMix", 1 }, "VOX 12-Band Mix",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.78f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "masterGain", 1 }, "Master Output",
            juce::NormalisableRange<float>(0.0f, 1.2f, 0.001f), 0.80f));

        return { params.begin(), params.end() };
    }
}


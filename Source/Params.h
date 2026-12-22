#pragma once

#include <JuceHeader.h>
#include <array>
#include <memory>
#include <vector>

namespace TurbineParams
{
    struct FactoryPreset
    {
        const char* name;
        const char* category;
        const char* description;
        int instrument;
        int fanMode;
        int personality;
        int routingMode; // 0 = Parallel, 1 = Serial
        float airflowPressure;
        float turbulence;
        float breathNoise;
        float pitchInstability;
        float filterCutoff;
        float filterRes;
        float fanRpm;
        bool seqEnabled;
        float seqBpm;
        float pressureDist;
        float crystalRes;
        float subharmonicGen;
        float stereoCyclone;
        float delayMix;
        float reverbMix;
        bool voxEnabled;
        float voxMix;
    };

    inline const std::array<FactoryPreset, 14>& getFactoryPresets()
    {
        static const std::array<FactoryPreset, 14> presets {{
            { "Bamboo Zen Garden", "BEAUTIFUL",
              "Soft continuous bamboo with a gentle breathing fan",
              0, 0, 0, 0, 0.60f, 0.10f, 0.35f, 0.08f, 5000.0f, 1.2f, 1.2f, false, 90.0f,
              0.00f, 0.30f, 0.10f, 0.30f, 0.30f, 0.50f, false, 0.0f },
            { "Pan Pipe Cathedral", "BEAUTIFUL",
              "Airy pan pipes swelling on slow pressure pulses",
              1, 3, 0, 0, 0.70f, 0.15f, 0.40f, 0.06f, 6000.0f, 1.0f, 0.8f, false, 100.0f,
              0.00f, 0.35f, 0.10f, 0.60f, 0.40f, 0.70f, false, 0.0f },
            { "Ocarina Music Box", "FUTURISTIC",
              "Plucky intermittent ocarina over a ticking fan",
              2, 1, 1, 0, 0.65f, 0.20f, 0.25f, 0.05f, 7000.0f, 1.5f, 3.0f, true, 120.0f,
              0.10f, 0.40f, 0.05f, 0.35f, 0.35f, 0.40f, false, 0.0f },
            { "Wooden Flute Campfire", "BEAUTIFUL",
              "Warm wooden flute over a steady low fan",
              3, 0, 0, 0, 0.60f, 0.12f, 0.45f, 0.09f, 4200.0f, 1.3f, 1.5f, false, 95.0f,
              0.00f, 0.25f, 0.15f, 0.30f, 0.25f, 0.45f, false, 0.0f },
            { "Shell Horn Tide Call", "AGGRESSIVE",
              "Reverse-thrust shell horn with huge tidal swells",
              4, 4, 2, 1, 0.80f, 0.30f, 0.50f, 0.15f, 3000.0f, 2.5f, 0.6f, false, 80.0f,
              0.15f, 0.20f, 0.50f, 0.40f, 0.30f, 0.60f, false, 0.0f },
            { "Cryo-Pipe Zero Kelvin", "FUTURISTIC",
              "Icy stall-and-recover cryo pipe with crystal shimmer",
              5, 5, 1, 0, 0.75f, 0.35f, 0.30f, 0.10f, 8000.0f, 3.0f, 2.2f, true, 110.0f,
              0.20f, 0.70f, 0.15f, 0.55f, 0.45f, 0.55f, false, 0.0f },
            { "Bansuri Monsoon", "BEAUTIFUL",
              "Lush bansuri riding monsoon pressure pulses",
              6, 3, 0, 0, 0.70f, 0.20f, 0.40f, 0.08f, 5500.0f, 1.4f, 1.8f, false, 105.0f,
              0.00f, 0.35f, 0.12f, 0.50f, 0.30f, 0.60f, false, 0.0f },
            { "Duduk Ember Vigil", "BEAUTIFUL",
              "Mournful reedy duduk on a slow continuous fan",
              7, 0, 0, 1, 0.65f, 0.15f, 0.50f, 0.12f, 3500.0f, 2.0f, 1.0f, false, 85.0f,
              0.05f, 0.20f, 0.30f, 0.30f, 0.25f, 0.50f, false, 0.0f },
            { "Kaval Mountain Echo", "FUTURISTIC",
              "Intermittent kaval with wide canyon echoes",
              8, 1, 1, 0, 0.70f, 0.25f, 0.40f, 0.10f, 6000.0f, 1.6f, 2.6f, true, 115.0f,
              0.12f, 0.40f, 0.10f, 0.60f, 0.50f, 0.50f, false, 0.0f },
            { "Glass Flute Aurora", "BEAUTIFUL",
              "Shimmering glass flute under aurora pressure pulses",
              9, 3, 0, 0, 0.60f, 0.10f, 0.20f, 0.06f, 9000.0f, 2.2f, 2.0f, false, 100.0f,
              0.00f, 0.80f, 0.10f, 0.50f, 0.40f, 0.65f, false, 0.0f },
            { "Bone Whistle Hollow Ridge", "AGGRESSIVE",
              "Eerie turbo-burst bone whistle with a fast sequencer",
              10, 2, 2, 1, 0.70f, 0.30f, 0.45f, 0.14f, 5000.0f, 2.4f, 3.5f, true, 132.0f,
              0.25f, 0.30f, 0.20f, 0.45f, 0.35f, 0.45f, false, 0.0f },
            { "Didgeridoo Turbine Drone", "AGGRESSIVE",
              "Deep turbo didgeridoo drone locked to the turbine",
              11, 2, 2, 1, 0.90f, 0.40f, 0.50f, 0.18f, 2200.0f, 3.5f, 1.4f, true, 96.0f,
              0.30f, 0.25f, 0.80f, 0.30f, 0.20f, 0.40f, false, 0.0f },
            { "Dizi Jade Membrane", "FUTURISTIC",
              "Bright buzzy dizi with jade membrane shimmer",
              12, 0, 1, 0, 0.65f, 0.18f, 0.35f, 0.08f, 7500.0f, 1.8f, 1.6f, false, 110.0f,
              0.05f, 0.40f, 0.10f, 0.40f, 0.30f, 0.40f, false, 0.0f },
            { "Xiao Midnight Temple", "BEAUTIFUL",
              "Deep meditative xiao in a reverse-thrust temple",
              13, 4, 0, 1, 0.60f, 0.12f, 0.40f, 0.07f, 4000.0f, 1.2f, 0.7f, false, 75.0f,
              0.00f, 0.30f, 0.40f, 0.35f, 0.35f, 0.70f, false, 0.0f }
        }};
        return presets;
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "instrument", 1 }, "Wind Instrument",
            juce::StringArray {
                "Bamboo Flute", "Pan Flute", "Clay Ocarina", "Wooden Flute",
                "Shell Horn", "Cryo-Pipe", "Bansuri Flute", "Armenian Duduk",
                "Balkan Kaval", "Glass Flute", "Bone Whistle", "Didgeridoo",
                "Chinese Dizi", "Chinese Xiao"
            }, 5));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "fanMode", 1 }, "Fan Mode",
            juce::StringArray {
                "Continuous", "Intermittent", "Turbo Burst",
                "Pressure Pulse", "Reverse Thrust", "Stall & Recover"
            }, 3));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "personality", 1 }, "Personality",
            juce::StringArray { "Beautiful", "Futuristic", "Aggressive" }, 1));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "routingMode", 1 }, "Signal Routing",
            juce::StringArray { "Parallel", "Serial" }, 0));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "airflowPressure", 1 }, "Airflow Pressure",
            juce::NormalisableRange<float>(0.05f, 1.0f, 0.001f), 0.78f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "turbulence", 1 }, "Turbulence",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.26f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "breathNoise", 1 }, "Breath Noise",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.38f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "pitchInstability", 1 }, "Pitch Drift",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.14f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "filterCutoff", 1 }, "Filter Cutoff",
            juce::NormalisableRange<float>(120.0f, 14000.0f, 1.0f, 0.35f), 4900.0f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "filterRes", 1 }, "Filter Resonance",
            juce::NormalisableRange<float>(0.5f, 12.0f, 0.01f), 3.6f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "fanRpm", 1 }, "Fan RPM Rate",
            juce::NormalisableRange<float>(0.2f, 18.0f, 0.05f), 3.4f));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { "seqEnabled", 1 }, "Airflow Sequencer", true));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "seqBpm", 1 }, "Sequencer BPM",
            juce::NormalisableRange<float>(60.0f, 190.0f, 1.0f), 118.0f));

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

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "pressureDist", 1 }, "Pressure Drive",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.18f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "crystalRes", 1 }, "Crystal Resonance",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.52f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "subharmonicGen", 1 }, "Subharmonic Bloom",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.20f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "stereoCyclone", 1 }, "Stereo Cyclone",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.54f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "delayMix", 1 }, "Delay Mix",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.38f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "reverbMix", 1 }, "Reverb Mix",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.46f));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { "voxEnabled", 1 }, "VOX Matrix Enable", false));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "voxMix", 1 }, "VOX Harmonic Mix",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "masterGain", 1 }, "Master Output",
            juce::NormalisableRange<float>(0.0f, 1.2f, 0.001f), 0.80f));

        return { params.begin(), params.end() };
    }
}

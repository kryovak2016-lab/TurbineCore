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

    inline const std::array<FactoryPreset, 19>& getFactoryPresets()
    {
        static const std::array<FactoryPreset, 19> presets {{
            {
                "Night Flight", "FUTURISTIC",
                "P43 NVG tactical wind lead with crystal overtones & ping-pong",
                5, 3, 1, 0, 0.78f, 0.26f, 0.38f, 0.14f, 4900.0f, 3.6f, 3.4f, true, 118.0f,
                0.18f, 0.52f, 0.20f, 0.54f, 0.38f, 0.46f, false, 0.0f
            },
            {
                "Deep Turbine", "FUTURISTIC",
                "Heavy industrial turbine drone with deep subharmonic bloom",
                11, 0, 1, 0, 0.86f, 0.28f, 0.34f, 0.12f, 2400.0f, 3.2f, 1.8f, false, 108.0f,
                0.24f, 0.34f, 0.64f, 0.32f, 0.30f, 0.52f, false, 0.0f
            },
            {
                "Rotor Wash", "BEAUTIFUL",
                "Sweeping atmospheric pan flute pad on cyclic rotor swells",
                1, 3, 0, 0, 0.72f, 0.22f, 0.46f, 0.11f, 5800.0f, 2.0f, 2.2f, false, 110.0f,
                0.00f, 0.48f, 0.14f, 0.56f, 0.40f, 0.58f, false, 0.0f
            },
            {
                "Stealth Mode", "AGGRESSIVE",
                "Dark sub-octave wind stealth pulse with resonant cutoff",
                7, 4, 2, 1, 0.80f, 0.34f, 0.28f, 0.16f, 2100.0f, 4.8f, 2.6f, true, 110.0f,
                0.38f, 0.24f, 0.62f, 0.30f, 0.30f, 0.40f, false, 0.0f
            },
            {
                "Chopper Blade", "AGGRESSIVE",
                "High-RPM intermittent fan blades slicing wooden flute harmonics",
                3, 1, 2, 1, 0.88f, 0.58f, 0.42f, 0.24f, 3900.0f, 5.4f, 8.4f, true, 128.0f,
                0.54f, 0.38f, 0.35f, 0.60f, 0.32f, 0.34f, false, 0.0f
            },
            {
                "Thermal Bamboo Stalker", "FUTURISTIC",
                "Overblown bamboo shakuhachi with 16-step pulse & crystal cyclone",
                0, 3, 1, 0, 0.74f, 0.35f, 0.42f, 0.22f, 4100.0f, 4.2f, 3.6f, true, 118.0f,
                0.24f, 0.45f, 0.22f, 0.48f, 0.38f, 0.44f, false, 0.0f
            },
            {
                "Himalayan Glass Sanctuary", "BEAUTIFUL",
                "Pure continuous Andean pan pipes with shimmer cathedral wash",
                1, 0, 0, 0, 0.62f, 0.10f, 0.30f, 0.08f, 6400.0f, 1.4f, 1.1f, false, 110.0f,
                0.00f, 0.56f, 0.12f, 0.28f, 0.34f, 0.58f, false, 0.0f
            },
            {
                "Canyon Wind Whistle", "BEAUTIFUL",
                "Airy bone whistle carried by steady canyon wind & cavern echo",
                10, 0, 0, 0, 0.66f, 0.16f, 0.48f, 0.14f, 5600.0f, 2.1f, 1.5f, false, 112.0f,
                0.00f, 0.42f, 0.08f, 0.36f, 0.36f, 0.56f, false, 0.0f
            },
            {
                "Chinese Dizi Dragon", "BEAUTIFUL",
                "Singing bamboo Dizi with dimo reed membrane buzz & tape echo",
                12, 3, 0, 0, 0.74f, 0.18f, 0.36f, 0.14f, 6200.0f, 2.2f, 1.6f, false, 112.0f,
                0.04f, 0.48f, 0.14f, 0.35f, 0.34f, 0.54f, false, 0.0f
            },
            {
                "Jade Temple Xiao", "BEAUTIFUL",
                "Deep meditative Chinese Xiao vertical bamboo inside stone cavern",
                13, 0, 0, 0, 0.64f, 0.12f, 0.44f, 0.10f, 4400.0f, 1.6f, 0.9f, false, 96.0f,
                0.00f, 0.36f, 0.22f, 0.24f, 0.32f, 0.60f, false, 0.0f
            },
            {
                "Ocarina of the Clouds", "BEAUTIFUL",
                "Warm clay ocarina floating through golden ping-pong sky halls",
                2, 0, 0, 0, 0.70f, 0.08f, 0.28f, 0.09f, 5200.0f, 1.5f, 1.2f, false, 108.0f,
                0.00f, 0.44f, 0.10f, 0.26f, 0.38f, 0.56f, false, 0.0f
            },
            {
                "Aurora Glass Cathedral", "BEAUTIFUL",
                "Pure glass flute breathing gently through slow Pressure Pulse swells",
                9, 3, 0, 0, 0.72f, 0.12f, 0.34f, 0.08f, 6800.0f, 1.6f, 1.2f, false, 104.0f,
                0.00f, 0.68f, 0.18f, 0.48f, 0.38f, 0.62f, false, 0.0f
            },
            {
                "Crystal Glass Shimmer", "BEAUTIFUL",
                "Crystal glass flute with fourth-harmonic bell shimmer & long tail",
                9, 0, 0, 0, 0.68f, 0.14f, 0.28f, 0.10f, 7600.0f, 1.8f, 1.4f, false, 100.0f,
                0.00f, 0.74f, 0.10f, 0.42f, 0.36f, 0.58f, false, 0.0f
            },
            {
                "Xenomorph Cockpit Vox", "VOX ALIEN",
                "Cryo-Pipe driven through intermittent fan blades & vocal chop",
                5, 1, 1, 1, 0.85f, 0.46f, 0.32f, 0.16f, 5200.0f, 3.8f, 5.5f, true, 112.0f,
                0.38f, 0.35f, 0.30f, 0.64f, 0.36f, 0.45f, true, 0.85f
            },
            {
                "Reverse Thrust Ocarina", "BEAUTIFUL",
                "Clay ocarina pulled backwards through Reverse Thrust suction",
                2, 4, 0, 0, 0.68f, 0.22f, 0.48f, 0.25f, 3400.0f, 2.6f, 1.8f, false, 105.0f,
                0.06f, 0.38f, 0.16f, 0.44f, 0.48f, 0.52f, false, 0.0f
            },
            {
                "Armenian Duduk Reactor", "FUTURISTIC",
                "Warm apricot-wood duduk reed with subharmonic bloom & pulse",
                7, 3, 1, 0, 0.82f, 0.38f, 0.34f, 0.20f, 3200.0f, 3.6f, 2.8f, true, 108.0f,
                0.22f, 0.28f, 0.48f, 0.40f, 0.35f, 0.48f, false, 0.0f
            },
            {
                "Bansuri Monsoon Drift", "BEAUTIFUL",
                "Silky Indian bamboo bansuri carried on slow monsoon wind gusts",
                6, 3, 0, 0, 0.68f, 0.16f, 0.42f, 0.12f, 5000.0f, 1.8f, 1.4f, false, 102.0f,
                0.00f, 0.40f, 0.15f, 0.38f, 0.34f, 0.50f, false, 0.0f
            },
            {
                "Balkan Kaval Starlight", "FUTURISTIC",
                "Rim-blown wooden Kaval with intermittent cuts & stereo cyclone",
                8, 1, 1, 0, 0.78f, 0.32f, 0.38f, 0.18f, 4600.0f, 3.2f, 4.2f, true, 120.0f,
                0.18f, 0.45f, 0.20f, 0.62f, 0.36f, 0.44f, false, 0.0f
            },
            {
                "Subharmonic Didgeridoo Abyss", "AGGRESSIVE",
                "Massive eucalyptus didgeridoo drone with Turbo Burst & saturation",
                11, 2, 2, 1, 0.92f, 0.64f, 0.36f, 0.28f, 2900.0f, 5.8f, 4.8f, true, 124.0f,
                0.62f, 0.34f, 0.72f, 0.48f, 0.32f, 0.42f, false, 0.0f
            }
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

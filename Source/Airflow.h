#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cmath>

namespace TurbineDSP
{
    enum class FanMode : int
    {
        Continuous = 0,
        Intermittent = 1,
        TurboBurst = 2,
        PressurePulse = 3,
        ReverseThrust = 4,
        StallRecover = 5
    };

    enum class AirflowStep : int
    {
        Off = 0,
        Soft = 1,
        Hard = 2,
        Harder = 3,
        Stop = 4,
        Reverse = 5,
        Turbo = 6
    };

    struct AirflowFrame
    {
        float amplitudeGain = 1.0f;
        float cutoffMultiplier = 1.0f;
        float pitchCentsOffset = 0.0f;
        float breathNoiseLevel = 0.35f;
        float driveAmount = 0.0f;
        float harmonicIntensity = 0.5f;
        bool reverseActive = false;
    };

    class AirflowEngine
    {
    public:
        static constexpr int kNumSteps = 16;

        AirflowEngine()
        {
            // Signature Dr. Kryovak pattern:
            // HARD -> STOP -> HARDER -> SOFT -> HARD -> REVERSE -> ...
            steps = {
                AirflowStep::Hard,   AirflowStep::Stop,    AirflowStep::Harder, AirflowStep::Soft,
                AirflowStep::Hard,   AirflowStep::Reverse, AirflowStep::Hard,   AirflowStep::Soft,
                AirflowStep::Turbo,  AirflowStep::Hard,    AirflowStep::Stop,   AirflowStep::Harder,
                AirflowStep::Soft,   AirflowStep::Reverse, AirflowStep::Hard,   AirflowStep::Turbo
            };
        }

        void prepare(double newSampleRate)
        {
            sampleRate = (newSampleRate > 1000.0) ? newSampleRate : 44100.0;
            phase = 0.0;
            stallPhase = 0.0;
            turboPhase = 0.0;
            samplesSinceStep = 0.0;
            currentStepIndex.store(0, std::memory_order_relaxed);

            smoothGain.reset(sampleRate, 0.015);
            smoothCutoff.reset(sampleRate, 0.018);
            smoothPitch.reset(sampleRate, 0.020);
            smoothBreath.reset(sampleRate, 0.018);
            smoothDrive.reset(sampleRate, 0.015);

            smoothGain.setCurrentAndTargetValue(0.85f);
            smoothCutoff.setCurrentAndTargetValue(1.0f);
            smoothPitch.setCurrentAndTargetValue(0.0f);
            smoothBreath.setCurrentAndTargetValue(0.35f);
            smoothDrive.setCurrentAndTargetValue(0.2f);
        }

        void reset()
        {
            phase = 0.0;
            stallPhase = 0.0;
            turboPhase = 0.0;
            samplesSinceStep = 0.0;
            currentStepIndex.store(0, std::memory_order_relaxed);
        }

        void setStep(int index, AirflowStep state)
        {
            if (index >= 0 && index < kNumSteps)
                steps[static_cast<size_t>(index)] = state;
        }

        AirflowStep getStep(int index) const
        {
            if (index >= 0 && index < kNumSteps)
                return steps[static_cast<size_t>(index)];
            return AirflowStep::Hard;
        }

        int getCurrentStepIndex() const noexcept
        {
            return currentStepIndex.load(std::memory_order_relaxed);
        }

        float getCurrentPressureEnvelope() const noexcept
        {
            return latestPressureEnvelope.load(std::memory_order_relaxed);
        }

        AirflowFrame processSample(
            FanMode mode,
            float basePressure,
            float turbulence,
            float baseBreathNoise,
            float pitchInstability,
            float fanRpmHz,
            bool sequencerEnabled,
            double bpm) noexcept
        {
            const double invSr = 1.0 / sampleRate;
            const double twoPi = juce::MathConstants<double>::twoPi;

            // 1. Advance 16-step programmable airflow sequencer (16th notes)
            AirflowStep activeStep = AirflowStep::Hard;
            if (sequencerEnabled)
            {
                const double safeBpm = juce::jlimit(40.0, 240.0, bpm);
                const double samplesPer16th = (60.0 / safeBpm / 4.0) * sampleRate;
                samplesSinceStep += 1.0;

                if (samplesSinceStep >= samplesPer16th)
                {
                    samplesSinceStep -= samplesPer16th;
                    const int nextIdx = (currentStepIndex.load(std::memory_order_relaxed) + 1) % kNumSteps;
                    currentStepIndex.store(nextIdx, std::memory_order_relaxed);
                }
                activeStep = steps[static_cast<size_t>(currentStepIndex.load(std::memory_order_relaxed))];
            }

            // 2. Step energy mapping
            float stepGain = 1.0f;
            float stepCutoff = 1.0f;
            float stepPitch = 0.0f;
            float stepBreath = 1.0f;
            float stepDrive = 0.25f;
            bool stepReverse = false;

            if (sequencerEnabled)
            {
                switch (activeStep)
                {
                    case AirflowStep::Off:
                        stepGain = 0.05f; stepCutoff = 0.30f; stepPitch = 0.0f; stepBreath = 0.15f; stepDrive = 0.0f;
                        break;
                    case AirflowStep::Soft:
                        stepGain = 0.55f; stepCutoff = 0.68f; stepPitch = -5.0f; stepBreath = 0.55f; stepDrive = 0.10f;
                        break;
                    case AirflowStep::Hard:
                        stepGain = 0.90f; stepCutoff = 1.00f; stepPitch = 6.0f; stepBreath = 0.85f; stepDrive = 0.35f;
                        break;
                    case AirflowStep::Harder:
                        stepGain = 1.12f; stepCutoff = 1.32f; stepPitch = 14.0f; stepBreath = 1.05f; stepDrive = 0.68f;
                        break;
                    case AirflowStep::Stop:
                        stepGain = 0.01f; stepCutoff = 0.18f; stepPitch = -24.0f; stepBreath = 0.05f; stepDrive = 0.0f;
                        break;
                    case AirflowStep::Reverse:
                        stepGain = 0.78f; stepCutoff = 0.86f; stepPitch = -18.0f; stepBreath = 1.25f; stepDrive = 0.45f;
                        stepReverse = true;
                        break;
                    case AirflowStep::Turbo:
                        stepGain = 1.30f; stepCutoff = 1.60f; stepPitch = 22.0f; stepBreath = 1.40f; stepDrive = 0.95f;
                        break;
                }
            }

            // 3. Fan behavioral physics
            const double safeRpm = juce::jlimit(0.1, 24.0, static_cast<double>(fanRpmHz));
            phase += safeRpm * invSr;
            if (phase >= 1.0) phase -= 1.0;

            float fanWave = 1.0f;
            float fanPitchOffset = 0.0f;
            float fanDriveBoost = 0.0f;
            bool reverseFlow = stepReverse;

            switch (mode)
            {
                case FanMode::Continuous:
                {
                    fanWave = 0.95f + 0.05f * static_cast<float>(std::sin(phase * twoPi * 0.5));
                    break;
                }
                case FanMode::Intermittent:
                {
                    const float blade = static_cast<float>(std::sin(phase * twoPi));
                    fanWave = (blade > -0.1f) ? 1.0f : 0.12f;
                    break;
                }
                case FanMode::TurboBurst:
                {
                    turboPhase += (safeRpm * 0.38) * invSr;
                    if (turboPhase >= 1.0) turboPhase -= 1.0;
                    // Sharp exponential air blast on first 22% of cycle
                    if (turboPhase < 0.22)
                    {
                        const float burstEnv = static_cast<float>(1.0 - turboPhase / 0.22);
                        fanWave = 0.85f + 0.65f * burstEnv;
                        fanPitchOffset = 18.0f * burstEnv;
                        fanDriveBoost = 0.45f * burstEnv;
                    }
                    else
                    {
                        fanWave = 0.68f;
                    }
                    break;
                }
                case FanMode::PressurePulse:
                {
                    const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(phase * twoPi));
                    fanWave = 0.42f + 0.68f * pulse;
                    fanPitchOffset = (pulse - 0.5f) * 20.0f;
                    fanDriveBoost = pulse * 0.28f;
                    break;
                }
                case FanMode::ReverseThrust:
                {
                    reverseFlow = true;
                    // Suction ramp (rising reverse envelope)
                    fanWave = 0.20f + 0.95f * static_cast<float>(phase);
                    fanPitchOffset = -28.0f * (1.0f - static_cast<float>(phase));
                    break;
                }
                case FanMode::StallRecover:
                {
                    stallPhase += (safeRpm * 0.18) * invSr;
                    if (stallPhase >= 1.0) stallPhase -= 1.0;

                    if (stallPhase < 0.28)
                    {
                        // Spin down
                        const float decay = 1.0f - static_cast<float>(stallPhase / 0.28);
                        fanWave = 0.12f + 0.78f * decay;
                        fanPitchOffset = -35.0f * (1.0f - decay);
                    }
                    else if (stallPhase < 0.58)
                    {
                        // Mechanical stall sputter
                        const float flutter = static_cast<float>(std::sin(phase * twoPi * 3.0));
                        fanWave = 0.06f + 0.05f * std::max(0.0f, flutter);
                        fanPitchOffset = -42.0f;
                    }
                    else
                    {
                        // Powerful surge recovery
                        const float surge = static_cast<float>((stallPhase - 0.58) / 0.42);
                        fanWave = 0.35f + 1.10f * std::sqrt(surge);
                        fanPitchOffset = 20.0f * (1.0f - surge);
                        fanDriveBoost = 0.55f * (1.0f - surge * 0.5f);
                    }
                    break;
                }
            }

            // 4. Turbulence noise flutter
            const float turbMod = 1.0f + turbulence * 0.35f * static_cast<float>(std::sin(phase * twoPi * 3.7));
            const float targetGain = juce::jlimit(0.02f, 1.45f, basePressure * fanWave * stepGain * turbMod);
            const float targetCutoff = juce::jlimit(0.18f, 2.2f, (0.40f + targetGain * 0.72f) * stepCutoff);
            const float targetPitch = (pitchInstability * 38.0f * static_cast<float>(std::sin(phase * twoPi * 2.3)))
                                      + fanPitchOffset + stepPitch;
            const float targetBreath = juce::jlimit(0.05f, 1.5f, baseBreathNoise * stepBreath * (0.6f + turbulence * 0.8f));
            const float targetDrive = juce::jlimit(0.0f, 1.0f, stepDrive + fanDriveBoost + turbulence * 0.25f);

            smoothGain.setTargetValue(targetGain);
            smoothCutoff.setTargetValue(targetCutoff);
            smoothPitch.setTargetValue(targetPitch);
            smoothBreath.setTargetValue(targetBreath);
            smoothDrive.setTargetValue(targetDrive);

            AirflowFrame frame;
            frame.amplitudeGain = smoothGain.getNextValue();
            frame.cutoffMultiplier = smoothCutoff.getNextValue();
            frame.pitchCentsOffset = smoothPitch.getNextValue();
            frame.breathNoiseLevel = smoothBreath.getNextValue();
            frame.driveAmount = smoothDrive.getNextValue();
            frame.harmonicIntensity = juce::jlimit(0.1f, 1.0f, 0.35f + frame.amplitudeGain * 0.55f);
            frame.reverseActive = reverseFlow;

            latestPressureEnvelope.store(frame.amplitudeGain, std::memory_order_relaxed);
            return frame;
        }

    private:
        double sampleRate = 44100.0;
        double phase = 0.0;
        double stallPhase = 0.0;
        double turboPhase = 0.0;
        double samplesSinceStep = 0.0;

        std::array<AirflowStep, kNumSteps> steps {};
        std::atomic<int> currentStepIndex { 0 };
        std::atomic<float> latestPressureEnvelope { 0.7f };

        juce::SmoothedValue<float> smoothGain;
        juce::SmoothedValue<float> smoothCutoff;
        juce::SmoothedValue<float> smoothPitch;
        juce::SmoothedValue<float> smoothBreath;
        juce::SmoothedValue<float> smoothDrive;
    };
}

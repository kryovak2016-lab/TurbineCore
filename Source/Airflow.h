#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <cmath>

namespace turbine
{
    struct AirflowState
    {
        std::atomic<float> pressure { 0.5f };
        std::atomic<int>   mode     { 0 };
        std::atomic<int>   steps[16];
        std::atomic<bool>  seqOn    { true };

        AirflowState() { for (auto& s : steps) s.store (2); }
    };

    class AirflowEngine
    {
    public:
        AirflowState state;

        void prepare (double sr)
        {
            sampleRate = (sr > 0.0 ? sr : 44100.0);
            phase = 0.0;
            env = 0.0f;
        }

        void process (juce::AudioBuffer<float>& buffer)
        {
            const int n = buffer.getNumSamples();
            const int numCh = buffer.getNumChannels();
            if (n <= 0 || numCh <= 0) return;

            const float p    = state.pressure.load();
            const int   mode = state.mode.load();
            const bool  seq  = state.seqOn.load();

            const double inc = 4.0 / sampleRate;
            const float atk  = 1.0f - std::exp (-1.0f / (0.005f * (float) sampleRate));
            const float rel  = 1.0f - std::exp (-1.0f / (0.040f * (float) sampleRate));
            const float drive = 1.0f + p * 2.5f;
            const float norm  = std::tanh (drive);

            for (int i = 0; i < n; ++i)
            {
                phase += inc;
                if (phase >= 16.0) phase -= 16.0;
                const int   step = (int) phase;
                const float frac = (float) (phase - (double) step);
                const int   v    = seq ? state.steps[(size_t) step].load() : 2;

                float target = levelFor (v);
                switch (mode)
                {
                    case 0:  target = 0.65f + p * 0.5f; break;
                    case 1:  break;
                    case 2:  if (v == 4) target *= 1.0f + 1.5f * std::exp (-frac * 12.0f); break;
                    case 3:  target = (step % 2 == 0 ? 1.0f : 0.3f); break;
                    case 4:  target = levelFor (v) * frac; break;
                    case 5:  target = (step % 4 == 3 ? 0.0f : levelFor (v) * juce::jmin (1.0f, frac * 3.0f)); break;
                    default: break;
                }

                env += (target > env ? atk : rel) * (target - env);
                const float gain = env * (0.35f + p * 1.1f);

                for (int ch = 0; ch < numCh; ++ch)
                {
                    auto* d = buffer.getWritePointer (ch);
                    d[i] = std::tanh (d[i] * drive * gain) / norm;
                }
            }
        }

    private:
        static float levelFor (int v)
        {
            switch (v)
            {
                case 0:  return 0.0f;
                case 1:  return 0.35f;
                case 2:  return 0.65f;
                case 3:  return 1.0f;
                default: return 1.5f;
            }
        }
        double sampleRate = 44100.0, phase = 0.0;
        float env = 0.0f;
    };
}

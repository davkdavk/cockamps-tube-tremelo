#include "TremEngine.h"

void TremEngine::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        lfoPhase += rate / sampleRate;
        if (lfoPhase >= 1.0)
            lfoPhase -= 1.0;

        float lfo = 0.0f;

        if (waveform == 0)
        {
            lfo = 0.5f + 0.5f * std::sin((float) (lfoPhase * juce::MathConstants<double>::twoPi));
        }
        else if (waveform == 1)
        {
            lfo = (float) (lfoPhase < 0.5 ? lfoPhase * 2.0 : 2.0 - lfoPhase * 2.0);
        }
        else
        {
            float raw = 0.5f + 0.5f * std::sin((float) (lfoPhase * juce::MathConstants<double>::twoPi));
            float biasShift = bias * 0.4f;
            lfo = juce::jlimit(0.0f, 1.0f, raw + biasShift * (raw - 0.5f) * 2.0f);
        }

        if (waveform != 2)
        {
            float biasShift = bias * 0.25f;
            lfo = juce::jlimit(0.0f, 1.0f, lfo + biasShift * (lfo - 0.5f));
        }

        const float gain = 1.0f - (depth * (1.0f - lfo));

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = buffer.getSample(ch, i);
            const float wet = dry * gain;
            buffer.setSample(ch, i, dry * (1.0f - mix) + wet * mix);
        }
    }
}

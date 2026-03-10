#pragma once

#include <JuceHeader.h>

class TremEngine
{
public:
    void prepare(double newSampleRate, int newNumChannels)
    {
        sampleRate = newSampleRate;
        numChannels = juce::jmin(2, newNumChannels);
        lfoPhase = 0.0;
    }

    void reset()
    {
        lfoPhase = 0.0;
    }

    void process(juce::AudioBuffer<float>& buffer);

    float rate = 4.0f;
    float depth = 0.70f;
    float bias = 0.30f;
    float mix = 0.80f;
    int waveform = 0;

private:
    double sampleRate = 48000.0;
    int numChannels = 2;
    double lfoPhase = 0.0;
};

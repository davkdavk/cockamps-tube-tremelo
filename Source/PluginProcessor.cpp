#include "PluginProcessor.h"
#include "PluginEditor.h"

TubeTremoloAudioProcessor::TubeTremoloAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , apvts(*this, nullptr, "PARAMS", createParameterLayout())
{
}

void TubeTremoloAudioProcessor::prepareToPlay(double sampleRate, int)
{
    tremEngine.prepare(sampleRate, getTotalNumInputChannels());
}

void TubeTremoloAudioProcessor::releaseResources()
{
}

bool TubeTremoloAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainIn = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainIn.isDisabled() || mainOut.isDisabled())
        return false;

    if (mainIn != mainOut)
        return false;

    return mainIn == juce::AudioChannelSet::mono() || mainIn == juce::AudioChannelSet::stereo();
}

void TubeTremoloAudioProcessor::updateEngineParams()
{
    tremEngine.rate = apvts.getRawParameterValue("rate")->load();
    tremEngine.depth = apvts.getRawParameterValue("depth")->load();
    tremEngine.bias = apvts.getRawParameterValue("bias")->load();
    tremEngine.mix = apvts.getRawParameterValue("mix")->load();
    tremEngine.waveform = (int) (apvts.getRawParameterValue("waveform")->load() + 0.5f);
}

void TubeTremoloAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (apvts.getRawParameterValue("bypass")->load() > 0.5f)
        return;

    updateEngineParams();
    tremEngine.process(buffer);
}

void TubeTremoloAudioProcessor::processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&)
{
}

juce::AudioProcessorEditor* TubeTremoloAudioProcessor::createEditor()
{
    return new TubeTremoloAudioProcessorEditor(*this);
}

void TubeTremoloAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState().createXml())
        copyXmlToBinary(*state, destData);
}

void TubeTremoloAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xmlState = getXmlFromBinary(data, sizeInBytes))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorValueTreeState::ParameterLayout TubeTremoloAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "rate", "RATE",
        juce::NormalisableRange<float>(0.1f, 12.0f, 0.01f), 4.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "depth", "DEPTH",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.70f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "bias", "BIAS",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.30f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "mix", "MIX",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.80f));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        "waveform", "WAVE",
        juce::StringArray { "Sine", "Triangle", "Bias-warped" }, 0));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        "bypass", "POWER", false));

    return layout;
}

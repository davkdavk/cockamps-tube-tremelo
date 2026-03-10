#pragma once

#include <JuceHeader.h>
#include <memory>

#include "PluginProcessor.h"

class TubeLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void setUiScale(float newScale) { uiScale = newScale; }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool isHovered, bool isDown) override;

private:
    float uiScale = 1.0f;
};

class InvisibleToggleLAF final : public juce::LookAndFeel_V4
{
public:
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override {}
};

class KnobRow final : public juce::Component
{
public:
    KnobRow(juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
            const juce::String& labelText, TubeLookAndFeel& laf);

    void setLabelHeight(int newHeight) { labelHeight = newHeight; }

    void resized() override;

private:
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    int labelHeight = 20;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KnobRow)
};

class WaveformButton final : public juce::Component
{
public:
    WaveformButton(juce::AudioProcessorValueTreeState& apvts,
                   const juce::String& labelText,
                   int buttonIndex,
                   const juce::String& paramId,
                   TubeLookAndFeel& laf);

    void resized() override;

private:
    juce::ToggleButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
    std::unique_ptr<juce::ParameterAttachment> parameterAttachment;
    int index = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformButton)
};

class TubeTremoloAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit TubeTremoloAudioProcessorEditor(TubeTremoloAudioProcessor& processor);
    ~TubeTremoloAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    TubeTremoloAudioProcessor& processor;
    TubeLookAndFeel laf;
    InvisibleToggleLAF invisibleLaf;

    KnobRow knobRate { processor.apvts, "rate", "RATE", laf };
    KnobRow knobDepth { processor.apvts, "depth", "DEPTH", laf };
    KnobRow knobBias { processor.apvts, "bias", "BIAS", laf };
    KnobRow knobMix { processor.apvts, "mix", "MIX", laf };

    WaveformButton buttonSine { processor.apvts, "SINE", 0, "waveform", laf };
    WaveformButton buttonTriangle { processor.apvts, "TRIANGLE", 1, "waveform", laf };
    WaveformButton buttonWarped { processor.apvts, "WARPED", 2, "waveform", laf };

    juce::ToggleButton powerToggle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TubeTremoloAudioProcessorEditor)
};

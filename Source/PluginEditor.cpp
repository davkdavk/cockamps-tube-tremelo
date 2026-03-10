#include "PluginEditor.h"

static juce::Colour colourFromHex(juce::uint32 value)
{
    return juce::Colour((juce::uint32) value);
}

void TubeLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                       juce::Slider&)
{
    const auto bounds = juce::Rectangle<float>((float) x, (float) y, (float) width, (float) height);
    const float inset = 6.0f * uiScale;
    const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f - inset;
    const auto centre = bounds.getCentre();

    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const auto body = juce::Colour(0xCC1A1208);
    const auto accent = colourFromHex(0xFFE8B85A);

    g.setColour(body);
    g.fillEllipse(centre.getX() - radius, centre.getY() - radius,
                  radius * 2.0f, radius * 2.0f);

    g.setColour(colourFromHex(0xFF5A4820));
    g.drawEllipse(centre.getX() - radius, centre.getY() - radius,
                  radius * 2.0f, radius * 2.0f, 1.5f * uiScale);

    const float arcRadius = radius + inset;
    juce::Path arc;
    arc.addArc(centre.getX() - arcRadius, centre.getY() - arcRadius,
               arcRadius * 2.0f, arcRadius * 2.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(colourFromHex(0xFF2A1E10));
    g.strokePath(arc, juce::PathStrokeType(2.5f * uiScale));

    juce::Path arcValue;
    arcValue.addArc(centre.getX() - arcRadius, centre.getY() - arcRadius,
                    arcRadius * 2.0f, arcRadius * 2.0f, rotaryStartAngle, angle, true);
    g.setColour(accent);
    g.strokePath(arcValue, juce::PathStrokeType(3.0f * uiScale));

    const float pointerAngle = angle - (juce::MathConstants<float>::pi * 0.5f);
    juce::Line<float> pointer(centre.getX(), centre.getY(),
                               centre.getX() + radius * std::cos(pointerAngle),
                               centre.getY() + radius * std::sin(pointerAngle));
    g.setColour(colourFromHex(0xFFFFD87F));
    g.drawLine(pointer, 2.0f * uiScale);
}

void TubeLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                       bool isHovered, bool)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(2.0f);
    const auto base = colourFromHex(0xFF1E160A);
    const auto border = colourFromHex(0xFF5A4820);
    const auto accent = colourFromHex(0xFFE8B85A);

    g.setColour(base);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(border);
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f * uiScale);

    if (button.getToggleState())
    {
        g.setColour(accent.withAlpha(isHovered ? 0.9f : 0.75f));
        g.fillRoundedRectangle(bounds.reduced(4.0f), 3.0f);
    }

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font("Courier New", 14.0f * uiScale, juce::Font::bold));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds(),
                     juce::Justification::centred, 1);
}

KnobRow::KnobRow(juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                 const juce::String& labelText, TubeLookAndFeel& laf)
{
    slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f,
                               true);
    slider.setLookAndFeel(&laf);

    label.setText(labelText, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, juce::Colours::white);
    label.setFont(juce::Font("Courier New", 9.0f, juce::Font::bold));

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider);

    addAndMakeVisible(slider);
    addAndMakeVisible(label);
}

void KnobRow::resized()
{
    auto bounds = getLocalBounds();
    auto labelArea = bounds.removeFromBottom(labelHeight).translated(0, -5);
    label.setBounds(labelArea);
    slider.setBounds(bounds);
}

WaveformButton::WaveformButton(juce::AudioProcessorValueTreeState& apvts,
                               const juce::String& labelText,
                               int buttonIndex,
                               const juce::String& paramId,
                               TubeLookAndFeel& laf)
    : index(buttonIndex)
{
    button.setButtonText(labelText);
    button.setClickingTogglesState(true);
    button.setLookAndFeel(&laf);
    button.setColour(juce::ToggleButton::textColourId, juce::Colours::white);

    if (auto* param = apvts.getParameter(paramId))
    {
        parameterAttachment = std::make_unique<juce::ParameterAttachment>(
            *param,
            [this](float value)
            {
                const int selection = (int) std::round(value);
                button.setToggleState(selection == index, juce::dontSendNotification);
            },
            nullptr);
        parameterAttachment->sendInitialUpdate();
    }

    button.onClick = [this, &apvts, paramId]
    {
        if (button.getToggleState())
        {
            if (auto* param = apvts.getParameter(paramId))
            {
                if (parameterAttachment)
                    parameterAttachment->setValueAsCompleteGesture((float) index);
                else
                    param->setValueNotifyingHost(param->convertTo0to1((float) index));
            }
        }
    };

    addAndMakeVisible(button);
}

void WaveformButton::resized()
{
    button.setBounds(getLocalBounds());
}

static constexpr float kUiScale = 0.6f;

TubeTremoloAudioProcessorEditor::TubeTremoloAudioProcessorEditor(TubeTremoloAudioProcessor& proc)
    : AudioProcessorEditor(&proc)
    , processor(proc)
{
    laf.setUiScale(kUiScale);
    setSize((int) std::round(1408.0f * kUiScale), (int) std::round(768.0f * kUiScale));

    powerToggle.setLookAndFeel(&invisibleLaf);
    powerToggle.setClickingTogglesState(true);
    powerToggle.onClick = [this] { repaint(); };
    powerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, "bypass", powerToggle);

    const int labelHeight = (int) std::round(20.0f * kUiScale);
    knobRate.setLabelHeight(labelHeight);
    knobDepth.setLabelHeight(labelHeight);
    knobBias.setLabelHeight(labelHeight);
    knobMix.setLabelHeight(labelHeight);

    addAndMakeVisible(knobRate);
    addAndMakeVisible(knobDepth);
    addAndMakeVisible(knobBias);
    addAndMakeVisible(knobMix);

    addAndMakeVisible(buttonSine);
    addAndMakeVisible(buttonTriangle);
    addAndMakeVisible(buttonWarped);

    addAndMakeVisible(powerToggle);
}

TubeTremoloAudioProcessorEditor::~TubeTremoloAudioProcessorEditor()
{
    powerToggle.setLookAndFeel(nullptr);
}

void TubeTremoloAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto image = juce::ImageCache::getFromMemory(BinaryData::TubeTremeloBG_png, BinaryData::TubeTremeloBG_pngSize);
    g.drawImage(image, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);

    const bool isPowered = processor.apvts.getRawParameterValue("bypass")->load() < 0.5f;

    const float imageWidth = 1380.0f;
    const float imageHeight = 752.0f;
    const float scaleX = (float) getWidth() / imageWidth;
    const float scaleY = (float) getHeight() / imageHeight;
    const float scaleR = juce::jmin(scaleX, scaleY);

    const float ledX = 1096.0f * scaleX;
    const float ledY = 629.0f * scaleY;
    const float ledW = 32.0f * scaleX;
    const float ledH = 32.0f * scaleY;

    if (isPowered)
    {
        g.setColour(juce::Colour(0xFFFFAA00).withAlpha(0.85f));
        g.fillEllipse(ledX, ledY, ledW, ledH);
        g.setColour(juce::Colour(0xFFFFAA00).withAlpha(0.25f));
        g.fillEllipse(ledX - 10.0f * scaleX, ledY - 10.0f * scaleY,
                      ledW + 20.0f * scaleX, ledH + 20.0f * scaleY);
    }
    else
    {
        g.setColour(juce::Colour(0xFF332200).withAlpha(0.85f));
        g.fillEllipse(ledX, ledY, ledW, ledH);
    }

    const float switchX = 1327.0f * scaleX;
    const float switchY = (isPowered ? 700.0f : 685.0f) * scaleY;
    g.setColour(juce::Colour(0xFF888888));
    g.fillRoundedRectangle(switchX - 7.0f * scaleX, switchY - 16.0f * scaleY,
                           14.0f * scaleX, 32.0f * scaleY, 4.0f * scaleR);
    g.setColour(juce::Colour(0xFF444444));
    g.drawRoundedRectangle(switchX - 7.0f * scaleX, switchY - 16.0f * scaleY,
                           14.0f * scaleX, 32.0f * scaleY, 4.0f * scaleR, 1.5f * scaleR);
}

void TubeTremoloAudioProcessorEditor::resized()
{
    const float imageWidth = 1380.0f;
    const float imageHeight = 752.0f;
    const float scaleX = (float) getWidth() / imageWidth;
    const float scaleY = (float) getHeight() / imageHeight;

    auto scale = [](float value) { return (int) std::round(value * kUiScale); };
    const int knobSize = scale(90.0f);
    const int knobHeight = knobSize + scale(20.0f);

    knobRate.setBounds(scale(400.0f) - knobSize / 2, scale(400.0f) - knobSize / 2, knobSize, knobHeight);
    knobDepth.setBounds(scale(550.0f) - knobSize / 2, scale(400.0f) - knobSize / 2, knobSize, knobHeight);
    knobBias.setBounds(scale(700.0f) - knobSize / 2, scale(400.0f) - knobSize / 2, knobSize, knobHeight);
    knobMix.setBounds(scale(850.0f) - knobSize / 2, scale(400.0f) - knobSize / 2, knobSize, knobHeight);

    buttonSine.setBounds(scale(450.0f), scale(520.0f), scale(120.0f), scale(36.0f));
    buttonTriangle.setBounds(scale(600.0f), scale(520.0f), scale(120.0f), scale(36.0f));
    buttonWarped.setBounds(scale(750.0f), scale(520.0f), scale(120.0f), scale(36.0f));

    powerToggle.setBounds((int) std::round(1310.0f * scaleX),
                          (int) std::round(685.0f * scaleY),
                          (int) std::round(50.0f * scaleX),
                          (int) std::round(60.0f * scaleY));
}

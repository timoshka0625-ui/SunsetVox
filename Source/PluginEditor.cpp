#include "PluginEditor.h"

SunsetVocalAudioProcessorEditor::SunsetVocalAudioProcessorEditor (SunsetVocalAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    const auto& presets = SunsetVocalAudioProcessor::getPresets();
    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
        presetBox.addItem (presets[static_cast<size_t> (i)].name, i + 1);

    presetBox.setSelectedId (audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        audioProcessor.setCurrentProgram (presetBox.getSelectedId() - 1);
    };
    presetBox.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0x662B1D34));
    presetBox.setColour (juce::ComboBox::outlineColourId,    juce::Colour (0x88FFD0C8));
    presetBox.setColour (juce::ComboBox::textColourId,       juce::Colours::white);
    addAndMakeVisible (presetBox);

    setupKnob (compSlider,   compLabel,   "COMP");
    setupKnob (warmthSlider, warmthLabel, "WARMTH");
    setupKnob (spaceSlider,  spaceLabel,  "SPACE");
    setupKnob (mixSlider,    mixLabel,    "MIX");

    compAttachment   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "comp",   compSlider);
    warmthAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "warmth", warmthSlider);
    spaceAttachment  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "space",  spaceSlider);
    mixAttachment    = std::make_unique<SliderAttachment> (audioProcessor.apvts, "mix",    mixSlider);

    setSize (640, 380);
}

void SunsetVocalAudioProcessorEditor::setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& text)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 58, 18);
    slider.setColour (juce::Slider::rotarySliderFillColourId,    juce::Colour (0xFFFF9BB3));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0x55FFFFFF));
    slider.setColour (juce::Slider::thumbColourId,               juce::Colour (0xFFFFE5B4));
    slider.setColour (juce::Slider::textBoxTextColourId,         juce::Colours::white);
    slider.setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, juce::Colour (0xFFFCE8E6));
    label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    addAndMakeVisible (label);
}

void SunsetVocalAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float w = bounds.getWidth();
    const float h = bounds.getHeight();
    const float horizonY = h * 0.52f;
    const float shoreY   = h * 0.78f;

    juce::ColourGradient sky (juce::Colour (0xFF3E2B5C), 0.0f, 0.0f,
                              juce::Colour (0xFFFF9AA2), 0.0f, horizonY, false);
    sky.addColour (0.45, juce::Colour (0xFFCC6B99));
    sky.addColour (0.82, juce::Colour (0xFFFFB5A7));
    g.setGradientFill (sky);
    g.fillRect (0.0f, 0.0f, w, horizonY);

    const float sunR = 52.0f;
    const float sunX = w * 0.5f;
    const float sunY = horizonY - 12.0f;
    g.setColour (juce::Colour (0x44FFE0B5));
    g.fillEllipse (sunX - sunR * 1.45f, sunY - sunR * 1.45f, sunR * 2.9f, sunR * 2.9f);
    g.setColour (juce::Colour (0xFFFFE5CC));
    g.fillEllipse (sunX - sunR, sunY - sunR, sunR * 2.0f, sunR * 2.0f);

    juce::ColourGradient sea (juce::Colour (0xFFE58BA0), 0.0f, horizonY,
                              juce::Colour (0xFF4A587E), 0.0f, shoreY, false);
    g.setGradientFill (sea);
    g.fillRect (0.0f, horizonY, w, shoreY - horizonY);

    g.setColour (juce::Colour (0x55FFE5CC));
    g.fillRoundedRectangle (sunX - 42.0f, horizonY + 8.0f, 84.0f, 5.0f, 2.5f);
    g.fillRoundedRectangle (sunX - 28.0f, horizonY + 22.0f, 56.0f, 4.0f, 2.0f);

    juce::ColourGradient sand (juce::Colour (0xFFD8A48F), 0.0f, shoreY,
                               juce::Colour (0xFF8C5E58), 0.0f, h, false);
    g.setGradientFill (sand);
    g.fillRect (0.0f, shoreY, w, h - shoreY);

    juce::Rectangle<float> panel (28.0f, 88.0f, w - 56.0f, h - 118.0f);
    g.setColour (juce::Colour (0x3D1F1426));
    g.fillRoundedRectangle (panel, 18.0f);
    g.setColour (juce::Colour (0x55FFD6D6));
    g.drawRoundedRectangle (panel, 18.0f, 1.2f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("SUNSET VOCAL", 32, 24, 240, 32, juce::Justification::left);
    g.setColour (juce::Colour (0xCCFFE0DC));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("INDIE TAPE CHAIN", 34, 52, 200, 18, juce::Justification::left);
}

void SunsetVocalAudioProcessorEditor::resized()
{
    presetBox.setBounds (getWidth() - 220, 30, 190, 30);

    const int knobSize = 108;
    const int labelH   = 22;
    const int startX   = 56;
    const int gap      = 32;
    const int y        = 152;

    compLabel.setBounds   (startX, y - 26, knobSize, labelH);
    compSlider.setBounds  (startX, y,      knobSize, knobSize);

    warmthLabel.setBounds (startX + (knobSize + gap), y - 26, knobSize, labelH);
    warmthSlider.setBounds(startX + (knobSize + gap), y,      knobSize, knobSize);

    spaceLabel.setBounds  (startX + (knobSize + gap) * 2, y - 26, knobSize, labelH);
    spaceSlider.setBounds (startX + (knobSize + gap) * 2, y,      knobSize, knobSize);

    mixLabel.setBounds    (startX + (knobSize + gap) * 3, y - 26, knobSize, labelH);
    mixSlider.setBounds   (startX + (knobSize + gap) * 3, y,      knobSize, knobSize);
}

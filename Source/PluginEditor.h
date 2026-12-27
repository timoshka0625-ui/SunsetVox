#pragma once
#include "PluginProcessor.h"

class SunsetVocalAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SunsetVocalAudioProcessorEditor (SunsetVocalAudioProcessor&);
    ~SunsetVocalAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    SunsetVocalAudioProcessor& audioProcessor;

    juce::ComboBox presetBox;
    juce::Slider compSlider, warmthSlider, spaceSlider, mixSlider;
    juce::Label  compLabel, warmthLabel, spaceLabel, mixLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> compAttachment, warmthAttachment, spaceAttachment, mixAttachment;

    void setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& text);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SunsetVocalAudioProcessorEditor)
};

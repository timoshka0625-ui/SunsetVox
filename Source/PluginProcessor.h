#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>

class SunsetVocalAudioProcessor : public juce::AudioProcessor
{
public:
    SunsetVocalAudioProcessor();
    ~SunsetVocalAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.8; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    struct Preset
    {
        const char* name;
        float comp;
        float warmth;
        float space;
        float mix;

        float hpfHz;
        float lowShelfDb;
        float midPeakDb;
        float highShelfDb;
        float flangerMix;
        float flangerRateHz;
        float flangerFeedback;
    };

    static const std::array<Preset, 6>& getPresets();

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateEqCoefficients (const Preset& preset);

    int currentPresetIndex = 0;
    double currentSampleRate = 44100.0;

    using FilterDuplicator = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                                          juce::dsp::IIR::Coefficients<float>>;
    FilterDuplicator hpFilter;
    FilterDuplicator lowShelfFilter;
    FilterDuplicator midPeakFilter;
    FilterDuplicator highShelfFilter;

    juce::dsp::Compressor<float> compressor;
    juce::dsp::Reverb reverb;

    std::vector<std::vector<float>> flangerBuffer;
    int flangerWritePos = 0;
    float flangerPhase = 0.0f;

    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> spaceBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SunsetVocalAudioProcessor)
};

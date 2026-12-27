#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

const std::array<SunsetVocalAudioProcessor::Preset, 6>& SunsetVocalAudioProcessor::getPresets()
{
    static const std::array<Preset, 6> presets = {{
        { "Bedroom Tape",     0.45f, 0.58f,  0.35f, 0.78f, 115.0f, -1.5f,  1.5f, -3.5f, 0.14f, 0.18f,  0.22f },
        { "Sunny Slapback",   0.35f, 0.35f,  0.25f, 0.72f, 130.0f, -2.0f,  2.5f, -1.0f, 0.08f, 0.25f,  0.12f },
        { "Late Pier Reverb", 0.55f, 0.40f,  0.75f, 0.85f, 105.0f, -1.0f,  0.5f, -2.0f, 0.20f, 0.14f,  0.28f },
        { "Flanger Dream",    0.42f, 0.48f,  0.58f, 0.82f, 120.0f, -2.5f,  1.0f, -1.5f, 0.52f, 0.22f,  0.55f },
        { "Lo-Fi Telephone",  0.65f, 0.72f,  0.22f, 0.80f, 320.0f, -6.0f,  4.5f, -7.5f, 0.18f, 0.30f,  0.25f },
        { "Dry Demo",         0.20f, 0.15f,  0.08f, 0.50f,  90.0f,  0.0f,  0.0f,  0.0f, 0.00f, 0.15f,  0.00f }
    }};
    return presets;
}

SunsetVocalAudioProcessor::SunsetVocalAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout SunsetVocalAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "comp", 1 }, "Comp", 0.0f, 1.0f, 0.45f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "warmth", 1 }, "Warmth", 0.0f, 1.0f, 0.58f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "space", 1 }, "Space", 0.0f, 1.0f, 0.35f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "mix", 1 }, "Mix", 0.0f, 1.0f, 0.78f));

    return { params.begin(), params.end() };
}

void SunsetVocalAudioProcessor::updateEqCoefficients (const Preset& p)
{
    const float lowGain  = juce::Decibels::decibelsToGain (p.lowShelfDb);
    const float midGain  = juce::Decibels::decibelsToGain (p.midPeakDb);
    const float highGain = juce::Decibels::decibelsToGain (p.highShelfDb);

    *hpFilter.state        = *juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, p.hpfHz, 0.707f);
    *lowShelfFilter.state  = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (currentSampleRate, 220.0f, 0.707f, lowGain);
    *midPeakFilter.state   = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, 1400.0f, 1.1f, midGain);
    *highShelfFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (currentSampleRate, 6500.0f, 0.707f, highGain);
}

void SunsetVocalAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32> (getTotalNumOutputChannels());

    hpFilter.prepare (spec);
    lowShelfFilter.prepare (spec);
    midPeakFilter.prepare (spec);
    highShelfFilter.prepare (spec);
    updateEqCoefficients (getPresets()[static_cast<size_t> (currentPresetIndex)]);

    compressor.prepare (spec);
    compressor.setAttack (18.0f);
    compressor.setRelease (140.0f);

    reverb.prepare (spec);

    const int numCh = juce::jmax (1, getTotalNumOutputChannels());
    const int maxDelaySamples = static_cast<int> (sampleRate * 0.05) + 8;
    flangerBuffer.assign (static_cast<size_t> (numCh), std::vector<float> (static_cast<size_t> (maxDelaySamples), 0.0f));
    flangerWritePos = 0;
    flangerPhase = 0.0f;

    dryBuffer.setSize (getTotalNumOutputChannels(), samplesPerBlock);
    spaceBuffer.setSize (getTotalNumOutputChannels(), samplesPerBlock);
}

void SunsetVocalAudioProcessor::releaseResources() {}

bool SunsetVocalAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void SunsetVocalAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    const auto& preset = getPresets()[static_cast<size_t> (currentPresetIndex)];

    const float compAmt   = apvts.getRawParameterValue ("comp")->load();
    const float warmthAmt = apvts.getRawParameterValue ("warmth")->load();
    const float spaceAmt  = apvts.getRawParameterValue ("space")->load();
    const float mixAmt    = apvts.getRawParameterValue ("mix")->load();

    dryBuffer.setSize (numChannels, numSamples, false, false, true);
    dryBuffer.makeCopyOf (buffer, true);

    juce::dsp::AudioBlock<float> block (buffer);
    hpFilter.process (juce::dsp::ProcessContextReplacing<float> (block));
    lowShelfFilter.process (juce::dsp::ProcessContextReplacing<float> (block));
    midPeakFilter.process (juce::dsp::ProcessContextReplacing<float> (block));
    highShelfFilter.process (juce::dsp::ProcessContextReplacing<float> (block));

    const float drive = 1.0f + warmthAmt * 3.2f;
    const float norm  = std::tanh (drive);
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            const float x = data[i] * drive;
            data[i] = std::tanh (x) / norm;
        }
    }

    compressor.setThreshold (-8.0f - compAmt * 18.0f);
    compressor.setRatio (1.6f + compAmt * 3.4f);
    compressor.process (juce::dsp::ProcessContextReplacing<float> (block));

    const int delayLen = static_cast<int> (flangerBuffer[0].size());
    const float flMix = juce::jlimit (0.0f, 0.85f, preset.flangerMix * (0.4f + spaceAmt * 0.9f));
    const float baseDelayMs = 2.0f;
    const float depthMs = 3.5f + spaceAmt * 4.0f;
    const float phaseInc = static_cast<float> (juce::MathConstants<double>::twoPi * preset.flangerRateHz / currentSampleRate);

    for (int i = 0; i < numSamples; ++i)
    {
        flangerPhase += phaseInc;
        if (flangerPhase >= juce::MathConstants<float>::twoPi)
            flangerPhase -= juce::MathConstants<float>::twoPi;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float phaseOffset = (ch == 1) ? 0.6f : 0.0f;
            const float lfo = 0.5f * (1.0f + std::sin (flangerPhase + phaseOffset));
            const float delaySamples = static_cast<float> ((baseDelayMs + lfo * depthMs) * 0.001 * currentSampleRate);

            float readPos = static_cast<float> (flangerWritePos) - delaySamples;
            while (readPos < 0.0f)
                readPos += static_cast<float> (delayLen);

            const int idx0 = static_cast<int> (readPos) % delayLen;
            const int idx1 = (idx0 + 1) % delayLen;
            const float frac = readPos - static_cast<float> (static_cast<int> (readPos));

            auto& line = flangerBuffer[static_cast<size_t> (ch % static_cast<int> (flangerBuffer.size()))];
            const float delayed = line[static_cast<size_t> (idx0)] * (1.0f - frac)
                                + line[static_cast<size_t> (idx1)] * frac;

            float* samplePtr = buffer.getWritePointer (ch) + i;
            const float drySample = *samplePtr;
            line[static_cast<size_t> (flangerWritePos)] = juce::jlimit (-1.5f, 1.5f, drySample + delayed * preset.flangerFeedback);
            *samplePtr = drySample * (1.0f - flMix * 0.5f) + delayed * flMix;
        }

        flangerWritePos = (flangerWritePos + 1) % delayLen;
    }

    juce::dsp::Reverb::Parameters revParams;
    revParams.roomSize = 0.25f + spaceAmt * 0.65f;
    revParams.damping  = 0.58f + (1.0f - spaceAmt) * 0.22f;
    revParams.wetLevel = 0.16f + spaceAmt * 0.54f;
    revParams.dryLevel = 0.0f;
    revParams.width    = 0.90f;
    reverb.setParameters (revParams);

    spaceBuffer.setSize (numChannels, numSamples, false, false, true);
    spaceBuffer.makeCopyOf (buffer, true);
    juce::dsp::AudioBlock<float> spaceBlock (spaceBuffer);
    reverb.process (juce::dsp::ProcessContextReplacing<float> (spaceBlock));

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* out = buffer.getWritePointer (ch);
        const auto* wetSpace = spaceBuffer.getReadPointer (ch);
        const auto* dry = dryBuffer.getReadPointer (ch);

        for (int i = 0; i < numSamples; ++i)
        {
            const float processed = out[i] + wetSpace[i] * spaceAmt * 0.65f;
            out[i] = dry[i] * (1.0f - mixAmt) + processed * mixAmt;
        }
    }
}

int SunsetVocalAudioProcessor::getNumPrograms() { return static_cast<int> (getPresets().size()); }
int SunsetVocalAudioProcessor::getCurrentProgram() { return currentPresetIndex; }

void SunsetVocalAudioProcessor::setCurrentProgram (int index)
{
    const auto& presets = getPresets();
    if (index < 0 || index >= static_cast<int> (presets.size()))
        return;

    currentPresetIndex = index;
    const auto& p = presets[static_cast<size_t> (index)];

    auto setParam = [this] (const char* id, float val)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (val));
    };

    setParam ("comp",   p.comp);
    setParam ("warmth", p.warmth);
    setParam ("space",  p.space);
    setParam ("mix",    p.mix);

    updateEqCoefficients (p);
}

const juce::String SunsetVocalAudioProcessor::getProgramName (int index)
{
    const auto& presets = getPresets();
    if (index >= 0 && index < static_cast<int> (presets.size()))
        return presets[static_cast<size_t> (index)].name;
    return {};
}

void SunsetVocalAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetIndex", currentPresetIndex, nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SunsetVocalAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState && xmlState->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xmlState);
        currentPresetIndex = juce::jlimit (0, getNumPrograms() - 1, static_cast<int> (tree.getProperty ("presetIndex", 0)));
        apvts.replaceState (tree);
        updateEqCoefficients (getPresets()[static_cast<size_t> (currentPresetIndex)]);
    }
}

juce::AudioProcessorEditor* SunsetVocalAudioProcessor::createEditor()
{
    return new SunsetVocalAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SunsetVocalAudioProcessor();
}

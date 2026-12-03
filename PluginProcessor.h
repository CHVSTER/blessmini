#include "PluginProcessor.h"
#include "PluginEditor.h"

BlessMiniAudioProcessor::BlessMiniAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    for (auto& s : waveform)
        s.store (0.0f);
}

void BlessMiniAudioProcessor::prepareToPlay (double, int)
{
    lowPassState = 0.0f;
}

void BlessMiniAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    if (numSamples == 0 || totalNumInputChannels == 0)
        return;

    const float* left  = buffer.getReadPointer (0);
    const float* right = totalNumInputChannels > 1 ? buffer.getReadPointer (1) : left;

    float lowAcc = 0.0f;
    float highAcc = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float mono = 0.5f * (left[i] + right[i]);

        lowPassState += 0.05f * (mono - lowPassState);
        float highPass = mono - lowPassState;

        lowAcc  += lowPassState * lowPassState;
        highAcc += highPass * highPass;

        if (i % 2 == 0)
        {
            waveform[writeIndex].store (mono, std::memory_order_relaxed);
            writeIndex = (writeIndex + 1) % scopeSize;
        }
    }

    float rmsLow  = std::sqrt (lowAcc / (float) numSamples);
    float rmsHigh = std::sqrt (highAcc / (float) numSamples);

    lowEnergy.store  (std::max (rmsLow,  lowEnergy.load()  * 0.85f));
    highEnergy.store (std::max (rmsHigh, highEnergy.load() * 0.85f));
}

juce::AudioProcessorEditor* BlessMiniAudioProcessor::createEditor()
{
    return new BlessMiniAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BlessMiniAudioProcessor();
}
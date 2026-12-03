#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>

class BlessMiniAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit BlessMiniAudioProcessorEditor (BlessMiniAudioProcessor&);
    ~BlessMiniAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void spawnFragments (float x, float y, int count, float force, int colorType);
    void drawPixelRect (juce::Graphics& g, float x, float y, float size, int pixelStep, juce::Colour col);
    juce::Colour getStyleColour (int styleIdx, int variant) const;

    struct Fragment
    {
        float x = 0.0f;
        float y = 0.0f;
        float vx = 0.0f;
        float vy = 0.0f;
        float size = 6.0f;
        float life = 1.0f;
        int colorType = 0;
    };

    BlessMiniAudioProcessor& audioProcessor;
    std::vector<Fragment> fragments;
    juce::Random rng;

    float phase = 0.0f;
    float prevLow = 0.0f;
    float prevHigh = 0.0f;
    int currentStyle = 0;
    bool isMiniMode = false;

    juce::Slider sensSlider;
    juce::Slider shatterSlider;
    juce::Slider pixelSlider;

    juce::Label sensLabel;
    juce::Label shatterLabel;
    juce::Label pixelLabel;

    juce::TextButton styleButton;
    juce::TextButton miniButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessorEditor)
};

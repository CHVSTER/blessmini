#include "PluginEditor.h"

BlessMiniAudioProcessorEditor::BlessMiniAudioProcessorEditor (BlessMiniAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (420, 420);
    startTimerHz (60);
}

void BlessMiniAudioProcessorEditor::timerCallback()
{
    float high = audioProcessor.highEnergy.load();
    phase += 0.03f + high * 0.25f;
    repaint();
}

void BlessMiniAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto center = bounds.getCentre();

    g.fillAll (juce::Colour::fromRGB (12, 12, 18));

    float low  = juce::jlimit (0.0f, 1.0f, audioProcessor.lowEnergy.load() * 3.5f);
    float high = juce::jlimit (0.0f, 1.0f, audioProcessor.highEnergy.load() * 5.0f);

    float outerRadius = 70.0f + low * 110.0f;
    juce::Colour glowColor = juce::Colour::fromHSV (std::fmod (phase * 0.05f, 1.0f), 0.75f, 0.9f, 0.25f);
    g.setColour (glowColor);
    g.fillEllipse (center.x - outerRadius, center.y - outerRadius, outerRadius * 2.0f, outerRadius * 2.0f);

    juce::Path melodyShape;
    const int numPoints = BlessMiniAudioProcessor::scopeSize;
    const float baseRadius = 85.0f + low * 40.0f;

    for (int i = 0; i < numPoints; ++i)
    {
        float angle = juce::MathConstants<float>::twoPi * ((float) i / (float) numPoints) + phase;
        float sample = audioProcessor.waveform[i].load (std::memory_order_relaxed);

        float harmonic = std::sin (angle * 5.0f + phase * 2.0f) * (high * 25.0f);
        float r = baseRadius + (sample * 130.0f) + harmonic;

        float x = center.x + std::cos (angle) * r;
        float y = center.y + std::sin (angle) * r;

        if (i == 0)
            melodyShape.startNewSubPath (x, y);
        else
            melodyShape.lineTo (x, y);
    }
    melodyShape.closeSubPath();

    juce::Colour lineColor = juce::Colour::fromHSV (std::fmod (phase * 0.05f + 0.15f, 1.0f), 0.85f, 1.0f, 0.95f);
    g.setColour (lineColor);
    g.strokePath (melodyShape, juce::PathStrokeType (2.5f + low * 3.0f));

    juce::Path innerWeb;
    int petals = 8;
    for (int i = 0; i <= petals * 16; ++i)
    {
        float t = (float) i / (float) (petals * 16) * juce::MathConstants<float>::twoPi;
        float r = (30.0f + high * 65.0f) * std::cos (petals * 0.5f * t + phase);
        float x = center.x + std::cos (t - phase * 0.5f) * r;
        float y = center.y + std::sin (t - phase * 0.5f) * r;

        if (i == 0) innerWeb.startNewSubPath (x, y);
        else        innerWeb.lineTo (x, y);
    }
    g.setColour (juce::Colours::white.withAlpha (0.35f + high * 0.5f));
    g.strokePath (innerWeb, juce::PathStrokeType (1.5f));

    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.setFont (14.0f);
    g.drawText ("blessmini", bounds.reduced (14.0f), juce::Justification::bottomRight);
}
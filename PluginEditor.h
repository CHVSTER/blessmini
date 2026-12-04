#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>
#include <array>

class Y2KLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
};

class BlessMiniAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit BlessMiniAudioProcessorEditor (BlessMiniAudioProcessor&);
    ~BlessMiniAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void switchMode (int newMode);
    void initVoxelSphere();

    // --- Режим 1: 3D Воксельный шар ---
    struct Voxel
    {
        float hx, hy, hz; // Домашняя позиция на сфере
        float x, y, z;    // Текущая позиция
        float vx, vy, vz; // Скорость разлета
        float size;
        int shade;
    };
    std::vector<Voxel> voxels;
    float rotX = 0.0f, rotY = 0.0f;

    // --- Режим 2: Плавные линии из ниоткуда ---
    struct AetherRibbon
    {
        float angle;
        float speed;
        float curveFreq;
        float life;
        float maxLen;
        float hue;
        float thickness;
    };
    std::vector<AetherRibbon> ribbons;

    // --- Режим 3: 4 пушки с краской ---
    struct PaintDrop
    {
        float x, y;
        float vx, vy;
        float radius;
        float life;
        bool splatted;
        juce::Colour colour;
    };
    std::vector<PaintDrop> paintDrops;
    std::array<float, 4> cannonRecoil { 0.0f, 0.0f, 0.0f, 0.0f };
    int cannonTurn = 0;

    // --- Режим 4: Хромированное колесо с шипами ---
    float wheelAngle = 0.0f;
    static constexpr int numSpikes = 24;
    std::array<float, numSpikes> spikeLengths {};

    BlessMiniAudioProcessor& audioProcessor;
    Y2KLookAndFeel y2kLnf;
    juce::Random rng;

    float phase = 0.0f;
    float prevLow = 0.0f;
    float prevHigh = 0.0f;
    int currentMode = 0;
    bool isMiniMode = false;

    // Индивидуальные значения 3 ручек для каждого из 4 режимов
    std::array<std::array<double, 3>, 4> modeKnobValues {{
        { 1.3, 1.2, 0.85 }, // 01 VOXEL ORB: SENS, BLAST, MAGNET
        { 1.3, 1.1, 1.20 }, // 02 AETHER FLOW: SENS, FLOW, CURL
        { 1.3, 1.2, 1.10 }, // 03 CHROMA CANNONS: SENS, RATE, SPLAT
        { 1.3, 1.2, 1.00 }  // 04 CHROME WHEEL: SENS, SPIKES, RPM
    }};

    juce::Slider knob1, knob2, knob3;
    juce::Label label1, label2, label3;
    juce::TextButton modeButton;
    juce::TextButton miniButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessorEditor)
};

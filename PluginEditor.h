#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>
#include <array>

class Y2KLiquidLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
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
    void initBrickWall();
    void drawLiquidChromeFrame (juce::Graphics& g, juce::Rectangle<float> bounds, float low, float high);

    struct Voxel
    {
        float hx, hy, hz;
        float x, y, z;
        float vx, vy, vz;
        float size;
        int shade;
    };
    std::vector<Voxel> voxels;
    float rotX = 0.0f, rotY = 0.0f;

    struct KaleidoPattern
    {
        float radius;
        float rotation;
        float rotSpeed;
        int petals;
        int maurerStep;
        float life;
        float hue;
        int styleType;
    };
    std::vector<KaleidoPattern> patterns;

    struct Rocket
    {
        float x, y;
        float vx, vy;
        float targetX, targetY;
        float hue;
        std::vector<juce::Point<float>> trail;
    };
    struct Spark
    {
        float x, y;
        float vx, vy;
        float life;
        float size;
        juce::Colour colour;
    };
    std::vector<Rocket> rockets;
    std::vector<Spark> sparks;
    std::array<float, 4> batteryRecoil { 0.0f, 0.0f, 0.0f, 0.0f };
    int batteryTurn = 0;

    struct Brick
    {
        float normX, normY, normW, normH;
        bool isLetterBless;
        float damage;
        float hitFlash;
    };
    struct Debris
    {
        float x, y, vx, vy, rot, vrot, size, life;
        bool isBrassShell;
        juce::Colour col;
    };
    struct BulletTracer
    {
        float x1, y1, x2, y2, life;
    };
    std::vector<Brick> bricks;
    std::vector<Debris> debris;
    std::vector<BulletTracer> tracers;
    float uziRecoil = 0.0f;
    float uziAimX = 0.5f, uziAimY = 0.5f;
    float muzzleFlash = 0.0f;
    int shotCooldown = 0;

    BlessMiniAudioProcessor& audioProcessor;
    Y2KLiquidLookAndFeel y2kLnf;
    juce::Random rng;

    float phase = 0.0f;
    float prevLow = 0.0f;
    float prevHigh = 0.0f;
    int currentMode = 0;
    bool isMiniMode = false;

    std::array<std::array<double, 4>, 4> modeKnobValues {{
        { 1.0, 0.25, 0.0, 1.2 },
        { 1.0, 0.45, 0.0, 1.3 },
        { 1.0, 0.35, 0.0, 1.3 },
        { 1.0, 0.20, 0.0, 1.4 }
    }};

    juce::Slider knob1, knob2, knob3, knob4;
    juce::Label label1, label2, label3, label4;
    juce::Label valLabel1, valLabel2, valLabel3, valLabel4;
    juce::TextButton modeButton;
    juce::TextButton miniButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessorEditor)
};

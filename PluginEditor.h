#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>
#include <array>
#include <cmath>

struct Vec3
{
    float x = 0.0f, y = 0.0f, z = 0.0f;
    Vec3 operator+ (const Vec3& o) const { return { x + o.x, y + o.y, z + o.z }; }
    Vec3 operator- (const Vec3& o) const { return { x - o.x, y - o.y, z - o.z }; }
    Vec3 operator* (float s) const       { return { x * s,   y * s,   z * s }; }
    Vec3 operator/ (float s) const       { return { x / s,   y / s,   z / s }; }
    Vec3& operator+= (const Vec3& o)     { x += o.x; y += o.y; z += o.z; return *this; }
    float length() const                 { return std::sqrt (x * x + y * y + z * z); }
};

class MonochromeCalligraphyLookAndFeel : public juce::LookAndFeel_V4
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
    void initGlassPrism();
    void initBrickWall (int phraseIndex);
    void drawMonochromeLiquidFrame (juce::Graphics& g, juce::Rectangle<float> bounds, float low, float high);
    void drawChibiGirl (juce::Graphics& g, float x, float y, float scale, bool facingRight, float throwAnim, bool pixelMode, float alpha);

    struct PrismShard
    {
        std::array<Vec3, 3> homeVerts;
        Vec3 centerHome, offset, vel, rot, vrot;
        float reflectivity;
    };
    std::vector<PrismShard> shards;
    float prismRotY = 0.0f, prismRotX = 0.25f;

    struct ChibiSticker
    {
        float x, y, vx, vy, size, targetSize, rotation, rotSpeed, life, seed;
        int shapeType; // 0=собачка, 1=котик, 2=звезда, 3=сердечко, 4=крест, 5=спираль, 6=молния
        juce::Colour colour;
    };
    std::vector<ChibiSticker> stickers;
    float chibiThrowLeft = 0.0f, chibiThrowRight = 0.0f;
    bool nextThrowLeft = true;

    struct Rocket
    {
        float x, y, vx, vy, hue;
        int team;
        std::vector<juce::Point<float>> trail;
    };
    struct Spark
    {
        float x, y, vx, vy, life, size;
        juce::Colour colour;
    };
    struct Shockwave
    {
        float x, y, radius, maxRadius, life;
    };
    std::vector<Rocket> rockets;
    std::vector<Spark> sparks;
    std::vector<Shockwave> shockwaves;
    std::array<float, 4> batteryRecoil { 0.0f, 0.0f, 0.0f, 0.0f };
    float collisionPulse = 0.0f;
    int batteryTurn = 0;

    struct Brick
    {
        float normX, normY, normW, normH;
        bool isLetter;
        float damage, hitFlash, shadeVar;
    };
    struct Debris
    {
        float x, y, vx, vy, rot, vrot, size, life;
        int kind;
        juce::Colour col;
    };
    struct BulletTracer
    {
        float x1, y1, x2, y2, life;
    };
    std::vector<Brick> bricks;
    std::vector<Debris> debris;
    std::vector<BulletTracer> tracers;
    int currentPhraseIndex = 0;
    float uziRecoil = 0.0f, uziAimX = 0.5f, uziAimY = 0.5f, muzzleFlash = 0.0f;
    int shotCooldown = 0;

    BlessMiniAudioProcessor& audioProcessor;
    MonochromeCalligraphyLookAndFeel monoLnf;
    juce::Random rng;

    float phase = 0.0f, prevLow = 0.0f, prevHigh = 0.0f;
    int currentMode = 0;
    bool isMiniMode = false;
    float modeTransitionAnim = 1.0f;
    std::array<float, 4> smoothKnobPos { 0.5f, 0.25f, 0.5f, 0.35f };

    std::array<std::array<double, 4>, 4> modeKnobValues {{
        { 1.0, 0.20, 0.0, 0.45 },
        { 1.0, 0.30, 0.0, 0.00 },
        { 1.0, 0.25, 0.0, 0.80 },
        { 1.0, 0.15, 0.0, 0.00 }
    }};

    juce::Slider knob1, knob2, knob3, knob4;
    juce::Label label1, label2, label3, label4;
    juce::Label valLabel1, valLabel2, valLabel3, valLabel4;
    juce::TextButton modeButton, miniButton;
    juce::TextButton phraseBtn1, phraseBtn2, phraseBtn3;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessorEditor)
};

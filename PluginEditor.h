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
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class BlessMiniAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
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
    void initBulletWall (const juce::String& text);
    void drawMonochromeLiquidFrame (juce::Graphics& g, juce::Rectangle<float> bounds, float low, float high);
    void drawChibiGirl (juce::Graphics& g, float x, float y, float scale, bool facingRight, float throwAnim, bool pixelMode, float alpha);

    // Mode 1: Glass Prism + Shockwaves
    struct PrismShard { std::array<Vec3, 3> homeVerts; Vec3 centerHome, offset, vel, rot, vrot; float reflectivity; };
    struct PrismWave { float radius, maxRadius, life; };
    std::vector<PrismShard> shards;
    std::vector<PrismWave> prismWaves;
    float prismRotY = 0.0f, prismRotX = 0.25f;

    // Mode 2: Chibi Stickers + Golden Rare + Bounce
    struct ChibiSticker { float x, y, vx, vy, size, targetSize, rotation, rotSpeed, life; int shapeType; bool isGolden; juce::Colour colour; };
    std::vector<ChibiSticker> stickers;
    float chibiThrowLeft = 0.0f, chibiThrowRight = 0.0f, chibiBounce = 0.0f;
    bool nextThrowLeft = true;

    // Mode 3: Sky Clash + Smoke + Screen Shake + Ricochet Sparks
    struct Rocket { float x, y, vx, vy, hue; int team; std::vector<juce::Point<float>> trail; };
    struct SmokePuff { float x, y, vx, vy, radius, life; };
    struct Spark { float x, y, vx, vy, life, size; juce::Colour colour; };
    struct Shockwave { float x, y, radius, maxRadius, life; };
    std::vector<Rocket> rockets;
    std::vector<SmokePuff> smokePuffs;
    std::vector<Spark> sparks;
    std::vector<Shockwave> shockwaves;
    std::array<float, 4> batteryRecoil { 0.0f, 0.0f, 0.0f, 0.0f };
    float collisionPulse = 0.0f, shakeTime = 0.0f;
    int batteryTurn = 0;

    // Mode 4: Uzi Wall (Bullet Holes + White/Red Color + Custom Text)
    struct BulletHoleTarget
    {
        float normX, normY, radius, seed;
        bool shot;
        float flash;
        std::array<float, 5> crackAngles;
        std::array<float, 5> crackLengths;
    };
    struct Debris { float x, y, vx, vy, rot, vrot, size, life; int kind; juce::Colour col; };
    struct BulletTracer { float x1, y1, x2, y2, life; };
    std::vector<BulletHoleTarget> bulletTargets;
    std::vector<Debris> debris;
    std::vector<BulletTracer> tracers;
    int wallColorMode = 0; // 0 = White, 1 = Red
    float uziRecoil = 0.0f, uziAimX = 0.5f, uziAimY = 0.5f, muzzleFlash = 0.0f;
    int shotCooldown = 0;

    BlessMiniAudioProcessor& audioProcessor;
    MonochromeCalligraphyLookAndFeel monoLnf;
    juce::Random rng;

    float phase = 0.0f, prevLow = 0.0f, prevHigh = 0.0f;
    int currentMode = 0;
    bool isMiniMode = false;
    float modeTransitionAnim = 1.0f;
    std::array<float, 4> smoothKnobPos { 0.5f, 0.25f, 0.5f, 0.45f };

    juce::Slider knob1, knob2, knob3, knob4;
    juce::Label label1, label2, label3, label4;
    juce::Label valLabel1, valLabel2, valLabel3, valLabel4;
    juce::TextButton modeButton, miniButton;
    juce::TextEditor wallTextEditor;
    juce::TextButton colorWhiteBtn, colorRedBtn, clearWallBtn;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> att1, att2, att3, att4;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessorEditor)
};

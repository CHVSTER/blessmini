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

    Vec3& operator+= (const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    float length() const             { return std::sqrt (x * x + y * y + z * z); }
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
    void initBrickWall();
    void drawMonochromeLiquidFrame (juce::Graphics& g, juce::Rectangle<float> bounds, float low, float high);
    juce::Font getCalligraphyFont (float size, bool bold = true) const;

    // --- Режим 1: Стеклянная 3D-призма (осколки) ---
    struct PrismShard
    {
        std::array<Vec3, 3> homeVerts;
        Vec3 centerHome;
        Vec3 offset;
        Vec3 vel;
        Vec3 rot;
        Vec3 vrot;
        float reflectivity;
    };
    std::vector<PrismShard> shards;
    float prismRotY = 0.0f;
    float prismRotX = 0.25f;

    // --- Режим 2: Спирали, кривые, звезды, сердечки, морды котиков и кресты ---
    struct PopSigil
    {
        float x, y;
        float vx, vy;
        float size;
        float targetSize;
        float rotation;
        float rotSpeed;
        float life;
        int shapeType;
        juce::Colour colour;
        float seed;
    };
    std::vector<PopSigil> sigils;

    // --- Режим 3: Угловые батареи фейерверков ---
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

    // --- Режим 4: Детализированный UZI и кирпичная стена со словом BLESS ---
    struct Brick
    {
        float normX, normY, normW, normH;
        bool isLetterBless;
        float damage;
        float hitFlash;
        float shadeVar;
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
    float uziRecoil = 0.0f;
    float uziAimX = 0.5f, uziAimY = 0.5f;
    float muzzleFlash = 0.0f;
    int shotCooldown = 0;

    BlessMiniAudioProcessor& audioProcessor;
    MonochromeCalligraphyLookAndFeel monoLnf;
    juce::Random rng;

    float phase = 0.0f;
    float prevLow = 0.0f;
    float prevHigh = 0.0f;
    int currentMode = 0;
    bool isMiniMode = false;

    float modeTransitionAnim = 1.0f;
    std::array<float, 4> smoothKnobPos { 0.5f, 0.25f, 0.5f, 0.35f };

    std::array<std::array<double, 4>, 4> modeKnobValues {{
        { 1.0, 0.25, 0.0, 1.3 },
        { 1.0, 0.45, 0.0, 1.4 },
        { 1.0, 0.35, 0.0, 1.3 },
        { 1.0, 0.20, 0.0, 1.5 }
    }};

    juce::Slider knob1, knob2, knob3, knob4;
    juce::Label label1, label2, label3, label4;
    juce::Label valLabel1, valLabel2, valLabel3, valLabel4;
    juce::TextButton modeButton;
    juce::TextButton miniButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessorEditor)
};

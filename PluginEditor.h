#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>
#include <array>
#include <cmath>
#include <memory>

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

struct UiThemePalette
{
    juce::Colour bgTopLeft, bgMid1, bgMid2, bgBotRight;
    juce::Colour accentPrimary, accentSecondary, textPrimary, textSecondary, borderGlow;
};

class MonochromeCalligraphyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    UiThemePalette palette;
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

    void mouseMove (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp   (const juce::MouseEvent& e) override;

private:
    void timerCallback() override;
    void applyTheme (int themeIdx);
    void syncModeUI (int newMode, bool resetParticles);
    void initGlassShape (int shapeIdx);
    void buildCustomDrawnShape();
    void initSingularity();
    void initBulletWall (const juce::String& text);
    void loadVideoFile (const juce::File& file);
    void rebuildCachedBackdrop (int w, int h);

    int currentTheme = 0;
    UiThemePalette theme;
    juce::Image cachedBackdrop;
    int cachedW = 0, cachedH = 0, cachedTheme = -1;

    // Mode 1: 5 Shapes + 6th Custom Draw
    struct PrismShard { std::array<Vec3, 3> homeVerts; Vec3 centerHome, offset, vel, rot, vrot; float reflectivity; };
    struct PrismWave { float radius, maxRadius, life; };
    std::vector<PrismShard> shards;
    std::vector<PrismWave> prismWaves;
    std::vector<juce::Point<float>> customStrokePoints;
    bool isDrawingShape = false;
    int currentShapeIndex = 0;
    float prismRotY = 0.0f, prismRotX = 0.25f;

    // Mode 2: Singularity (Detailed Gravitational Suction + Warmth)
    struct VortexParticle
    {
        float angle;
        float radius;
        float baseSpeed;
        float size;
        float heat;
        float trailLen;
        int layer; // 0 = outer dust, 1 = mid plasma, 2 = inner photon stream
    };
    std::vector<VortexParticle> vortexParticles;
    int singularityPalette = 0;
    float singularitySpin = 0.0f;
    float smoothLow = 0.0f, smoothHigh = 0.0f;

    // Mode 3: Sky Clash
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
    bool isManualTurret = false, isMouseFiring = false;
    juce::Point<float> turretAimPos { 260.0f, 260.0f };
    int manualFireCooldown = 0;

    // Mode 4: Uzi Wall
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
    int wallColorMode = 0;
    float uziRecoil = 0.0f, uziAimX = 0.5f, uziAimY = 0.5f, muzzleFlash = 0.0f;
    int shotCooldown = 0;
    float wallResetTimer = 0.0f;

    // Mode 5: Clean Local Video Player (Lazy-initialized so FL Studio never fails loading)
    std::unique_ptr<juce::VideoComponent> videoPlayer;
    bool isVideoLoaded = false;
    juce::String videoStatusText { "Click 'Load Video' to play your video file" };
    std::unique_ptr<juce::FileChooser> fileChooser;

    BlessMiniAudioProcessor& audioProcessor;
    MonochromeCalligraphyLookAndFeel monoLnf;
    juce::Random rng;

    float phase = 0.0f, prevLow = 0.0f, prevHigh = 0.0f;
    int lastObservedMode = -1, lastObservedSubMode = -1;
    bool isMiniMode = false;
    float modeTransitionAnim = 1.0f;
    std::array<float, 4> smoothKnobPos { 0.5f, 0.25f, 0.5f, 0.45f };

    juce::Slider knob1, knob2, knob3, knob4;
    juce::Label label1, label2, label3, label4;
    juce::Label valLabel1, valLabel2, valLabel3, valLabel4;
    juce::TextButton modeButton, themeButton, miniButton;

    juce::TextButton shapeSelectBtn, clearDrawBtn;
    juce::TextButton singularityColorBtn;
    juce::TextButton turretControlBtn;
    juce::TextEditor wallTextEditor;
    juce::TextButton colorWhiteBtn, colorRedBtn, clearWallBtn;
    juce::TextButton loadVideoBtn;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> att1, att2, att3, att4;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessorEditor)
};

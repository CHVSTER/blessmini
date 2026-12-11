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

class DetailedHardwareLookAndFeel : public juce::LookAndFeel_V4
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
    void rebuildTexturedChassis (int w, int h);

    void drawHexBolt (juce::Graphics& g, float cx, float cy, float r);
    void drawPhoneEnvironmentIcon (juce::Graphics& g, int fxIdx, juce::Rectangle<float> box, bool active);

    int currentTheme = 0;
    UiThemePalette theme, prevThemePalette;
    float themeFade = 1.0f;

    juce::Image cachedChassis;
    int cachedW = 0, cachedH = 0, cachedTheme = -1;

    // Ambient floating dust motes across all modes
    struct AmbientMote { float x, y, vx, vy, size, phase; };
    std::vector<AmbientMote> ambientMotes;

    // Mode 1: Glass Prism
    struct PrismShard { std::array<Vec3, 3> homeVerts; Vec3 centerHome, offset, vel, rot, vrot; float reflectivity; };
    struct PrismWave { float radius, maxRadius, life; };
    std::vector<PrismShard> shards;
    std::vector<PrismWave> prismWaves;
    std::vector<juce::Point<float>> customStrokePoints;
    bool isDrawingShape = false;
    int currentShapeIndex = 0;
    float prismRotY = 0.0f, prismRotX = 0.25f;

    // Mode 2: Singularity (Detailed Black Hole + Soft Saturation)
    struct VortexParticle { float angle, radius, baseSpeed, size, heat, trailLen; int layer; };
    std::vector<VortexParticle> vortexParticles;
    int singularityPalette = 0;
    float singularitySpin = 0.0f;

    // Mode 3: Pocket Phone (6 Interactive Image Buttons)
    int phoneEffectIndex = 0; // 0: Walkie, 1: Underwater, 2: Vinyl, 3: Soft Walls, 4: Rain, 5: Open Air
    std::array<juce::Rectangle<float>, 6> phoneBtnRects {};
    std::array<float, 6> phoneBtnHoverAnim { 0, 0, 0, 0, 0, 0 };
    struct RainDrop { float x, y, len, speed; };
    std::vector<RainDrop> phoneRainDrops;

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

    // Mode 5: DirectShow Video Deck
    std::unique_ptr<juce::VideoComponent> videoPlayer;
    bool isVideoLoaded = false;
    juce::File currentVideoFile;
    juce::String videoStatusText { "Select any video file (.mp4, .avi, .wmv, .mov)" };
    std::unique_ptr<juce::FileChooser> fileChooser;

    BlessMiniAudioProcessor& audioProcessor;
    DetailedHardwareLookAndFeel hardwareLnf;
    juce::Random rng;

    float phase = 0.0f, prevLow = 0.0f, prevHigh = 0.0f;
    float smoothLow = 0.0f, smoothHigh = 0.0f;
    int lastObservedMode = -1, lastObservedSubMode = -1;
    bool isMiniMode = false;
    float modeTransitionAnim = 1.0f;
    std::array<float, 2> smoothKnobPos { 0.5f, 0.45f };

    // Only 2 Big Detailed Knobs (Output & Mode FX)
    juce::Slider knobVol, knobFx;
    juce::Label labelVol, labelFx;
    juce::Label valLabelVol, valLabelFx;

    juce::TextButton modeButton, miniButton;
    std::array<juce::Rectangle<float>, 4> themeSwatchRects {};

    juce::TextButton shapeSelectBtn, clearDrawBtn;
    juce::TextButton singularityColorBtn;
    juce::TextEditor wallTextEditor;
    juce::TextButton colorWhiteBtn, colorRedBtn, clearWallBtn;
    juce::TextButton loadVideoBtn, playPauseVideoBtn, externalPlayerBtn;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> attVol, attFx;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessorEditor)
};

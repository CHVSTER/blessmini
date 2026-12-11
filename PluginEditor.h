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

class LiquidGlassHelveticaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    UiThemePalette palette;
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class AutomatableKnob : public juce::Slider
{
public:
    std::function<void (juce::Point<int>)> onRightClick;
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isRightButtonDown() || e.mods.isPopupMenu())
        {
            if (onRightClick)
                onRightClick (e.getScreenPosition());
            return;
        }
        juce::Slider::mouseDown (e);
    }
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
    void showKnobAutomationMenu (const juce::String& paramID, const juce::String& displayName, float defaultVal);
    void applyTheme (int themeIdx);
    void syncModeUI (int newMode, bool resetParticles);
    void initGlassShape (int shapeIdx);
    void buildCustomDrawnShape();
    void initSingularity();
    void initFloralLetters (const juce::String& text);
    void initCrackedGlass();
    void rebuildLiquidGlassChassis (int w, int h);

    void drawLiquidGlassText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> bounds,
                              juce::Font font, juce::Justification just, float glowAlpha = 0.35f);
    void drawLiquidDropletBolt (juce::Graphics& g, float cx, float cy, float r);
    void drawPhoneEnvironmentIcon (juce::Graphics& g, int fxIdx, juce::Rectangle<float> box, bool active);

    static constexpr int numThemes = 6;
    int currentTheme = 0;
    UiThemePalette theme, prevThemePalette;
    float themeFade = 1.0f;

    juce::Image cachedChassis;
    int cachedW = 0, cachedH = 0, cachedTheme = -1;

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

    // Mode 2: Singularity (Smooth motion + rounded glowing particles)
    struct VortexParticle { float angle, radius, baseSpeed, size, heat, trailLen, wobblePhase; int layer; };
    std::vector<VortexParticle> vortexParticles;
    int singularityPalette = 0;
    float singularitySpin = 0.0f;
    float bhDriftPhaseX = 0.0f, bhDriftPhaseY = 1.1f;
    float bhOffsetX = 0.0f, bhOffsetY = 0.0f;

    // Mode 3: Pocket Phone
    int phoneEffectIndex = 0;
    std::array<juce::Rectangle<float>, 6> phoneBtnRects {};
    std::array<float, 6> phoneBtnHoverAnim { 0, 0, 0, 0, 0, 0 };
    struct RainDrop { float x, y, len, speed, ripple; };
    std::vector<RainDrop> phoneRainDrops;

    // Mode 4: Floral Bloom
    struct FloralLetterNode
    {
        float normX, normY;
        float bloomProgress;
        float targetBloom;
        float petalAngle;
        float size;
        float leafAngleL, leafAngleR;
        int flowerVariant;
    };
    struct MeadowGrassBlade { float x, height, swayPhase, thickness; int shade; };
    struct FloatingPetal { float x, y, vx, vy, rot, vrot, size, life; int kind; };
    std::vector<FloralLetterNode> floralNodes;
    std::vector<MeadowGrassBlade> grassBlades;
    std::vector<FloatingPetal> floatingPetals;
    int bloomColorMode = 0;
    float bloomResetTimer = 0.0f;

    // Mode 5: Detailed Randomized Cracked Glass & Flowing Water
    struct GlassCrackBranch
    {
        std::vector<juce::Point<float>> points;
        float revealProgress;
        float targetReveal;
        float width;
        float triggerThreshold; // Staggered activation order
        int depthLevel;         // 0 = primary fracture, 1 = secondary branch, 2 = micro-webbing
        bool leaksWater;
    };
    struct WaterStreamDrop
    {
        float x, y, vy, radius, trailLen, alpha;
    };
    std::vector<juce::Point<float>> crackImpactOrigins;
    std::vector<GlassCrackBranch> glassCracks;
    std::vector<WaterStreamDrop> waterStreams;
    float waterPoolLevel = 0.05f;
    float waterWavePhase = 0.0f;
    float crackSpawnCooldown = 0.0f;

    BlessMiniAudioProcessor& audioProcessor;
    LiquidGlassHelveticaLookAndFeel liquidLnf;
    juce::Random rng;

    float phase = 0.0f, prevLow = 0.0f, prevHigh = 0.0f;
    float smoothLow = 0.0f, smoothHigh = 0.0f;
    int lastObservedMode = -1, lastObservedSubMode = -1;
    bool isMiniMode = false;
    float modeTransitionAnim = 1.0f;
    std::array<float, 2> smoothKnobPos { 0.5f, 0.45f };

    AutomatableKnob knobVol, knobFx;
    juce::Label labelVol, labelFx;
    juce::Label valLabelVol, valLabelFx;

    juce::TextButton modeButton, miniButton;
    std::array<juce::Rectangle<float>, numThemes> themeSwatchRects {};

    juce::TextButton shapeSelectBtn, clearDrawBtn;
    juce::TextButton singularityColorBtn;
    juce::TextEditor bloomTextEditor;
    juce::TextButton bloomWhiteBtn, bloomPinkBtn, bloomBlueBtn, rebloomBtn;
    juce::TextButton repairGlassBtn;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> attVol, attFx;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessorEditor)
};

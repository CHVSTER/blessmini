#include "PluginEditor.h"
#include <cmath>
#include <algorithm>
#include <string>

static juce::Font makeCalligraphy (float size, bool bold) { return juce::Font (juce::FontOptions ("Georgia", size, bold ? (juce::Font::bold | juce::Font::italic) : juce::Font::italic)); }

static UiThemePalette getPaletteForTheme (int idx)
{
    if (idx == 1) // Sakura Velvet (Rich warm rose & plum)
        return { juce::Colour::fromRGB (44, 32, 48), juce::Colour::fromRGB (62, 44, 68), juce::Colour::fromRGB (30, 22, 34), juce::Colour::fromRGB (18, 13, 22),
                 juce::Colour::fromRGB (255, 168, 208), juce::Colour::fromRGB (165, 232, 218), juce::Colour::fromRGB (255, 240, 248), juce::Colour::fromRGB (208, 182, 212), juce::Colour::fromRGB (255, 175, 212) };
    if (idx == 2) // Cyber Mint (Deep emerald & electric teal)
        return { juce::Colour::fromRGB (12, 26, 28), juce::Colour::fromRGB (20, 42, 44), juce::Colour::fromRGB (10, 20, 22), juce::Colour::fromRGB (5, 11, 13),
                 juce::Colour::fromRGB (64, 255, 198), juce::Colour::fromRGB (255, 115, 175), juce::Colour::fromRGB (232, 255, 248), juce::Colour::fromRGB (150, 205, 192), juce::Colour::fromRGB (64, 255, 198) };
    if (idx == 3) // Arctic Cobalt (Sapphire & ice)
        return { juce::Colour::fromRGB (16, 26, 44), juce::Colour::fromRGB (26, 42, 70), juce::Colour::fromRGB (12, 20, 34), juce::Colour::fromRGB (7, 11, 20),
                 juce::Colour::fromRGB (130, 205, 255), juce::Colour::fromRGB (255, 195, 110), juce::Colour::fromRGB (232, 244, 255), juce::Colour::fromRGB (155, 185, 220), juce::Colour::fromRGB (130, 205, 255) };
    // 0: Obsidian Gold (Luxury dark brushed titanium & warm champagne gold)
    return { juce::Colour::fromRGB (26, 25, 29), juce::Colour::fromRGB (38, 36, 42), juce::Colour::fromRGB (16, 15, 18), juce::Colour::fromRGB (9, 9, 11),
             juce::Colour::fromRGB (245, 212, 148), juce::Colour::fromRGB (195, 195, 208), juce::Colour::fromRGB (248, 244, 236), juce::Colour::fromRGB (185, 180, 172), juce::Colour::fromRGB (245, 212, 148) };
}

static UiThemePalette lerpPalette (const UiThemePalette& a, const UiThemePalette& b, float t)
{
    return {
        a.bgTopLeft.interpolatedWith (b.bgTopLeft, t),
        a.bgMid1.interpolatedWith (b.bgMid1, t),
        a.bgMid2.interpolatedWith (b.bgMid2, t),
        a.bgBotRight.interpolatedWith (b.bgBotRight, t),
        a.accentPrimary.interpolatedWith (b.accentPrimary, t),
        a.accentSecondary.interpolatedWith (b.accentSecondary, t),
        a.textPrimary.interpolatedWith (b.textPrimary, t),
        a.textSecondary.interpolatedWith (b.textSecondary, t),
        a.borderGlow.interpolatedWith (b.borderGlow, t)
    };
}

static void setAutomatableInt (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramID, int newValue)
{
    if (auto* p = apvts.getParameter (paramID))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) newValue));
        p->endChangeGesture();
    }
}

void DetailedHardwareLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    auto centre = bounds.getCentre();

    // Deep multi-layered cast shadow
    g.setColour (juce::Colours::black.withAlpha (0.72f));
    g.fillEllipse (centre.x - radius + 2.0f, centre.y - radius + 4.0f, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.40f));
    g.fillEllipse (centre.x - radius - 2.0f, centre.y - radius + 1.0f, radius * 2.04f, radius * 2.04f);

    // Outer metallic chamfered ring
    juce::ColourGradient outerBezel (palette.accentPrimary.interpolatedWith (juce::Colours::white, 0.4f), centre.x - radius, centre.y - radius,
                                     palette.bgBotRight, centre.x + radius, centre.y + radius, false);
    outerBezel.addColour (0.5, palette.bgMid1);
    g.setGradientFill (outerBezel);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    // 24 fine machined knurl ticks around outer bezel
    for (int i = 0; i < 24; ++i)
    {
        float frac = (float) i / 23.0f;
        float tickA = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle);
        bool lit = frac <= sliderPos + 0.01f;
        g.setColour (lit ? palette.accentPrimary : palette.bgBotRight.brighter (0.28f));
        g.drawLine (centre.x + std::sin (tickA) * radius * 0.80f, centre.y - std::cos (tickA) * radius * 0.80f,
                    centre.x + std::sin (tickA) * radius * 0.95f, centre.y - std::cos (tickA) * radius * 0.95f, lit ? 1.8f : 1.0f);
    }

    // Glowing value arc
    juce::Path valueArc;
    valueArc.addCentredArc (centre.x, centre.y, radius * 0.88f, radius * 0.88f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (palette.accentPrimary.withAlpha (0.32f));
    g.strokePath (valueArc, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (palette.accentPrimary);
    g.strokePath (valueArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Inner weighted cap with radial sheen
    float innerR = radius * 0.72f;
    juce::ColourGradient capGrad (palette.bgMid1.brighter (0.14f), centre.x - innerR * 0.6f, centre.y - innerR * 0.8f,
                                  palette.bgBotRight, centre.x + innerR * 0.6f, centre.y + innerR * 0.8f, false);
    g.setGradientFill (capGrad);
    g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour (palette.borderGlow.withAlpha (0.45f));
    g.drawEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.1f);

    // Specular glass highlight on top half of cap
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.fillEllipse (centre.x - innerR * 0.65f, centre.y - innerR * 0.82f, innerR * 1.30f, innerR * 0.62f);

    // Illuminated indicator needle
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.8f, -innerR + 2.5f, 3.6f, innerR * 0.62f, 1.6f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (palette.accentPrimary);
    g.fillPath (pointer);
}

void DetailedHardwareLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&, bool isHighlighted, bool isDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    float corner = 6.0f;
    bool toggled = button.getToggleState();

    // Drop shadow
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 1.8f), corner);

    juce::ColourGradient pillGrad (palette.accentPrimary.withAlpha (toggled ? 0.45f : (isHighlighted ? 0.28f : 0.14f)), 0.0f, bounds.getY(),
                                   palette.bgBotRight.withAlpha (isDown ? 0.92f : 0.78f), 0.0f, bounds.getBottom(), false);
    g.setGradientFill (pillGrad);
    g.fillRoundedRectangle (bounds, corner);

    auto topBevel = bounds.reduced (2.0f, 1.0f);
    topBevel.setHeight (topBevel.getHeight() * 0.42f);
    g.setColour (juce::Colours::white.withAlpha (0.09f));
    g.fillRoundedRectangle (topBevel, corner * 0.7f);

    g.setColour (palette.borderGlow.withAlpha (toggled ? 0.95f : (isHighlighted ? 0.80f : 0.48f)));
    g.drawRoundedRectangle (bounds, corner, toggled ? 1.5f : 1.0f);
}

BlessMiniAudioProcessorEditor::BlessMiniAudioProcessorEditor (BlessMiniAudioProcessor& p) : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&hardwareLnf);

    auto initKnob = [this] (juce::Slider& s, juce::Label& l, juce::Label& vl, bool isPct)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.onValueChange = [this, &s, &vl, isPct]
        {
            double v = s.getValue();
            vl.setText (isPct ? (juce::String ((int) (v * 100)) + "%") : (juce::String (v, 2) + "x"), juce::dontSendNotification);
        };
        addAndMakeVisible (s);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (makeCalligraphy (14.0f, true));
        addAndMakeVisible (l);
        vl.setJustificationType (juce::Justification::centred);
        vl.setFont (makeCalligraphy (11.5f, false));
        addAndMakeVisible (vl);
    };
    initKnob (knobVol, labelVol, valLabelVol, false);
    initKnob (knobFx,  labelFx,  valLabelFx,  true);

    attVol = std::make_unique<SliderAttachment> (audioProcessor.apvts, "volume",   knobVol);
    attFx  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "modespec", knobFx);

    modeButton.onClick = [this] { setAutomatableInt (audioProcessor.apvts, "mode", (lastObservedMode + 1) % 5); };
    addAndMakeVisible (modeButton);

    miniButton.setButtonText ("Mini");
    miniButton.onClick = [this]
    {
        isMiniMode = ! isMiniMode;
        miniButton.setButtonText (isMiniMode ? "Full" : "Mini");
        modeTransitionAnim = 0.0f;
        cachedW = 0;
        setSize (isMiniMode ? 230 : 540, isMiniMode ? 230 : 600);
    };
    addAndMakeVisible (miniButton);

    // Mode 1 controls
    shapeSelectBtn.setButtonText ("Shape: Prism");
    shapeSelectBtn.onClick = [this] { setAutomatableInt (audioProcessor.apvts, "submode", (currentShapeIndex + 1) % 6); };
    addChildComponent (shapeSelectBtn);

    clearDrawBtn.setButtonText ("Clear Draw");
    clearDrawBtn.onClick = [this] { customStrokePoints.clear(); shards.clear(); };
    addChildComponent (clearDrawBtn);

    // Mode 2 controls
    singularityColorBtn.setButtonText ("Core: Solar");
    singularityColorBtn.onClick = [this] { setAutomatableInt (audioProcessor.apvts, "submode", (singularityPalette + 1) % 3); };
    addChildComponent (singularityColorBtn);

    // Mode 4 controls
    wallTextEditor.setText (audioProcessor.customWallText, juce::dontSendNotification);
    wallTextEditor.setInputRestrictions (24);
    wallTextEditor.setJustification (juce::Justification::centredLeft);
    wallTextEditor.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    wallTextEditor.onTextChange = [this]
    {
        audioProcessor.customWallText = wallTextEditor.getText();
        initBulletWall (audioProcessor.customWallText);
        debris.clear(); tracers.clear(); wallResetTimer = 0.0f;
    };
    addChildComponent (wallTextEditor);

    colorWhiteBtn.setButtonText ("White");     colorWhiteBtn.onClick = [this] { setAutomatableInt (audioProcessor.apvts, "submode", 0); }; addChildComponent (colorWhiteBtn);
    colorRedBtn.setButtonText ("Red");         colorRedBtn.onClick   = [this] { setAutomatableInt (audioProcessor.apvts, "submode", 1); }; addChildComponent (colorRedBtn);
    clearWallBtn.setButtonText ("Reset 15s");  clearWallBtn.onClick  = [this] { initBulletWall (wallTextEditor.getText()); debris.clear(); tracers.clear(); wallResetTimer = 0.0f; }; addChildComponent (clearWallBtn);

    // Mode 5 (Video Deck) controls
    loadVideoBtn.setButtonText ("Load Video");
    loadVideoBtn.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser> ("Select Video File", juce::File {}, "*.mp4;*.avi;*.wmv;*.mov;*.mkv;*.mpg;*.mpeg");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file.existsAsFile())
                loadVideoFile (file);
        });
    };
    addChildComponent (loadVideoBtn);

    playPauseVideoBtn.setButtonText ("Play / Pause");
    playPauseVideoBtn.onClick = [this]
    {
        if (videoPlayer != nullptr && isVideoLoaded)
        {
            if (videoPlayer->isPlaying()) videoPlayer->stop();
            else videoPlayer->play();
        }
    };
    addChildComponent (playPauseVideoBtn);

    externalPlayerBtn.setButtonText ("Popout");
    externalPlayerBtn.onClick = [this]
    {
        if (currentVideoFile.existsAsFile())
            currentVideoFile.startAsProcess();
    };
    addChildComponent (externalPlayerBtn);

    // Init ambient motes & rain
    for (int i = 0; i < 45; ++i)
        ambientMotes.push_back ({ rng.nextFloat(), rng.nextFloat(), (rng.nextFloat() - 0.5f) * 0.0015f, -0.0005f - rng.nextFloat() * 0.0015f, 1.0f + rng.nextFloat() * 2.2f, rng.nextFloat() * 6.28f });

    for (int i = 0; i < 36; ++i)
        phoneRainDrops.push_back ({ rng.nextFloat(), rng.nextFloat(), 6.0f + rng.nextFloat() * 10.0f, 0.015f + rng.nextFloat() * 0.02f });

    currentTheme = audioProcessor.uiThemeIndex % 4;
    theme = prevThemePalette = getPaletteForTheme (currentTheme);
    hardwareLnf.palette = theme;
    applyTheme (currentTheme);

    initGlassShape (0);
    initSingularity();
    initBulletWall (audioProcessor.customWallText);

    int initialMode = (int) audioProcessor.apvts.getRawParameterValue ("mode")->load();
    syncModeUI (initialMode, true);

    setSize (540, 600);
    startTimerHz (60);
}

BlessMiniAudioProcessorEditor::~BlessMiniAudioProcessorEditor()
{
    if (videoPlayer != nullptr)
        videoPlayer->closeVideo();
    setLookAndFeel (nullptr);
}

void BlessMiniAudioProcessorEditor::loadVideoFile (const juce::File& file)
{
    if (! file.existsAsFile()) return;
    currentVideoFile = file;
    audioProcessor.savedVideoPath = file.getFullPathName();

    // Use DirectShow backend (false) on Windows for broader custom MP4/AVI codec compatibility inside VST3
    if (videoPlayer == nullptr)
    {
        videoPlayer = std::make_unique<juce::VideoComponent> (false);
        addChildComponent (*videoPlayer);
    }

    videoPlayer->closeVideo();
    isVideoLoaded = false;

    auto res = videoPlayer->load (file);
    if (res.wasOk())
    {
        isVideoLoaded = true;
        videoPlayer->setAudioVolume (0.0f);
        videoPlayer->play();
        videoStatusText = file.getFileName();
    }
    else
    {
        videoStatusText = "Codec blocked by DAW - click 'Popout' or use WMV/AVI";
    }
    resized();
}

void BlessMiniAudioProcessorEditor::applyTheme (int themeIdx)
{
    prevThemePalette = theme;
    currentTheme = themeIdx % 4;
    audioProcessor.uiThemeIndex = currentTheme;
    themeFade = 0.0f;
}

void BlessMiniAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    // Check Theme Swatch clicks in top bar
    if (! isMiniMode)
    {
        for (int i = 0; i < 4; ++i)
        {
            if (themeSwatchRects[i].expanded (3.0f).contains (e.position))
            {
                applyTheme (i);
                return;
            }
        }
    }

    // Mode 2 (Pocket Phone) 6 interactive picture buttons
    if (lastObservedMode == 2 && ! isMiniMode)
    {
        for (int i = 0; i < 6; ++i)
        {
            if (phoneBtnRects[i].contains (e.position))
            {
                setAutomatableInt (audioProcessor.apvts, "submode", i);
                return;
            }
        }
    }

    // Mode 0 custom drawing
    if (lastObservedMode == 0 && currentShapeIndex == 5 && ! isMiniMode)
    {
        float topH = 86.0f, visH = (float) getHeight() - topH - 122.0f;
        if (e.position.y > topH && e.position.y < topH + visH)
        {
            isDrawingShape = true;
            customStrokePoints.clear();
            customStrokePoints.push_back (e.position);
        }
    }
}

void BlessMiniAudioProcessorEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (isDrawingShape && lastObservedMode == 0 && currentShapeIndex == 5)
    {
        float topH = 86.0f, visH = (float) getHeight() - topH - 122.0f;
        if (e.position.y > topH && e.position.y < topH + visH)
        {
            if (customStrokePoints.empty() || customStrokePoints.back().getDistanceFrom (e.position) > 8.0f)
                customStrokePoints.push_back (e.position);
        }
    }
}

void BlessMiniAudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    if (isDrawingShape)
    {
        isDrawingShape = false;
        buildCustomDrawnShape();
    }
}

void BlessMiniAudioProcessorEditor::initSingularity()
{
    vortexParticles.clear();
    vortexParticles.reserve (260);
    for (int i = 0; i < 260; ++i)
    {
        float norm = (float) i / 260.0f;
        VortexParticle p;
        p.angle     = rng.nextFloat() * juce::MathConstants<float>::twoPi;
        p.radius    = 36.0f + norm * 172.0f + (rng.nextFloat() - 0.5f) * 10.0f;
        p.baseSpeed = 0.022f + (1.0f - norm) * 0.082f + rng.nextFloat() * 0.015f;
        p.layer     = (i % 3);
        p.size      = (p.layer == 2) ? (1.4f + (1.0f - norm) * 2.1f) : (1.1f + (1.0f - norm) * 2.5f);
        p.heat      = 1.0f - norm;
        p.trailLen  = 0.14f + (1.0f - norm) * 0.38f;
        vortexParticles.push_back (p);
    }
}

void BlessMiniAudioProcessorEditor::buildCustomDrawnShape()
{
    if (customStrokePoints.size() < 3) return;
    shards.clear();
    float topH = 86.0f, visH = (float) getHeight() - topH - 122.0f;
    float cx = getWidth() * 0.5f, cy = topH + visH * 0.5f;

    std::vector<Vec3> pts;
    for (const auto& p : customStrokePoints)
        pts.push_back ({ (p.x - cx) * 0.72f, (p.y - cy) * 0.72f, 0.0f });

    Vec3 front { 0.0f, 0.0f, 32.0f }, back { 0.0f, 0.0f, -32.0f };
    auto addTri = [&] (Vec3 a, Vec3 b, Vec3 c) { shards.push_back ({ { a, b, c }, (a + b + c) / 3.0f, {}, {}, {}, {}, 0.55f + rng.nextFloat() * 0.45f }); };

    for (size_t i = 0; i < pts.size(); ++i)
    {
        Vec3 p0 = pts[i], p1 = pts[(i + 1) % pts.size()];
        Vec3 f0 { p0.x, p0.y, 14.0f }, f1 { p1.x, p1.y, 14.0f };
        Vec3 b0 { p0.x, p0.y, -14.0f }, b1 { p1.x, p1.y, -14.0f };
        addTri (front, f0, f1); addTri (back, b1, b0);
        addTri (f0, b0, b1); addTri (f0, b1, f1);
    }
}

void BlessMiniAudioProcessorEditor::initGlassShape (int shapeIdx)
{
    currentShapeIndex = shapeIdx % 6;
    const char* names[6] = { "Shape: Prism", "Shape: Cube", "Shape: Octa", "Shape: Torus", "Shape: Star", "Shape: Draw" };
    shapeSelectBtn.setButtonText (names[currentShapeIndex]);
    shards.clear(); prismWaves.clear();

    if (currentShapeIndex == 5)
    {
        if (customStrokePoints.size() >= 3) buildCustomDrawnShape();
        return;
    }

    auto addTri = [&] (Vec3 a, Vec3 b, Vec3 c) { shards.push_back ({ { a, b, c }, (a + b + c) / 3.0f, {}, {}, {}, {}, 0.45f + rng.nextFloat() * 0.55f }); };

    if (currentShapeIndex == 0)
    {
        const int rings = 4, sectors = 8; const float maxR = 68.0f, maxH = 92.0f;
        auto getPt = [&] (int ri, int si) -> Vec3 { float t = (float) ri / rings, a = ((float) si / sectors) * juce::MathConstants<float>::twoPi; return { std::cos (a) * maxR * t, maxH * (1.0f - t), std::sin (a) * maxR * t }; };
        for (int hemi = 0; hemi < 2; ++hemi)
        {
            float ys = (hemi == 0) ? -1.0f : 1.0f;
            for (int r = 0; r < rings; ++r)
                for (int s = 0; s < sectors; ++s)
                {
                    auto p00 = getPt (r, s), p01 = getPt (r, s + 1), p10 = getPt (r + 1, s), p11 = getPt (r + 1, s + 1);
                    p00.y *= ys; p01.y *= ys; p10.y *= ys; p11.y *= ys;
                    addTri (p00, p10, p11); if (r > 0) addTri (p00, p11, p01);
                }
        }
    }
    else if (currentShapeIndex == 1)
    {
        const float s = 56.0f; const int n = 3;
        auto addFace = [&] (Vec3 origin, Vec3 uAxis, Vec3 vAxis)
        {
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < n; ++j)
                {
                    float u0 = -1.0f + 2.0f * i / n, u1 = -1.0f + 2.0f * (i + 1) / n;
                    float v0 = -1.0f + 2.0f * j / n, v1 = -1.0f + 2.0f * (j + 1) / n;
                    Vec3 p00 = origin + uAxis * u0 + vAxis * v0, p10 = origin + uAxis * u1 + vAxis * v0;
                    Vec3 p11 = origin + uAxis * u1 + vAxis * v1, p01 = origin + uAxis * u0 + vAxis * v1;
                    addTri (p00, p10, p11); addTri (p00, p11, p01);
                }
        };
        addFace ({ 0, 0, s }, { s, 0, 0 }, { 0, s, 0 }); addFace ({ 0, 0, -s }, { -s, 0, 0 }, { 0, s, 0 });
        addFace ({ s, 0, 0 }, { 0, 0, -s }, { 0, s, 0 }); addFace ({ -s, 0, 0 }, { 0, 0, s }, { 0, s, 0 });
        addFace ({ 0, s, 0 }, { s, 0, 0 }, { 0, 0, -s }); addFace ({ 0, -s, 0 }, { s, 0, 0 }, { 0, 0, s });
    }
    else if (currentShapeIndex == 2)
    {
        const float r = 84.0f; Vec3 top { 0, -r, 0 }, bot { 0, r, 0 };
        Vec3 eq[4] = { { r, 0, 0 }, { 0, 0, r }, { -r, 0, 0 }, { 0, 0, -r } };
        auto subdivide = [&] (Vec3 a, Vec3 b, Vec3 c) { Vec3 ab = (a + b) * 0.5f, bc = (b + c) * 0.5f, ca = (c + a) * 0.5f; addTri (a, ab, ca); addTri (ab, b, bc); addTri (ca, bc, c); addTri (ab, bc, ca); };
        for (int i = 0; i < 4; ++i) { subdivide (top, eq[i], eq[(i + 1) % 4]); subdivide (bot, eq[(i + 1) % 4], eq[i]); }
    }
    else if (currentShapeIndex == 3)
    {
        const int segU = 14, segV = 6; const float R = 54.0f, r = 22.0f;
        auto torPt = [&] (int iu, int iv) -> Vec3 { float u = ((float) iu / segU) * juce::MathConstants<float>::twoPi, v = ((float) iv / segV) * juce::MathConstants<float>::twoPi; return { (R + r * std::cos (v)) * std::cos (u), r * std::sin (v), (R + r * std::cos (v)) * std::sin (u) }; };
        for (int iu = 0; iu < segU; ++iu)
            for (int iv = 0; iv < segV; ++iv) { auto p00 = torPt (iu, iv), p10 = torPt (iu + 1, iv), p11 = torPt (iu + 1, iv + 1), p01 = torPt (iu, iv + 1); addTri (p00, p10, p11); addTri (p00, p11, p01); }
    }
    else
    {
        const int pts = 5; const float outerR = 86.0f, innerR = 36.0f, depthZ = 28.0f;
        Vec3 front { 0, 0, depthZ }, back { 0, 0, -depthZ }; std::vector<Vec3> ring;
        for (int i = 0; i < pts * 2; ++i) { float a = ((float) i / (pts * 2)) * juce::MathConstants<float>::twoPi - juce::MathConstants<float>::halfPi, rad = (i % 2 == 0) ? outerR : innerR; ring.push_back ({ std::cos (a) * rad, std::sin (a) * rad, 0.0f }); }
        for (size_t i = 0; i < ring.size(); ++i) { Vec3 p0 = ring[i], p1 = ring[(i + 1) % ring.size()]; addTri (front, p0, p1); addTri (back, p1, p0); }
    }
}

static bool getGlyph3x5 (char ch, int gx, int gy)
{
    if (gx < 0 || gx >= 3 || gy < 0 || gy >= 5) return false;
    if (ch >= 'a' && ch <= 'z') ch = (char) (ch - 'a' + 'A');
    if (ch == '#') { static const char* g[5] = {"101","111","101","111","101"}; return g[gy][gx] == '1'; }
    if (ch == '-') { static const char* g[5] = {"000","000","111","000","000"}; return g[gy][gx] == '1'; }
    if (ch == '!') { static const char* g[5] = {"010","010","010","000","010"}; return g[gy][gx] == '1'; }
    if (ch == '?') { static const char* g[5] = {"110","001","010","000","010"}; return g[gy][gx] == '1'; }
    if (ch == '.') { static const char* g[5] = {"000","000","000","000","010"}; return g[gy][gx] == '1'; }
    if (ch >= '0' && ch <= '9')
    {
        static const char* d[10][5] = {
            {"111","101","101","101","111"},{"010","110","010","010","111"},{"111","001","111","100","111"},{"111","001","111","001","111"},{"101","101","111","001","001"},
            {"111","100","111","001","111"},{"111","100","111","101","111"},{"111","001","001","010","010"},{"111","101","111","101","111"},{"111","101","111","001","111"}
        };
        return d[ch - '0'][gy][gx] == '1';
    }
    static const char* a[26][5] = {
        {"010","101","111","101","101"},{"110","101","110","101","110"},{"011","100","100","100","011"},{"110","101","101","101","110"},{"111","100","110","100","111"},{"111","100","110","100","100"},
        {"011","100","101","101","011"},{"101","101","111","101","101"},{"111","010","010","010","111"},{"001","001","001","101","010"},{"101","101","110","101","101"},{"100","100","100","100","111"},
        {"101","111","111","101","101"},{"101","111","111","111","101"},{"111","101","101","101","111"},{"110","101","110","100","100"},{"111","101","101","111","001"},{"110","101","110","101","101"},
        {"011","100","010","001","110"},{"111","010","010","010","010"},{"101","101","101","101","111"},{"101","101","101","101","010"},{"101","101","111","111","101"},{"101","101","010","101","101"},
        {"101","101","010","010","010"},{"111","001","010","100","111"}
    };
    return (ch >= 'A' && ch <= 'Z') ? (a[ch - 'A'][gy][gx] == '1') : false;
}

void BlessMiniAudioProcessorEditor::initBulletWall (const juce::String& rawText)
{
    bulletTargets.clear();
    std::string str = rawText.trim().toStdString();
    if (str.empty()) str = "BLESSOUT";

    std::vector<std::string> lines;
    if (str.size() > 11)
    {
        size_t sp = str.rfind (' ', 11);
        if (sp != std::string::npos && sp > 0) { lines.push_back (str.substr (0, sp)); lines.push_back (str.substr (sp + 1, 11)); }
        else { lines.push_back (str.substr (0, 11)); lines.push_back (str.substr (11, 11)); }
    }
    else lines.push_back (str);

    int maxCols = 1;
    for (const auto& ln : lines) maxCols = std::max (maxCols, (int) ln.size() * 4 - 1);
    int totalRows = (int) lines.size() * 6 - 1;

    float cellW = std::min (0.86f / (float) maxCols, 0.044f);
    float cellH = std::min (0.76f / (float) totalRows, 0.068f);
    float startY = 0.5f - (totalRows * cellH) * 0.5f;

    for (size_t li = 0; li < lines.size(); ++li)
    {
        const auto& ln = lines[li];
        int lineCols = (int) ln.size() * 4 - 1;
        float startX = 0.5f - (lineCols * cellW) * 0.5f;

        for (size_t ci = 0; ci < ln.size(); ++ci)
            for (int gy = 0; gy < 5; ++gy)
                for (int gx = 0; gx < 3; ++gx)
                    if (getGlyph3x5 (ln[ci], gx, gy))
                    {
                        float nx = startX + ((float) (ci * 4 + gx) + 0.5f) * cellW + (rng.nextFloat() - 0.5f) * cellW * 0.22f;
                        float ny = startY + ((float) (li * 6 + gy) + 0.5f) * cellH + (rng.nextFloat() - 0.5f) * cellH * 0.22f;
                        BulletHoleTarget bh;
                        bh.normX = nx; bh.normY = ny; bh.radius = (4.6f + rng.nextFloat() * 1.8f);
                        bh.seed = rng.nextFloat() * 6.28f; bh.shot = false; bh.flash = 0.0f;
                        for (int k = 0; k < 5; ++k) { bh.crackAngles[k] = bh.seed + k * (juce::MathConstants<float>::twoPi / 5.0f) + (rng.nextFloat() - 0.5f) * 0.5f; bh.crackLengths[k] = 1.4f + rng.nextFloat() * 1.1f; }
                        bulletTargets.push_back (bh);
                    }
    }
}

void BlessMiniAudioProcessorEditor::syncModeUI (int newMode, bool resetParticles)
{
    lastObservedMode = newMode;
    modeTransitionAnim = 0.0f;
    const char* titles[5] = { "I. Glass Prism", "II. Singularity", "III. Pocket Phone", "IV. Uzi Wall", "V. Video Deck" };
    modeButton.setButtonText (titles[newMode]);
    labelVol.setText ("Output", juce::dontSendNotification);

    if (newMode == 0)      { labelFx.setText ("Prism Space", juce::dontSendNotification); if (resetParticles) prismWaves.clear(); }
    else if (newMode == 1) { labelFx.setText ("Soft Sat",    juce::dontSendNotification); }
    else if (newMode == 2) { labelFx.setText ("Env Depth",   juce::dontSendNotification); }
    else if (newMode == 3) { labelFx.setText ("Distort",     juce::dontSendNotification); if (resetParticles) { initBulletWall (wallTextEditor.getText()); debris.clear(); tracers.clear(); wallResetTimer = 0.0f; } }
    else                   { labelFx.setText ("Play Speed",  juce::dontSendNotification); }
    resized();
}

void BlessMiniAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    shapeSelectBtn.setVisible      (! isMiniMode && lastObservedMode == 0);
    clearDrawBtn.setVisible        (! isMiniMode && lastObservedMode == 0 && currentShapeIndex == 5);
    singularityColorBtn.setVisible (! isMiniMode && lastObservedMode == 1);

    bool showWall = (! isMiniMode && lastObservedMode == 3);
    wallTextEditor.setVisible (showWall); colorWhiteBtn.setVisible (showWall);
    colorRedBtn.setVisible (showWall); clearWallBtn.setVisible (showWall);

    bool showVideoMode = (lastObservedMode == 4);
    loadVideoBtn.setVisible (! isMiniMode && showVideoMode);
    playPauseVideoBtn.setVisible (! isMiniMode && showVideoMode && isVideoLoaded);
    externalPlayerBtn.setVisible (! isMiniMode && showVideoMode && currentVideoFile.existsAsFile());
    if (videoPlayer != nullptr)
        videoPlayer->setVisible (showVideoMode && isVideoLoaded);

    if (isMiniMode)
    {
        knobVol.setVisible (false); knobFx.setVisible (false);
        labelVol.setVisible (false); labelFx.setVisible (false);
        valLabelVol.setVisible (false); valLabelFx.setVisible (false);
        modeButton.setVisible (false); miniButton.setBounds (area.getWidth() - 52, 10, 42, 22);
        if (videoPlayer != nullptr && showVideoMode && isVideoLoaded)
            videoPlayer->setBounds (area.reduced (12));
        return;
    }

    knobVol.setVisible (true); knobFx.setVisible (true);
    labelVol.setVisible (true); labelFx.setVisible (true);
    valLabelVol.setVisible (true); valLabelFx.setVisible (true);
    modeButton.setVisible (true);

    auto topBar = area.removeFromTop (52).reduced (16, 11);
    modeButton.setBounds (topBar.removeFromLeft (158));

    // 4 Theme Color Swatches right next to Mode button
    float swX = (float) modeButton.getRight() + 12.0f;
    float swY = (float) topBar.getCentreY() - 7.0f;
    for (int i = 0; i < 4; ++i)
        themeSwatchRects[i] = { swX + i * 20.0f, swY, 14.0f, 14.0f };

    miniButton.setBounds (topBar.removeFromRight (52));

    auto subRow = area.removeFromTop (34).reduced (16, 4);
    if (lastObservedMode == 0)
    {
        shapeSelectBtn.setBounds (subRow.removeFromLeft (130));
        if (currentShapeIndex == 5) { subRow.removeFromLeft (8); clearDrawBtn.setBounds (subRow.removeFromLeft (105)); }
    }
    else if (lastObservedMode == 1) singularityColorBtn.setBounds (subRow.removeFromLeft (130));
    else if (lastObservedMode == 3)
    {
        wallTextEditor.setBounds (subRow.removeFromLeft (230)); subRow.removeFromLeft (8);
        colorWhiteBtn.setBounds (subRow.removeFromLeft (68)); subRow.removeFromLeft (6);
        colorRedBtn.setBounds (subRow.removeFromLeft (60)); subRow.removeFromLeft (6);
        clearWallBtn.setBounds (subRow);
    }
    else if (lastObservedMode == 4)
    {
        loadVideoBtn.setBounds (subRow.removeFromLeft (115)); subRow.removeFromLeft (8);
        playPauseVideoBtn.setBounds (subRow.removeFromLeft (105)); subRow.removeFromLeft (8);
        externalPlayerBtn.setBounds (subRow.removeFromLeft (85));
    }

    auto bottomDeck = area.removeFromBottom (122).reduced (46, 8);
    if (videoPlayer != nullptr && showVideoMode && isVideoLoaded)
        videoPlayer->setBounds (area.reduced (20, 14));

    // Layout 2 Big Detailed Knobs with wide spacing
    int colW = bottomDeck.getWidth() / 2;
    auto layoutBigKnob = [&] (juce::Slider& s, juce::Label& l, juce::Label& vl)
    {
        auto col = bottomDeck.removeFromLeft (colW).reduced (16, 0);
        l.setBounds (col.removeFromBottom (18));
        vl.setBounds (col.removeFromBottom (15));
        s.setBounds (col);
    };
    layoutBigKnob (knobVol, labelVol, valLabelVol);
    layoutBigKnob (knobFx,  labelFx,  valLabelFx);
}

void BlessMiniAudioProcessorEditor::drawHexBolt (juce::Graphics& g, float cx, float cy, float r)
{
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.fillEllipse (cx - r - 1.0f, cy - r + 1.0f, (r + 1.0f) * 2.0f, (r + 1.0f) * 2.0f);
    juce::ColourGradient boltGrad (theme.accentSecondary.brighter (0.35f), cx - r, cy - r, theme.bgBotRight, cx + r, cy + r, false);
    g.setGradientFill (boltGrad);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawLine (cx - r * 0.55f, cy - r * 0.35f, cx + r * 0.55f, cy + r * 0.35f, 1.3f);
}

void BlessMiniAudioProcessorEditor::rebuildTexturedChassis (int w, int h)
{
    if (cachedW == w && cachedH == h && cachedTheme == currentTheme && themeFade >= 0.99f && cachedChassis.isValid()) return;
    cachedW = w; cachedH = h; cachedTheme = currentTheme;
    cachedChassis = juce::Image (juce::Image::ARGB, juce::jmax (1, w), juce::jmax (1, h), true);
    juce::Graphics bg (cachedChassis);

    juce::ColourGradient baseGrad (theme.bgTopLeft, 0.0f, 0.0f, theme.bgBotRight, (float) w, (float) h, false);
    baseGrad.addColour (0.45, theme.bgMid1);
    baseGrad.addColour (0.55, theme.bgMid2);
    bg.setGradientFill (baseGrad);
    bg.fillAll();

    // Fine brushed metal micro-grain texture
    juce::Random texRng (1337);
    for (int y = 0; y < h; y += 2)
    {
        float alpha = (y % 4 == 0) ? 0.024f : 0.012f;
        bg.setColour ((y % 4 == 0 ? juce::Colours::white : juce::Colours::black).withAlpha (alpha));
        bg.drawHorizontalLine (y, 0.0f, (float) w);
    }
    for (int i = 0; i < 900; ++i)
    {
        float rx = texRng.nextFloat() * w;
        float ry = texRng.nextFloat() * h;
        bg.setColour (juce::Colours::white.withAlpha (0.018f));
        bg.fillRect (rx, ry, 1.5f, 1.5f);
    }

    // Recessed screen bezel shadow
    float topH = isMiniMode ? 0.0f : 86.0f, botH = isMiniMode ? 0.0f : 122.0f, visH = (float) h - topH - botH;
    juce::ColourGradient vignette (juce::Colours::transparentBlack, w * 0.5f, topH + visH * 0.5f,
                                   juce::Colours::black.withAlpha (0.62f), 0.0f, topH, true);
    bg.setGradientFill (vignette);
    bg.fillRect (0.0f, topH, (float) w, visH);

    // Subtle engraved architectural grid inside display
    bg.setColour (theme.accentPrimary.withAlpha (0.032f));
    for (int gx = 32; gx < w; gx += 32) bg.drawVerticalLine (gx, topH, topH + visH);
    for (int gy = (int) topH + 32; gy < (int) (topH + visH); gy += 32) bg.drawHorizontalLine (gy, 0.0f, (float) w);
}

void BlessMiniAudioProcessorEditor::drawPhoneEnvironmentIcon (juce::Graphics& g, int fxIdx, juce::Rectangle<float> box, bool active)
{
    auto c = box.getCentre();
    float r = juce::jmin (box.getWidth(), box.getHeight()) * 0.30f;
    auto col = active ? theme.accentPrimary : theme.textSecondary;
    g.setColour (col);

    if (fxIdx == 0) // 1. Walkie-Talkie icon
    {
        g.drawRoundedRectangle (c.x - r * 0.55f, c.y - r * 0.6f, r * 1.1f, r * 1.5f, 2.5f, 1.6f);
        g.drawLine (c.x + r * 0.25f, c.y - r * 0.6f, c.x + r * 0.25f, c.y - r * 1.25f, 1.8f);
        g.drawLine (c.x - r * 0.25f, c.y - r * 0.2f, c.x + r * 0.25f, c.y - r * 0.2f, 1.2f);
        g.drawLine (c.x - r * 0.25f, c.y + r * 0.1f, c.x + r * 0.25f, c.y + r * 0.1f, 1.2f);
    }
    else if (fxIdx == 1) // 2. Underwater waves + bubbles icon
    {
        for (int w = -1; w <= 1; ++w)
        {
            juce::Path wave;
            float wy = c.y + w * r * 0.45f;
            wave.startNewSubPath (c.x - r * 0.9f, wy);
            wave.quadraticTo (c.x - r * 0.45f, wy - r * 0.35f, c.x, wy);
            wave.quadraticTo (c.x + r * 0.45f, wy + r * 0.35f, c.x + r * 0.9f, wy);
            g.strokePath (wave, juce::PathStrokeType (1.5f));
        }
        g.drawEllipse (c.x + r * 0.4f, c.y - r * 0.95f, 4.0f, 4.0f, 1.2f);
    }
    else if (fxIdx == 2) // 3. Old Vinyl disc icon
    {
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.7f);
        g.drawEllipse (c.x - r * 0.65f, c.y - r * 0.65f, r * 1.3f, r * 1.3f, 1.0f);
        g.fillEllipse (c.x - r * 0.24f, c.y - r * 0.24f, r * 0.48f, r * 0.48f);
    }
    else if (fxIdx == 3) // 4. Soft Walls (Acoustic padded diamond tiles)
    {
        g.drawRoundedRectangle (c.x - r * 0.95f, c.y - r * 0.85f, r * 1.9f, r * 1.7f, 3.0f, 1.6f);
        g.drawLine (c.x, c.y - r * 0.85f, c.x, c.y + r * 0.85f, 1.1f);
        g.drawLine (c.x - r * 0.95f, c.y, c.x + r * 0.95f, c.y, 1.1f);
        g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.5f, 3.0f, 3.0f);
        g.fillEllipse (c.x + r * 0.35f, c.y + r * 0.3f, 3.0f, 3.0f);
    }
    else if (fxIdx == 4) // 5. Rainy Weather (Cloud + rain streaks)
    {
        g.drawEllipse (c.x - r * 0.75f, c.y - r * 0.65f, r * 0.8f, r * 0.65f, 1.5f);
        g.drawEllipse (c.x - r * 0.25f, c.y - r * 0.85f, r * 0.95f, r * 0.8f, 1.5f);
        g.drawLine (c.x - r * 0.4f, c.y + r * 0.25f, c.x - r * 0.6f, c.y + r * 0.85f, 1.4f);
        g.drawLine (c.x + r * 0.05f, c.y + r * 0.25f, c.x - r * 0.15f, c.y + r * 0.85f, 1.4f);
        g.drawLine (c.x + r * 0.5f, c.y + r * 0.25f, c.x + r * 0.3f, c.y + r * 0.85f, 1.4f);
    }
    else // 6. Open Air (Sun & wind curves)
    {
        g.drawEllipse (c.x - r * 0.45f, c.y - r * 0.75f, r * 0.9f, r * 0.9f, 1.6f);
        juce::Path wind;
        wind.startNewSubPath (c.x - r * 0.95f, c.y + r * 0.45f);
        wind.quadraticTo (c.x, c.y + r * 0.15f, c.x + r * 0.95f, c.y + r * 0.55f);
        g.strokePath (wind, juce::PathStrokeType (1.5f));
    }
}

void BlessMiniAudioProcessorEditor::timerCallback()
{
    if (themeFade < 1.0f)
    {
        themeFade = juce::jmin (1.0f, themeFade + 0.07f);
        theme = lerpPalette (prevThemePalette, getPaletteForTheme (currentTheme), themeFade);
        hardwareLnf.palette = theme;
        for (auto* l : { &labelVol, &labelFx }) l->setColour (juce::Label::textColourId, theme.textPrimary);
        for (auto* vl : { &valLabelVol, &valLabelFx }) vl->setColour (juce::Label::textColourId, theme.textSecondary);
        for (auto* b : { &modeButton, &miniButton, &shapeSelectBtn, &clearDrawBtn, &singularityColorBtn, &colorWhiteBtn, &clearWallBtn, &loadVideoBtn, &playPauseVideoBtn, &externalPlayerBtn })
            b->setColour (juce::TextButton::textColourOffId, theme.textPrimary);
        colorRedBtn.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (255, 110, 110));
        wallTextEditor.setColour (juce::TextEditor::backgroundColourId, theme.bgBotRight);
        wallTextEditor.setColour (juce::TextEditor::textColourId, theme.textPrimary);
        wallTextEditor.setColour (juce::TextEditor::outlineColourId, theme.borderGlow.withAlpha (0.55f));
        wallTextEditor.setColour (juce::TextEditor::focusedOutlineColourId, theme.accentPrimary);
    }

    int hostMode = (int) audioProcessor.apvts.getRawParameterValue ("mode")->load (std::memory_order_relaxed);
    if (hostMode != lastObservedMode)
        syncModeUI (hostMode, true);

    int hostSub = (int) audioProcessor.apvts.getRawParameterValue ("submode")->load (std::memory_order_relaxed);
    if (hostSub != lastObservedSubMode)
    {
        lastObservedSubMode = hostSub;
        if (lastObservedMode == 0) initGlassShape (hostSub % 6);
        else if (lastObservedMode == 1)
        {
            singularityPalette = hostSub % 3;
            const char* cNames[3] = { "Core: Solar", "Core: Theme", "Core: Crimson" };
            singularityColorBtn.setButtonText (cNames[singularityPalette]);
        }
        else if (lastObservedMode == 2)
        {
            phoneEffectIndex = hostSub % 6;
        }
        else if (lastObservedMode == 3)
        {
            wallColorMode = hostSub % 2;
            colorWhiteBtn.setToggleState (wallColorMode == 0, juce::dontSendNotification);
            colorRedBtn.setToggleState (wallColorMode == 1, juce::dontSendNotification);
        }
        resized();
    }

    if (modeTransitionAnim < 1.0f) modeTransitionAnim = juce::jmin (1.0f, modeTransitionAnim + 0.075f);
    float vol = (float) knobVol.getValue(), modeSpec = (float) knobFx.getValue();
    smoothKnobPos[0] += ((vol / 2.0f) - smoothKnobPos[0]) * 0.22f;
    smoothKnobPos[1] += (modeSpec     - smoothKnobPos[1]) * 0.22f;

    float sensMult = 0.85f + vol * 0.55f;
    float low  = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.8f * sensMult);
    float high = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.4f * sensMult);
    smoothLow  += (low  - smoothLow)  * 0.16f;
    smoothHigh += (high - smoothHigh) * 0.18f;

    float lowDelta = low - prevLow, highDelta = high - prevHigh;
    phase += 0.032f + smoothHigh * 0.14f;

    // Update ambient dust motes
    for (auto& m : ambientMotes)
    {
        m.x += m.vx + std::sin (phase * 0.5f + m.phase) * 0.0005f;
        m.y += m.vy * (1.0f + smoothLow * 1.5f);
        if (m.y < 0.0f) { m.y = 1.0f; m.x = rng.nextFloat(); }
        if (m.x < 0.0f) m.x += 1.0f; else if (m.x > 1.0f) m.x -= 1.0f;
    }

    auto bounds = getLocalBounds().toFloat();
    float topH = isMiniMode ? 0.0f : 86.0f, botH = isMiniMode ? 0.0f : 122.0f;
    float visW = bounds.getWidth(), visH = bounds.getHeight() - topH - botH, cx = visW * 0.5f, cy = topH + visH * 0.5f;

    if (lastObservedMode == 0)
    {
        prismRotY += 0.018f + smoothHigh * 0.055f; prismRotX = 0.24f + std::sin (phase * 0.4f) * 0.18f;
        bool shatter = (lowDelta > 0.11f && low > 0.22f) || (highDelta > 0.13f && high > 0.28f);
        if (lowDelta > 0.13f && low > 0.30f && prismWaves.size() < 5)
            prismWaves.push_back ({ 16.0f, juce::jmin (visW, visH) * 0.48f, 1.0f });

        for (auto it = prismWaves.begin(); it != prismWaves.end();) { it->radius += (it->maxRadius - it->radius) * 0.12f; it->life -= 0.032f; if (it->life <= 0.0f) it = prismWaves.erase (it); else ++it; }

        float springK = 0.055f * (1.15f - modeSpec * 0.72f);
        for (auto& sh : shards)
        {
            if (shatter && rng.nextFloat() < 0.82f)
            {
                Vec3 dir = sh.centerHome / (sh.centerHome.length() + 0.001f);
                float impulse = (3.4f + (low + high) * 6.0f) * (1.15f + modeSpec * 0.75f) * (0.6f + rng.nextFloat() * 0.8f);
                sh.vel += dir * impulse + Vec3 { (rng.nextFloat() - 0.5f) * 2.0f, (rng.nextFloat() - 0.5f) * 2.0f, (rng.nextFloat() - 0.5f) * 2.0f };
                sh.vrot += Vec3 { (rng.nextFloat() - 0.5f) * 0.20f, (rng.nextFloat() - 0.5f) * 0.20f, (rng.nextFloat() - 0.5f) * 0.20f };
            }
            sh.vel = (sh.vel - sh.offset * springK) * (0.86f + modeSpec * 0.05f); sh.offset += sh.vel;
            sh.vrot = (sh.vrot - sh.rot * (springK * 1.25f)) * 0.85f; sh.rot += sh.vrot;
        }
    }
    else if (lastObservedMode == 1)
    {
        float spinBoost = 0.55f + modeSpec * 2.2f + smoothHigh * 1.4f;
        float suctionPull = 0.35f + modeSpec * 1.45f + smoothLow * 1.65f;
        singularitySpin += 0.022f * spinBoost;

        for (auto& p : vortexParticles)
        {
            float gravAccel = 1.0f + std::pow (1.0f - juce::jlimit (0.0f, 1.0f, (p.radius - 32.0f) / 170.0f), 2.0f) * 2.8f;
            p.angle += p.baseSpeed * spinBoost * gravAccel * 0.55f;
            if (p.angle > juce::MathConstants<float>::twoPi) p.angle -= juce::MathConstants<float>::twoPi;
            p.radius -= suctionPull * gravAccel * (0.28f + p.layer * 0.08f);
            p.heat = juce::jlimit (0.0f, 1.0f, 1.0f - (p.radius - 34.0f) / 165.0f);
            if (p.radius < 34.0f) { p.radius = 185.0f + rng.nextFloat() * 25.0f; p.angle = rng.nextFloat() * juce::MathConstants<float>::twoPi; }
        }
    }
    else if (lastObservedMode == 2)
    {
        for (int i = 0; i < 6; ++i)
        {
            float target = (i == phoneEffectIndex) ? 1.0f : 0.0f;
            phoneBtnHoverAnim[i] += (target - phoneBtnHoverAnim[i]) * 0.22f;
        }
        if (phoneEffectIndex == 4)
        {
            for (auto& rd : phoneRainDrops)
            {
                rd.y += rd.speed * (0.7f + modeSpec * 0.8f);
                rd.x -= 0.003f;
                if (rd.y > 1.0f) { rd.y = 0.0f; rd.x = rng.nextFloat(); }
                if (rd.x < 0.0f) rd.x += 1.0f;
            }
        }
    }
    else if (lastObservedMode == 3)
    {
        wallResetTimer += 1.0f / 60.0f;
        if (wallResetTimer >= 15.0f) { wallResetTimer = 0.0f; initBulletWall (wallTextEditor.getText()); debris.clear(); tracers.clear(); }
        int remSec = juce::jmax (1, 15 - (int) wallResetTimer);
        clearWallBtn.setButtonText ("Reset " + juce::String (remSec) + "s");

        uziRecoil *= 0.72f; muzzleFlash *= 0.55f; if (shotCooldown > 0) shotCooldown--;
        for (auto& bh : bulletTargets) bh.flash *= 0.82f;
        float signal = std::max (low, high); int minDelay = juce::jmax (2, (int) (4.0f - modeSpec * 2.0f));
        if (signal > 0.14f && shotCooldown == 0)
        {
            shotCooldown = minDelay; uziRecoil = 1.0f; muzzleFlash = 1.0f;
            std::vector<int> targets;
            for (int i = 0; i < (int) bulletTargets.size(); ++i) if (! bulletTargets[i].shot) targets.push_back (i);
            if (! targets.empty())
            {
                BulletHoleTarget& tb = bulletTargets[targets[rng.nextInt ((int) targets.size())]];
                tb.shot = true; tb.flash = 1.0f;
                float wallX = visW * 0.025f, wallY = topH + visH * 0.03f, wallW = visW * 0.95f, wallH = visH * 0.68f;
                float hx = wallX + tb.normX * wallW, hy = wallY + tb.normY * wallH;
                uziAimX += (tb.normX - uziAimX) * 0.45f; uziAimY += (tb.normY - uziAimY) * 0.45f;
                float gx = cx + (uziAimX - 0.5f) * (visW * 0.44f), gy = topH + visH * 0.86f;
                tracers.push_back ({ gx, gy - 24.0f, hx, hy, 1.0f });
                debris.push_back ({ gx + 14.0f, gy - 4.0f, 2.8f + rng.nextFloat() * 3.2f, -3.8f - rng.nextFloat() * 2.2f, 0.0f, 0.35f, isMiniMode ? 3.5f : 5.5f, 1.0f, 1, juce::Colour::fromRGB (240, 225, 165) });
                int chips = 7 + (int) (modeSpec * 5.0f);
                for (int d = 0; d < chips; ++d)
                {
                    auto hitCol = (wallColorMode == 1) ? juce::Colour::fromRGB (255, 70, 70) : theme.accentPrimary;
                    auto col = (d < 4) ? hitCol : (d % 2 == 0 ? juce::Colour::fromRGB (115, 115, 122) : juce::Colour::fromRGB (65, 65, 72));
                    debris.push_back ({ hx, hy, (rng.nextFloat() - 0.5f) * (6.2f + modeSpec * 3.0f), -1.8f - rng.nextFloat() * 3.8f, rng.nextFloat() * 3.14f, (rng.nextFloat() - 0.5f) * 0.32f, (2.6f + rng.nextFloat() * 3.8f) * (isMiniMode ? 0.6f : 1.0f), 1.0f, (d < 4) ? 2 : 0, col });
                }
            }
        }
        for (auto it = tracers.begin(); it != tracers.end();) { it->life -= 0.22f; if (it->life <= 0.0f) it = tracers.erase (it); else ++it; }
        for (auto it = debris.begin(); it != debris.end();) { it->x += it->vx; it->y += it->vy; it->vy += (it->kind == 2) ? 0.09f : 0.26f; it->rot += it->vrot; it->life -= (it->kind == 2) ? 0.055f : 0.026f; if (it->life <= 0.0f) it = debris.erase (it); else ++it; }
    }
    else if (lastObservedMode == 4 && isVideoLoaded && videoPlayer != nullptr)
    {
        if (! videoPlayer->isPlaying())
            videoPlayer->play();
        videoPlayer->setPlaySpeed (juce::jlimit (0.35, 2.2, (double) (0.50 + modeSpec * 1.25)));
    }

    prevLow = low; prevHigh = high; repaint();
}

void BlessMiniAudioProcessorEditor::paint (juce::Graphics& g)
{
    int iw = getWidth(), ih = getHeight();
    rebuildTexturedChassis (iw, ih);
    g.drawImageAt (cachedChassis, 0, 0);

    float w = (float) iw, h = (float) ih;
    float modeSpec = (float) knobFx.getValue();
    float topH = isMiniMode ? 0.0f : 86.0f, botH = isMiniMode ? 0.0f : 122.0f, visH = h - topH - botH, cx = w * 0.5f, cy = topH + visH * 0.5f;

    // Ambient floating dust motes
    for (const auto& m : ambientMotes)
    {
        g.setColour (theme.accentPrimary.withAlpha (0.14f + smoothHigh * 0.14f));
        g.fillEllipse (m.x * w, topH + m.y * visH, m.size, m.size);
    }

    float ease = 1.0f - std::pow (1.0f - modeTransitionAnim, 3.0f), scale = (isMiniMode ? 0.52f : 1.0f) * (0.82f + 0.18f * ease);

    if (lastObservedMode == 0)
    {
        if (currentShapeIndex == 5 && shards.empty() && ! isMiniMode)
        {
            g.setFont (makeCalligraphy (15.0f, false));
            g.setColour (theme.textSecondary.withAlpha (0.75f));
            g.drawText ("Hold Left Mouse Button & Draw Any Shape", 20, (int) (cy - 14), iw - 40, 28, juce::Justification::centred);
        }
        if (isDrawingShape && customStrokePoints.size() > 1)
        {
            juce::Path drawPath; drawPath.startNewSubPath (customStrokePoints[0]);
            for (size_t i = 1; i < customStrokePoints.size(); ++i) drawPath.lineTo (customStrokePoints[i]);
            g.setColour (theme.accentPrimary); g.strokePath (drawPath, juce::PathStrokeType (2.4f));
        }

        float glowR = (38.0f + smoothLow * 42.0f + modeSpec * 48.0f) * scale;
        juce::ColourGradient core (theme.accentPrimary.withAlpha ((0.35f + modeSpec * 0.35f) * ease), cx, cy, juce::Colours::transparentBlack, cx + glowR * 1.5f, cy + glowR * 1.5f, true);
        g.setGradientFill (core); g.fillEllipse (cx - glowR * 1.5f, cy - glowR * 1.5f, glowR * 3.0f, glowR * 3.0f);

        for (const auto& pw : prismWaves) { g.setColour (theme.accentPrimary.withAlpha (pw.life * 0.42f * ease)); g.drawEllipse (cx - pw.radius * scale, cy - pw.radius * scale, pw.radius * 2.0f * scale, pw.radius * 2.0f * scale, 1.8f); }
        if (modeSpec > 0.35f) { g.setColour (theme.accentSecondary.withAlpha ((modeSpec - 0.35f) * 0.35f * ease)); for (int r = 0; r < 6; ++r) { float a = prismRotY + r * (juce::MathConstants<float>::pi / 3.0f); g.drawLine (cx - std::cos (a) * 160.0f * scale, cy - std::sin (a) * 160.0f * scale, cx + std::cos (a) * 160.0f * scale, cy + std::sin (a) * 160.0f * scale, 1.0f); } }

        struct Proj { juce::Point<float> p[3]; float depth, bright, alpha; };
        std::vector<Proj> list; list.reserve (shards.size());
        float cosY = std::cos (prismRotY), sinY = std::sin (prismRotY), cosX = std::cos (prismRotX), sinX = std::sin (prismRotX);
        for (const auto& sh : shards)
        {
            Proj ps; float avgZ = 0.0f, crx = std::cos (sh.rot.x), srx = std::sin (sh.rot.x), cry = std::cos (sh.rot.y), sry = std::sin (sh.rot.y);
            for (int i = 0; i < 3; ++i)
            {
                Vec3 loc = sh.homeVerts[i] - sh.centerHome; float ly1 = loc.y * crx - loc.z * srx, lz1 = loc.y * srx + loc.z * crx;
                Vec3 wld = sh.centerHome + sh.offset + Vec3 { loc.x * cry - lz1 * sry, ly1, loc.x * sry + lz1 * cry };
                float wx1 = wld.x * cosY - wld.z * sinY, wz1 = wld.x * sinY + wld.z * cosY, wy2 = wld.y * cosX - wz1 * sinX, wz2 = wld.y * sinX + wz1 * cosX;
                float persp = 310.0f / (310.0f + wz2 + 165.0f);
                ps.p[i] = { cx + wx1 * persp * scale * 1.55f, cy + wy2 * persp * scale * 1.55f }; avgZ += wz2;
            }
            ps.depth = avgZ / 3.0f; float light = juce::jlimit (0.25f, 1.0f, 0.72f - ps.depth / 150.0f); ps.bright = light * sh.reflectivity; ps.alpha = (0.30f + 0.42f * light) * ease; list.push_back (ps);
        }
        std::sort (list.begin(), list.end(), [] (const Proj& a, const Proj& b) { return a.depth > b.depth; });
        float caShift = smoothHigh * (4.5f + modeSpec * 5.0f) * scale;
        for (const auto& ps : list)
        {
            juce::Path tri; tri.startNewSubPath (ps.p[0]); tri.lineTo (ps.p[1]); tri.lineTo (ps.p[2]); tri.closeSubPath();
            juce::ColourGradient face (theme.accentPrimary.withAlpha (ps.alpha), ps.p[0].x, ps.p[0].y, theme.accentSecondary.withAlpha (ps.alpha * 0.45f), ps.p[2].x, ps.p[2].y, false);
            g.setGradientFill (face); g.fillPath (tri);
            if (caShift > 0.6f)
            {
                juce::Path triR = tri, triB = tri;
                triR.applyTransform (juce::AffineTransform::translation (-caShift, 0.0f)); triB.applyTransform (juce::AffineTransform::translation (caShift, 0.0f));
                g.setColour (juce::Colour::fromRGB (255, 65, 95).withAlpha (ps.bright * 0.34f * ease)); g.strokePath (triR, juce::PathStrokeType (1.0f));
                g.setColour (juce::Colour::fromRGB (65, 215, 255).withAlpha (ps.bright * 0.34f * ease)); g.strokePath (triB, juce::PathStrokeType (1.0f));
            }
            g.setColour (theme.accentPrimary.withAlpha (juce::jlimit (0.15f, 0.95f, ps.bright * 1.1f * ease))); g.strokePath (tri, juce::PathStrokeType (1.1f + modeSpec * 0.6f));
        }
    }
    else if (lastObservedMode == 1)
    {
        juce::Colour coreWarm  = (singularityPalette == 0) ? juce::Colour::fromRGB (255, 195, 90)
                               : (singularityPalette == 2 ? juce::Colour::fromRGB (255, 75, 105) : theme.accentPrimary.interpolatedWith (juce::Colours::white, 0.35f));
        juce::Colour midAmber  = (singularityPalette == 0) ? juce::Colour::fromRGB (255, 112, 28)
                               : (singularityPalette == 2 ? juce::Colour::fromRGB (210, 24, 65) : theme.accentPrimary);
        juce::Colour deepOuter = (singularityPalette == 0) ? juce::Colour::fromRGB (130, 32, 12)
                               : (singularityPalette == 2 ? juce::Colour::fromRGB (85, 8, 28) : theme.accentSecondary);

        float bhR = (36.0f + smoothLow * 10.0f) * scale;
        float haloR = bhR * (3.2f + modeSpec * 1.6f + smoothHigh * 0.5f);

        juce::ColourGradient ambientLens (midAmber.withAlpha ((0.32f + modeSpec * 0.34f) * ease), cx, cy,
                                          juce::Colours::transparentBlack, cx + haloR, cy + haloR, true);
        ambientLens.addColour (0.35, deepOuter.withAlpha ((0.24f + modeSpec * 0.25f) * ease));
        g.setGradientFill (ambientLens);
        g.fillEllipse (cx - haloR, cy - haloR, haloR * 2.0f, haloR * 2.0f);

        for (int ring = 0; ring < 4; ++ring)
        {
            float cycle = std::fmod (singularitySpin * 0.35f + ring * 0.25f, 1.0f);
            float rBase = (182.0f * (1.0f - cycle) + bhR * 0.95f * cycle) * scale;
            float ringAlpha = std::sin (cycle * juce::MathConstants<float>::pi) * (0.28f + modeSpec * 0.38f) * ease;

            juce::Path waveRing;
            const int segs = 72;
            for (int s = 0; s <= segs; ++s)
            {
                float a = ((float) s / segs) * juce::MathConstants<float>::twoPi;
                float sample = audioProcessor.waveform[(s * 3) % BlessMiniAudioProcessor::scopeSize].load (std::memory_order_relaxed);
                float warp = sample * (24.0f * (1.0f - cycle) + 6.0f) * (0.4f + modeSpec * 0.9f) * scale;
                float twistA = a + cycle * (1.4f + modeSpec * 1.8f);
                float px = cx + std::cos (twistA) * (rBase + warp);
                float py = cy + std::sin (twistA) * (rBase + warp) * 0.84f;
                if (s == 0) waveRing.startNewSubPath (px, py);
                else waveRing.lineTo (px, py);
            }
            waveRing.closeSubPath();
            g.setColour (coreWarm.withAlpha (ringAlpha));
            g.strokePath (waveRing, juce::PathStrokeType (1.2f + (1.0f - cycle) * 1.0f));
        }

        float einsteinR = bhR * (1.36f + smoothHigh * 0.14f);
        juce::ColourGradient einsteinGrad (coreWarm.withAlpha ((0.42f + modeSpec * 0.35f) * ease), cx, cy - einsteinR,
                                           juce::Colours::transparentBlack, cx, cy + einsteinR * 0.3f, false);
        g.setGradientFill (einsteinGrad);
        g.drawEllipse (cx - einsteinR * 1.15f, cy - einsteinR, einsteinR * 2.30f, einsteinR * 2.0f, 3.5f + modeSpec * 2.5f);

        float tiltAngle = -0.22f + std::sin (singularitySpin * 0.25f) * 0.04f;
        {
            juce::Graphics::ScopedSaveState backDisk (g);
            g.addTransform (juce::AffineTransform::rotation (tiltAngle, cx, cy));
            for (const auto& p : vortexParticles)
            {
                if (std::sin (p.angle) >= 0.0f) continue;
                float rx = p.radius * 1.32f * scale, ry = p.radius * 0.32f * scale;
                float a1 = p.angle, a2 = p.angle - p.trailLen * (0.6f + modeSpec * 0.9f);
                float x1 = cx + std::cos (a1) * rx, y1 = cy + std::sin (a1) * ry;
                float x2 = cx + std::cos (a2) * (rx * 1.04f), y2 = cy + std::sin (a2) * (ry * 1.04f);
                g.setColour (deepOuter.interpolatedWith (midAmber, p.heat).withAlpha ((0.25f + p.heat * 0.45f) * ease));
                g.drawLine (x2, y2, x1, y1, p.size * scale);
            }
        }

        g.setColour (juce::Colours::black);
        g.fillEllipse (cx - bhR, cy - bhR, bhR * 2.0f, bhR * 2.0f);
        g.setColour (midAmber.withAlpha ((0.35f + modeSpec * 0.30f) * ease));
        g.drawEllipse (cx - bhR * 1.08f, cy - bhR * 1.08f, bhR * 2.16f, bhR * 2.16f, 3.0f);
        g.setColour (coreWarm.interpolatedWith (juce::Colours::white, 0.55f).withAlpha ((0.82f + smoothHigh * 0.18f) * ease));
        g.drawEllipse (cx - bhR, cy - bhR, bhR * 2.0f, bhR * 2.0f, 1.8f + modeSpec * 1.2f);

        {
            juce::Graphics::ScopedSaveState frontDisk (g);
            g.addTransform (juce::AffineTransform::rotation (tiltAngle, cx, cy));
            for (const auto& p : vortexParticles)
            {
                if (std::sin (p.angle) < 0.0f) continue;
                float rx = p.radius * 1.32f * scale, ry = p.radius * 0.32f * scale;
                float a1 = p.angle, a2 = p.angle - p.trailLen * (0.6f + modeSpec * 0.9f);
                float x1 = cx + std::cos (a1) * rx, y1 = cy + std::sin (a1) * ry;
                float x2 = cx + std::cos (a2) * (rx * 1.04f), y2 = cy + std::sin (a2) * (ry * 1.04f);
                g.setColour (midAmber.interpolatedWith (coreWarm, p.heat).withAlpha ((0.45f + p.heat * 0.55f) * ease));
                g.drawLine (x2, y2, x1, y1, p.size * 1.15f * scale);
            }
        }
    }
    else if (lastObservedMode == 2)
    {
        // III. Detailed Pocket Phone with 6 Interactive Picture Buttons
        float phW = isMiniMode ? 120.0f : 236.0f;
        float phH = isMiniMode ? 185.0f : 352.0f;
        auto phoneRect = juce::Rectangle<float> (cx - phW * 0.5f, cy - phH * 0.5f + 4.0f, phW, phH);

        // Antenna
        float antW = isMiniMode ? 7.0f : 12.0f, antH = isMiniMode ? 16.0f : 28.0f;
        g.setColour (theme.bgBotRight);
        g.fillRoundedRectangle (phoneRect.getRight() - antW * 2.4f, phoneRect.getY() - antH + 4.0f, antW, antH, 3.0f);
        g.setColour (theme.borderGlow.withAlpha (0.65f));
        g.drawRoundedRectangle (phoneRect.getRight() - antW * 2.4f, phoneRect.getY() - antH + 4.0f, antW, antH, 3.0f, 1.2f);

        // Deep phone drop shadow
        g.setColour (juce::Colours::black.withAlpha (0.72f));
        g.fillRoundedRectangle (phoneRect.translated (4.0f, 8.0f), 22.0f);

        // Metallic Phone Body
        juce::ColourGradient bodyGrad (theme.bgMid1.brighter (0.16f), phoneRect.getX(), phoneRect.getY(),
                                       theme.bgBotRight, phoneRect.getRight(), phoneRect.getBottom(), false);
        g.setGradientFill (bodyGrad);
        g.fillRoundedRectangle (phoneRect, 22.0f);
        g.setColour (theme.borderGlow.withAlpha (0.85f));
        g.drawRoundedRectangle (phoneRect, 22.0f, 1.8f);

        // Earpiece speaker grille
        float spkW = phW * 0.28f;
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.fillRoundedRectangle (cx - spkW * 0.5f, phoneRect.getY() + 11.0f, spkW, 4.0f, 2.0f);

        // Recessed Phone Screen
        auto scrRect = phoneRect.reduced (isMiniMode ? 10.0f : 16.0f, 0.0f);
        scrRect.setTop (phoneRect.getY() + (isMiniMode ? 22.0f : 26.0f));
        scrRect.setHeight (phH * 0.34f);

        g.setColour (juce::Colour::fromRGB (8, 10, 14));
        g.fillRoundedRectangle (scrRect, 10.0f);
        g.setColour (theme.accentPrimary.withAlpha (0.45f));
        g.drawRoundedRectangle (scrRect, 10.0f, 1.3f);

        // Screen Environment Visual + Live Waveform
        {
            juce::Graphics::ScopedSaveState scrClip (g);
            juce::Path sp; sp.addRoundedRectangle (scrRect.reduced (1.5f), 8.5f);
            g.reduceClipRegion (sp);

            if (phoneEffectIndex == 4) // Rainy screen visual
            {
                g.setColour (theme.accentPrimary.withAlpha (0.45f));
                for (const auto& rd : phoneRainDrops)
                {
                    float rx = scrRect.getX() + rd.x * scrRect.getWidth();
                    float ry = scrRect.getY() + rd.y * scrRect.getHeight();
                    g.drawLine (rx, ry, rx - 3.0f, ry + rd.len, 1.1f);
                }
            }

            juce::Path pWave;
            for (int i = 0; i < 48; ++i)
            {
                float s = audioProcessor.waveform[(i * 5) % BlessMiniAudioProcessor::scopeSize].load (std::memory_order_relaxed);
                float px = scrRect.getX() + 8.0f + ((float) i / 47.0f) * (scrRect.getWidth() - 16.0f);
                float py = scrRect.getCentreY() + juce::jlimit (-scrRect.getHeight() * 0.32f, scrRect.getHeight() * 0.32f, s * 36.0f);
                if (i == 0) pWave.startNewSubPath (px, py); else pWave.lineTo (px, py);
            }
            g.setColour (theme.accentPrimary);
            g.strokePath (pWave, juce::PathStrokeType (1.6f));

            const char* envNames[6] = { "WALKIE-TALKIE", "UNDERWATER", "OLD VINYL", "SOFT WALLS", "RAINY WEATHER", "OPEN AIR" };
            g.setFont (makeCalligraphy (isMiniMode ? 9.5f : 12.0f, true));
            g.setColour (theme.textPrimary);
            g.drawText (envNames[phoneEffectIndex], scrRect.toNearestInt().removeFromTop (22), juce::Justification::centred);
        }

        // 6 Picture Buttons Grid (3 columns x 2 rows)
        auto keypadArea = phoneRect.reduced (isMiniMode ? 10.0f : 16.0f, 0.0f);
        keypadArea.setTop (scrRect.getBottom() + (isMiniMode ? 10.0f : 14.0f));
        keypadArea.setBottom (phoneRect.getBottom() - (isMiniMode ? 12.0f : 16.0f));

        float gap = isMiniMode ? 5.0f : 9.0f;
        float bw = (keypadArea.getWidth() - gap * 2.0f) / 3.0f;
        float bh = (keypadArea.getHeight() - gap) / 2.0f;
        const char* shortTags[6] = { "1.RADIO", "2.WATER", "3.VINYL", "4.WALLS", "5.RAIN", "6.AIR" };

        for (int idx = 0; idx < 6; ++idx)
        {
            int col = idx % 3, row = idx / 3;
            juce::Rectangle<float> br (keypadArea.getX() + col * (bw + gap), keypadArea.getY() + row * (bh + gap), bw, bh);
            phoneBtnRects[idx] = br;
            bool isSel = (idx == phoneEffectIndex);
            float hAnim = phoneBtnHoverAnim[idx];

            g.setColour (juce::Colours::black.withAlpha (0.65f));
            g.fillRoundedRectangle (br.translated (0.0f, 2.0f), 9.0f);

            juce::ColourGradient btnGrad (theme.accentPrimary.withAlpha (0.12f + hAnim * 0.36f), br.getX(), br.getY(),
                                          theme.bgBotRight, br.getX(), br.getBottom(), false);
            g.setGradientFill (btnGrad);
            g.fillRoundedRectangle (br, 9.0f);

            g.setColour (theme.borderGlow.withAlpha (isSel ? 1.0f : 0.38f));
            g.drawRoundedRectangle (br, 9.0f, isSel ? 1.8f : 1.0f);

            auto iconZone = br.reduced (4.0f);
            if (! isMiniMode)
            {
                auto lblZone = iconZone.removeFromBottom (14.0f);
                g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
                g.setColour (isSel ? theme.accentPrimary : theme.textSecondary);
                g.drawText (shortTags[idx], lblZone.toNearestInt(), juce::Justification::centred);
            }
            drawPhoneEnvironmentIcon (g, idx, iconZone, isSel);
        }
    }
    else if (lastObservedMode == 3)
    {
        float wallX = w * 0.025f, wallY = topH + visH * 0.03f, wallW = w * 0.95f, wallH = visH * 0.68f;
        juce::ColourGradient wallSlab (theme.bgMid1, wallX, wallY, theme.bgBotRight, wallX, wallY + wallH, false);
        g.setGradientFill (wallSlab); g.fillRoundedRectangle (wallX, wallY, wallW, wallH, 6.0f);

        g.setColour (juce::Colours::black.withAlpha (0.28f * ease));
        for (int s = 1; s <= 3; ++s) g.drawVerticalLine ((int) (wallX + wallW * (s * 0.25f)), wallY + 2.0f, wallY + wallH - 2.0f);
        g.drawHorizontalLine ((int) (wallY + wallH * 0.5f), wallX + 2.0f, wallX + wallW - 2.0f);
        g.setColour (theme.borderGlow.withAlpha ((0.35f + modeSpec * 0.55f) * ease));
        g.drawRoundedRectangle (wallX, wallY, wallW, wallH, 6.0f, 1.2f + modeSpec * 1.2f);

        juce::Colour holeCoreCol = (wallColorMode == 1) ? juce::Colour::fromRGB (245, 36, 46) : theme.accentPrimary;
        juce::Colour holeGlowCol = (wallColorMode == 1) ? juce::Colour::fromRGB (255, 25, 35) : theme.accentPrimary;

        for (const auto& bh : bulletTargets)
        {
            if (! bh.shot) continue;
            float hx = wallX + bh.normX * wallW, hy = wallY + bh.normY * wallH, hr = bh.radius * scale;
            float glowRad = hr * (2.2f + bh.flash * 1.6f + smoothHigh * 0.6f);
            juce::ColourGradient hg (holeGlowCol.withAlpha ((0.36f + bh.flash * 0.45f) * ease), hx, hy, juce::Colours::transparentBlack, hx + glowRad, hy + glowRad, true);
            g.setGradientFill (hg); g.fillEllipse (hx - glowRad, hy - glowRad, glowRad * 2.0f, glowRad * 2.0f);

            g.setColour (juce::Colours::black.withAlpha (0.72f * ease));
            for (int k = 0; k < 5; ++k) { float ca = bh.crackAngles[k], cl = hr * bh.crackLengths[k]; g.drawLine (hx + std::cos (ca) * hr * 0.7f, hy + std::sin (ca) * hr * 0.7f, hx + std::cos (ca) * cl, hy + std::sin (ca) * cl, 1.1f); }
            g.setColour (juce::Colour::fromRGB (10, 10, 12).withAlpha (0.88f * ease)); g.fillEllipse (hx - hr * 1.18f, hy - hr * 1.18f, hr * 2.36f, hr * 2.36f);
            g.setColour (holeCoreCol.withAlpha (ease)); g.fillEllipse (hx - hr * 0.82f, hy - hr * 0.82f, hr * 1.64f, hr * 1.64f);
        }

        juce::Colour tracerCol = (wallColorMode == 1) ? juce::Colour::fromRGB (255, 90, 95) : theme.accentPrimary;
        for (const auto& tr : tracers) { g.setColour (tracerCol.withAlpha (tr.life * ease)); g.drawLine (tr.x1, tr.y1, tr.x2, tr.y2, 2.0f + modeSpec * 1.5f); }
        for (const auto& d : debris) { juce::Graphics::ScopedSaveState state (g); g.addTransform (juce::AffineTransform::rotation (d.rot, d.x, d.y)); g.setColour (d.col.withAlpha (juce::jlimit (0.0f, 1.0f, d.life) * ease)); g.fillRect (d.x - d.size * 0.5f, d.y - d.size * 0.5f, d.size, d.size); }

        float gx = cx + (uziAimX - 0.5f) * (w * 0.44f), gy = topH + visH * 0.86f + uziRecoil * 8.0f * scale, aim = (uziAimX - 0.5f) * 0.42f;
        juce::Graphics::ScopedSaveState gun (g); g.addTransform (juce::AffineTransform::rotation (aim, gx, gy));
        if (modeSpec > 0.35f) { g.setColour (tracerCol.withAlpha ((modeSpec - 0.35f) * 0.65f * ease)); g.drawLine (gx + 6.0f * scale, gy - 20.0f * scale, gx + 6.0f * scale, gy - 220.0f * scale, 1.2f); }
        if (muzzleFlash > 0.08f) { float mfR = (18.0f + muzzleFlash * 22.0f + modeSpec * 12.0f) * scale; juce::Path star; star.addStar ({ gx, gy - 42.0f * scale }, 6, mfR * 0.3f, mfR, muzzleFlash * 0.5f); g.setColour (tracerCol.withAlpha (muzzleFlash * 0.85f)); g.fillPath (star); }
        g.setColour (theme.bgMid2); g.fillRect (gx - 4.5f * scale, gy - 40.0f * scale, 9.0f * scale, 18.0f * scale);
        juce::ColourGradient body (theme.accentPrimary, gx - 15.0f * scale, gy, theme.bgBotRight, gx + 15.0f * scale, gy, false);
        g.setGradientFill (body); g.fillRoundedRectangle (gx - 15.0f * scale, gy - 22.0f * scale, 30.0f * scale, 42.0f * scale, 3.5f);
        g.setColour (theme.textPrimary); g.fillRoundedRectangle (gx - 5.5f * scale, gy + (-2.0f + uziRecoil * 10.0f) * scale, 11.0f * scale, 6.5f * scale, 2.0f);
        g.setColour (theme.bgBotRight); g.fillRect (gx - 7.5f * scale, gy + 20.0f * scale, 15.0f * scale, 26.0f * scale);
    }
    else if (lastObservedMode == 4)
    {
        auto vidBox = juce::Rectangle<float> (18.0f, topH + 12.0f, w - 36.0f, visH - 24.0f);
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.fillRoundedRectangle (vidBox.translated (0.0f, 4.0f), 10.0f);
        g.setColour (theme.bgBotRight.withAlpha (0.92f));
        g.fillRoundedRectangle (vidBox, 10.0f);
        g.setColour (theme.borderGlow.withAlpha (0.50f + smoothLow * 0.45f));
        g.drawRoundedRectangle (vidBox, 10.0f, 1.8f + smoothLow * 2.0f);
        if (! isVideoLoaded)
        {
            g.setFont (makeCalligraphy (14.5f, false));
            g.setColour (theme.textSecondary);
            g.drawText (videoStatusText, vidBox.toNearestInt().reduced (16), juce::Justification::centred);
        }
    }

    if (! isMiniMode)
    {
        float headerH = 86.0f;
        juce::ColourGradient topGlass (theme.accentPrimary.withAlpha (0.14f), 0.0f, 0.0f, theme.bgBotRight.withAlpha (0.92f), 0.0f, headerH, false);
        g.setGradientFill (topGlass); g.fillRect (0.0f, 0.0f, w, headerH);

        juce::ColourGradient botGlass (theme.bgBotRight.withAlpha (0.94f), 0.0f, h - botH, theme.accentPrimary.withAlpha (0.12f), 0.0f, h, false);
        g.setGradientFill (botGlass); g.fillRect (0.0f, h - botH, w, botH);
        g.setColour (theme.borderGlow.withAlpha (0.58f)); g.drawHorizontalLine ((int) headerH, 0.0f, w); g.drawHorizontalLine ((int) (h - botH), 0.0f, w);

        // Draw 4 interactive Theme Swatches
        for (int i = 0; i < 4; ++i)
        {
            auto sw = themeSwatchRects[i];
            auto pal = getPaletteForTheme (i);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.fillEllipse (sw.translated (0.0f, 1.5f));
            g.setColour (pal.accentPrimary);
            g.fillEllipse (sw);
            if (i == currentTheme)
            {
                g.setColour (juce::Colours::white);
                g.drawEllipse (sw.expanded (2.5f), 1.4f);
            }
        }

        // Progress bars under top of bottom deck for the 2 big knobs
        float deckX = 46.0f, colW = (w - 92.0f) / 2.0f;
        for (int i = 0; i < 2; ++i)
        {
            float bx = deckX + i * colW + 24.0f, bw = colW - 48.0f, by = h - botH + 5.0f;
            g.setColour (theme.accentPrimary.withAlpha (0.16f)); g.fillRoundedRectangle (bx, by, bw, 2.5f, 1.2f);
            g.setColour (theme.accentPrimary.withAlpha (0.90f)); g.fillRoundedRectangle (bx, by, juce::jlimit (0.0f, 1.0f, smoothKnobPos[i]) * bw, 2.5f, 1.2f);
        }

        // Mini Scope
        juce::Path scope;
        for (int i = 0; i < 32; ++i)
        {
            float s = audioProcessor.waveform[(i * 8) % BlessMiniAudioProcessor::scopeSize].load (std::memory_order_relaxed);
            float px = 278.0f + ((float) i / 31.0f) * 76.0f;
            float py = 26.0f + juce::jlimit (-12.0f, 12.0f, s * 22.0f);
            if (i == 0) scope.startNewSubPath (px, py); else scope.lineTo (px, py);
        }
        g.setColour (theme.accentPrimary.withAlpha (0.86f));
        g.strokePath (scope, juce::PathStrokeType (1.4f));

        juce::String titleText = "blessmini";
        if (lastObservedMode == 1)
        {
            int plusCount = (int) (modeSpec * 6.0f);
            for (int k = 0; k < plusCount; ++k) titleText += "+";
        }
        g.setFont (makeCalligraphy (19.0f, true));
        g.setColour (theme.textPrimary);
        g.drawText (titleText, 356, 12, 114, 26, juce::Justification::centred);
    }

    if (modeTransitionAnim < 1.0f)
    {
        g.setColour (theme.accentPrimary.withAlpha ((1.0f - modeTransitionAnim) * 0.20f));
        g.fillRect (0.0f, topH, w, visH);
    }

    // Outer chassis frame & 8 machined hex bolts
    g.setColour (theme.borderGlow.withAlpha (0.80f));
    g.drawRect (getLocalBounds().toFloat().reduced (0.5f), 2.0f);

    float ro = 7.5f;
    drawHexBolt (g, ro, ro, 2.8f);
    drawHexBolt (g, w - ro, ro, 2.8f);
    drawHexBolt (g, ro, h - ro, 2.8f);
    drawHexBolt (g, w - ro, h - ro, 2.8f);
    if (! isMiniMode)
    {
        drawHexBolt (g, ro, 86.0f, 2.4f);
        drawHexBolt (g, w - ro, 86.0f, 2.4f);
        drawHexBolt (g, ro, h - 122.0f, 2.4f);
        drawHexBolt (g, w - ro, h - 122.0f, 2.4f);
    }
}

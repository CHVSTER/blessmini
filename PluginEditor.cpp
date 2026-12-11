#include "PluginEditor.h"
#include <cmath>
#include <algorithm>
#include <string>

static juce::Font makeCalligraphy (float size, bool bold) { return juce::Font (juce::FontOptions ("Georgia", size, bold ? (juce::Font::bold | juce::Font::italic) : juce::Font::italic)); }

static UiThemePalette getPaletteForTheme (int idx)
{
    if (idx == 1) // Pastel
        return { juce::Colour::fromRGB (46, 40, 54), juce::Colour::fromRGB (66, 56, 76), juce::Colour::fromRGB (34, 30, 42), juce::Colour::fromRGB (22, 19, 28),
                 juce::Colour::fromRGB (255, 196, 224), juce::Colour::fromRGB (182, 238, 224), juce::Colour::fromRGB (255, 244, 250), juce::Colour::fromRGB (214, 196, 220), juce::Colour::fromRGB (255, 196, 224) };
    if (idx == 2) // Neon
        return { juce::Colour::fromRGB (14, 10, 26), juce::Colour::fromRGB (24, 16, 44), juce::Colour::fromRGB (10, 8, 20), juce::Colour::fromRGB (5, 4, 12),
                 juce::Colour::fromRGB (0, 255, 215), juce::Colour::fromRGB (255, 42, 165), juce::Colour::fromRGB (235, 255, 252), juce::Colour::fromRGB (165, 145, 225), juce::Colour::fromRGB (0, 255, 215) };
    if (idx == 3) // Cold
        return { juce::Colour::fromRGB (18, 28, 42), juce::Colour::fromRGB (28, 44, 64), juce::Colour::fromRGB (14, 22, 34), juce::Colour::fromRGB (8, 13, 22),
                 juce::Colour::fromRGB (150, 220, 255), juce::Colour::fromRGB (105, 165, 235), juce::Colour::fromRGB (232, 246, 255), juce::Colour::fromRGB (155, 190, 220), juce::Colour::fromRGB (150, 220, 255) };
    // Monochrome
    return { juce::Colour::fromRGB (28, 28, 32), juce::Colour::fromRGB (40, 40, 46), juce::Colour::fromRGB (14, 14, 17), juce::Colour::fromRGB (8, 8, 10),
             juce::Colours::white, juce::Colour::fromRGB (180, 180, 190), juce::Colour::fromRGB (242, 242, 246), juce::Colour::fromRGB (185, 185, 195), juce::Colours::white };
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

void MonochromeCalligraphyLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f, angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    auto centre = bounds.getCentre();
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (centre.x - radius + 1.5f, centre.y - radius + 2.5f, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient outerBezel (palette.accentPrimary.interpolatedWith (juce::Colours::white, 0.45f), centre.x - radius, centre.y - radius, palette.bgBotRight, centre.x + radius, centre.y + radius, false);
    outerBezel.addColour (0.45, palette.accentSecondary.withAlpha (0.75f));
    g.setGradientFill (outerBezel); g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    for (int i = 0; i <= 10; ++i)
    {
        float frac = (float) i / 10.0f, tickA = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle);
        bool lit = frac <= sliderPos + 0.01f;
        g.setColour (lit ? palette.accentPrimary : palette.bgMid2.brighter (0.25f));
        g.drawLine (centre.x + std::sin (tickA) * radius * 0.80f, centre.y - std::cos (tickA) * radius * 0.80f,
                    centre.x + std::sin (tickA) * radius * 0.94f, centre.y - std::cos (tickA) * radius * 0.94f, lit ? 1.6f : 1.0f);
    }

    float innerR = radius * 0.72f;
    juce::ColourGradient obsidian (palette.bgMid1, centre.x - innerR * 0.5f, centre.y - innerR, palette.bgBotRight, centre.x + innerR * 0.5f, centre.y + innerR, false);
    g.setGradientFill (obsidian); g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour (palette.accentPrimary.withAlpha (0.25f)); g.fillEllipse (centre.x - innerR * 0.62f, centre.y - innerR * 0.80f, innerR * 1.24f, innerR * 0.58f);

    juce::Path valueArc; valueArc.addCentredArc (centre.x, centre.y, radius * 0.87f, radius * 0.87f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (palette.accentPrimary.withAlpha (0.95f)); g.strokePath (valueArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer; pointer.addRoundedRectangle (-1.5f, -innerR + 2.0f, 3.0f, innerR * 0.56f, 1.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (palette.accentPrimary); g.fillPath (pointer);
}

void MonochromeCalligraphyLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&, bool isHighlighted, bool isDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    float corner = bounds.getHeight() * 0.48f; bool toggled = button.getToggleState();
    juce::ColourGradient pillGrad (palette.accentPrimary.withAlpha (toggled ? 0.52f : (isHighlighted ? 0.34f : 0.18f)), 0.0f, bounds.getY(),
                                   palette.bgBotRight.withAlpha (isDown ? 0.85f : 0.65f), 0.0f, bounds.getBottom(), false);
    g.setGradientFill (pillGrad); g.fillRoundedRectangle (bounds, corner);
    auto gloss = bounds.reduced (3.0f, 1.5f); gloss.setHeight (gloss.getHeight() * 0.42f);
    g.setColour (palette.accentPrimary.withAlpha (0.24f)); g.fillRoundedRectangle (gloss, corner * 0.7f);
    g.setColour (palette.borderGlow.withAlpha (toggled ? 1.0f : (isHighlighted ? 0.90f : 0.58f)));
    g.drawRoundedRectangle (bounds, corner, toggled ? 1.5f : 1.1f);
}

BlessMiniAudioProcessorEditor::BlessMiniAudioProcessorEditor (BlessMiniAudioProcessor& p) : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&monoLnf);
    auto initKnob = [this] (juce::Slider& s, juce::Label& l, juce::Label& vl, int index)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.onValueChange = [this, &s, &vl, index]
        {
            double v = s.getValue();
            vl.setText (index == 2 ? ((v >= 0 ? "+" : "") + juce::String (v, 1) + " st") : ((index == 1 || index == 3) ? (juce::String ((int) (v * 100)) + "%") : juce::String (v, 2)), juce::dontSendNotification);
        };
        addAndMakeVisible (s);
        l.setJustificationType (juce::Justification::centred); l.setFont (makeCalligraphy (13.0f, true)); addAndMakeVisible (l);
        vl.setJustificationType (juce::Justification::centred); vl.setFont (makeCalligraphy (11.0f, false)); addAndMakeVisible (vl);
    };
    initKnob (knob1, label1, valLabel1, 0); initKnob (knob2, label2, valLabel2, 1); initKnob (knob3, label3, valLabel3, 2); initKnob (knob4, label4, valLabel4, 3);

    att1 = std::make_unique<SliderAttachment> (audioProcessor.apvts, "volume",   knob1);
    att2 = std::make_unique<SliderAttachment> (audioProcessor.apvts, "space",    knob2);
    att3 = std::make_unique<SliderAttachment> (audioProcessor.apvts, "pitch",    knob3);
    att4 = std::make_unique<SliderAttachment> (audioProcessor.apvts, "modespec", knob4);

    modeButton.onClick = [this] { setAutomatableInt (audioProcessor.apvts, "mode", (lastObservedMode + 1) % 5); };
    addAndMakeVisible (modeButton);

    themeButton.onClick = [this] { applyTheme ((currentTheme + 1) % 4); };
    addAndMakeVisible (themeButton);

    miniButton.setButtonText ("Mini");
    miniButton.onClick = [this] { isMiniMode = ! isMiniMode; miniButton.setButtonText (isMiniMode ? "Full" : "Mini"); modeTransitionAnim = 0.0f; cachedW = 0; setSize (isMiniMode ? 225 : 520, isMiniMode ? 225 : 580); };
    addAndMakeVisible (miniButton);

    // Mode 1 controls
    shapeSelectBtn.setButtonText ("Shape: Prism");
    shapeSelectBtn.onClick = [this] { setAutomatableInt (audioProcessor.apvts, "submode", (currentShapeIndex + 1) % 6); };
    addChildComponent (shapeSelectBtn);

    clearDrawBtn.setButtonText ("Clear Draw");
    clearDrawBtn.onClick = [this] { customStrokePoints.clear(); shards.clear(); };
    addChildComponent (clearDrawBtn);

    // Mode 2 (Singularity) controls
    singularityColorBtn.setButtonText ("Core: Solar");
    singularityColorBtn.onClick = [this] { setAutomatableInt (audioProcessor.apvts, "submode", (singularityPalette + 1) % 3); };
    addChildComponent (singularityColorBtn);

    // Mode 3 controls
    turretControlBtn.setButtonText ("Guns: Auto");
    turretControlBtn.onClick = [this] { setAutomatableInt (audioProcessor.apvts, "submode", isManualTurret ? 0 : 1); };
    addChildComponent (turretControlBtn);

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

    colorWhiteBtn.setButtonText ("White"); colorWhiteBtn.onClick = [this] { setAutomatableInt (audioProcessor.apvts, "submode", 0); }; addChildComponent (colorWhiteBtn);
    colorRedBtn.setButtonText ("Red");     colorRedBtn.onClick   = [this] { setAutomatableInt (audioProcessor.apvts, "submode", 1); }; addChildComponent (colorRedBtn);
    clearWallBtn.setButtonText ("Reset 15s"); clearWallBtn.onClick = [this] { initBulletWall (wallTextEditor.getText()); debris.clear(); tracers.clear(); wallResetTimer = 0.0f; }; addChildComponent (clearWallBtn);

    // Mode 5 (Simple Video Player: just load and play your video file)
    loadVideoBtn.setButtonText ("Load Video");
    loadVideoBtn.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser> ("Select Video File", juce::File {}, "*.mp4;*.mov;*.avi;*.mkv;*.webm;*.m4v");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file.existsAsFile())
                loadVideoFile (file);
        });
    };
    addChildComponent (loadVideoBtn);

    applyTheme (audioProcessor.uiThemeIndex);
    initGlassShape (0);
    initSingularity();
    initBulletWall (audioProcessor.customWallText);

    int initialMode = (int) audioProcessor.apvts.getRawParameterValue ("mode")->load();
    syncModeUI (initialMode, true);

    setSize (520, 580);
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
    audioProcessor.savedVideoPath = file.getFullPathName();

    if (videoPlayer == nullptr)
    {
        videoPlayer = std::make_unique<juce::VideoComponent> (true);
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
        videoStatusText = "Cannot load video: " + res.getErrorMessage();
    }
    resized();
}

void BlessMiniAudioProcessorEditor::applyTheme (int themeIdx)
{
    currentTheme = themeIdx % 4;
    audioProcessor.uiThemeIndex = currentTheme;
    theme = getPaletteForTheme (currentTheme);
    monoLnf.palette = theme;
    cachedTheme = -1;

    const char* tNames[4] = { "Mono", "Pastel", "Neon", "Cold" };
    themeButton.setButtonText (tNames[currentTheme]);

    for (auto* l : { &label1, &label2, &label3, &label4 }) l->setColour (juce::Label::textColourId, theme.textPrimary);
    for (auto* vl : { &valLabel1, &valLabel2, &valLabel3, &valLabel4 }) vl->setColour (juce::Label::textColourId, theme.textSecondary);
    for (auto* b : { &modeButton, &themeButton, &miniButton, &shapeSelectBtn, &clearDrawBtn, &singularityColorBtn, &turretControlBtn, &colorWhiteBtn, &clearWallBtn, &loadVideoBtn })
        b->setColour (juce::TextButton::textColourOffId, theme.textPrimary);
    colorRedBtn.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (255, 110, 110));

    wallTextEditor.setColour (juce::TextEditor::backgroundColourId, theme.bgBotRight);
    wallTextEditor.setColour (juce::TextEditor::textColourId, theme.textPrimary);
    wallTextEditor.setColour (juce::TextEditor::outlineColourId, theme.borderGlow.withAlpha (0.55f));
    wallTextEditor.setColour (juce::TextEditor::focusedOutlineColourId, theme.accentPrimary);
    repaint();
}

void BlessMiniAudioProcessorEditor::mouseMove (const juce::MouseEvent& e) { turretAimPos = e.position; }

void BlessMiniAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    turretAimPos = e.position;
    if (lastObservedMode == 2 && isManualTurret) isMouseFiring = true;

    if (lastObservedMode == 0 && currentShapeIndex == 5 && ! isMiniMode)
    {
        float topH = 84.0f, visH = (float) getHeight() - topH - 114.0f;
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
    turretAimPos = e.position;
    if (isDrawingShape && lastObservedMode == 0 && currentShapeIndex == 5)
    {
        float topH = 84.0f, visH = (float) getHeight() - topH - 114.0f;
        if (e.position.y > topH && e.position.y < topH + visH)
        {
            if (customStrokePoints.empty() || customStrokePoints.back().getDistanceFrom (e.position) > 8.0f)
                customStrokePoints.push_back (e.position);
        }
    }
}

void BlessMiniAudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    isMouseFiring = false;
    if (isDrawingShape)
    {
        isDrawingShape = false;
        buildCustomDrawnShape();
    }
}

void BlessMiniAudioProcessorEditor::initSingularity()
{
    vortexParticles.clear();
    vortexParticles.reserve (220);
    for (int i = 0; i < 220; ++i)
    {
        float norm = (float) i / 220.0f;
        VortexParticle p;
        p.angle     = rng.nextFloat() * juce::MathConstants<float>::twoPi;
        p.radius    = 36.0f + norm * 165.0f + (rng.nextFloat() - 0.5f) * 10.0f;
        p.baseSpeed = 0.025f + (1.0f - norm) * 0.075f + rng.nextFloat() * 0.015f;
        p.layer     = (i % 3);
        p.size      = (p.layer == 2) ? (1.4f + (1.0f - norm) * 2.0f) : (1.1f + (1.0f - norm) * 2.4f);
        p.heat      = 1.0f - norm;
        p.trailLen  = 0.12f + (1.0f - norm) * 0.34f;
        vortexParticles.push_back (p);
    }
}

void BlessMiniAudioProcessorEditor::buildCustomDrawnShape()
{
    if (customStrokePoints.size() < 3) return;
    shards.clear();
    float topH = 84.0f, visH = (float) getHeight() - topH - 114.0f;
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
    const char* titles[5] = { "I. Glass Prism", "II. Singularity", "III. Sky Clash", "IV. Uzi Wall", "V. Media Deck" };
    modeButton.setButtonText (titles[newMode]);
    label1.setText ("Volume", juce::dontSendNotification); label2.setText ("Space", juce::dontSendNotification); label3.setText ("Pitch", juce::dontSendNotification);

    if (newMode == 0)      { label4.setText ("Reverb",    juce::dontSendNotification); if (resetParticles) prismWaves.clear(); }
    else if (newMode == 1) { label4.setText ("Warm++",    juce::dontSendNotification); }
    else if (newMode == 2) { label4.setText ("Time/Fade", juce::dontSendNotification); if (resetParticles) { rockets.clear(); smokePuffs.clear(); sparks.clear(); shockwaves.clear(); } }
    else if (newMode == 3) { label4.setText ("Distort",   juce::dontSendNotification); if (resetParticles) { initBulletWall (wallTextEditor.getText()); debris.clear(); tracers.clear(); wallResetTimer = 0.0f; } }
    else                   { label4.setText ("Speed",     juce::dontSendNotification); }
    resized();
}

void BlessMiniAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    shapeSelectBtn.setVisible      (! isMiniMode && lastObservedMode == 0);
    clearDrawBtn.setVisible        (! isMiniMode && lastObservedMode == 0 && currentShapeIndex == 5);
    singularityColorBtn.setVisible (! isMiniMode && lastObservedMode == 1);
    turretControlBtn.setVisible    (! isMiniMode && lastObservedMode == 2);

    bool showWall = (! isMiniMode && lastObservedMode == 3);
    wallTextEditor.setVisible (showWall); colorWhiteBtn.setVisible (showWall);
    colorRedBtn.setVisible (showWall); clearWallBtn.setVisible (showWall);

    bool showVideoMode = (lastObservedMode == 4);
    loadVideoBtn.setVisible (! isMiniMode && showVideoMode);
    if (videoPlayer != nullptr)
        videoPlayer->setVisible (showVideoMode && isVideoLoaded);

    if (isMiniMode)
    {
        knob1.setVisible (false); knob2.setVisible (false); knob3.setVisible (false); knob4.setVisible (false);
        label1.setVisible (false); label2.setVisible (false); label3.setVisible (false); label4.setVisible (false);
        valLabel1.setVisible (false); valLabel2.setVisible (false); valLabel3.setVisible (false); valLabel4.setVisible (false);
        modeButton.setVisible (false); themeButton.setVisible (false); miniButton.setBounds (area.getWidth() - 52, 10, 42, 22);
        if (videoPlayer != nullptr && showVideoMode && isVideoLoaded)
            videoPlayer->setBounds (area.reduced (10));
        return;
    }

    knob1.setVisible (true); knob2.setVisible (true); knob3.setVisible (true); knob4.setVisible (true);
    label1.setVisible (true); label2.setVisible (true); label3.setVisible (true); label4.setVisible (true);
    valLabel1.setVisible (true); valLabel2.setVisible (true); valLabel3.setVisible (true); valLabel4.setVisible (true);
    modeButton.setVisible (true); themeButton.setVisible (true);

    auto topBar = area.removeFromTop (52).reduced (16, 11);
    modeButton.setBounds (topBar.removeFromLeft (152));
    topBar.removeFromLeft (6);
    themeButton.setBounds (topBar.removeFromLeft (64));
    miniButton.setBounds (topBar.removeFromRight (52));

    auto subRow = area.removeFromTop (32).reduced (16, 4);
    if (lastObservedMode == 0)
    {
        shapeSelectBtn.setBounds (subRow.removeFromLeft (130));
        if (currentShapeIndex == 5) { subRow.removeFromLeft (8); clearDrawBtn.setBounds (subRow.removeFromLeft (105)); }
    }
    else if (lastObservedMode == 1) singularityColorBtn.setBounds (subRow.removeFromLeft (130));
    else if (lastObservedMode == 2) turretControlBtn.setBounds (subRow.removeFromLeft (130));
    else if (lastObservedMode == 3)
    {
        wallTextEditor.setBounds (subRow.removeFromLeft (220)); subRow.removeFromLeft (8);
        colorWhiteBtn.setBounds (subRow.removeFromLeft (68)); subRow.removeFromLeft (6);
        colorRedBtn.setBounds (subRow.removeFromLeft (60)); subRow.removeFromLeft (6);
        clearWallBtn.setBounds (subRow);
    }
    else if (lastObservedMode == 4)
    {
        loadVideoBtn.setBounds (subRow.removeFromLeft (130));
    }

    auto bottomDeck = area.removeFromBottom (114).reduced (16, 8);
    if (videoPlayer != nullptr && showVideoMode && isVideoLoaded)
        videoPlayer->setBounds (area.reduced (18, 12));

    int colW = bottomDeck.getWidth() / 4;
    auto layoutCol = [&] (juce::Slider& s, juce::Label& l, juce::Label& vl) { auto col = bottomDeck.removeFromLeft (colW).reduced (4, 0); l.setBounds (col.removeFromBottom (16)); vl.setBounds (col.removeFromBottom (14)); s.setBounds (col); };
    layoutCol (knob1, label1, valLabel1); layoutCol (knob2, label2, valLabel2); layoutCol (knob3, label3, valLabel3); layoutCol (knob4, label4, valLabel4);
}

void BlessMiniAudioProcessorEditor::rebuildCachedBackdrop (int w, int h)
{
    if (cachedW == w && cachedH == h && cachedTheme == currentTheme && cachedBackdrop.isValid()) return;
    cachedW = w; cachedH = h; cachedTheme = currentTheme;
    cachedBackdrop = juce::Image (juce::Image::ARGB, juce::jmax (1, w), juce::jmax (1, h), true);
    juce::Graphics bg (cachedBackdrop);
    juce::ColourGradient baseGrad (theme.bgTopLeft, 0.0f, 0.0f, theme.bgBotRight, (float) w, (float) h, false);
    baseGrad.addColour (0.45, theme.bgMid1); baseGrad.addColour (0.55, theme.bgMid2);
    bg.setGradientFill (baseGrad); bg.fillAll();

    float topH = isMiniMode ? 0.0f : 84.0f, botH = isMiniMode ? 0.0f : 114.0f, visH = (float) h - topH - botH;
    juce::ColourGradient vignette (juce::Colours::transparentBlack, w * 0.5f, topH + visH * 0.5f, juce::Colours::black.withAlpha (0.52f), 0.0f, topH, true);
    bg.setGradientFill (vignette); bg.fillRect (0.0f, topH, (float) w, visH);
}

void BlessMiniAudioProcessorEditor::timerCallback()
{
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
            isManualTurret = (hostSub % 2) == 1;
            turretControlBtn.setButtonText (isManualTurret ? "Guns: Manual" : "Guns: Auto");
            turretControlBtn.setToggleState (isManualTurret, juce::dontSendNotification);
        }
        else if (lastObservedMode == 3)
        {
            wallColorMode = hostSub % 2;
            colorWhiteBtn.setToggleState (wallColorMode == 0, juce::dontSendNotification);
            colorRedBtn.setToggleState (wallColorMode == 1, juce::dontSendNotification);
        }
        resized();
    }

    if (modeTransitionAnim < 1.0f) modeTransitionAnim = juce::jmin (1.0f, modeTransitionAnim + 0.085f);
    float vol = (float) knob1.getValue(), rev = (float) knob2.getValue(), pitch = (float) knob3.getValue(), modeSpec = (float) knob4.getValue();
    float targetPos[4] = { vol / 2.0f, rev, (pitch + 12.0f) / 24.0f, modeSpec };
    for (int i = 0; i < 4; ++i) smoothKnobPos[i] += (targetPos[i] - smoothKnobPos[i]) * 0.25f;

    float sensMult = 0.85f + vol * 0.55f;
    float low  = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.8f * sensMult);
    float high = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.4f * sensMult);

    // Smooth energy envelopes for silky 60 FPS fluid animation
    smoothLow  += (low  - smoothLow)  * 0.18f;
    smoothHigh += (high - smoothHigh) * 0.20f;

    float lowDelta = low - prevLow, highDelta = high - prevHigh;
    float pitchSpeed = std::pow (2.0f, pitch / 24.0f);
    phase += (0.032f + smoothHigh * 0.14f) * pitchSpeed;

    auto bounds = getLocalBounds().toFloat();
    float topH = isMiniMode ? 0.0f : 84.0f, botH = isMiniMode ? 0.0f : 114.0f;
    float visW = bounds.getWidth(), visH = bounds.getHeight() - topH - botH, cx = visW * 0.5f, cy = topH + visH * 0.5f;

    if (lastObservedMode == 0)
    {
        prismRotY += (0.018f + smoothHigh * 0.055f) * pitchSpeed; prismRotX = 0.24f + std::sin (phase * 0.4f) * 0.18f;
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
        // Silky gravitational spiral vortex sucking audio energy inward
        float spinBoost = (0.55f + modeSpec * 2.2f + smoothHigh * 1.4f) * pitchSpeed;
        float suctionPull = (0.35f + modeSpec * 1.45f + smoothLow * 1.65f);
        singularitySpin += 0.022f * spinBoost;

        for (auto& p : vortexParticles)
        {
            float gravAccel = 1.0f + std::pow (1.0f - juce::jlimit (0.0f, 1.0f, (p.radius - 32.0f) / 170.0f), 2.0f) * 2.8f;
            p.angle += p.baseSpeed * spinBoost * gravAccel * 0.55f;
            if (p.angle > juce::MathConstants<float>::twoPi)
                p.angle -= juce::MathConstants<float>::twoPi;

            // Spiraling inward toward event horizon
            p.radius -= suctionPull * gravAccel * (0.28f + p.layer * 0.08f);
            p.heat = juce::jlimit (0.0f, 1.0f, 1.0f - (p.radius - 34.0f) / 165.0f);

            // Respawn smoothly at outer perimeter once swallowed by event horizon
            if (p.radius < 34.0f)
            {
                p.radius = 185.0f + rng.nextFloat() * 25.0f;
                p.angle  = rng.nextFloat() * juce::MathConstants<float>::twoPi;
            }
        }
    }
    else if (lastObservedMode == 2)
    {
        for (auto& rec : batteryRecoil) rec *= 0.78f;
        shakeTime = juce::jmax (0.0f, shakeTime - 0.06f);
        collisionPulse = juce::jmax (0.0f, collisionPulse - 0.02f * (1.2f - modeSpec * 0.65f));
        audioProcessor.collisionTimePulse.store (collisionPulse, std::memory_order_relaxed);
        float slowFactor = 1.0f - collisionPulse * modeSpec * 0.68f;
        if (manualFireCooldown > 0) manualFireCooldown--;

        float pad = isMiniMode ? 18.0f : 34.0f;
        float corners[4][2] = { { pad, topH + pad }, { visW - pad, topH + pad }, { pad, topH + visH - pad }, { visW - pad, topH + visH - pad } };

        if (isManualTurret && ! isMiniMode)
        {
            if (isMouseFiring && manualFireCooldown == 0 && rockets.size() < 24)
            {
                manualFireCooldown = 5; int ci = batteryTurn++ % 4; batteryRecoil[ci] = 1.0f;
                float sx = corners[ci][0], sy = corners[ci][1];
                float tx = juce::jlimit (10.0f, visW - 10.0f, turretAimPos.x), ty = juce::jlimit (topH + 10.0f, topH + visH - 10.0f, turretAimPos.y);
                float dx = tx - sx, dy = ty - sy, dist = std::sqrt (dx * dx + dy * dy) + 0.001f, spd = 11.5f + smoothHigh * 5.0f;
                rockets.push_back ({ sx, sy, (dx / dist) * spd, (dy / dist) * spd, std::fmod (phase * 0.25f, 1.0f), ci % 2, {} });
            }
        }
        else
        {
            bool fire = (lowDelta > 0.10f && low > 0.20f) || (highDelta > 0.11f && high > 0.22f) || (rng.nextFloat() < (low + high) * 0.14f * slowFactor);
            if (fire && rockets.size() < 20)
            {
                int pair = batteryTurn++ % 2, cL = (pair == 0) ? 0 : 2, cR = (pair == 0) ? 3 : 1;
                batteryRecoil[cL] = batteryRecoil[cR] = 1.0f;
                float meetX = cx + (rng.nextFloat() - 0.5f) * 34.0f, meetY = cy + (rng.nextFloat() - 0.5f) * 34.0f;
                auto spawnShot = [&] (int ci, int team) { float sx = corners[ci][0], sy = corners[ci][1], dx = meetX - sx, dy = meetY - sy, dist = std::sqrt (dx * dx + dy * dy) + 0.001f, spd = 10.0f + smoothHigh * 6.0f; rockets.push_back ({ sx, sy, (dx / dist) * spd, (dy / dist) * spd, std::fmod (phase * 0.2f + team * 0.45f, 1.0f), team, {} }); };
                spawnShot (cL, 0); spawnShot (cR, 1);
            }
        }

        for (auto& r : rockets)
        {
            r.trail.push_back ({ r.x, r.y }); if (r.trail.size() > 8) r.trail.erase (r.trail.begin());
            if (smokePuffs.size() < 80 && rng.nextFloat() < 0.50f)
                smokePuffs.push_back ({ r.x + (rng.nextFloat() - 0.5f) * 4.0f, r.y + (rng.nextFloat() - 0.5f) * 4.0f, -r.vx * 0.08f, -r.vy * 0.08f - 0.30f, 3.0f, 1.0f });
            r.x += r.vx * slowFactor; r.y += r.vy * slowFactor;
        }
        std::vector<bool> dead (rockets.size(), false);
        for (size_t i = 0; i < rockets.size(); ++i)
        {
            if (dead[i]) continue;
            for (size_t j = i + 1; j < rockets.size(); ++j)
            {
                if (dead[j] || rockets[i].team == rockets[j].team) continue;
                if (std::hypot (rockets[i].x - rockets[j].x, rockets[i].y - rockets[j].y) < 24.0f)
                {
                    dead[i] = dead[j] = true; float hx = 0.5f * (rockets[i].x + rockets[j].x), hy = 0.5f * (rockets[i].y + rockets[j].y);
                    collisionPulse = 1.0f; shakeTime = 1.0f; audioProcessor.collisionTimePulse.store (1.0f, std::memory_order_relaxed);
                    shockwaves.push_back ({ hx, hy, 6.0f, (55.0f + modeSpec * 95.0f) * (isMiniMode ? 0.55f : 1.0f), 1.0f });
                    int cnt = (int) (26 + modeSpec * 28);
                    for (int s = 0; s < cnt; ++s)
                    {
                        if (sparks.size() >= 320) sparks.erase (sparks.begin());
                        float a = rng.nextFloat() * juce::MathConstants<float>::twoPi, spd = (2.4f + rng.nextFloat() * 6.0f) * (0.75f + modeSpec * 0.5f);
                        auto col = (s % 2 == 0) ? theme.accentPrimary : theme.accentSecondary;
                        sparks.push_back ({ hx, hy, std::cos (a) * spd, std::sin (a) * spd, 1.0f, (2.4f + rng.nextFloat() * 2.6f) * (isMiniMode ? 0.65f : 1.0f), col });
                    }
                    break;
                }
            }
        }
        std::vector<Rocket> alive;
        for (size_t i = 0; i < rockets.size(); ++i) if (! dead[i] && rockets[i].x > -20.0f && rockets[i].x < visW + 20.0f && rockets[i].y > topH - 20.0f && rockets[i].y < topH + visH + 20.0f) alive.push_back (std::move (rockets[i]));
        rockets = std::move (alive);
        for (auto it = smokePuffs.begin(); it != smokePuffs.end();) { it->x += it->vx * slowFactor; it->y += it->vy * slowFactor; it->radius += 0.24f * slowFactor; it->life -= 0.034f; if (it->life <= 0.0f) it = smokePuffs.erase (it); else ++it; }
        for (auto it = shockwaves.begin(); it != shockwaves.end();) { it->radius += (it->maxRadius - it->radius) * 0.14f; it->life -= 0.034f; if (it->life <= 0.0f) it = shockwaves.erase (it); else ++it; }
        float spDecay = 0.022f * (1.25f - modeSpec * 0.65f);
        for (auto it = sparks.begin(); it != sparks.end();)
        {
            it->x += it->vx * slowFactor; it->y += it->vy * slowFactor; it->vy += 0.08f * slowFactor; it->vx *= 0.97f;
            if (it->x < 4.0f) { it->x = 4.0f; it->vx = std::abs (it->vx) * 0.72f; }
            else if (it->x > visW - 4.0f) { it->x = visW - 4.0f; it->vx = -std::abs (it->vx) * 0.72f; }
            if (it->y < topH + 4.0f) { it->y = topH + 4.0f; it->vy = std::abs (it->vy) * 0.72f; }
            else if (it->y > topH + visH - 4.0f) { it->y = topH + visH - 4.0f; it->vy = -std::abs (it->vy) * 0.72f; }
            it->life -= spDecay; if (it->life <= 0.0f) it = sparks.erase (it); else ++it;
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
        videoPlayer->setPlaySpeed (juce::jlimit (0.35, 2.2, (double) (0.55 + modeSpec * 1.15) * (double) pitchSpeed));
    }

    prevLow = low; prevHigh = high; repaint();
}

void BlessMiniAudioProcessorEditor::paint (juce::Graphics& g)
{
    int iw = getWidth(), ih = getHeight();
    rebuildCachedBackdrop (iw, ih);
    g.drawImageAt (cachedBackdrop, 0, 0);

    float w = (float) iw, h = (float) ih;
    float modeSpec = (float) knob4.getValue();

    juce::Path silk; silk.startNewSubPath (0.0f, h * 0.36f); silk.cubicTo (w * 0.33f, h * (0.22f + smoothLow * 0.11f), w * 0.66f, h * (0.54f - smoothHigh * 0.11f), w, h * 0.40f); silk.lineTo (w, h); silk.lineTo (0.0f, h); silk.closeSubPath();
    g.setColour (theme.accentPrimary.withAlpha (0.045f)); g.fillPath (silk);

    float topH = isMiniMode ? 0.0f : 84.0f, botH = isMiniMode ? 0.0f : 114.0f, visH = h - topH - botH, cx = w * 0.5f, cy = topH + visH * 0.5f;
    g.setColour (theme.accentPrimary.withAlpha (0.08f)); float r1 = juce::jmin (w, visH) * 0.41f + smoothLow * 8.0f; g.drawEllipse (cx - r1, cy - r1, r1 * 2.0f, r1 * 2.0f, 1.0f);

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
        // High-detail smooth Black Hole sucking sound waves & warm plasma inward
        juce::Colour coreWarm  = (singularityPalette == 0) ? juce::Colour::fromRGB (255, 195, 90)
                               : (singularityPalette == 2 ? juce::Colour::fromRGB (255, 75, 105) : theme.accentPrimary.interpolatedWith (juce::Colours::white, 0.35f));
        juce::Colour midAmber  = (singularityPalette == 0) ? juce::Colour::fromRGB (255, 112, 28)
                               : (singularityPalette == 2 ? juce::Colour::fromRGB (210, 24, 65) : theme.accentPrimary);
        juce::Colour deepOuter = (singularityPalette == 0) ? juce::Colour::fromRGB (130, 32, 12)
                               : (singularityPalette == 2 ? juce::Colour::fromRGB (85, 8, 28) : theme.accentSecondary);

        float bhR = (36.0f + smoothLow * 10.0f) * scale;
        float haloR = bhR * (3.2f + modeSpec * 1.6f + smoothHigh * 0.5f);

        // 1. Deep Warm Ambient Gravitational Halo
        juce::ColourGradient ambientLens (midAmber.withAlpha ((0.32f + modeSpec * 0.34f) * ease), cx, cy,
                                          juce::Colours::transparentBlack, cx + haloR, cy + haloR, true);
        ambientLens.addColour (0.35, deepOuter.withAlpha ((0.24f + modeSpec * 0.25f) * ease));
        g.setGradientFill (ambientLens);
        g.fillEllipse (cx - haloR, cy - haloR, haloR * 2.0f, haloR * 2.0f);

        // 2. Incoming Audio Waveform Rings Being Sucked Into the Event Horizon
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

        // 3. Relativistic Einstein Lensing Arch (Upper & Lower bent light halo)
        {
            float einsteinR = bhR * (1.36f + smoothHigh * 0.14f);
            juce::ColourGradient einsteinGrad (coreWarm.withAlpha ((0.42f + modeSpec * 0.35f) * ease), cx, cy - einsteinR,
                                               juce::Colours::transparentBlack, cx, cy + einsteinR * 0.3f, false);
            g.setGradientFill (einsteinGrad);
            g.drawEllipse (cx - einsteinR * 1.15f, cy - einsteinR, einsteinR * 2.30f, einsteinR * 2.0f, 3.5f + modeSpec * 2.5f);
        }

        // 4. Back Half of Tilted Accretion Spiral Vortex (Behind Black Hole)
        float tiltAngle = -0.22f + std::sin (singularitySpin * 0.25f) * 0.04f;
        {
            juce::Graphics::ScopedSaveState backDisk (g);
            g.addTransform (juce::AffineTransform::rotation (tiltAngle, cx, cy));
            for (const auto& p : vortexParticles)
            {
                if (std::sin (p.angle) >= 0.0f) continue;
                float rx = p.radius * 1.32f * scale;
                float ry = p.radius * 0.32f * scale;
                float a1 = p.angle;
                float a2 = p.angle - p.trailLen * (0.6f + modeSpec * 0.9f);
                float x1 = cx + std::cos (a1) * rx, y1 = cy + std::sin (a1) * ry;
                float x2 = cx + std::cos (a2) * (rx * 1.04f), y2 = cy + std::sin (a2) * (ry * 1.04f);

                auto col = deepOuter.interpolatedWith (midAmber, p.heat).withAlpha ((0.25f + p.heat * 0.45f) * ease);
                g.setColour (col);
                g.drawLine (x2, y2, x1, y1, p.size * scale);
            }
        }

        // 5. Event Horizon Core (Pure Obsidian Void + Glowing Photon Ring)
        g.setColour (juce::Colours::black);
        g.fillEllipse (cx - bhR, cy - bhR, bhR * 2.0f, bhR * 2.0f);

        // Inner gravitational shadow rim
        g.setColour (midAmber.withAlpha ((0.35f + modeSpec * 0.30f) * ease));
        g.drawEllipse (cx - bhR * 1.08f, cy - bhR * 1.08f, bhR * 2.16f, bhR * 2.16f, 3.0f);

        // Sharp blinding photon ring
        g.setColour (coreWarm.interpolatedWith (juce::Colours::white, 0.55f).withAlpha ((0.82f + smoothHigh * 0.18f) * ease));
        g.drawEllipse (cx - bhR, cy - bhR, bhR * 2.0f, bhR * 2.0f, 1.8f + modeSpec * 1.2f);

        // 6. Front Half of Tilted Accretion Spiral Vortex (In Front of Black Hole)
        {
            juce::Graphics::ScopedSaveState frontDisk (g);
            g.addTransform (juce::AffineTransform::rotation (tiltAngle, cx, cy));
            for (const auto& p : vortexParticles)
            {
                if (std::sin (p.angle) < 0.0f) continue;
                float rx = p.radius * 1.32f * scale;
                float ry = p.radius * 0.32f * scale;
                float a1 = p.angle;
                float a2 = p.angle - p.trailLen * (0.6f + modeSpec * 0.9f);
                float x1 = cx + std::cos (a1) * rx, y1 = cy + std::sin (a1) * ry;
                float x2 = cx + std::cos (a2) * (rx * 1.04f), y2 = cy + std::sin (a2) * (ry * 1.04f);

                auto col = midAmber.interpolatedWith (coreWarm, p.heat).withAlpha ((0.45f + p.heat * 0.55f) * ease);
                g.setColour (col);
                g.drawLine (x2, y2, x1, y1, p.size * 1.15f * scale);
            }
        }
    }
    else if (lastObservedMode == 2)
    {
        juce::Graphics::ScopedSaveState shakeScope (g);
        if (shakeTime > 0.01f) { float mag = shakeTime * 6.5f * scale; g.addTransform (juce::AffineTransform::translation (std::sin (phase * 38.0f) * mag, std::cos (phase * 47.0f) * mag)); }
        if (collisionPulse > 0.02f) { g.setColour (theme.accentPrimary.withAlpha (collisionPulse * modeSpec * 0.18f * ease)); g.fillRect (0.0f, topH, w, visH); }
        for (const auto& sm : smokePuffs) { g.setColour (theme.accentSecondary.withAlpha (sm.life * 0.22f * ease)); g.fillEllipse (sm.x - sm.radius, sm.y - sm.radius, sm.radius * 2.0f, sm.radius * 2.0f); }
        for (const auto& sw : shockwaves) { g.setColour (theme.accentPrimary.withAlpha (sw.life * (0.45f + modeSpec * 0.45f) * ease)); g.drawEllipse (sw.x - sw.radius, sw.y - sw.radius, sw.radius * 2.0f, sw.radius * 2.0f, 1.5f + modeSpec * 2.0f); }
        for (const auto& sp : sparks) { float a = juce::jlimit (0.0f, 1.0f, sp.life) * ease; g.setColour (sp.colour.withAlpha (a * 0.28f)); g.fillEllipse (sp.x - sp.size * 2.2f, sp.y - sp.size * 2.2f, sp.size * 4.4f, sp.size * 4.4f); g.setColour (sp.colour.withAlpha (a)); g.fillEllipse (sp.x - sp.size * 0.5f, sp.y - sp.size * 0.5f, sp.size, sp.size); }
        for (const auto& r : rockets) { for (size_t t = 1; t < r.trail.size(); ++t) { float f = (float) t / r.trail.size(); g.setColour ((r.team == 0 ? theme.accentPrimary : theme.accentSecondary).withAlpha (f * 0.85f * ease)); g.drawLine (r.trail[t - 1].x, r.trail[t - 1].y, r.trail[t].x, r.trail[t].y, 2.5f * f); } g.setColour (theme.textPrimary.withAlpha (ease)); g.fillEllipse (r.x - 3.5f, r.y - 3.5f, 7.0f, 7.0f); }

        if (isManualTurret && ! isMiniMode)
        {
            float tx = juce::jlimit (10.0f, w - 10.0f, turretAimPos.x), ty = juce::jlimit (topH + 10.0f, topH + visH - 10.0f, turretAimPos.y);
            g.setColour (theme.accentPrimary.withAlpha (0.75f));
            g.drawEllipse (tx - 10.0f, ty - 10.0f, 20.0f, 20.0f, 1.2f);
            g.drawLine (tx - 14.0f, ty, tx + 14.0f, ty, 1.0f); g.drawLine (tx, ty - 14.0f, tx, ty + 14.0f, 1.0f);
        }

        float pad = isMiniMode ? 18.0f : 34.0f, corners[4][2] = { { pad, topH + pad }, { w - pad, topH + pad }, { pad, topH + visH - pad }, { w - pad, topH + visH - pad } };
        float targetX = (isManualTurret && ! isMiniMode) ? turretAimPos.x : cx, targetY = (isManualTurret && ! isMiniMode) ? turretAimPos.y : cy;

        for (int i = 0; i < 4; ++i)
        {
            float gx = corners[i][0], gy = corners[i][1], aim = std::atan2 (targetY - gy, targetX - gx), rec = batteryRecoil[i] * 8.0f * scale;
            juce::Graphics::ScopedSaveState state (g); g.addTransform (juce::AffineTransform::rotation (aim, gx, gy));
            for (int b = -1; b <= 1; ++b) { float bo = b * 7.5f * scale, bl = (28.0f - std::abs (b) * 3.0f) * scale, bt = 5.2f * scale; juce::ColourGradient bg (theme.accentPrimary, gx, gy + bo - bt * 0.5f, theme.bgBotRight, gx, gy + bo + bt * 0.5f, false); g.setGradientFill (bg); g.fillRoundedRectangle (gx - rec, gy + bo - bt * 0.5f, bl, bt, 1.5f); }
            float aw = 22.0f * scale, ah = 26.0f * scale; g.setColour (theme.bgBotRight); g.fillRoundedRectangle (gx - aw * 0.5f, gy - ah * 0.5f, aw, ah, 5.0f); g.setColour (theme.borderGlow); g.drawRoundedRectangle (gx - aw * 0.5f, gy - ah * 0.5f, aw, ah, 5.0f, 1.4f);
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
        auto vidBox = juce::Rectangle<float> (16.0f, topH + 10.0f, w - 32.0f, visH - 20.0f);
        g.setColour (theme.bgBotRight.withAlpha (0.85f));
        g.fillRoundedRectangle (vidBox, 10.0f);
        g.setColour (theme.borderGlow.withAlpha (0.45f + smoothLow * 0.50f));
        g.drawRoundedRectangle (vidBox, 10.0f, 1.5f + smoothLow * 2.2f);
        if (! isVideoLoaded)
        {
            g.setFont (makeCalligraphy (14.5f, false));
            g.setColour (theme.textSecondary);
            g.drawText (videoStatusText, vidBox.toNearestInt().reduced (16), juce::Justification::centred);
        }
    }

    if (! isMiniMode)
    {
        float headerH = 84.0f;
        juce::ColourGradient topGlass (theme.accentPrimary.withAlpha (0.14f), 0.0f, 0.0f, theme.bgBotRight.withAlpha (0.90f), 0.0f, headerH, false);
        g.setGradientFill (topGlass); g.fillRect (0.0f, 0.0f, w, headerH);
        juce::ColourGradient botGlass (theme.bgBotRight.withAlpha (0.92f), 0.0f, h - botH, theme.accentPrimary.withAlpha (0.12f), 0.0f, h, false);
        g.setGradientFill (botGlass); g.fillRect (0.0f, h - botH, w, botH);
        g.setColour (theme.borderGlow.withAlpha (0.55f)); g.drawHorizontalLine ((int) headerH, 0.0f, w); g.drawHorizontalLine ((int) (h - botH), 0.0f, w);

        float deckX = 16.0f, colW = (w - 32.0f) / 4.0f;
        for (int i = 0; i < 4; ++i) { float bx = deckX + i * colW + 14.0f, bw = colW - 28.0f, by = h - botH + 4.0f; g.setColour (theme.accentPrimary.withAlpha (0.16f)); g.fillRoundedRectangle (bx, by, bw, 2.0f, 1.0f); g.setColour (theme.accentPrimary.withAlpha (0.88f)); g.fillRoundedRectangle (bx, by, juce::jlimit (0.0f, 1.0f, smoothKnobPos[i]) * bw, 2.0f, 1.0f); }

        juce::Path scope;
        for (int i = 0; i < 32; ++i) { float s = audioProcessor.waveform[(i * 8) % BlessMiniAudioProcessor::scopeSize].load (std::memory_order_relaxed), px = 248.0f + ((float) i / 31.0f) * 82.0f, py = 26.0f + juce::jlimit (-12.0f, 12.0f, s * 22.0f); if (i == 0) scope.startNewSubPath (px, py); else scope.lineTo (px, py); }
        g.setColour (theme.accentPrimary.withAlpha (0.86f)); g.strokePath (scope, juce::PathStrokeType (1.3f));

        juce::String titleText = "blessmini";
        if (lastObservedMode == 1)
        {
            int plusCount = (int) (modeSpec * 6.0f);
            for (int k = 0; k < plusCount; ++k) titleText += "+";
        }
        g.setFont (makeCalligraphy (18.0f, true)); g.setColour (theme.textPrimary); g.drawText (titleText, 334, 12, 114, 26, juce::Justification::centred);
    }

    if (modeTransitionAnim < 1.0f) { g.setColour (theme.accentPrimary.withAlpha ((1.0f - modeTransitionAnim) * 0.20f)); g.fillRect (0.0f, topH, w, visH); }
    g.setColour (theme.borderGlow.withAlpha (0.78f)); g.drawRect (getLocalBounds().toFloat().reduced (0.5f), 1.8f);
    float ro = 6.5f, rv[4][2] = { { ro, ro }, { w - ro, ro }, { ro, h - ro }, { w - ro, h - ro } };
    g.setColour (theme.accentPrimary); for (auto& pt : rv) g.fillEllipse (pt[0] - 2.0f, pt[1] - 2.0f, 4.0f, 4.0f);
}

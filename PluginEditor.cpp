#include "PluginEditor.h"
#include <cmath>
#include <algorithm>
#include <string>

static juce::Font makeHelveticaGlass (float size, bool bold)
{
    return juce::Font (juce::FontOptions ("Helvetica", size, bold ? juce::Font::bold : juce::Font::plain));
}

// 6 Curated Gradient Palettes:
// 0 = Black & White (Primary), 1 = Rose Pink, 2 = Deep Blue, 3 = Violet Aurora, 4 = Crimson Sunset, 5 = Silver Ice
static UiThemePalette getPaletteForTheme (int idx)
{
    switch (idx % 6)
    {
        case 1: // Gradient Rose Pink
            return { juce::Colour::fromRGB (46, 20, 36), juce::Colour::fromRGB (82, 34, 62), juce::Colour::fromRGB (32, 14, 26), juce::Colour::fromRGB (16, 7, 14),
                     juce::Colour::fromRGB (255, 145, 202), juce::Colour::fromRGB (255, 205, 232), juce::Colour::fromRGB (255, 244, 250), juce::Colour::fromRGB (232, 185, 210), juce::Colour::fromRGB (255, 165, 214) };
        case 2: // Gradient Deep Blue
            return { juce::Colour::fromRGB (14, 28, 56), juce::Colour::fromRGB (26, 54, 104), juce::Colour::fromRGB (10, 20, 42), juce::Colour::fromRGB (5, 10, 24),
                     juce::Colour::fromRGB (115, 195, 255), juce::Colour::fromRGB (195, 232, 255), juce::Colour::fromRGB (238, 248, 255), juce::Colour::fromRGB (170, 206, 242), juce::Colour::fromRGB (135, 208, 255) };
        case 3: // Gradient Violet Aurora
            return { juce::Colour::fromRGB (34, 18, 58), juce::Colour::fromRGB (64, 32, 108), juce::Colour::fromRGB (24, 12, 42), juce::Colour::fromRGB (12, 6, 22),
                     juce::Colour::fromRGB (196, 145, 255), juce::Colour::fromRGB (232, 204, 255), juce::Colour::fromRGB (248, 242, 255), juce::Colour::fromRGB (204, 180, 238), juce::Colour::fromRGB (208, 165, 255) };
        case 4: // Gradient Crimson Sunset
            return { juce::Colour::fromRGB (52, 16, 24), juce::Colour::fromRGB (92, 26, 40), juce::Colour::fromRGB (36, 10, 16), juce::Colour::fromRGB (18, 5, 8),
                     juce::Colour::fromRGB (255, 118, 142), juce::Colour::fromRGB (255, 190, 202), juce::Colour::fromRGB (255, 242, 245), juce::Colour::fromRGB (235, 178, 190), juce::Colour::fromRGB (255, 138, 158) };
        case 5: // Gradient Silver Ice
            return { juce::Colour::fromRGB (22, 32, 42), juce::Colour::fromRGB (42, 58, 74), juce::Colour::fromRGB (15, 22, 30), juce::Colour::fromRGB (8, 12, 16),
                     juce::Colour::fromRGB (178, 224, 246), juce::Colour::fromRGB (226, 245, 255), juce::Colour::fromRGB (244, 251, 255), juce::Colour::fromRGB (182, 208, 224), juce::Colour::fromRGB (195, 232, 250) };
        default: // 0: Primary Black & White Liquid Glass
            return { juce::Colour::fromRGB (26, 26, 30), juce::Colour::fromRGB (44, 44, 50), juce::Colour::fromRGB (16, 16, 19), juce::Colour::fromRGB (8, 8, 10),
                     juce::Colours::white, juce::Colour::fromRGB (195, 198, 206), juce::Colour::fromRGB (250, 250, 254), juce::Colour::fromRGB (185, 188, 196), juce::Colours::white };
    }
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

void LiquidGlassHelveticaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    auto centre = bounds.getCentre();

    g.setColour (juce::Colours::black.withAlpha (0.72f));
    g.fillEllipse (centre.x - radius + 2.0f, centre.y - radius + 4.0f, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient outerBezel (palette.accentPrimary.interpolatedWith (juce::Colours::white, 0.55f), centre.x - radius, centre.y - radius,
                                     palette.bgBotRight, centre.x + radius, centre.y + radius, false);
    outerBezel.addColour (0.5, palette.bgMid1);
    g.setGradientFill (outerBezel);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    for (int i = 0; i < 24; ++i)
    {
        float frac = (float) i / 23.0f;
        float tickA = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle);
        bool lit = frac <= sliderPos + 0.01f;
        g.setColour (lit ? palette.accentPrimary : palette.bgBotRight.brighter (0.28f));
        g.drawLine (centre.x + std::sin (tickA) * radius * 0.80f, centre.y - std::cos (tickA) * radius * 0.80f,
                    centre.x + std::sin (tickA) * radius * 0.95f, centre.y - std::cos (tickA) * radius * 0.95f, lit ? 1.8f : 1.0f);
    }

    juce::Path valueArc;
    valueArc.addCentredArc (centre.x, centre.y, radius * 0.88f, radius * 0.88f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (palette.accentPrimary.withAlpha (0.30f));
    g.strokePath (valueArc, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (palette.accentPrimary);
    g.strokePath (valueArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    float innerR = radius * 0.72f;
    juce::ColourGradient capGrad (palette.bgMid1.brighter (0.18f), centre.x - innerR * 0.6f, centre.y - innerR * 0.8f,
                                  palette.bgBotRight, centre.x + innerR * 0.6f, centre.y + innerR * 0.8f, false);
    g.setGradientFill (capGrad);
    g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour (palette.borderGlow.withAlpha (0.55f));
    g.drawEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.2f);

    juce::ColourGradient glassHighlight (juce::Colours::white.withAlpha (0.28f), centre.x, centre.y - innerR * 0.85f,
                                         juce::Colours::transparentWhite, centre.x, centre.y, false);
    g.setGradientFill (glassHighlight);
    g.fillEllipse (centre.x - innerR * 0.72f, centre.y - innerR * 0.86f, innerR * 1.44f, innerR * 0.75f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.8f, -innerR + 2.5f, 3.6f, innerR * 0.62f, 1.8f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (palette.accentPrimary);
    g.fillPath (pointer);
}

void LiquidGlassHelveticaLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&, bool isHighlighted, bool isDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    float corner = bounds.getHeight() * 0.45f;
    bool toggled = button.getToggleState();

    g.setColour (juce::Colours::black.withAlpha (0.50f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 1.8f), corner);

    juce::ColourGradient glassBody (palette.accentPrimary.withAlpha (toggled ? 0.42f : (isHighlighted ? 0.28f : 0.14f)), 0.0f, bounds.getY(),
                                    palette.bgBotRight.withAlpha (isDown ? 0.90f : 0.72f), 0.0f, bounds.getBottom(), false);
    g.setGradientFill (glassBody);
    g.fillRoundedRectangle (bounds, corner);

    auto gloss = bounds.reduced (3.0f, 1.5f);
    gloss.setHeight (gloss.getHeight() * 0.44f);
    juce::ColourGradient glossGrad (juce::Colours::white.withAlpha (0.24f), 0.0f, gloss.getY(),
                                    juce::Colours::transparentWhite, 0.0f, gloss.getBottom(), false);
    g.setGradientFill (glossGrad);
    g.fillRoundedRectangle (gloss, corner * 0.75f);

    g.setColour (palette.borderGlow.withAlpha (toggled ? 0.98f : (isHighlighted ? 0.82f : 0.52f)));
    g.drawRoundedRectangle (bounds, corner, toggled ? 1.5f : 1.1f);
}

BlessMiniAudioProcessorEditor::BlessMiniAudioProcessorEditor (BlessMiniAudioProcessor& p) : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&liquidLnf);
    setResizable (true, true);
    setResizeLimits (540, 600, 540, 600);

    auto initKnob = [this] (AutomatableKnob& s, juce::Label& l, juce::Label& vl, const juce::String& paramID, const juce::String& dispName, float defVal, bool isPct)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.onValueChange = [this, &s, &vl, isPct]
        {
            double v = s.getValue();
            vl.setText (isPct ? (juce::String ((int) (v * 100)) + "%") : (juce::String (v, 2) + "x"), juce::dontSendNotification);
        };
        s.onRightClick = [this, paramID, dispName, defVal] (juce::Point<int>)
        {
            showKnobAutomationMenu (paramID, dispName, defVal);
        };
        addAndMakeVisible (s);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (makeHelveticaGlass (13.0f, true));
        addAndMakeVisible (l);
        vl.setJustificationType (juce::Justification::centred);
        vl.setFont (makeHelveticaGlass (11.0f, false));
        addAndMakeVisible (vl);
    };
    initKnob (knobVol, labelVol, valLabelVol, "volume",   "Output",  1.0f,  false);
    initKnob (knobFx,  labelFx,  valLabelFx,  "modespec", "Mode FX", 0.45f, true);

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
        if (isMiniMode)
        {
            setResizeLimits (170, 170, 760, 760);
            setSize (250, 250);
        }
        else
        {
            setResizeLimits (540, 600, 540, 600);
            setSize (540, 600);
        }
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
    singularityColorBtn.setButtonText ("Core: B&W");
    singularityColorBtn.onClick = [this] { setAutomatableInt (audioProcessor.apvts, "submode", (singularityPalette + 1) % 4); };
    addChildComponent (singularityColorBtn);

    // Mode 4 (Floral Bloom) controls
    bloomTextEditor.setText (audioProcessor.customBloomText, juce::dontSendNotification);
    bloomTextEditor.setInputRestrictions (24);
    bloomTextEditor.setJustification (juce::Justification::centredLeft);
    bloomTextEditor.setFont (makeHelveticaGlass (13.0f, true));
    bloomTextEditor.onTextChange = [this]
    {
        audioProcessor.customBloomText = bloomTextEditor.getText();
        initFloralLetters (audioProcessor.customBloomText);
        floatingPetals.clear();
        bloomResetTimer = 0.0f;
    };
    addChildComponent (bloomTextEditor);

    bloomWhiteBtn.setButtonText ("White");  bloomWhiteBtn.onClick = [this] { setAutomatableInt (audioProcessor.apvts, "submode", 0); }; addChildComponent (bloomWhiteBtn);
    bloomPinkBtn.setButtonText ("Pink");    bloomPinkBtn.onClick  = [this] { setAutomatableInt (audioProcessor.apvts, "submode", 1); }; addChildComponent (bloomPinkBtn);
    bloomBlueBtn.setButtonText ("Blue");    bloomBlueBtn.onClick  = [this] { setAutomatableInt (audioProcessor.apvts, "submode", 2); }; addChildComponent (bloomBlueBtn);
    rebloomBtn.setButtonText ("Bloom 15s"); rebloomBtn.onClick    = [this] { initFloralLetters (bloomTextEditor.getText()); floatingPetals.clear(); bloomResetTimer = 0.0f; }; addChildComponent (rebloomBtn);

    // Mode 5 (Cracked Glass & Water) controls
    repairGlassBtn.setButtonText ("Repair Glass");
    repairGlassBtn.onClick = [this] { initCrackedGlass(); };
    addChildComponent (repairGlassBtn);

    for (int i = 0; i < 45; ++i)
        ambientMotes.push_back ({ rng.nextFloat(), rng.nextFloat(), (rng.nextFloat() - 0.5f) * 0.0015f, -0.0005f - rng.nextFloat() * 0.0015f, 1.0f + rng.nextFloat() * 2.2f, rng.nextFloat() * 6.28f });

    for (int i = 0; i < 38; ++i)
        phoneRainDrops.push_back ({ rng.nextFloat(), rng.nextFloat(), 6.0f + rng.nextFloat() * 10.0f, 0.015f + rng.nextFloat() * 0.02f, rng.nextFloat() });

    for (int i = 0; i < 65; ++i)
        grassBlades.push_back ({ (float) i / 64.0f, 22.0f + rng.nextFloat() * 38.0f, rng.nextFloat() * 6.28f, 1.6f + rng.nextFloat() * 1.4f, i % 3 });

    currentTheme = audioProcessor.uiThemeIndex % numThemes;
    theme = prevThemePalette = getPaletteForTheme (currentTheme);
    liquidLnf.palette = theme;
    applyTheme (currentTheme);

    initGlassShape (0);
    initSingularity();
    initFloralLetters (audioProcessor.customBloomText);
    initCrackedGlass();

    int initialMode = (int) audioProcessor.apvts.getRawParameterValue ("mode")->load();
    syncModeUI (initialMode, true);

    setSize (540, 600);
    startTimerHz (60);
}

BlessMiniAudioProcessorEditor::~BlessMiniAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void BlessMiniAudioProcessorEditor::showKnobAutomationMenu (const juce::String& paramID, const juce::String& displayName, float defaultVal)
{
    auto* param = audioProcessor.apvts.getParameter (paramID);
    if (param == nullptr) return;

    param->beginChangeGesture();
    param->setValueNotifyingHost (param->getValue());
    param->endChangeGesture();

    juce::PopupMenu menu;
    menu.setLookAndFeel (&liquidLnf);
    menu.addSectionHeader (displayName + " - Automation");
    menu.addItem (1, "Arm / Touch for FL Studio Automation (Last Tweaked)");
    menu.addSeparator();
    menu.addItem (2, "Set 0% (Min)");
    menu.addItem (3, "Set 25%");
    menu.addItem (4, "Set 50%");
    menu.addItem (5, "Set 75%");
    menu.addItem (6, "Set 100% (Max)");
    menu.addSeparator();
    menu.addItem (7, "Reset to Default");

    menu.showMenuAsync (juce::PopupMenu::Options(), [param, defaultVal] (int res)
    {
        if (res <= 0) return;
        param->beginChangeGesture();
        if (res == 1)      param->setValueNotifyingHost (param->getValue());
        else if (res == 2) param->setValueNotifyingHost (0.0f);
        else if (res == 3) param->setValueNotifyingHost (0.25f);
        else if (res == 4) param->setValueNotifyingHost (0.50f);
        else if (res == 5) param->setValueNotifyingHost (0.75f);
        else if (res == 6) param->setValueNotifyingHost (1.0f);
        else if (res == 7) param->setValueNotifyingHost (param->convertTo0to1 (defaultVal));
        param->endChangeGesture();
    });
}

void BlessMiniAudioProcessorEditor::applyTheme (int themeIdx)
{
    prevThemePalette = theme;
    currentTheme = themeIdx % numThemes;
    audioProcessor.uiThemeIndex = currentTheme;
    themeFade = 0.0f;
}

void BlessMiniAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    if (! isMiniMode)
    {
        for (int i = 0; i < numThemes; ++i)
        {
            if (themeSwatchRects[i].expanded (3.5f).contains (e.position))
            {
                applyTheme (i);
                return;
            }
        }
    }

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

void BlessMiniAudioProcessorEditor::initCrackedGlass()
{
    glassCracks.clear();
    waterStreams.clear();
    crackImpactOrigins.clear();
    waterPoolLevel = 0.04f;
    crackSpawnCooldown = 0.0f;

    // Generate 3 to 5 randomized impact sites across the glass pane
    int numImpacts = 3 + rng.nextInt (3);
    for (int imp = 0; imp < numImpacts; ++imp)
    {
        float ix = 0.12f + rng.nextFloat() * 0.76f;
        float iy = 0.10f + rng.nextFloat() * 0.62f;
        crackImpactOrigins.push_back ({ ix, iy });

        float baseTrigger = (float) imp / (float) numImpacts * 0.65f;
        int primaryRays = 4 + rng.nextInt (4);

        for (int r = 0; r < primaryRays; ++r)
        {
            float baseAng = ((float) r / (float) primaryRays) * juce::MathConstants<float>::twoPi + (rng.nextFloat() - 0.5f) * 0.65f;
            float sx = ix, sy = iy;
            float ang = baseAng;
            int steps = 7 + rng.nextInt (6);

            GlassCrackBranch primary;
            primary.points.push_back ({ sx, sy });
            primary.revealProgress   = (imp == 0 && r < 2) ? 0.30f : 0.0f;
            primary.targetReveal     = (imp == 0 && r < 2) ? 0.75f : 0.0f;
            primary.width            = 1.25f + rng.nextFloat() * 0.85f;
            primary.triggerThreshold = baseTrigger + rng.nextFloat() * 0.25f;
            primary.depthLevel       = 0;
            primary.leaksWater       = (r % 2 == 0);

            for (int s = 0; s < steps; ++s)
            {
                ang += (rng.nextFloat() - 0.5f) * 0.78f;
                float stepLen = 0.022f + rng.nextFloat() * 0.032f;
                sx = juce::jlimit (0.03f, 0.97f, sx + std::cos (ang) * stepLen);
                sy = juce::jlimit (0.04f, 0.88f, sy + std::sin (ang) * stepLen);
                primary.points.push_back ({ sx, sy });

                // Fork secondary branches off vertices
                if (s >= 2 && s < steps - 1 && rng.nextFloat() < 0.55f)
                {
                    GlassCrackBranch sec;
                    float bx = sx, by = sy;
                    float bAng = ang + (rng.nextBool() ? 1.0f : -1.0f) * (0.45f + rng.nextFloat() * 0.55f);
                    int bSteps = 3 + rng.nextInt (4);
                    sec.points.push_back ({ bx, by });
                    sec.revealProgress   = 0.0f;
                    sec.targetReveal     = 0.0f;
                    sec.width            = 0.85f + rng.nextFloat() * 0.45f;
                    sec.triggerThreshold = primary.triggerThreshold + 0.08f + rng.nextFloat() * 0.15f;
                    sec.depthLevel       = 1;
                    sec.leaksWater       = (rng.nextFloat() < 0.35f);

                    for (int bs = 0; bs < bSteps; ++bs)
                    {
                        bAng += (rng.nextFloat() - 0.5f) * 0.65f;
                        float bLen = 0.015f + rng.nextFloat() * 0.022f;
                        bx = juce::jlimit (0.03f, 0.97f, bx + std::cos (bAng) * bLen);
                        by = juce::jlimit (0.04f, 0.88f, by + std::sin (bAng) * bLen);
                        sec.points.push_back ({ bx, by });

                        // Micro-hairline stress fracture
                        if (bs == 1 && rng.nextFloat() < 0.50f)
                        {
                            GlassCrackBranch micro;
                            float mx = bx, my = by;
                            float mAng = bAng + (rng.nextBool() ? 0.8f : -0.8f);
                            micro.points.push_back ({ mx, my });
                            micro.points.push_back ({ juce::jlimit (0.03f, 0.97f, mx + std::cos (mAng) * 0.018f),
                                                      juce::jlimit (0.04f, 0.88f, my + std::sin (mAng) * 0.018f) });
                            micro.revealProgress   = 0.0f;
                            micro.targetReveal     = 0.0f;
                            micro.width            = 0.55f;
                            micro.triggerThreshold = sec.triggerThreshold + 0.06f;
                            micro.depthLevel       = 2;
                            micro.leaksWater       = false;
                            glassCracks.push_back (micro);
                        }
                    }
                    glassCracks.push_back (sec);
                }
            }
            glassCracks.push_back (primary);
        }
    }

    // Shuffle order so cracks appear organically across random locations
    for (int i = (int) glassCracks.size() - 1; i > 0; --i)
        std::swap (glassCracks[i], glassCracks[rng.nextInt (i + 1)]);
}

void BlessMiniAudioProcessorEditor::initSingularity()
{
    vortexParticles.clear();
    vortexParticles.reserve (280);
    for (int i = 0; i < 280; ++i)
    {
        float norm = (float) i / 280.0f;
        VortexParticle p;
        p.angle       = rng.nextFloat() * juce::MathConstants<float>::twoPi;
        p.radius      = 36.0f + norm * 172.0f + (rng.nextFloat() - 0.5f) * 10.0f;
        p.baseSpeed   = 0.018f + (1.0f - norm) * 0.068f + rng.nextFloat() * 0.012f;
        p.layer       = (i % 3);
        p.size        = (p.layer == 2) ? (1.8f + (1.0f - norm) * 2.4f) : (1.5f + (1.0f - norm) * 2.8f);
        p.heat        = 1.0f - norm;
        p.trailLen    = 0.16f + (1.0f - norm) * 0.36f;
        p.wobblePhase = rng.nextFloat() * juce::MathConstants<float>::twoPi;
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

void BlessMiniAudioProcessorEditor::initFloralLetters (const juce::String& rawText)
{
    floralNodes.clear();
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

    float cellW = std::min (0.84f / (float) maxCols, 0.044f);
    float cellH = std::min (0.64f / (float) totalRows, 0.064f);
    float startY = 0.44f - (totalRows * cellH) * 0.5f;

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
                        float nx = startX + ((float) (ci * 4 + gx) + 0.5f) * cellW + (rng.nextFloat() - 0.5f) * cellW * 0.16f;
                        float ny = startY + ((float) (li * 6 + gy) + 0.5f) * cellH + (rng.nextFloat() - 0.5f) * cellH * 0.16f;
                        FloralLetterNode fn;
                        fn.normX = nx;
                        fn.normY = ny;
                        fn.bloomProgress = 0.0f;
                        fn.targetBloom   = 0.0f;
                        fn.petalAngle    = rng.nextFloat() * juce::MathConstants<float>::twoPi;
                        fn.size          = 5.4f + rng.nextFloat() * 1.8f;
                        fn.leafAngleL    = -0.65f - rng.nextFloat() * 0.4f;
                        fn.leafAngleR    = 0.65f + rng.nextFloat() * 0.4f;
                        fn.flowerVariant = rng.nextInt (3);
                        floralNodes.push_back (fn);
                    }
    }
}

void BlessMiniAudioProcessorEditor::syncModeUI (int newMode, bool resetParticles)
{
    lastObservedMode = newMode;
    modeTransitionAnim = 0.0f;
    const char* titles[5] = { "I. Glass Prism", "II. Singularity", "III. Pocket Phone", "IV. Floral Bloom", "V. Cracked Glass" };
    modeButton.setButtonText (titles[newMode]);
    labelVol.setText ("Output", juce::dontSendNotification);

    if (newMode == 0)      { labelFx.setText ("Prism Space", juce::dontSendNotification); if (resetParticles) prismWaves.clear(); }
    else if (newMode == 1) { labelFx.setText ("Soft Sat",    juce::dontSendNotification); }
    else if (newMode == 2) { labelFx.setText ("Env Depth",   juce::dontSendNotification); }
    else if (newMode == 3) { labelFx.setText ("Lush Glow",   juce::dontSendNotification); if (resetParticles) { initFloralLetters (bloomTextEditor.getText()); floatingPetals.clear(); bloomResetTimer = 0.0f; } }
    else                   { labelFx.setText ("Fade Tail",   juce::dontSendNotification); if (resetParticles) initCrackedGlass(); }
    resized();
}

void BlessMiniAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    shapeSelectBtn.setVisible      (! isMiniMode && lastObservedMode == 0);
    clearDrawBtn.setVisible        (! isMiniMode && lastObservedMode == 0 && currentShapeIndex == 5);
    singularityColorBtn.setVisible (! isMiniMode && lastObservedMode == 1);

    bool showBloom = (! isMiniMode && lastObservedMode == 3);
    bloomTextEditor.setVisible (showBloom);
    bloomWhiteBtn.setVisible   (showBloom);
    bloomPinkBtn.setVisible    (showBloom);
    bloomBlueBtn.setVisible    (showBloom);
    rebloomBtn.setVisible      (showBloom);

    repairGlassBtn.setVisible  (! isMiniMode && lastObservedMode == 4);

    if (isMiniMode)
    {
        knobVol.setVisible (false); knobFx.setVisible (false);
        labelVol.setVisible (false); labelFx.setVisible (false);
        valLabelVol.setVisible (false); valLabelFx.setVisible (false);
        modeButton.setVisible (false);
        miniButton.setBounds (area.getWidth() - 50, 10, 40, 20);
        return;
    }

    knobVol.setVisible (true); knobFx.setVisible (true);
    labelVol.setVisible (true); labelFx.setVisible (true);
    valLabelVol.setVisible (true); valLabelFx.setVisible (true);
    modeButton.setVisible (true);

    auto topBar = area.removeFromTop (52).reduced (16, 11);
    modeButton.setBounds (topBar.removeFromLeft (158));

    float swX = (float) modeButton.getRight() + 10.0f;
    float swY = (float) topBar.getCentreY() - 6.5f;
    for (int i = 0; i < numThemes; ++i)
        themeSwatchRects[i] = { swX + i * 19.0f, swY, 13.0f, 13.0f };

    miniButton.setBounds (topBar.removeFromRight (50));

    auto subRow = area.removeFromTop (34).reduced (16, 4);
    if (lastObservedMode == 0)
    {
        shapeSelectBtn.setBounds (subRow.removeFromLeft (130));
        if (currentShapeIndex == 5) { subRow.removeFromLeft (8); clearDrawBtn.setBounds (subRow.removeFromLeft (105)); }
    }
    else if (lastObservedMode == 1) singularityColorBtn.setBounds (subRow.removeFromLeft (130));
    else if (lastObservedMode == 3)
    {
        bloomTextEditor.setBounds (subRow.removeFromLeft (190)); subRow.removeFromLeft (6);
        bloomWhiteBtn.setBounds   (subRow.removeFromLeft (56));  subRow.removeFromLeft (4);
        bloomPinkBtn.setBounds    (subRow.removeFromLeft (52));  subRow.removeFromLeft (4);
        bloomBlueBtn.setBounds    (subRow.removeFromLeft (52));  subRow.removeFromLeft (6);
        rebloomBtn.setBounds      (subRow);
    }
    else if (lastObservedMode == 4)
    {
        repairGlassBtn.setBounds (subRow.removeFromLeft (130));
    }

    auto bottomDeck = area.removeFromBottom (122).reduced (46, 8);
    int colW = bottomDeck.getWidth() / 2;
    auto layoutBigKnob = [&] (AutomatableKnob& s, juce::Label& l, juce::Label& vl)
    {
        auto col = bottomDeck.removeFromLeft (colW).reduced (16, 0);
        l.setBounds (col.removeFromBottom (18));
        vl.setBounds (col.removeFromBottom (15));
        s.setBounds (col);
    };
    layoutBigKnob (knobVol, labelVol, valLabelVol);
    layoutBigKnob (knobFx,  labelFx,  valLabelFx);
}

void BlessMiniAudioProcessorEditor::drawLiquidGlassText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> bounds,
                                                         juce::Font font, juce::Justification just, float glowAlpha)
{
    g.setFont (font);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawText (text, bounds.translated (0.0f, 1.5f).toNearestInt(), just, false);

    g.setColour (theme.accentPrimary.withAlpha (glowAlpha));
    g.drawText (text, bounds.translated (0.0f, -0.8f).toNearestInt(), just, false);

    g.setColour (theme.textPrimary);
    g.drawText (text, bounds.toNearestInt(), just, false);

    juce::Graphics::ScopedSaveState clip (g);
    auto topHalf = bounds;
    topHalf.setHeight (bounds.getHeight() * 0.52f);
    g.reduceClipRegion (topHalf.toNearestInt());
    g.setColour (juce::Colours::white.withAlpha (0.38f));
    g.drawText (text, bounds.toNearestInt(), just, false);
}

void BlessMiniAudioProcessorEditor::drawLiquidDropletBolt (juce::Graphics& g, float cx, float cy, float r)
{
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (cx - r - 1.0f, cy - r + 1.2f, (r + 1.0f) * 2.0f, (r + 1.0f) * 2.0f);

    juce::ColourGradient dropGrad (juce::Colours::white.withAlpha (0.75f), cx - r * 0.5f, cy - r * 0.5f,
                                   theme.bgBotRight, cx + r, cy + r, true);
    g.setGradientFill (dropGrad);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

    g.setColour (theme.borderGlow.withAlpha (0.65f));
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 0.9f);
}

void BlessMiniAudioProcessorEditor::rebuildLiquidGlassChassis (int w, int h)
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

    for (int y = 0; y < h; y += 2)
    {
        float alpha = (y % 4 == 0) ? 0.020f : 0.010f;
        bg.setColour ((y % 4 == 0 ? juce::Colours::white : juce::Colours::black).withAlpha (alpha));
        bg.drawHorizontalLine (y, 0.0f, (float) w);
    }

    float topH = isMiniMode ? 0.0f : 86.0f, botH = isMiniMode ? 0.0f : 122.0f, visH = (float) h - topH - botH;
    juce::ColourGradient vignette (juce::Colours::transparentBlack, w * 0.5f, topH + visH * 0.5f,
                                   juce::Colours::black.withAlpha (0.62f), 0.0f, topH, true);
    bg.setGradientFill (vignette);
    bg.fillRect (0.0f, topH, (float) w, visH);

    bg.setColour (theme.accentPrimary.withAlpha (0.035f));
    for (int gx = 32; gx < w; gx += 32) bg.drawVerticalLine (gx, topH, topH + visH);
    for (int gy = (int) topH + 32; gy < (int) (topH + visH); gy += 32) bg.drawHorizontalLine (gy, 0.0f, (float) w);
}

void BlessMiniAudioProcessorEditor::drawPhoneEnvironmentIcon (juce::Graphics& g, int fxIdx, juce::Rectangle<float> box, bool active)
{
    auto c = box.getCentre();
    float r = juce::jmin (box.getWidth(), box.getHeight()) * 0.30f;
    auto col = active ? theme.accentPrimary : theme.textSecondary;
    g.setColour (col);

    if (fxIdx == 0)
    {
        g.drawRoundedRectangle (c.x - r * 0.55f, c.y - r * 0.6f, r * 1.1f, r * 1.5f, 2.5f, 1.6f);
        g.drawLine (c.x + r * 0.25f, c.y - r * 0.6f, c.x + r * 0.25f, c.y - r * 1.25f, 1.8f);
        g.drawLine (c.x - r * 0.25f, c.y - r * 0.2f, c.x + r * 0.25f, c.y - r * 0.2f, 1.2f);
        g.drawLine (c.x - r * 0.25f, c.y + r * 0.1f, c.x + r * 0.25f, c.y + r * 0.1f, 1.2f);
    }
    else if (fxIdx == 1)
    {
        for (int w = -1; w <= 1; ++w)
        {
            juce::Path wave;
            float wy = c.y + w * r * 0.45f;
            wave.startNewSubPath (c.x - r * 0.9f, wy);
            wave.quadraticTo (c.x - r * 0.45f, wy - r * 0.35f, c.x, wy);
            wave.quadraticTo (c.x + r * 0.45f, wy + r * 0.35f, c.x + r * 0.9f, wy);
            g.strokePath (wave, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.drawEllipse (c.x + r * 0.4f, c.y - r * 0.95f, 4.0f, 4.0f, 1.2f);
    }
    else if (fxIdx == 2)
    {
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.7f);
        g.drawEllipse (c.x - r * 0.65f, c.y - r * 0.65f, r * 1.3f, r * 1.3f, 1.0f);
        g.fillEllipse (c.x - r * 0.24f, c.y - r * 0.24f, r * 0.48f, r * 0.48f);
    }
    else if (fxIdx == 3)
    {
        g.drawRoundedRectangle (c.x - r * 0.95f, c.y - r * 0.85f, r * 1.9f, r * 1.7f, 3.0f, 1.6f);
        g.drawLine (c.x, c.y - r * 0.85f, c.x, c.y + r * 0.85f, 1.1f);
        g.drawLine (c.x - r * 0.95f, c.y, c.x + r * 0.95f, c.y, 1.1f);
        g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.5f, 3.0f, 3.0f);
        g.fillEllipse (c.x + r * 0.35f, c.y + r * 0.3f, 3.0f, 3.0f);
    }
    else if (fxIdx == 4)
    {
        g.drawEllipse (c.x - r * 0.75f, c.y - r * 0.65f, r * 0.8f, r * 0.65f, 1.5f);
        g.drawEllipse (c.x - r * 0.25f, c.y - r * 0.85f, r * 0.95f, r * 0.8f, 1.5f);
        g.drawLine (c.x - r * 0.4f, c.y + r * 0.25f, c.x - r * 0.6f, c.y + r * 0.85f, 1.4f);
        g.drawLine (c.x + r * 0.05f, c.y + r * 0.25f, c.x - r * 0.15f, c.y + r * 0.85f, 1.4f);
        g.drawLine (c.x + r * 0.5f, c.y + r * 0.25f, c.x + r * 0.3f, c.y + r * 0.85f, 1.4f);
    }
    else
    {
        g.drawEllipse (c.x - r * 0.45f, c.y - r * 0.75f, r * 0.9f, r * 0.9f, 1.6f);
        juce::Path wind;
        wind.startNewSubPath (c.x - r * 0.95f, c.y + r * 0.45f);
        wind.quadraticTo (c.x, c.y + r * 0.15f, c.x + r * 0.95f, c.y + r * 0.55f);
        g.strokePath (wind, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void BlessMiniAudioProcessorEditor::timerCallback()
{
    if (themeFade < 1.0f)
    {
        themeFade = juce::jmin (1.0f, themeFade + 0.07f);
        theme = lerpPalette (prevThemePalette, getPaletteForTheme (currentTheme), themeFade);
        liquidLnf.palette = theme;
        for (auto* l : { &labelVol, &labelFx }) l->setColour (juce::Label::textColourId, theme.textPrimary);
        for (auto* vl : { &valLabelVol, &valLabelFx }) vl->setColour (juce::Label::textColourId, theme.textSecondary);
        for (auto* b : { &modeButton, &miniButton, &shapeSelectBtn, &clearDrawBtn, &singularityColorBtn, &bloomWhiteBtn, &bloomPinkBtn, &bloomBlueBtn, &rebloomBtn, &repairGlassBtn })
            b->setColour (juce::TextButton::textColourOffId, theme.textPrimary);
        bloomTextEditor.setColour (juce::TextEditor::backgroundColourId, theme.bgBotRight);
        bloomTextEditor.setColour (juce::TextEditor::textColourId, theme.textPrimary);
        bloomTextEditor.setColour (juce::TextEditor::outlineColourId, theme.borderGlow.withAlpha (0.55f));
        bloomTextEditor.setColour (juce::TextEditor::focusedOutlineColourId, theme.accentPrimary);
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
            singularityPalette = hostSub % 4;
            const char* cNames[4] = { "Core: B&W", "Core: Rose", "Core: Blue", "Core: Violet" };
            singularityColorBtn.setButtonText (cNames[singularityPalette]);
        }
        else if (lastObservedMode == 2)
        {
            phoneEffectIndex = hostSub % 6;
        }
        else if (lastObservedMode == 3)
        {
            bloomColorMode = hostSub % 3;
            bloomWhiteBtn.setToggleState (bloomColorMode == 0, juce::dontSendNotification);
            bloomPinkBtn.setToggleState  (bloomColorMode == 1, juce::dontSendNotification);
            bloomBlueBtn.setToggleState  (bloomColorMode == 2, juce::dontSendNotification);
        }
        resized();
    }

    if (modeTransitionAnim < 1.0f) modeTransitionAnim = juce::jmin (1.0f, modeTransitionAnim + 0.055f);
    float vol = (float) knobVol.getValue(), modeSpec = (float) knobFx.getValue();
    smoothKnobPos[0] += ((vol / 2.0f) - smoothKnobPos[0]) * 0.16f;
    smoothKnobPos[1] += (modeSpec     - smoothKnobPos[1]) * 0.16f;

    float sensMult = 0.85f + vol * 0.55f;
    float low  = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.8f * sensMult);
    float high = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.4f * sensMult);
    smoothLow  += (low  - smoothLow)  * 0.11f;
    smoothHigh += (high - smoothHigh) * 0.13f;

    float lowDelta = low - prevLow, highDelta = high - prevHigh;
    phase += 0.028f + smoothHigh * 0.11f;

    for (auto& m : ambientMotes)
    {
        m.x += m.vx + std::sin (phase * 0.5f + m.phase) * 0.0005f;
        m.y += m.vy * (1.0f + smoothLow * 1.4f);
        if (m.y < 0.0f) { m.y = 1.0f; m.x = rng.nextFloat(); }
        if (m.x < 0.0f) m.x += 1.0f; else if (m.x > 1.0f) m.x -= 1.0f;
    }

    auto bounds = getLocalBounds().toFloat();
    float topH = isMiniMode ? 0.0f : 86.0f, botH = isMiniMode ? 0.0f : 122.0f;
    float visW = bounds.getWidth(), visH = bounds.getHeight() - topH - botH;

    if (lastObservedMode == 0)
    {
        prismRotY += 0.015f + smoothHigh * 0.045f;
        prismRotX = 0.24f + std::sin (phase * 0.35f) * 0.18f;
        bool shatter = (lowDelta > 0.11f && low > 0.22f) || (highDelta > 0.13f && high > 0.28f);
        if (lowDelta > 0.13f && low > 0.30f && prismWaves.size() < 5)
            prismWaves.push_back ({ 16.0f, juce::jmin (visW, visH) * 0.48f, 1.0f });

        for (auto it = prismWaves.begin(); it != prismWaves.end();) { it->radius += (it->maxRadius - it->radius) * 0.09f; it->life -= 0.024f; if (it->life <= 0.0f) it = prismWaves.erase (it); else ++it; }

        float springK = 0.045f * (1.15f - modeSpec * 0.72f);
        for (auto& sh : shards)
        {
            if (shatter && rng.nextFloat() < 0.82f)
            {
                Vec3 dir = sh.centerHome / (sh.centerHome.length() + 0.001f);
                float impulse = (3.2f + (low + high) * 5.6f) * (1.15f + modeSpec * 0.75f) * (0.6f + rng.nextFloat() * 0.8f);
                sh.vel += dir * impulse + Vec3 { (rng.nextFloat() - 0.5f) * 1.8f, (rng.nextFloat() - 0.5f) * 1.8f, (rng.nextFloat() - 0.5f) * 1.8f };
                sh.vrot += Vec3 { (rng.nextFloat() - 0.5f) * 0.16f, (rng.nextFloat() - 0.5f) * 0.16f, (rng.nextFloat() - 0.5f) * 0.16f };
            }
            sh.vel = (sh.vel - sh.offset * springK) * (0.89f + modeSpec * 0.04f); sh.offset += sh.vel;
            sh.vrot = (sh.vrot - sh.rot * (springK * 1.15f)) * 0.88f; sh.rot += sh.vrot;
        }
    }
    else if (lastObservedMode == 1)
    {
        // Smooth organic Lissajous gravitational glide for the black hole
        bhDriftPhaseX += 0.011f + smoothLow * 0.015f;
        bhDriftPhaseY += 0.0085f + smoothHigh * 0.012f;
        float targetOffX = std::sin (bhDriftPhaseX) * 14.0f + std::cos (bhDriftPhaseX * 0.45f) * 6.0f;
        float targetOffY = std::cos (bhDriftPhaseY) * 10.0f + std::sin (bhDriftPhaseY * 0.60f) * 5.0f;
        bhOffsetX += (targetOffX - bhOffsetX) * 0.045f;
        bhOffsetY += (targetOffY - bhOffsetY) * 0.045f;

        float spinBoost = 0.48f + modeSpec * 1.75f + smoothHigh * 1.05f;
        float suctionPull = 0.26f + modeSpec * 1.10f + smoothLow * 1.25f;
        singularitySpin += 0.016f * spinBoost;

        for (auto& p : vortexParticles)
        {
            float gravAccel = 1.0f + std::pow (1.0f - juce::jlimit (0.0f, 1.0f, (p.radius - 32.0f) / 170.0f), 1.8f) * 2.1f;
            p.angle += p.baseSpeed * spinBoost * gravAccel * 0.48f;
            if (p.angle > juce::MathConstants<float>::twoPi) p.angle -= juce::MathConstants<float>::twoPi;
            p.radius -= suctionPull * gravAccel * (0.22f + p.layer * 0.07f);
            p.heat = juce::jlimit (0.0f, 1.0f, 1.0f - (p.radius - 34.0f) / 165.0f);
            if (p.radius < 34.0f)
            {
                p.radius = 185.0f + rng.nextFloat() * 25.0f;
                p.angle = rng.nextFloat() * juce::MathConstants<float>::twoPi;
            }
        }
    }
    else if (lastObservedMode == 2)
    {
        for (int i = 0; i < 6; ++i)
        {
            float target = (i == phoneEffectIndex) ? 1.0f : 0.0f;
            phoneBtnHoverAnim[i] += (target - phoneBtnHoverAnim[i]) * 0.16f;
        }
        if (phoneEffectIndex == 4)
        {
            for (auto& rd : phoneRainDrops)
            {
                rd.y += rd.speed * (0.65f + modeSpec * 0.75f);
                rd.ripple += 0.035f;
                if (rd.ripple > 1.0f) rd.ripple = 0.0f;
                if (rd.y > 1.0f) { rd.y = 0.0f; rd.x = rng.nextFloat(); }
            }
        }
    }
    else if (lastObservedMode == 3)
    {
        bloomResetTimer += 1.0f / 60.0f;
        if (bloomResetTimer >= 15.0f)
        {
            bloomResetTimer = 0.0f;
            initFloralLetters (bloomTextEditor.getText());
            floatingPetals.clear();
        }
        int remSec = juce::jmax (1, 15 - (int) bloomResetTimer);
        rebloomBtn.setButtonText ("Bloom " + juce::String (remSec) + "s");

        float signal = std::max (low, high);
        for (auto& fn : floralNodes)
        {
            if (signal > 0.12f && fn.targetBloom < 1.0f && rng.nextFloat() < (0.045f + signal * 0.12f))
                fn.targetBloom = 1.0f;

            fn.bloomProgress += (fn.targetBloom - fn.bloomProgress) * 0.075f;
            fn.petalAngle += 0.008f + smoothHigh * 0.018f;

            if (fn.bloomProgress > 0.85f && rng.nextFloat() < 0.004f && floatingPetals.size() < 45)
            {
                floatingPetals.push_back ({ fn.normX * visW, topH + fn.normY * visH,
                                            (rng.nextFloat() - 0.5f) * 1.1f, -0.5f - rng.nextFloat() * 0.9f,
                                            rng.nextFloat() * 6.28f, (rng.nextFloat() - 0.5f) * 0.07f,
                                            3.0f + rng.nextFloat() * 2.5f, 1.0f, fn.flowerVariant });
            }
        }

        for (auto it = floatingPetals.begin(); it != floatingPetals.end();)
        {
            it->x += it->vx + std::sin (phase + it->rot) * 0.35f;
            it->y += it->vy;
            it->rot += it->vrot;
            it->life -= 0.011f;
            if (it->life <= 0.0f) it = floatingPetals.erase (it);
            else ++it;
        }
    }
    else if (lastObservedMode == 4)
    {
        waterWavePhase += 0.055f + smoothLow * 0.12f;
        if (crackSpawnCooldown > 0.0f) crackSpawnCooldown -= 1.0f / 60.0f;

        float signal = std::max (low, high);
        if (signal > 0.13f && crackSpawnCooldown <= 0.0f)
        {
            crackSpawnCooldown = 0.14f;
            int triggered = 0;
            for (auto& br : glassCracks)
            {
                if (br.targetReveal < 1.0f)
                {
                    br.targetReveal = juce::jmin (1.0f, br.targetReveal + 0.32f + modeSpec * 0.28f);
                    if (++triggered >= 2) break;
                }
            }
        }

        float totalCrackOpen = 0.0f;
        for (auto& br : glassCracks)
        {
            br.revealProgress += (br.targetReveal - br.revealProgress) * 0.075f;
            totalCrackOpen += br.revealProgress;

            if (br.leaksWater && br.revealProgress > 0.28f && waterStreams.size() < 85 && rng.nextFloat() < (0.12f + modeSpec * 0.20f))
            {
                int maxIdx = juce::jlimit (1, (int) br.points.size() - 1, (int) (br.revealProgress * (float) (br.points.size() - 1)));
                auto pt = br.points[rng.nextInt (maxIdx + 1)];
                waterStreams.push_back ({ pt.x, pt.y, 0.004f + rng.nextFloat() * 0.007f, 1.7f + rng.nextFloat() * 2.0f, 10.0f + rng.nextFloat() * 14.0f, 0.85f });
            }
        }

        float targetPool = 0.04f + (totalCrackOpen / (float) std::max (1, (int) glassCracks.size())) * 0.24f;
        waterPoolLevel += (targetPool - waterPoolLevel) * 0.025f;

        for (auto it = waterStreams.begin(); it != waterStreams.end();)
        {
            it->y += it->vy * (0.7f + modeSpec * 0.7f);
            it->vy += 0.00025f;
            if (it->y >= (1.0f - waterPoolLevel))
                it = waterStreams.erase (it);
            else
                ++it;
        }
    }

    prevLow = low; prevHigh = high; repaint();
}

void BlessMiniAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    int iw = getWidth(), ih = getHeight();
    rebuildLiquidGlassChassis (iw, ih);
    g.drawImageAt (cachedChassis, 0, 0);

    float w = (float) iw, h = (float) ih;
    float modeSpec = (float) knobFx.getValue();
    float topH = isMiniMode ? 0.0f : 86.0f, botH = isMiniMode ? 0.0f : 122.0f, visH = h - topH - botH, cx = w * 0.5f, cy = topH + visH * 0.5f;

    // Proportional scale factor for resizable Mini mode as well as Full mode
    float minDim = juce::jmin (w, visH);
    float responsiveFactor = isMiniMode ? (minDim / 230.0f) : 1.0f;

    for (const auto& m : ambientMotes)
    {
        g.setColour (theme.accentPrimary.withAlpha (0.14f + smoothHigh * 0.14f));
        g.fillEllipse (m.x * w, topH + m.y * visH, m.size, m.size);
    }

    float ease = 1.0f - std::pow (1.0f - modeTransitionAnim, 3.0f);
    float scale = (isMiniMode ? (0.68f * responsiveFactor) : 1.0f) * (0.84f + 0.16f * ease);

    if (lastObservedMode == 0)
    {
        if (currentShapeIndex == 5 && shards.empty() && ! isMiniMode)
            drawLiquidGlassText (g, "Hold Left Mouse Button & Draw Any Shape", { 20.0f, cy - 14.0f, w - 40.0f, 28.0f }, makeHelveticaGlass (14.0f, false), juce::Justification::centred, 0.25f);

        if (isDrawingShape && customStrokePoints.size() > 1)
        {
            juce::Path drawPath; drawPath.startNewSubPath (customStrokePoints[0]);
            for (size_t i = 1; i < customStrokePoints.size(); ++i) drawPath.lineTo (customStrokePoints[i]);
            g.setColour (theme.accentPrimary); g.strokePath (drawPath, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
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
            juce::Path tri; tri.addTriangle (ps.p[0], ps.p[1], ps.p[2]);
            if (caShift > 0.35f)
            {
                juce::Path tL = tri; tL.applyTransform (juce::AffineTransform::translation (-caShift, 0.0f));
                g.setColour (juce::Colour::fromRGB (130, 195, 255).withAlpha (ps.alpha * 0.36f)); g.strokePath (tL, juce::PathStrokeType (1.0f));
                juce::Path tR = tri; tR.applyTransform (juce::AffineTransform::translation (caShift, 0.0f));
                g.setColour (juce::Colour::fromRGB (255, 145, 202).withAlpha (ps.alpha * 0.36f)); g.strokePath (tR, juce::PathStrokeType (1.0f));
            }
            g.setColour (theme.accentPrimary.interpolatedWith (juce::Colours::white, ps.bright * 0.65f).withAlpha (ps.alpha)); g.fillPath (tri);
            g.setColour (juce::Colours::white.withAlpha ((0.35f + ps.bright * 0.55f) * ease)); g.strokePath (tri, juce::PathStrokeType (1.1f));
        }
    }
    else if (lastObservedMode == 1)
    {
        // Smooth floating Singularity with soft, rounded glowing orbs & smooth curved trails
        juce::Colour cCore = juce::Colours::white, cRim = juce::Colour::fromRGB (200, 205, 215), cOuter = juce::Colour::fromRGB (110, 115, 128);
        if (singularityPalette == 1)      { cCore = juce::Colour::fromRGB (255, 225, 242); cRim = juce::Colour::fromRGB (255, 130, 195); cOuter = juce::Colour::fromRGB (165, 45, 110); }
        else if (singularityPalette == 2) { cCore = juce::Colour::fromRGB (220, 245, 255); cRim = juce::Colour::fromRGB (95, 185, 255);  cOuter = juce::Colour::fromRGB (35, 95, 190); }
        else if (singularityPalette == 3) { cCore = juce::Colour::fromRGB (240, 220, 255); cRim = juce::Colour::fromRGB (190, 130, 255); cOuter = juce::Colour::fromRGB (95, 45, 175); }

        float bhX = cx + bhOffsetX * scale;
        float bhY = cy + bhOffsetY * scale;
        float tilt = 0.42f;
        float holeR = (28.0f + smoothLow * 8.5f) * scale;

        float haloR = (122.0f + smoothLow * 26.0f + modeSpec * 32.0f) * scale;
        juce::ColourGradient nebula (cRim.withAlpha ((0.28f + modeSpec * 0.24f) * ease), bhX, bhY,
                                     juce::Colours::transparentBlack, bhX + haloR, bhY + haloR * 0.65f, true);
        nebula.addColour (0.45, cOuter.withAlpha (0.16f * ease));
        g.setGradientFill (nebula);
        g.fillEllipse (bhX - haloR, bhY - haloR * 0.74f, haloR * 2.0f, haloR * 1.48f);

        for (int ring = 0; ring < 2; ++ring)
        {
            float lR = holeR * (1.28f + ring * 0.34f);
            g.setColour (cRim.withAlpha ((0.20f - ring * 0.07f) * ease));
            g.drawEllipse (bhX - lR, bhY - lR, lR * 2.0f, lR * 2.0f, 1.5f);
        }

        auto drawRoundedParticle = [&] (const VortexParticle& p, bool frontHalf)
        {
            float r = p.radius * scale;
            float yScale = (p.layer == 2) ? 0.85f : tilt;
            float sSin = std::sin (p.angle);
            if (! frontHalf && (sSin >= 0.0f && p.layer != 2)) return;
            if (frontHalf && (sSin < 0.0f && p.layer != 2)) return;

            float x2 = bhX + std::cos (p.angle) * r;
            float y2 = bhY + sSin * r * yScale;
            float prevA = p.angle - p.trailLen * (frontHalf ? 1.15f : 0.95f);
            float midA  = p.angle - p.trailLen * 0.55f;
            float x1 = bhX + std::cos (prevA) * r;
            float y1 = bhY + std::sin (prevA) * r * yScale;
            float xm = bhX + std::cos (midA) * r;
            float ym = bhY + std::sin (midA) * r * yScale;

            auto pCol = cOuter.interpolatedWith (cRim, p.heat).interpolatedWith (cCore, p.heat * p.heat);
            float pRad = p.size * scale * (frontHalf ? 0.85f : 0.72f);

            // Curved trail with rounded end caps (no sharp square edges)
            juce::Path trail;
            trail.startNewSubPath (x1, y1);
            trail.quadraticTo (xm, ym, x2, y2);
            g.setColour (pCol.withAlpha ((frontHalf ? 0.30f : 0.20f) + p.heat * 0.42f) * ease);
            g.strokePath (trail, juce::PathStrokeType (pRad * 1.45f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            // Soft glowing circular orb head
            float haloSize = pRad * 2.6f;
            g.setColour (pCol.withAlpha ((0.22f + p.heat * 0.32f) * ease));
            g.fillEllipse (x2 - haloSize, y2 - haloSize, haloSize * 2.0f, haloSize * 2.0f);

            g.setColour (cCore.interpolatedWith (pCol, 0.35f).withAlpha ((0.55f + p.heat * 0.42f) * ease));
            g.fillEllipse (x2 - pRad, y2 - pRad, pRad * 2.0f, pRad * 2.0f);
        };

        for (const auto& p : vortexParticles) drawRoundedParticle (p, false);

        g.setColour (juce::Colours::black);
        g.fillEllipse (bhX - holeR, bhY - holeR, holeR * 2.0f, holeR * 2.0f);

        float photonR = holeR * 1.06f;
        g.setColour (cRim.withAlpha (0.42f * ease));
        g.drawEllipse (bhX - photonR - 1.5f, bhY - photonR - 1.5f, (photonR + 1.5f) * 2.0f, (photonR + 1.5f) * 2.0f, 3.0f);
        g.setColour (cCore.withAlpha (0.94f * ease));
        g.drawEllipse (bhX - photonR, bhY - photonR, photonR * 2.0f, photonR * 2.0f, 1.4f);

        for (const auto& p : vortexParticles) drawRoundedParticle (p, true);
    }
    else if (lastObservedMode == 2)
    {
        float phoneW = (isMiniMode ? (132.0f * responsiveFactor) : 236.0f) * ease;
        float phoneH = (isMiniMode ? (196.0f * responsiveFactor) : 352.0f) * ease;
        juce::Rectangle<float> phoneRect (cx - phoneW * 0.5f, cy - phoneH * 0.5f + (isMiniMode ? 8.0f : 0.0f), phoneW, phoneH);

        g.setColour (juce::Colours::black.withAlpha (0.70f));
        g.fillRoundedRectangle (phoneRect.translated (0.0f, 7.0f), 24.0f * scale);

        juce::ColourGradient chassisGrad (theme.bgMid1.brighter (0.16f), phoneRect.getX(), phoneRect.getY(),
                                          theme.bgBotRight, phoneRect.getRight(), phoneRect.getBottom(), false);
        g.setGradientFill (chassisGrad);
        g.fillRoundedRectangle (phoneRect, 22.0f * scale);
        g.setColour (theme.borderGlow.withAlpha (0.72f));
        g.drawRoundedRectangle (phoneRect, 22.0f * scale, 1.5f);

        auto scr = phoneRect.reduced (9.0f * scale, 15.0f * scale);
        g.setColour (juce::Colour::fromRGB (10, 11, 14));
        g.fillRoundedRectangle (scr, 14.0f * scale);

        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (cx - 20.0f * scale, scr.getY() + 4.0f * scale, 40.0f * scale, 7.0f * scale, 3.5f * scale);

        const char* fxNames[6] = { "1.WALKIE", "2.WATER", "3.VINYL", "4.WALLS", "5.RAIN", "6.AIR" };

        if (! isMiniMode)
        {
            auto statusBox = scr.reduced (10.0f, 20.0f).removeFromTop (64.0f);

            g.setColour (theme.accentPrimary.withAlpha (0.14f));
            g.fillRoundedRectangle (statusBox, 10.0f);
            g.setColour (theme.borderGlow.withAlpha (0.45f));
            g.drawRoundedRectangle (statusBox, 10.0f, 1.0f);

            if (phoneEffectIndex == 4)
            {
                g.setColour (theme.accentSecondary.withAlpha (0.50f));
                for (const auto& rd : phoneRainDrops)
                {
                    float rx = statusBox.getX() + rd.x * statusBox.getWidth();
                    float ry = statusBox.getY() + rd.y * statusBox.getHeight();
                    g.drawLine (rx, ry, rx - 1.5f, ry + rd.len * 0.55f, 1.0f);
                    if (rd.y > 0.78f)
                    {
                        float ripR = rd.ripple * 7.0f;
                        g.drawEllipse (rx - ripR, statusBox.getBottom() - 6.0f - ripR * 0.3f, ripR * 2.0f, ripR * 0.6f, 0.9f);
                    }
                }
            }

            drawLiquidGlassText (g, fxNames[phoneEffectIndex], statusBox.reduced (6.0f, 4.0f), makeHelveticaGlass (14.0f, true), juce::Justification::centredTop, 0.30f);

            auto waveArea = statusBox.reduced (10.0f, 8.0f).withTrimmedTop (22.0f);
            juce::Path wPath;
            int rPos = audioProcessor.scopeWritePos.load (std::memory_order_relaxed);
            for (int i = 0; i < 64; ++i)
            {
                int idx = (rPos - 64 + i + BlessMiniAudioProcessor::scopeSize) % BlessMiniAudioProcessor::scopeSize;
                float s = juce::jlimit (-1.0f, 1.0f, audioProcessor.waveform[idx].load (std::memory_order_relaxed) * 2.2f);
                float px = waveArea.getX() + ((float) i / 63.0f) * waveArea.getWidth();
                float py = waveArea.getCentreY() - s * (waveArea.getHeight() * 0.45f);
                if (i == 0) wPath.startNewSubPath (px, py); else wPath.lineTo (px, py);
            }
            g.setColour (theme.accentPrimary);
            g.strokePath (wPath, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            auto gridArea = scr.reduced (10.0f, 14.0f).withTrimmedTop (82.0f);
            float btnW = (gridArea.getWidth() - 10.0f) * 0.5f;
            float btnH = (gridArea.getHeight() - 16.0f) / 3.0f;

            for (int i = 0; i < 6; ++i)
            {
                int col = i % 2, row = i / 2;
                juce::Rectangle<float> bRect (gridArea.getX() + col * (btnW + 10.0f), gridArea.getY() + row * (btnH + 8.0f), btnW, btnH);
                phoneBtnRects[i] = bRect;
                bool active = (i == phoneEffectIndex);
                float anim = phoneBtnHoverAnim[i];

                g.setColour (theme.accentPrimary.withAlpha (0.08f + anim * 0.24f));
                g.fillRoundedRectangle (bRect, 12.0f);
                g.setColour (theme.borderGlow.withAlpha (0.35f + anim * 0.60f));
                g.drawRoundedRectangle (bRect, 12.0f, active ? 1.6f : 1.0f);

                drawPhoneEnvironmentIcon (g, i, bRect.withHeight (btnH * 0.64f), active);
                g.setFont (makeHelveticaGlass (9.5f, active));
                g.setColour (active ? theme.textPrimary : theme.textSecondary);
                g.drawText (fxNames[i], bRect.withTrimmedTop (btnH * 0.60f).toNearestInt(), juce::Justification::centred, false);
            }
        }
        else
        {
            // Mini Mode Phone: Live Wave Sound + Active Preset Display
            auto miniScreen = scr.reduced (6.0f * responsiveFactor, 16.0f * responsiveFactor);
            auto labelBox = miniScreen.removeFromTop (miniScreen.getHeight() * 0.30f);
            g.setFont (makeHelveticaGlass (juce::jmax (9.0f, 11.0f * responsiveFactor), true));
            g.setColour (theme.accentPrimary);
            g.drawText (fxNames[phoneEffectIndex], labelBox.toNearestInt(), juce::Justification::centred, false);

            auto waveBox = miniScreen.reduced (2.0f, 4.0f);
            g.setColour (theme.accentPrimary.withAlpha (0.12f));
            g.fillRoundedRectangle (waveBox, 8.0f);
            g.setColour (theme.borderGlow.withAlpha (0.35f));
            g.drawRoundedRectangle (waveBox, 8.0f, 1.0f);

            juce::Path miniWave;
            int rPos = audioProcessor.scopeWritePos.load (std::memory_order_relaxed);
            for (int i = 0; i < 64; ++i)
            {
                int idx = (rPos - 64 + i + BlessMiniAudioProcessor::scopeSize) % BlessMiniAudioProcessor::scopeSize;
                float s = juce::jlimit (-1.0f, 1.0f, audioProcessor.waveform[idx].load (std::memory_order_relaxed) * 2.5f);
                float px = waveBox.getX() + 4.0f + ((float) i / 63.0f) * (waveBox.getWidth() - 8.0f);
                float py = waveBox.getCentreY() - s * (waveBox.getHeight() * 0.42f);
                if (i == 0) miniWave.startNewSubPath (px, py); else miniWave.lineTo (px, py);
            }
            g.setColour (theme.accentPrimary.withAlpha (0.35f));
            g.strokePath (miniWave, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (juce::Colours::white);
            g.strokePath (miniWave, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
    else if (lastObservedMode == 3)
    {
        juce::Colour petalMain = juce::Colours::white, petalRim = juce::Colour::fromRGB (215, 222, 232), letterCol = juce::Colours::white;
        if (bloomColorMode == 1)      { petalMain = juce::Colour::fromRGB (255, 165, 212); petalRim = juce::Colour::fromRGB (255, 220, 238); letterCol = juce::Colour::fromRGB (255, 235, 245); }
        else if (bloomColorMode == 2) { petalMain = juce::Colour::fromRGB (115, 198, 255); petalRim = juce::Colour::fromRGB (205, 236, 255); letterCol = juce::Colour::fromRGB (225, 246, 255); }

        juce::Colour leafDark  = juce::Colour::fromRGB (24, 62, 46);
        juce::Colour leafLight = juce::Colour::fromRGB (58, 124, 92);

        float meadowY = topH + visH;
        juce::ColourGradient meadowMist (leafLight.withAlpha (0.20f * ease), cx, meadowY,
                                         juce::Colours::transparentBlack, cx, meadowY - visH * 0.45f, false);
        g.setGradientFill (meadowMist);
        g.fillRect (0.0f, meadowY - visH * 0.45f, w, visH * 0.45f);

        for (const auto& gb : grassBlades)
        {
            float bx = gb.x * w;
            float sway = std::sin (phase * 0.9f + gb.swayPhase) * (4.0f + smoothHigh * 6.0f);
            float bh = gb.height * scale;
            juce::Path blade;
            blade.startNewSubPath (bx, meadowY);
            blade.quadraticTo (bx + sway * 0.5f, meadowY - bh * 0.55f, bx + sway, meadowY - bh);
            g.setColour ((gb.shade == 0 ? leafDark : leafLight).withAlpha (0.55f * ease));
            g.strokePath (blade, juce::PathStrokeType (gb.thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        for (const auto& fn : floralNodes)
        {
            float px = fn.normX * w;
            float py = topH + fn.normY * visH;
            float prog = fn.bloomProgress;
            float r = fn.size * scale * (0.45f + 0.55f * prog);

            float stemLen = (14.0f + prog * 10.0f) * scale;
            float sway = std::sin (phase * 0.8f + fn.petalAngle) * 2.2f * prog;
            juce::Path stem;
            stem.startNewSubPath (px + sway * 0.5f, py + stemLen);
            stem.quadraticTo (px - sway * 0.4f, py + stemLen * 0.5f, px, py);
            g.setColour (leafLight.withAlpha ((0.35f + prog * 0.45f) * ease));
            g.strokePath (stem, juce::PathStrokeType (1.4f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            for (int side = 0; side < 2; ++side)
            {
                float lAng = (side == 0 ? fn.leafAngleL : fn.leafAngleR) + std::sin (phase + fn.petalAngle) * 0.08f;
                float leafLen = (6.5f + prog * 6.5f) * scale;
                float lx = px + std::cos (lAng - juce::MathConstants<float>::halfPi) * leafLen;
                float ly = py + 4.0f * scale + std::sin (lAng - juce::MathConstants<float>::halfPi) * leafLen;
                juce::Path leaf;
                leaf.startNewSubPath (px, py + 4.0f * scale);
                leaf.quadraticTo ((px + lx) * 0.5f - 2.5f * scale, (py + ly) * 0.5f - 2.5f * scale, lx, ly);
                leaf.quadraticTo ((px + lx) * 0.5f + 2.5f * scale, (py + ly) * 0.5f + 2.5f * scale, px, py + 4.0f * scale);
                g.setColour ((side == 0 ? leafDark : leafLight).withAlpha ((0.45f + prog * 0.45f) * ease));
                g.fillPath (leaf);
            }

            int numPetals = 5;
            float openSpread = 0.25f + prog * 0.75f;
            for (int pt = 0; pt < numPetals; ++pt)
            {
                float a = fn.petalAngle + (float) pt * (juce::MathConstants<float>::twoPi / (float) numPetals);
                float dist = r * 0.72f * openSpread;
                float ptx = px + std::cos (a) * dist;
                float pty = py + std::sin (a) * dist;
                float pr = r * (0.48f + 0.28f * prog);

                g.setColour (petalMain.withAlpha ((0.22f + prog * 0.52f) * ease));
                g.fillEllipse (ptx - pr, pty - pr, pr * 2.0f, pr * 2.0f);
                g.setColour (petalRim.withAlpha (0.40f * prog * ease));
                g.drawEllipse (ptx - pr, pty - pr, pr * 2.0f, pr * 2.0f, 0.8f);
            }

            if (prog > 0.08f)
            {
                float coreR = r * (0.45f + 0.42f * prog);
                juce::ColourGradient coreGlow (letterCol.withAlpha (prog * 0.95f * ease), px, py,
                                               petalMain.withAlpha (prog * 0.25f * ease), px + coreR * 1.6f, py + coreR * 1.6f, true);
                g.setGradientFill (coreGlow);
                g.fillEllipse (px - coreR * 1.4f, py - coreR * 1.4f, coreR * 2.8f, coreR * 2.8f);

                g.setColour (juce::Colours::white.withAlpha (prog * 0.96f * ease));
                g.fillEllipse (px - coreR * 0.58f, py - coreR * 0.58f, coreR * 1.16f, coreR * 1.16f);
            }
        }

        for (const auto& fp : floatingPetals)
        {
            g.setColour (petalMain.withAlpha (fp.life * 0.72f * ease));
            g.fillEllipse (fp.x - fp.size, fp.y - fp.size * 0.6f, fp.size * 2.0f, fp.size * 1.2f);
        }
    }
    else if (lastObservedMode == 4)
    {
        // V. Detailed Randomized Cracked Glass & Flowing Water
        juce::Colour waterCol = theme.accentPrimary;
        if (currentTheme == 0) waterCol = juce::Colour::fromRGB (195, 225, 255);

        juce::ColourGradient glassSheet (juce::Colours::white.withAlpha (0.04f * ease), 0.0f, topH,
                                         waterCol.withAlpha (0.07f * ease), w, topH + visH, false);
        g.setGradientFill (glassSheet);
        g.fillRect (0.0f, topH, w, visH);

        // Subtle crystalline stress halos around active impact points
        for (const auto& imp : crackImpactOrigins)
        {
            float ix = imp.x * w, iy = topH + imp.y * visH;
            float rStar = 18.0f * responsiveFactor;
            juce::ColourGradient impGlow (juce::Colours::white.withAlpha (0.14f * ease), ix, iy,
                                          juce::Colours::transparentWhite, ix + rStar, iy + rStar, true);
            g.setGradientFill (impGlow);
            g.fillEllipse (ix - rStar, iy - rStar, rStar * 2.0f, rStar * 2.0f);
        }

        for (const auto& br : glassCracks)
        {
            if (br.revealProgress <= 0.01f || br.points.size() < 2) continue;
            float totalSegs = (float) (br.points.size() - 1);
            float exactSeg  = br.revealProgress * totalSegs;
            int fullSegs    = (int) exactSeg;
            float rem       = exactSeg - (float) fullSegs;

            juce::Path crackPath;
            crackPath.startNewSubPath (br.points[0].x * w, topH + br.points[0].y * visH);

            for (int s = 0; s < fullSegs && s < (int) br.points.size() - 1; ++s)
                crackPath.lineTo (br.points[s + 1].x * w, topH + br.points[s + 1].y * visH);

            if (fullSegs < (int) br.points.size() - 1)
            {
                auto p0 = br.points[fullSegs];
                auto p1 = br.points[fullSegs + 1];
                float ix = p0.x + (p1.x - p0.x) * rem;
                float iy = p0.y + (p1.y - p0.y) * rem;
                crackPath.lineTo (ix * w, topH + iy * visH);
            }

            float strokeW = br.width * (isMiniMode ? responsiveFactor : 1.0f);

            if (br.depthLevel == 0)
            {
                juce::Path shadowPath = crackPath;
                shadowPath.applyTransform (juce::AffineTransform::translation (1.2f, 1.4f));
                g.setColour (juce::Colours::black.withAlpha (0.68f * ease));
                g.strokePath (shadowPath, juce::PathStrokeType (strokeW * 1.35f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
            }

            float alphaMult = (br.depthLevel == 0) ? 0.84f : ((br.depthLevel == 1) ? 0.62f : 0.42f);
            g.setColour (juce::Colours::white.withAlpha (alphaMult * ease));
            g.strokePath (crackPath, juce::PathStrokeType (strokeW, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));

            if (br.depthLevel <= 1)
            {
                juce::Path glintPath = crackPath;
                glintPath.applyTransform (juce::AffineTransform::translation (-0.8f, -0.6f));
                g.setColour (waterCol.withAlpha (0.42f * ease));
                g.strokePath (glintPath, juce::PathStrokeType (strokeW * 0.65f));
            }
        }

        for (const auto& ws : waterStreams)
        {
            float wx = ws.x * w;
            float wy = topH + ws.y * visH;
            juce::ColourGradient streamGrad (waterCol.withAlpha (0.0f), wx, wy - ws.trailLen,
                                             juce::Colours::white.withAlpha (ws.alpha * 0.85f * ease), wx, wy, false);
            g.setGradientFill (streamGrad);
            g.fillRoundedRectangle (wx - ws.radius * 0.55f, wy - ws.trailLen, ws.radius * 1.1f, ws.trailLen, ws.radius * 0.5f);

            g.setColour (juce::Colours::white.withAlpha (ws.alpha * 0.90f * ease));
            g.fillEllipse (wx - ws.radius, wy - ws.radius, ws.radius * 2.0f, ws.radius * 2.2f);
        }

        float poolTopY = topH + visH * (1.0f - waterPoolLevel);
        juce::Path waterBody;
        waterBody.startNewSubPath (0.0f, topH + visH);
        waterBody.lineTo (0.0f, poolTopY);

        int waveSteps = 32;
        for (int i = 0; i <= waveSteps; ++i)
        {
            float t = (float) i / (float) waveSteps;
            float wx = t * w;
            float ripple = std::sin (waterWavePhase + t * 10.0f) * (2.2f + smoothLow * 5.5f)
                         + std::cos (waterWavePhase * 1.4f - t * 16.0f) * 1.2f;
            waterBody.lineTo (wx, poolTopY + ripple);
        }
        waterBody.lineTo (w, topH + visH);
        waterBody.closeSubPath();

        juce::ColourGradient poolGrad (waterCol.withAlpha (0.34f * ease), cx, poolTopY,
                                       theme.bgBotRight.interpolatedWith (waterCol, 0.35f).withAlpha (0.68f * ease), cx, topH + visH, false);
        g.setGradientFill (poolGrad);
        g.fillPath (waterBody);

        g.setColour (juce::Colours::white.withAlpha (0.65f * ease));
        g.strokePath (waterBody, juce::PathStrokeType (1.4f));
    }

    if (! isMiniMode)
    {
        auto topPanel = juce::Rectangle<float> (8.0f, 6.0f, w - 16.0f, 76.0f);
        g.setColour (juce::Colours::black.withAlpha (0.48f));
        g.fillRoundedRectangle (topPanel.translated (0.0f, 2.0f), 16.0f);
        juce::ColourGradient topGlass (juce::Colours::white.withAlpha (0.10f), 0.0f, topPanel.getY(),
                                       theme.bgBotRight.withAlpha (0.82f), 0.0f, topPanel.getBottom(), false);
        g.setGradientFill (topGlass);
        g.fillRoundedRectangle (topPanel, 16.0f);
        g.setColour (theme.borderGlow.withAlpha (0.42f));
        g.drawRoundedRectangle (topPanel, 16.0f, 1.1f);

        juce::Colour swatchCols[numThemes] = {
            juce::Colours::white,
            juce::Colour::fromRGB (255, 145, 202),
            juce::Colour::fromRGB (115, 195, 255),
            juce::Colour::fromRGB (196, 145, 255),
            juce::Colour::fromRGB (255, 118, 142),
            juce::Colour::fromRGB (178, 224, 246)
        };
        for (int i = 0; i < numThemes; ++i)
        {
            auto r = themeSwatchRects[i];
            g.setColour (swatchCols[i]);
            g.fillEllipse (r);
            g.setColour (juce::Colours::white.withAlpha (0.45f));
            g.fillEllipse (r.reduced (2.5f).withHeight (r.getHeight() * 0.42f));
            if (currentTheme == i)
            {
                g.setColour (juce::Colours::white);
                g.drawEllipse (r.expanded (2.6f), 1.4f);
            }
        }

        auto deck = juce::Rectangle<float> (12.0f, h - 118.0f, w - 24.0f, 108.0f);
        g.setColour (juce::Colours::black.withAlpha (0.58f));
        g.fillRoundedRectangle (deck.translated (0.0f, 3.0f), 20.0f);

        juce::ColourGradient deckGrad (juce::Colours::white.withAlpha (0.11f), 0.0f, deck.getY(),
                                       theme.bgBotRight.withAlpha (0.90f), 0.0f, deck.getBottom(), false);
        g.setGradientFill (deckGrad);
        g.fillRoundedRectangle (deck, 20.0f);

        auto deckMeniscus = deck.reduced (8.0f, 2.0f);
        deckMeniscus.setHeight (18.0f);
        juce::ColourGradient meniscusGrad (juce::Colours::white.withAlpha (0.18f), 0.0f, deckMeniscus.getY(),
                                           juce::Colours::transparentWhite, 0.0f, deckMeniscus.getBottom(), false);
        g.setGradientFill (meniscusGrad);
        g.fillRoundedRectangle (deckMeniscus, 12.0f);

        g.setColour (theme.borderGlow.withAlpha (0.48f));
        g.drawRoundedRectangle (deck, 20.0f, 1.2f);

        drawLiquidDropletBolt (g, deck.getX() + 14.0f, deck.getY() + 14.0f, 4.0f);
        drawLiquidDropletBolt (g, deck.getRight() - 14.0f, deck.getY() + 14.0f, 4.0f);
        drawLiquidDropletBolt (g, deck.getX() + 14.0f, deck.getBottom() - 14.0f, 4.0f);
        drawLiquidDropletBolt (g, deck.getRight() - 14.0f, deck.getBottom() - 14.0f, 4.0f);

        drawLiquidGlassText (g, "BLESSMINI", { deck.getX() + 26.0f, deck.getY() + 8.0f, 110.0f, 18.0f },
                             makeHelveticaGlass (11.0f, true), juce::Justification::centredLeft, 0.25f);
    }
    else
    {
        drawLiquidGlassText (g, "BLESSMINI", { 12.0f, 11.0f, 95.0f, 20.0f },
                             makeHelveticaGlass (12.0f, true), juce::Justification::centredLeft, 0.30f);

        // Subtle liquid-glass resize grip lines in bottom-right corner of Mini mode
        g.setColour (theme.borderGlow.withAlpha (0.50f));
        g.drawLine (w - 14.0f, h - 5.0f, w - 5.0f, h - 14.0f, 1.2f);
        g.drawLine (w - 10.0f, h - 5.0f, w - 5.0f, h - 10.0f, 1.2f);
    }

    g.setColour (theme.borderGlow.withAlpha (0.45f));
    g.drawRoundedRectangle (bounds.reduced (1.0f), 14.0f, 1.5f);
}

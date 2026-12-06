#include "PluginEditor.h"
#include <cmath>
#include <algorithm>
#include <string>

static juce::Font makeCalligraphy (float size, bool bold) { return juce::Font (juce::FontOptions ("Georgia", size, bold ? (juce::Font::bold | juce::Font::italic) : juce::Font::italic)); }

void MonochromeCalligraphyLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f, angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    auto centre = bounds.getCentre();
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (centre.x - radius + 1.5f, centre.y - radius + 2.5f, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient outerBezel (juce::Colour::fromRGB (245, 245, 248), centre.x - radius, centre.y - radius, juce::Colour::fromRGB (45, 45, 50), centre.x + radius, centre.y + radius, false);
    outerBezel.addColour (0.4, juce::Colour::fromRGB (175, 175, 182)); outerBezel.addColour (0.7, juce::Colour::fromRGB (85, 85, 92));
    g.setGradientFill (outerBezel); g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    for (int i = 0; i <= 10; ++i)
    {
        float frac = (float) i / 10.0f, tickA = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle);
        bool lit = frac <= sliderPos + 0.01f;
        g.setColour (lit ? juce::Colours::white : juce::Colour::fromRGB (90, 90, 95));
        g.drawLine (centre.x + std::sin (tickA) * radius * 0.80f, centre.y - std::cos (tickA) * radius * 0.80f,
                    centre.x + std::sin (tickA) * radius * 0.94f, centre.y - std::cos (tickA) * radius * 0.94f, lit ? 1.6f : 1.0f);
    }

    float innerR = radius * 0.72f;
    juce::ColourGradient obsidian (juce::Colour::fromRGB (58, 58, 64), centre.x - innerR * 0.5f, centre.y - innerR, juce::Colour::fromRGB (12, 12, 15), centre.x + innerR * 0.5f, centre.y + innerR, false);
    g.setGradientFill (obsidian); g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.28f)); g.fillEllipse (centre.x - innerR * 0.62f, centre.y - innerR * 0.80f, innerR * 1.24f, innerR * 0.58f);

    juce::Path valueArc; valueArc.addCentredArc (centre.x, centre.y, radius * 0.87f, radius * 0.87f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (juce::Colours::white.withAlpha (0.92f)); g.strokePath (valueArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer; pointer.addRoundedRectangle (-1.5f, -innerR + 2.0f, 3.0f, innerR * 0.56f, 1.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (juce::Colours::white); g.fillPath (pointer);
}

void MonochromeCalligraphyLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&, bool isHighlighted, bool isDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    float corner = bounds.getHeight() * 0.48f; bool toggled = button.getToggleState();
    juce::ColourGradient pillGrad (juce::Colour::fromRGB (245, 245, 250).withAlpha (toggled ? 0.55f : (isHighlighted ? 0.34f : 0.20f)), 0.0f, bounds.getY(),
                                   juce::Colour::fromRGB (35, 35, 40).withAlpha (isDown ? 0.75f : 0.55f), 0.0f, bounds.getBottom(), false);
    g.setGradientFill (pillGrad); g.fillRoundedRectangle (bounds, corner);
    auto gloss = bounds.reduced (3.0f, 1.5f); gloss.setHeight (gloss.getHeight() * 0.42f);
    g.setColour (juce::Colours::white.withAlpha (0.28f)); g.fillRoundedRectangle (gloss, corner * 0.7f);
    g.setColour (juce::Colours::white.withAlpha (toggled ? 1.0f : (isHighlighted ? 0.90f : 0.60f)));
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
        l.setJustificationType (juce::Justification::centred); l.setFont (makeCalligraphy (13.0f, true)); l.setColour (juce::Label::textColourId, juce::Colour::fromRGB (240, 240, 245)); addAndMakeVisible (l);
        vl.setJustificationType (juce::Justification::centred); vl.setFont (makeCalligraphy (11.0f, false)); vl.setColour (juce::Label::textColourId, juce::Colour::fromRGB (185, 185, 195)); addAndMakeVisible (vl);
    };
    initKnob (knob1, label1, valLabel1, 0); initKnob (knob2, label2, valLabel2, 1); initKnob (knob3, label3, valLabel3, 2); initKnob (knob4, label4, valLabel4, 3);

    att1 = std::make_unique<SliderAttachment> (audioProcessor.apvts, "volume",   knob1);
    att2 = std::make_unique<SliderAttachment> (audioProcessor.apvts, "space",    knob2);
    att3 = std::make_unique<SliderAttachment> (audioProcessor.apvts, "pitch",    knob3);
    att4 = std::make_unique<SliderAttachment> (audioProcessor.apvts, "modespec", knob4);

    modeButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    modeButton.onClick = [this] { switchMode ((currentMode + 1) % 4); };
    addAndMakeVisible (modeButton);

    miniButton.setButtonText ("Mini"); miniButton.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (230, 230, 235));
    miniButton.onClick = [this] { isMiniMode = ! isMiniMode; miniButton.setButtonText (isMiniMode ? "Full" : "Mini"); modeTransitionAnim = 0.0f; setSize (isMiniMode ? 225 : 520, isMiniMode ? 225 : 580); };
    addAndMakeVisible (miniButton);

    // Mode 1: 5 Shapes button
    shapeSelectBtn.setButtonText ("Shape: Prism");
    shapeSelectBtn.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    shapeSelectBtn.onClick = [this] { initGlassShape ((currentShapeIndex + 1) % 5); };
    addChildComponent (shapeSelectBtn);

    // Mode 2: Chibi action mode button
    chibiModeBtn.setButtonText ("Chibi: Dance");
    chibiModeBtn.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    chibiModeBtn.onClick = [this]
    {
        chibiActionMode = (chibiActionMode + 1) % 3;
        const char* names[3] = { "Chibi: Dance", "Chibi: Static", "Chibi: Bombs" };
        chibiModeBtn.setButtonText (names[chibiActionMode]);
        stickers.clear(); chibiExplosions.clear();
    };
    addChildComponent (chibiModeBtn);

    // Mode 3: Auto / Manual turret control
    turretControlBtn.setButtonText ("Guns: Auto");
    turretControlBtn.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    turretControlBtn.onClick = [this]
    {
        isManualTurret = ! isManualTurret;
        turretControlBtn.setButtonText (isManualTurret ? "Guns: Manual" : "Guns: Auto");
        turretControlBtn.setToggleState (isManualTurret, juce::dontSendNotification);
    };
    addChildComponent (turretControlBtn);

    // Mode 4: Uzi Wall controls
    wallTextEditor.setText (audioProcessor.customWallText, juce::dontSendNotification);
    wallTextEditor.setInputRestrictions (24);
    wallTextEditor.setJustification (juce::Justification::centredLeft);
    wallTextEditor.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    wallTextEditor.setColour (juce::TextEditor::backgroundColourId, juce::Colour::fromRGB (18, 18, 22));
    wallTextEditor.setColour (juce::TextEditor::textColourId, juce::Colours::white);
    wallTextEditor.setColour (juce::TextEditor::outlineColourId, juce::Colours::white.withAlpha (0.55f));
    wallTextEditor.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::white);
    wallTextEditor.onTextChange = [this]
    {
        audioProcessor.customWallText = wallTextEditor.getText();
        initBulletWall (audioProcessor.customWallText);
        debris.clear(); tracers.clear(); wallResetTimer = 0.0f;
    };
    addChildComponent (wallTextEditor);

    auto setWallColor = [this] (int mode)
    {
        wallColorMode = mode; audioProcessor.wallBulletColorMode = mode;
        colorWhiteBtn.setToggleState (mode == 0, juce::dontSendNotification);
        colorRedBtn.setToggleState (mode == 1, juce::dontSendNotification);
    };

    colorWhiteBtn.setButtonText ("White"); colorWhiteBtn.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    colorWhiteBtn.onClick = [setWallColor] { setWallColor (0); };
    addChildComponent (colorWhiteBtn);

    colorRedBtn.setButtonText ("Red"); colorRedBtn.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (255, 110, 110));
    colorRedBtn.onClick = [setWallColor] { setWallColor (1); };
    addChildComponent (colorRedBtn);

    clearWallBtn.setButtonText ("Reset 15s"); clearWallBtn.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    clearWallBtn.onClick = [this] { initBulletWall (wallTextEditor.getText()); debris.clear(); tracers.clear(); wallResetTimer = 0.0f; };
    addChildComponent (clearWallBtn);

    setWallColor (audioProcessor.wallBulletColorMode);
    initGlassShape (0);
    initBulletWall (audioProcessor.customWallText);
    switchMode (audioProcessor.activeMode.load());
    setSize (520, 580);
    startTimerHz (60);
}

BlessMiniAudioProcessorEditor::~BlessMiniAudioProcessorEditor() { setLookAndFeel (nullptr); }

void BlessMiniAudioProcessorEditor::mouseMove (const juce::MouseEvent& e) { turretAimPos = e.position; }
void BlessMiniAudioProcessorEditor::mouseDrag (const juce::MouseEvent& e) { turretAimPos = e.position; }
void BlessMiniAudioProcessorEditor::mouseDown (const juce::MouseEvent& e) { turretAimPos = e.position; if (currentMode == 2 && isManualTurret) isMouseFiring = true; }
void BlessMiniAudioProcessorEditor::mouseUp   (const juce::MouseEvent&)    { isMouseFiring = false; }

void BlessMiniAudioProcessorEditor::initGlassShape (int shapeIdx)
{
    currentShapeIndex = shapeIdx % 5;
    const char* names[5] = { "Shape: Prism", "Shape: Cube", "Shape: Octa", "Shape: Torus", "Shape: Star" };
    shapeSelectBtn.setButtonText (names[currentShapeIndex]);
    shards.clear(); prismWaves.clear();

    auto addTri = [&] (Vec3 a, Vec3 b, Vec3 c) { shards.push_back ({ { a, b, c }, (a + b + c) / 3.0f, {}, {}, {}, {}, 0.45f + rng.nextFloat() * 0.55f }); };

    if (currentShapeIndex == 0) // 1. Double Prism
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
    else if (currentShapeIndex == 1) // 2. Shattered Cube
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
    else if (currentShapeIndex == 2) // 3. Faceted Octahedron
    {
        const float r = 84.0f;
        Vec3 top { 0, -r, 0 }, bot { 0, r, 0 };
        Vec3 eq[4] = { { r, 0, 0 }, { 0, 0, r }, { -r, 0, 0 }, { 0, 0, -r } };
        auto subdivide = [&] (Vec3 a, Vec3 b, Vec3 c)
        {
            Vec3 ab = (a + b) * 0.5f, bc = (b + c) * 0.5f, ca = (c + a) * 0.5f;
            addTri (a, ab, ca); addTri (ab, b, bc); addTri (ca, bc, c); addTri (ab, bc, ca);
        };
        for (int i = 0; i < 4; ++i)
        {
            subdivide (top, eq[i], eq[(i + 1) % 4]);
            subdivide (bot, eq[(i + 1) % 4], eq[i]);
        }
    }
    else if (currentShapeIndex == 3) // 4. Glass Torus Ring
    {
        const int segU = 14, segV = 6; const float R = 54.0f, r = 22.0f;
        auto torPt = [&] (int iu, int iv) -> Vec3
        {
            float u = ((float) iu / segU) * juce::MathConstants<float>::twoPi;
            float v = ((float) iv / segV) * juce::MathConstants<float>::twoPi;
            return { (R + r * std::cos (v)) * std::cos (u), r * std::sin (v), (R + r * std::cos (v)) * std::sin (u) };
        };
        for (int iu = 0; iu < segU; ++iu)
            for (int iv = 0; iv < segV; ++iv)
            {
                auto p00 = torPt (iu, iv), p10 = torPt (iu + 1, iv), p11 = torPt (iu + 1, iv + 1), p01 = torPt (iu, iv + 1);
                addTri (p00, p10, p11); addTri (p00, p11, p01);
            }
    }
    else // 5. 3D Crystal Star
    {
        const int pts = 5; const float outerR = 86.0f, innerR = 36.0f, depthZ = 28.0f;
        Vec3 front { 0, 0, depthZ }, back { 0, 0, -depthZ };
        std::vector<Vec3> ring;
        for (int i = 0; i < pts * 2; ++i)
        {
            float a = ((float) i / (pts * 2)) * juce::MathConstants<float>::twoPi - juce::MathConstants<float>::halfPi;
            float rad = (i % 2 == 0) ? outerR : innerR;
            ring.push_back ({ std::cos (a) * rad, std::sin (a) * rad, 0.0f });
        }
        for (size_t i = 0; i < ring.size(); ++i)
        {
            Vec3 p0 = ring[i], p1 = ring[(i + 1) % ring.size()];
            addTri (front, p0, p1);
            addTri (back, p1, p0);
        }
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
        {
            for (int gy = 0; gy < 5; ++gy)
            {
                for (int gx = 0; gx < 3; ++gx)
                {
                    if (getGlyph3x5 (ln[ci], gx, gy))
                    {
                        float nx = startX + ((float) (ci * 4 + gx) + 0.5f) * cellW + (rng.nextFloat() - 0.5f) * cellW * 0.22f;
                        float ny = startY + ((float) (li * 6 + gy) + 0.5f) * cellH + (rng.nextFloat() - 0.5f) * cellH * 0.22f;
                        BulletHoleTarget bh;
                        bh.normX = nx; bh.normY = ny; bh.radius = (4.6f + rng.nextFloat() * 1.8f);
                        bh.seed = rng.nextFloat() * 6.28f; bh.shot = false; bh.flash = 0.0f;
                        for (int k = 0; k < 5; ++k)
                        {
                            bh.crackAngles[k] = bh.seed + k * (juce::MathConstants<float>::twoPi / 5.0f) + (rng.nextFloat() - 0.5f) * 0.5f;
                            bh.crackLengths[k] = 1.4f + rng.nextFloat() * 1.1f;
                        }
                        bulletTargets.push_back (bh);
                    }
                }
            }
        }
    }
}

void BlessMiniAudioProcessorEditor::switchMode (int newMode)
{
    currentMode = newMode;
    audioProcessor.activeMode.store (currentMode);
    modeTransitionAnim = 0.0f;

    const char* titles[4] = { "I. Glass Prism", "II. Chibi Stickers", "III. Sky Clash", "IV. Uzi Wall" };
    modeButton.setButtonText (titles[currentMode]);
    label1.setText ("Volume", juce::dontSendNotification);
    label2.setText ("Space",  juce::dontSendNotification);
    label3.setText ("Pitch",  juce::dontSendNotification);

    if (currentMode == 0)      { label4.setText ("Reverb",    juce::dontSendNotification); prismWaves.clear(); }
    else if (currentMode == 1) { label4.setText ("Bitcrush",  juce::dontSendNotification); stickers.clear(); chibiExplosions.clear(); }
    else if (currentMode == 2) { label4.setText ("Time/Fade", juce::dontSendNotification); rockets.clear(); smokePuffs.clear(); sparks.clear(); shockwaves.clear(); }
    else                       { label4.setText ("Distort",   juce::dontSendNotification); initBulletWall (wallTextEditor.getText()); debris.clear(); tracers.clear(); wallResetTimer = 0.0f; }

    resized();
}

void BlessMiniAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    shapeSelectBtn.setVisible (! isMiniMode && currentMode == 0);
    chibiModeBtn.setVisible   (! isMiniMode && currentMode == 1);
    turretControlBtn.setVisible (! isMiniMode && currentMode == 2);

    bool showWallControls = (! isMiniMode && currentMode == 3);
    wallTextEditor.setVisible (showWallControls);
    colorWhiteBtn.setVisible  (showWallControls);
    colorRedBtn.setVisible    (showWallControls);
    clearWallBtn.setVisible   (showWallControls);

    if (isMiniMode)
    {
        knob1.setVisible (false); knob2.setVisible (false); knob3.setVisible (false); knob4.setVisible (false);
        label1.setVisible (false); label2.setVisible (false); label3.setVisible (false); label4.setVisible (false);
        valLabel1.setVisible (false); valLabel2.setVisible (false); valLabel3.setVisible (false); valLabel4.setVisible (false);
        modeButton.setVisible (false); miniButton.setBounds (area.getWidth() - 52, 10, 42, 22);
        return;
    }

    knob1.setVisible (true); knob2.setVisible (true); knob3.setVisible (true); knob4.setVisible (true);
    label1.setVisible (true); label2.setVisible (true); label3.setVisible (true); label4.setVisible (true);
    valLabel1.setVisible (true); valLabel2.setVisible (true); valLabel3.setVisible (true); valLabel4.setVisible (true);
    modeButton.setVisible (true);

    auto topBar = area.removeFromTop (52).reduced (16, 11);
    modeButton.setBounds (topBar.removeFromLeft (185)); miniButton.setBounds (topBar.removeFromRight (64));

    auto subRow = area.removeFromTop (32).reduced (16, 4);
    if (currentMode == 0)      shapeSelectBtn.setBounds (subRow.removeFromLeft (130));
    else if (currentMode == 1) chibiModeBtn.setBounds (subRow.removeFromLeft (130));
    else if (currentMode == 2) turretControlBtn.setBounds (subRow.removeFromLeft (130));
    else if (currentMode == 3)
    {
        wallTextEditor.setBounds (subRow.removeFromLeft (220)); subRow.removeFromLeft (8);
        colorWhiteBtn.setBounds (subRow.removeFromLeft (68)); subRow.removeFromLeft (6);
        colorRedBtn.setBounds (subRow.removeFromLeft (60)); subRow.removeFromLeft (6);
        clearWallBtn.setBounds (subRow);
    }

    auto bottomDeck = area.removeFromBottom (114).reduced (16, 8);
    int colW = bottomDeck.getWidth() / 4;
    auto layoutCol = [&] (juce::Slider& s, juce::Label& l, juce::Label& vl) { auto col = bottomDeck.removeFromLeft (colW).reduced (4, 0); l.setBounds (col.removeFromBottom (16)); vl.setBounds (col.removeFromBottom (14)); s.setBounds (col); };
    layoutCol (knob1, label1, valLabel1); layoutCol (knob2, label2, valLabel2); layoutCol (knob3, label3, valLabel3); layoutCol (knob4, label4, valLabel4);
}

void BlessMiniAudioProcessorEditor::timerCallback()
{
    if (modeTransitionAnim < 1.0f) modeTransitionAnim = juce::jmin (1.0f, modeTransitionAnim + 0.065f);
    float vol = (float) knob1.getValue(), rev = (float) knob2.getValue(), pitch = (float) knob3.getValue(), modeSpec = (float) knob4.getValue();
    float targetPos[4] = { vol / 2.0f, rev, (pitch + 12.0f) / 24.0f, modeSpec };
    for (int i = 0; i < 4; ++i) smoothKnobPos[i] += (targetPos[i] - smoothKnobPos[i]) * 0.25f;

    float sensMult = 0.85f + vol * 0.55f;
    float low  = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.8f * sensMult);
    float high = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.4f * sensMult);
    float lowDelta = low - prevLow, highDelta = high - prevHigh;
    float pitchSpeed = std::pow (2.0f, pitch / 24.0f);
    phase += (0.032f + high * 0.16f) * pitchSpeed;

    auto bounds = getLocalBounds().toFloat();
    float topH = isMiniMode ? 0.0f : 84.0f, botH = isMiniMode ? 0.0f : 114.0f;
    float visW = bounds.getWidth(), visH = bounds.getHeight() - topH - botH, cx = visW * 0.5f, cy = topH + visH * 0.5f;

    if (currentMode == 0)
    {
        prismRotY += (0.016f + high * 0.055f) * pitchSpeed; prismRotX = 0.24f + std::sin (phase * 0.4f) * 0.18f;
        bool shatter = (lowDelta > 0.11f && low > 0.22f) || (highDelta > 0.13f && high > 0.28f);
        if (lowDelta > 0.13f && low > 0.30f && prismWaves.size() < 6)
            prismWaves.push_back ({ 16.0f, juce::jmin (visW, visH) * 0.48f, 1.0f });

        for (auto it = prismWaves.begin(); it != prismWaves.end();) { it->radius += (it->maxRadius - it->radius) * 0.12f; it->life -= 0.032f; if (it->life <= 0.0f) it = prismWaves.erase (it); else ++it; }

        float springK = 0.052f * (1.15f - modeSpec * 0.72f);
        for (auto& sh : shards)
        {
            if (shatter && rng.nextFloat() < 0.82f)
            {
                Vec3 dir = sh.centerHome / (sh.centerHome.length() + 0.001f);
                float impulse = (3.5f + (low + high) * 6.5f) * (1.15f + modeSpec * 0.75f) * (0.6f + rng.nextFloat() * 0.8f);
                sh.vel += dir * impulse + Vec3 { (rng.nextFloat() - 0.5f) * 2.2f, (rng.nextFloat() - 0.5f) * 2.2f, (rng.nextFloat() - 0.5f) * 2.2f };
                sh.vrot += Vec3 { (rng.nextFloat() - 0.5f) * 0.22f, (rng.nextFloat() - 0.5f) * 0.22f, (rng.nextFloat() - 0.5f) * 0.22f };
            }
            sh.vel = (sh.vel - sh.offset * springK) * (0.86f + modeSpec * 0.06f); sh.offset += sh.vel;
            sh.vrot = (sh.vrot - sh.rot * (springK * 1.3f)) * 0.85f; sh.rot += sh.vrot;
        }
    }
    else if (currentMode == 1)
    {
        chibiThrowLeft *= 0.82f; chibiThrowRight *= 0.82f;
        if (chibiActionMode == 0) // Dance
        {
            chibiBounce = chibiBounce * 0.78f + low * 0.30f;
            chibiDancePhase += (0.09f + (low + high) * 0.18f) * pitchSpeed;
        }
        else if (chibiActionMode == 1) // Static
        {
            chibiBounce *= 0.80f;
        }
        else // Bombs
        {
            chibiBounce = chibiBounce * 0.80f + low * 0.18f;
            chibiDancePhase += 0.05f;
        }

        bool spawn = (lowDelta > 0.09f || highDelta > 0.09f || rng.nextFloat() < (0.14f + (low + high) * 0.28f));
        if (spawn && stickers.size() < 26)
        {
            ChibiSticker st; bool fromLeft = nextThrowLeft; nextThrowLeft = ! nextThrowLeft;
            if (fromLeft) chibiThrowLeft = 1.0f; else chibiThrowRight = 1.0f;
            float girlX = fromLeft ? (visW * 0.14f) : (visW * 0.86f), girlY = topH + visH * 0.72f;
            st.x = girlX + (fromLeft ? 16.0f : -16.0f); st.y = girlY - 12.0f;
            float targetX = cx + (rng.nextFloat() - 0.5f) * (visW * 0.44f), targetY = topH + visH * (0.20f + rng.nextFloat() * 0.44f);
            st.vx = (targetX - st.x) * 0.034f; st.vy = (targetY - st.y) * 0.034f - 1.3f; st.size = 8.0f;
            st.isBomb = (chibiActionMode == 2);
            st.targetSize = (st.isBomb ? (24.0f + low * 16.0f) : (30.0f + low * 34.0f + rng.nextFloat() * 18.0f)) * (isMiniMode ? 0.52f : 1.0f);
            st.rotation = (rng.nextFloat() - 0.5f) * 0.7f; st.rotSpeed = (rng.nextBool() ? 1.0f : -1.0f) * (0.02f + high * 0.05f) * pitchSpeed;
            st.life = 0.0f; st.shapeType = rng.nextInt (7);
            st.isGolden = (! st.isBomb) && (lowDelta > 0.16f || highDelta > 0.16f) && rng.nextFloat() < 0.35f;
            float specBal = juce::jlimit (0.0f, 1.0f, high / (low + high + 0.001f));
            st.colour = st.isBomb ? juce::Colour::fromRGB (255, 85, 45)
                                  : (st.isGolden ? juce::Colour::fromRGB (255, 222, 110)
                                                 : juce::Colour::fromHSV (std::fmod (specBal * 0.75f + phase * 0.15f + rng.nextFloat() * 0.14f, 1.0f), 0.78f + modeSpec * 0.22f, 1.0f, 1.0f));
            stickers.push_back (st);
        }
        float decay = (chibiActionMode == 2) ? 0.022f : (0.015f * (1.25f - rev * 0.6f));
        for (auto it = stickers.begin(); it != stickers.end();)
        {
            it->life += decay; it->x += it->vx; it->y += it->vy; it->vx *= 0.97f; it->vy = it->vy * 0.97f + 0.025f; it->rotation += it->rotSpeed; it->size += (it->targetSize - it->size) * 0.15f;
            if (it->life >= 1.0f)
            {
                if (it->isBomb)
                {
                    chibiExplosions.push_back ({ it->x, it->y, 8.0f, (65.0f + low * 55.0f) * (isMiniMode ? 0.55f : 1.0f), 1.0f });
                }
                it = stickers.erase (it);
            }
            else ++it;
        }
        for (auto it = chibiExplosions.begin(); it != chibiExplosions.end();) { it->radius += (it->maxRadius - it->radius) * 0.16f; it->life -= 0.036f; if (it->life <= 0.0f) it = chibiExplosions.erase (it); else ++it; }
    }
    else if (currentMode == 2)
    {
        for (auto& rec : batteryRecoil) rec *= 0.80f;
        shakeTime = juce::jmax (0.0f, shakeTime - 0.055f);
        collisionPulse = juce::jmax (0.0f, collisionPulse - 0.018f * (1.2f - modeSpec * 0.65f));
        audioProcessor.collisionTimePulse.store (

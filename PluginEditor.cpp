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
        audioProcessor.collisionTimePulse.store (collisionPulse, std::memory_order_relaxed);
        float slowFactor = 1.0f - collisionPulse * modeSpec * 0.68f;
        if (manualFireCooldown > 0) manualFireCooldown--;

        float pad = isMiniMode ? 18.0f : 34.0f;
        float corners[4][2] = { { pad, topH + pad }, { visW - pad, topH + pad }, { pad, topH + visH - pad }, { visW - pad, topH + visH - pad } };

        if (isManualTurret && ! isMiniMode)
        {
            if (isMouseFiring && manualFireCooldown == 0 && rockets.size() < 28)
            {
                manualFireCooldown = 5;
                int ci = batteryTurn++ % 4;
                batteryRecoil[ci] = 1.0f;
                float sx = corners[ci][0], sy = corners[ci][1];
                float tx = juce::jlimit (10.0f, visW - 10.0f, turretAimPos.x);
                float ty = juce::jlimit (topH + 10.0f, topH + visH - 10.0f, turretAimPos.y);
                float dx = tx - sx, dy = ty - sy, dist = std::sqrt (dx * dx + dy * dy) + 0.001f, spd = 11.5f + high * 5.0f;
                rockets.push_back ({ sx, sy, (dx / dist) * spd, (dy / dist) * spd, std::fmod (phase * 0.25f, 1.0f), ci % 2, {} });
            }
        }
        else
        {
            bool fire = (lowDelta > 0.10f && low > 0.20f) || (highDelta > 0.11f && high > 0.22f) || (rng.nextFloat() < (low + high) * 0.14f * slowFactor);
            if (fire && rockets.size() < 24)
            {
                int pair = batteryTurn++ % 2, cL = (pair == 0) ? 0 : 2, cR = (pair == 0) ? 3 : 1;
                batteryRecoil[cL] = batteryRecoil[cR] = 1.0f;
                float meetX = cx + (rng.nextFloat() - 0.5f) * 34.0f, meetY = cy + (rng.nextFloat() - 0.5f) * 34.0f;
                auto spawnShot = [&] (int ci, int team) { float sx = corners[ci][0], sy = corners[ci][1], dx = meetX - sx, dy = meetY - sy, dist = std::sqrt (dx * dx + dy * dy) + 0.001f, spd = 9.5f + high * 6.5f; rockets.push_back ({ sx, sy, (dx / dist) * spd, (dy / dist) * spd, std::fmod (phase * 0.2f + team * 0.45f, 1.0f), team, {} }); };
                spawnShot (cL, 0); spawnShot (cR, 1);
            }
        }

        for (auto& r : rockets)
        {
            r.trail.push_back ({ r.x, r.y }); if (r.trail.size() > 10) r.trail.erase (r.trail.begin());
            if (smokePuffs.size() < 120 && rng.nextFloat() < 0.65f)
                smokePuffs.push_back ({ r.x + (rng.nextFloat() - 0.5f) * 4.0f, r.y + (rng.nextFloat() - 0.5f) * 4.0f, -r.vx * 0.08f + (rng.nextFloat() - 0.5f) * 0.6f, -r.vy * 0.08f - 0.3f, 3.0f, 1.0f });
            r.x += r.vx * slowFactor; r.y += r.vy * slowFactor;
        }
        std::vector<bool> dead (rockets.size(), false);
        for (size_t i = 0; i < rockets.size(); ++i)
        {
            if (dead[i]) continue;
            for (size_t j = i + 1; j < rockets.size(); ++j)
            {
                if (dead[j] || rockets[i].team == rockets[j].team) continue;
                if (std::hypot (rockets[i].x - rockets[j].x, rockets[i].y - rockets[j].y) < 22.0f)
                {
                    dead[i] = dead[j] = true; float hx = 0.5f * (rockets[i].x + rockets[j].x), hy = 0.5f * (rockets[i].y + rockets[j].y);
                    collisionPulse = 1.0f; shakeTime = 1.0f; audioProcessor.collisionTimePulse.store (1.0f, std::memory_order_relaxed);
                    shockwaves.push_back ({ hx, hy, 6.0f, (55.0f + modeSpec * 95.0f) * (isMiniMode ? 0.55f : 1.0f), 1.0f });
                    int cnt = (int) (32 + modeSpec * 36);
                    for (int s = 0; s < cnt; ++s)
                    {
                        if (sparks.size() >= 480) sparks.erase (sparks.begin());
                        float a = rng.nextFloat() * juce::MathConstants<float>::twoPi, spd = (2.2f + rng.nextFloat() * 6.4f) * (0.75f + modeSpec * 0.5f);
                        auto col = (modeSpec > 0.55f && rng.nextBool()) ? juce::Colours::white : juce::Colour::fromHSV (std::fmod (rockets[i].hue + rng.nextFloat() * 0.25f, 1.0f), 0.85f, 1.0f, 1.0f);
                        sparks.push_back ({ hx, hy, std::cos (a) * spd, std::sin (a) * spd, 1.0f, (2.4f + rng.nextFloat() * 2.6f) * (isMiniMode ? 0.65f : 1.0f), col });
                    }
                    break;
                }
            }
        }
        std::vector<Rocket> alive;
        for (size_t i = 0; i < rockets.size(); ++i) if (! dead[i] && rockets[i].x > -20.0f && rockets[i].x < visW + 20.0f && rockets[i].y > topH - 20.0f && rockets[i].y < topH + visH + 20.0f) alive.push_back (std::move (rockets[i]));
        rockets = std::move (alive);
        for (auto it = smokePuffs.begin(); it != smokePuffs.end();) { it->x += it->vx * slowFactor; it->y += it->vy * slowFactor; it->radius += 0.22f * slowFactor; it->life -= 0.032f; if (it->life <= 0.0f) it = smokePuffs.erase (it); else ++it; }
        for (auto it = shockwaves.begin(); it != shockwaves.end();) { it->radius += (it->maxRadius - it->radius) * 0.14f; it->life -= 0.032f; if (it->life <= 0.0f) it = shockwaves.erase (it); else ++it; }
        float spDecay = 0.022f * (1.25f - modeSpec * 0.65f);
        for (auto it = sparks.begin(); it != sparks.end();)
        {
            it->x += it->vx * slowFactor; it->y += it->vy * slowFactor; it->vy += 0.08f * slowFactor; it->vx *= 0.975f;
            if (it->x < 4.0f) { it->x = 4.0f; it->vx = std::abs (it->vx) * 0.72f; }
            else if (it->x > visW - 4.0f) { it->x = visW - 4.0f; it->vx = -std::abs (it->vx) * 0.72f; }
            if (it->y < topH + 4.0f) { it->y = topH + 4.0f; it->vy = std::abs (it->vy) * 0.72f; }
            else if (it->y > topH + visH - 4.0f) { it->y = topH + visH - 4.0f; it->vy = -std::abs (it->vy) * 0.72f; }
            it->life -= spDecay; if (it->life <= 0.0f) it = sparks.erase (it); else ++it;
        }
    }
    else
    {
        // Auto-reset Uzi Wall every 15 seconds (60 Hz timer -> 1/60s per tick)
        wallResetTimer += 1.0f / 60.0f;
        if (wallResetTimer >= 15.0f)
        {
            wallResetTimer = 0.0f;
            initBulletWall (wallTextEditor.getText());
            debris.clear(); tracers.clear();
        }
        int remSec = juce::jmax (1, 15 - (int) wallResetTimer);
        clearWallBtn.setButtonText ("Reset " + juce::String (remSec) + "s");

        uziRecoil *= 0.72f; muzzleFlash *= 0.52f; if (shotCooldown > 0) shotCooldown--;
        for (auto& bh : bulletTargets) bh.flash *= 0.82f;
        float signal = std::max (low, high); int minDelay = juce::jmax (1, (int) (4.0f - modeSpec * 2.5f));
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
                uziAimX += (tb.normX - uziAimX) * 0.52f; uziAimY += (tb.normY - uziAimY) * 0.52f;
                float gx = cx + (uziAimX - 0.5f) * (visW * 0.44f), gy = topH + visH * 0.86f;
                tracers.push_back ({ gx, gy - 24.0f, hx, hy, 1.0f });
                debris.push_back ({ gx + 14.0f, gy - 4.0f, 2.6f + rng.nextFloat() * 3.2f, -3.8f - rng.nextFloat() * 2.4f, 0.0f, 0.38f, isMiniMode ? 3.5f : 5.5f, 1.0f, 1, juce::Colour::fromRGB (240, 225, 165) });
                int chips = 8 + (int) (modeSpec * 6.0f);
                for (int d = 0; d < chips; ++d)
                {
                    auto hitCol = (wallColorMode == 1) ? juce::Colour::fromRGB (255, 70, 70) : juce::Colours::white;
                    auto col = (d < 4) ? hitCol : (d % 2 == 0 ? juce::Colour::fromRGB (115, 115, 122) : juce::Colour::fromRGB (65, 65, 72));
                    debris.push_back ({ hx, hy, (rng.nextFloat() - 0.5f) * (6.5f + modeSpec * 3.0f), -1.6f - rng.nextFloat() * 3.8f, rng.nextFloat() * 3.14f, (rng.nextFloat() - 0.5f) * 0.32f, (2.6f + rng.nextFloat() * 3.8f) * (isMiniMode ? 0.6f : 1.0f), 1.0f, (d < 4) ? 2 : 0, col });
                }
            }
        }
        for (auto it = tracers.begin(); it != tracers.end();) { it->life -= 0.24f; if (it->life <= 0.0f) it = tracers.erase (it); else ++it; }
        for (auto it = debris.begin(); it != debris.end();) { it->x += it->vx; it->y += it->vy; it->vy += (it->kind == 2) ? 0.08f : 0.26f; it->rot += it->vrot; it->life -= (it->kind == 2) ? 0.06f : 0.026f; if (it->life <= 0.0f) it = debris.erase (it); else ++it; }
    }
    prevLow = low; prevHigh = high; repaint();
}

void BlessMiniAudioProcessorEditor::drawChibiGirl (juce::Graphics& g, float x, float y, float scale, bool facingRight, float throwAnim, float dancePh, int actionMode, bool pixelMode, float alpha)
{
    juce::Graphics::ScopedSaveState state (g);
    float sway = (actionMode == 0) ? std::sin (dancePh) * 0.14f : 0.0f;
    g.addTransform (juce::AffineTransform::rotation (sway, 0.0f, 24.0f)
                        .scaled ((facingRight ? 1.0f : -1.0f) * scale, scale)
                        .translated (x, y));

    juce::Colour lineCol = juce::Colours::white.withAlpha (alpha), fillDark = juce::Colour::fromRGB (22, 22, 26).withAlpha (alpha), hairCol = (pixelMode ? juce::Colour::fromRGB (240, 240, 250) : juce::Colour::fromRGB (175, 175, 185)).withAlpha (alpha);
    float hairSwing = (actionMode == 0) ? std::cos (dancePh * 2.0f) * 4.5f : 0.0f;

    juce::Path twinL, twinR;
    twinL.startNewSubPath (-14.0f, -24.0f); twinL.quadraticTo (-32.0f, -18.0f, -28.0f - throwAnim * 5.0f - hairSwing, 6.0f); twinL.quadraticTo (-18.0f, 2.0f, -15.0f, -14.0f); twinL.closeSubPath();
    twinR.startNewSubPath (14.0f, -24.0f); twinR.quadraticTo (30.0f, -16.0f, 25.0f + throwAnim * 4.0f + hairSwing, 5.0f); twinR.quadraticTo (16.0f, 1.0f, 14.0f, -14.0f); twinR.closeSubPath();
    g.setColour (hairCol); g.fillPath (twinL); g.fillPath (twinR); g.setColour (lineCol); g.strokePath (twinL, juce::PathStrokeType (1.5f)); g.strokePath (twinR, juce::PathStrokeType (1.5f));

    juce::Path body; body.startNewSubPath (-11.0f, 2.0f); body.lineTo (11.0f, 2.0f); body.lineTo (16.0f, 28.0f); body.lineTo (-16.0f, 28.0f); body.closeSubPath();
    g.setColour (fillDark); g.fillPath (body); g.setColour (lineCol); g.strokePath (body, juce::PathStrokeType (1.6f));

    float armDance = (actionMode == 0) ? std::sin (dancePh * 2.0f) * 0.45f : 0.0f;
    { juce::Graphics::ScopedSaveState arm (g); g.addTransform (juce::AffineTransform::rotation (-0.35f - throwAnim * 0.95f - armDance, 9.0f, 6.0f)); g.setColour (lineCol); g.fillRoundedRectangle (8.0f, 3.0f, 17.0f, 5.5f, 2.5f); }
    g.setColour (fillDark); g.fillEllipse (-18.0f, -34.0f, 36.0f, 35.0f); g.setColour (lineCol); g.drawEllipse (-18.0f, -34.0f, 36.0f, 35.0f, 1.7f);

    juce::Path bangs; bangs.startNewSubPath (-18.0f, -18.0f); bangs.quadraticTo (-16.0f, -35.0f, 0.0f, -35.0f); bangs.quadraticTo (16.0f, -35.0f, 18.0f, -18.0f);
    bangs.lineTo (9.0f, -24.0f); bangs.lineTo (3.0f, -17.0f); bangs.lineTo (-3.0f, -24.0f); bangs.lineTo (-10.0f, -17.0f); bangs.closeSubPath();
    g.setColour (hairCol); g.fillPath (bangs); g.setColour (lineCol); g.strokePath (bangs, juce::PathStrokeType (1.4f));

    if (pixelMode) { g.setColour (lineCol); g.fillRect (-10.0f, -17.0f, 9.0f, 5.0f); g.fillRect (3.0f, -17.0f, 9.0f, 5.0f); g.drawLine (-1.0f, -15.0f, 3.0f, -15.0f, 1.5f); }
    else { g.setColour (lineCol); g.fillEllipse (-10.0f, -18.0f, 6.0f, 8.0f); g.fillEllipse (5.0f, -18.0f, 6.0f, 8.0f); g.setColour (fillDark); g.fillEllipse (-8.5f, -16.5f, 2.5f, 2.5f); g.fillEllipse (6.5f, -16.5f, 2.5f, 2.5f); g.setColour (lineCol); g.drawLine (-2.0f, -7.0f, 0.0f, -5.5f, 1.2f); g.drawLine (0.0f, -5.5f, 2.0f, -7.0f, 1.2f); }
}

void BlessMiniAudioProcessorEditor::drawMonochromeLiquidFrame (juce::Graphics& g, juce::Rectangle<float> bounds, float low, float high)
{
    float w = bounds.getWidth(), h = bounds.getHeight();
    juce::ColourGradient baseNoir (juce::Colour::fromRGB (28, 28, 32), 0.0f, 0.0f, juce::Colour::fromRGB (8, 8, 10), w, h, false);
    baseNoir.addColour (0.45, juce::Colour::fromRGB (40, 40, 46)); baseNoir.addColour (0.55, juce::Colour::fromRGB (14, 14, 17));
    g.setGradientFill (baseNoir); g.fillAll();

    juce::Path silk; silk.startNewSubPath (0.0f, h * 0.36f); silk.cubicTo (w * 0.33f, h * (0.22f + low * 0.11f), w * 0.66f, h * (0.54f - high * 0.11f), w, h * 0.40f); silk.lineTo (w, h); silk.lineTo (0.0f, h); silk.closeSubPath();
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.06f), 0.0f, h * 0.25f, juce::Colours::white.withAlpha (0.01f), w, h, false);
    g.setGradientFill (sheen); g.fillPath (silk);

    float topH = isMiniMode ? 0.0f : 84.0f, botH = isMiniMode ? 0.0f : 114.0f, visH = h - topH - botH, cx = w * 0.5f, cy = topH + visH * 0.5f;
    juce::ColourGradient vignette (juce::Colours::transparentBlack, cx, cy, juce::Colours::black.withAlpha (0.55f), 0.0f, topH, true);
    g.setGradientFill (vignette); g.fillRect (0.0f, topH, w, visH);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); float r1 = juce::jmin (w, visH) * 0.41f + low * 8.0f; g.drawEllipse (cx - r1, cy - r1, r1 * 2.0f, r1 * 2.0f, 1.0f);
}

void BlessMiniAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat(); float w = bounds.getWidth(), h = bounds.getHeight();
    float vol = (float) knob1.getValue(), modeSpec = (float) knob4.getValue();
    float low  = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.8f * (0.85f + vol * 0.55f));
    float high = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.4f * (0.85f + vol * 0.55f));
    drawMonochromeLiquidFrame (g, bounds, low, high);

    float topH = isMiniMode ? 0.0f : 84.0f, botH = isMiniMode ? 0.0f : 114.0f, visH = h - topH - botH, cx = w * 0.5f, cy = topH + visH * 0.5f;
    float ease = 1.0f - std::pow (1.0f - modeTransitionAnim, 3.0f), scale = (isMiniMode ? 0.52f : 1.0f) * (0.82f + 0.18f * ease);

    if (currentMode == 0)
    {
        float glowR = (38.0f + low * 42.0f + modeSpec * 48.0f) * scale;
        juce::ColourGradient core (juce::Colours::white.withAlpha ((0.35f + modeSpec * 0.35f) * ease), cx, cy, juce::Colours::transparentBlack, cx + glowR * 1.5f, cy + glowR * 1.5f, true);
        g.setGradientFill (core); g.fillEllipse (cx - glowR * 1.5f, cy - glowR * 1.5f, glowR * 3.0f, glowR * 3.0f);

        for (const auto& pw : prismWaves)
        {
            g.setColour (juce::Colours::white.withAlpha (pw.life * 0.42f * ease));
            g.drawEllipse (cx - pw.radius * scale, cy - pw.radius * scale, pw.radius * 2.0f * scale, pw.radius * 2.0f * scale, 1.8f);
        }

        if (modeSpec > 0.35f) { g.setColour (juce::Colours::white.withAlpha ((modeSpec - 0.35f) * 0.35f * ease)); for (int r = 0; r < 6; ++r) { float a = prismRotY + r * (juce::MathConstants<float>::pi / 3.0f); g.drawLine (cx - std::cos (a) * 160.0f * scale, cy - std::sin (a) * 160.0f * scale, cx + std::cos (a) * 160.0f * scale, cy + std::sin (a) * 160.0f * scale, 1.0f); } }

        struct Proj { juce::Point<float> p[3]; float depth, bright, alpha; };
        std::vector<Proj> list; float cosY = std::cos (prismRotY), sinY = std::sin (prismRotY), cosX = std::cos (prismRotX), sinX = std::sin (prismRotX);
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
        float caShift = high * (4.5f + modeSpec * 5.0f) * scale;
        for (const auto& ps : list)
        {
            juce::Path tri; tri.startNewSubPath (ps.p[0]); tri.lineTo (ps.p[1]); tri.lineTo (ps.p[2]); tri.closeSubPath();
            juce::ColourGradient face (juce::Colours::white.withAlpha (ps.alpha), ps.p[0].x, ps.p[0].y, juce::Colour::fromRGB (110, 115, 125).withAlpha (ps.alpha * 0.45f), ps.p[2].x, ps.p[2].y, false);
            g.setGradientFill (face); g.fillPath (tri);
            if (caShift > 0.6f)
            {
                juce::Path triR = tri, triB = tri;
                triR.applyTransform (juce::AffineTransform::translation (-caShift, 0.0f));
                triB.applyTransform (juce::AffineTransform::translation (caShift, 0.0f));
                g.setColour (juce::Colour::fromRGB (255, 65, 95).withAlpha (ps.bright * 0.36f * ease)); g.strokePath (triR, juce::PathStrokeType (1.0f));
                g.setColour (juce::Colour::fromRGB (65, 215, 255).withAlpha (ps.bright * 0.36f * ease)); g.strokePath (triB, juce::PathStrokeType (1.0f));
            }
            g.setColour (juce::Colours::white.withAlpha (juce::jlimit (0.15f, 0.95f, ps.bright * 1.1f * ease))); g.strokePath (tri, juce::PathStrokeType (1.1f + modeSpec * 0.6f));
        }
    }
    else if (currentMode == 1)
    {
        bool pixelMode = modeSpec > 0.45f;
        if (pixelMode) { g.setColour (juce::Colours::white.withAlpha ((modeSpec - 0.45f) * 0.16f * ease)); for (float gx = 0.0f; gx < w; gx += 18.0f) g.drawVerticalLine ((int) gx, topH, topH + visH); for (float gy = topH; gy < topH + visH; gy += 18.0f) g.drawHorizontalLine ((int) gy, 0.0f, w); }
        float bounceY = chibiBounce * 18.0f * scale;
        drawChibiGirl (g, w * 0.14f, topH + visH * 0.74f - bounceY, scale * 1.15f, true, chibiThrowLeft, chibiDancePhase, chibiActionMode, pixelMode, ease);
        drawChibiGirl (g, w * 0.86f, topH + visH * 0.74f - bounceY * 0.85f, scale * 1.15f, false, chibiThrowRight, chibiDancePhase + 1.1f, chibiActionMode, pixelMode, ease);

        for (const auto& ex : chibiExplosions)
        {
            juce::ColourGradient blast (juce::Colour::fromRGB (255, 230, 140).withAlpha (ex.life * 0.75f * ease), ex.x, ex.y, juce::Colour::fromRGB (255, 50, 30).withAlpha (0.0f), ex.x + ex.radius, ex.y + ex.radius, true);
            g.setGradientFill (blast); g.fillEllipse (ex.x - ex.radius, ex.y - ex.radius, ex.radius * 2.0f, ex.radius * 2.0f);
            g.setColour (juce::Colours::white.withAlpha (ex.life * 0.85f * ease)); g.drawEllipse (ex.x - ex.radius, ex.y - ex.radius, ex.radius * 2.0f, ex.radius * 2.0f, 2.0f);
        }

        for (const auto& st : stickers)
        {
            float a = (st.isBomb ? 1.0f : std::sin (st.life * juce::MathConstants<float>::pi)) * ease;
            juce::Colour col = st.colour.withAlpha (a), glow = st.colour.withAlpha (a * (st.isGolden ? 0.42f : 0.25f));
            juce::Graphics::ScopedSaveState state (g); g.addTransform (juce::AffineTransform::rotation (st.rotation, st.x, st.y));
            float r = st.size * 0.5f, strokeW = (pixelMode ? 2.6f : 1.8f) + (st.isGolden ? 0.8f : 0.0f);

            if (st.isBomb)
            {
                g.setColour (juce::Colour::fromRGB (20, 20, 24).withAlpha (a)); g.fillEllipse (st.x - r, st.y - r, r * 2.0f, r * 2.0f);
                g.setColour (juce::Colours::white.withAlpha (a * 0.9f)); g.drawEllipse (st.x - r, st.y - r, r * 2.0f, r * 2.0f, 1.8f);
                g.drawLine (st.x, st.y - r, st.x + r * 0.45f, st.y - r * 1.45f, 1.8f);
                g.setColour (juce::Colour::fromRGB (255, 190, 50).withAlpha (a)); g.fillEllipse (st.x + r * 0.32f, st.y - r * 1.6f, 5.0f, 5.0f);
                continue;
            }
            if (st.isGolden)
            {
                g.setColour (juce::Colour::fromRGB (255, 245, 190).withAlpha (a * 0.55f));
                g.drawEllipse (st.x - r * 1.18f, st.y - r * 1.18f, r * 2.36f, r * 2.36f, 1.2f);
            }
            if (st.shapeType == 0)
            {
                juce::Path dog; dog.addEllipse (st.x - r * 0.65f, st.y - r * 0.55f, r * 1.3f, r * 1.15f);
                g.setColour (glow); g.fillPath (dog); g.setColour (col); g.strokePath (dog, juce::PathStrokeType (strokeW));
                juce::Path earL, earR; earL.addEllipse (st.x - r * 0.95f, st.y - r * 0.35f, r * 0.42f, r * 0.85f); earR.addEllipse (st.x + r * 0.53f, st.y - r * 0.35f, r * 0.42f, r * 0.85f);
                g.fillPath (earL); g.fillPath (earR); g.fillEllipse (st.x - r * 0.30f, st.y - r * 0.15f, r * 0.16f, r * 0.18f); g.fillEllipse (st.x + r * 0.14f, st.y - r * 0.15f, r * 0.16f, r * 0.18f); g.fillEllipse (st.x - r * 0.11f, st.y + r * 0.08f, r * 0.22f, r * 0.15f);
            }
            else if (st.shapeType == 1)
            {
                juce::Path cat; cat.startNewSubPath (st.x - r * 0.72f, st.y - r * 0.25f); cat.lineTo (st.x - r * 0.78f, st.y - r * 0.92f); cat.lineTo (st.x - r * 0.26f, st.y - r * 0.55f); cat.lineTo (st.x + r * 0.26f, st.y - r * 0.55f); cat.lineTo (st.x + r * 0.78f, st.y - r * 0.92f); cat.lineTo (st.x + r * 0.72f, st.y - r * 0.25f); cat.quadraticTo (st.x + r * 0.85f, st.y + r * 0.55f, st.x, st.y + r * 0.65f); cat.quadraticTo (st.x - r * 0.85f, st.y + r * 0.55f, st.x - r * 0.72f, st.y - r * 0.25f); cat.closeSubPath();
                g.setColour (glow); g.fillPath (cat); g.setColour (col); g.strokePath (cat, juce::PathStrokeType (strokeW));
                g.fillEllipse (st.x - r * 0.34f, st.y - r * 0.14f, r * 0.16f, r * 0.22f); g.fillEllipse (st.x + r * 0.18f, st.y - r * 0.14f, r * 0.16f, r * 0.22f);
                g.drawLine (st.x - r * 0.55f, st.y + r * 0.16f, st.x - r * 0.96f, st.y + r * 0.10f, 1.2f); g.drawLine (st.x + r * 0.55f, st.y + r * 0.16f, st.x + r * 0.96f, st.y + r * 0.10f, 1.2f);
            }
            else if (st.shapeType == 2) { juce::Path star; star.addStar ({ st.x, st.y }, 5, r * 0.38f, r, 0.0f); g.setColour (glow); g.fillPath (star); g.setColour (col); g.strokePath (star, juce::PathStrokeType (strokeW)); }
            else if (st.shapeType == 3)
            {
                juce::Path heart; for (int i = 0; i <= 28; ++i) { float t = ((float) i / 28.0f) * juce::MathConstants<float>::twoPi, px = st.x + (16.0f * std::pow (std::sin (t), 3.0f) / 17.0f) * r, py = st.y - ((13.0f * std::cos (t) - 5.0f * std::cos (2.0f * t) - 2.0f * std::cos (3.0f * t) - std::cos (4.0f * t)) / 17.0f) * r; if (i == 0) heart.startNewSubPath (px, py); else heart.lineTo (px, py); }
                heart.closeSubPath(); g.setColour (glow); g.fillPath (heart); g.setColour (col); g.strokePath (heart, juce::PathStrokeType (strokeW));
            }
            else if (st.shapeType == 4)
            {
                float aw = r * 0.26f; juce::Path cross; cross.startNewSubPath (st.x - aw * 0.5f, st.y - r); cross.lineTo (st.x + aw * 0.5f, st.y - r); cross.lineTo (st.x + aw * 0.5f, st.y - r * 0.32f); cross.lineTo (st.x + r * 0.72f, st.y - r * 0.32f); cross.lineTo (st.x + r * 0.72f, st.y - r * 0.32f + aw); cross.lineTo (st.x + aw * 0.5f, st.y - r * 0.32f + aw); cross.lineTo (st.x + aw * 0.5f, st.y + r); cross.lineTo (st.x - aw * 0.5f, st.y + r); cross.lineTo (st.x - aw * 0.5f, st.y - r * 0.32f + aw); cross.lineTo (st.x - r * 0.72f, st.y - r * 0.32f + aw); cross.lineTo (st.x - r * 0.72f, st.y - r * 0.32f); cross.lineTo (st.x - aw * 0.5f, st.y - r * 0.32f); cross.closeSubPath();
                g.setColour (glow); g.fillPath (cross); g.setColour (col); g.strokePath (cross, juce::PathStrokeType (strokeW));
            }
            else if (st.shapeType == 5) { juce::Path spiral; for (int i = 0; i <= 16; ++i) { float f = (float) i / 16.0f, ang = f * juce::MathConstants<float>::twoPi * 2.4f, px = st.x + std::cos (ang) * r * f, py = st.y + std::sin (ang) * r * f; if (i == 0) spiral.startNewSubPath (px, py); else spiral.lineTo (px, py); } g.setColour (col); g.strokePath (spiral, juce::PathStrokeType (strokeW)); }
            else { juce::Path bolt; bolt.startNewSubPath (st.x + r * 0.15f, st.y - r); bolt.lineTo (st.x - r * 0.45f, st.y + r * 0.05f); bolt.lineTo (st.x + r * 0.05f, st.y + r * 0.05f); bolt.lineTo (st.x - r * 0.20f, st.y + r); bolt.lineTo (st.x + r * 0.45f, st.y - r * 0.08f); bolt.lineTo (st.x - r * 0.05f, st.y - r * 0.08f); bolt.closeSubPath(); g.setColour (glow); g.fillPath (bolt); g.setColour (col); g.strokePath (bolt, juce::PathStrokeType (strokeW)); }
        }
    }
    else if (currentMode == 2)
    {
        juce::Graphics::ScopedSaveState shakeScope (g);
        if (shakeTime > 0.01f)
        {
            float mag = shakeTime * 6.5f * scale;
            g.addTransform (juce::AffineTransform::translation (std::sin (phase * 38.0f) * mag, std::cos (phase * 47.0f) * mag));
        }
        if (collisionPulse > 0.02f) { g.setColour (juce::Colours::white.withAlpha (collisionPulse * modeSpec * 0.18f * ease)); g.fillRect (0.0f, topH, w, visH); }
        for (const auto& sm : smokePuffs) { g.setColour (juce::Colour::fromRGB (170, 170, 180).withAlpha (sm.life * 0.22f * ease)); g.fillEllipse (sm.x - sm.radius, sm.y - sm.radius, sm.radius * 2.0f, sm.radius * 2.0f); }
        for (const auto& sw : shockwaves) { g.setColour (juce::Colours::white.withAlpha (sw.life * (0.45f + modeSpec * 0.45f) * ease)); g.drawEllipse (sw.x - sw.radius, sw.y - sw.radius, sw.radius * 2.0f, sw.radius * 2.0f, 1.5f + modeSpec * 2.0f); }
        for (const auto& sp : sparks) { float a = juce::jlimit (0.0f, 1.0f, sp.life) * ease; g.setColour (sp.colour.withAlpha (a * 0.25f)); g.fillEllipse (sp.x - sp.size * 2.2f, sp.y - sp.size * 2.2f, sp.size * 4.4f, sp.size * 4.4f); g.setColour (sp.colour.withAlpha (a)); g.fillEllipse (sp.x - sp.size * 0.5f, sp.y - sp.size * 0.5f, sp.size, sp.size); }
        for (const auto& r : rockets) { for (size_t t = 1; t < r.trail.size(); ++t) { float f = (float) t / r.trail.size(); g.setColour (juce::Colour::fromHSV (r.hue, 0.7f, 1.0f, f * 0.8f * ease)); g.drawLine (r.trail[t - 1].x, r.trail[t - 1].y, r.trail[t].x, r.trail[t].y, 2.5f * f); } g.setColour (juce::Colours::white.withAlpha (ease)); g.fillEllipse (r.x - 3.5f, r.y - 3.5f, 7.0f, 7.0f); }

        if (isManualTurret && ! isMiniMode)
        {
            float tx = juce::jlimit (10.0f, w - 10.0f, turretAimPos.x), ty = juce::jlimit (topH + 10.0f, topH + visH - 10.0f, turretAimPos.y);
            g.setColour (juce::Colours::white.withAlpha (0.65f));
            g.drawEllipse (tx - 10.0f, ty - 10.0f, 20.0f, 20.0f, 1.2f);
            g.drawLine (tx - 14.0f, ty, tx + 14.0f, ty, 1.0f);
            g.drawLine (tx, ty - 14.0f, tx, ty + 14.0f, 1.0f);
        }

        float pad = isMiniMode ? 18.0f : 34.0f, corners[4][2] = { { pad, topH + pad }, { w - pad, topH + pad }, { pad, topH + visH - pad }, { w - pad, topH + visH - pad } };
        float targetX = (isManualTurret && ! isMiniMode) ? turretAimPos.x : cx;
        float targetY = (isManualTurret && ! isMiniMode) ? turretAimPos.y : cy;

        for (int i = 0; i < 4; ++i)
        {
            float gx = corners[i][0], gy = corners[i][1], aim = std::atan2 (targetY - gy, targetX - gx), rec = batteryRecoil[i] * 8.0f * scale;
            juce::Graphics::ScopedSaveState state (g); g.addTransform (juce::AffineTransform::rotation (aim, gx, gy));
            for (int b = -1; b <= 1; ++b) { float bo = b * 7.5f * scale, bl = (28.0f - std::abs (b) * 3.0f) * scale, bt = 5.2f * scale; juce::ColourGradient bg (juce::Colour::fromRGB (240, 240, 245), gx, gy + bo - bt * 0.5f, juce::Colour::fromRGB (55, 55, 62), gx, gy + bo + bt * 0.5f, false); g.setGradientFill (bg); g.fillRoundedRectangle (gx - rec, gy + bo - bt * 0.5f, bl, bt, 1.5f); }
            float aw = 22.0f * scale, ah = 26.0f * scale; g.setColour (juce::Colour::fromRGB (24, 24, 28)); g.fillRoundedRectangle (gx - aw * 0.5f, gy - ah * 0.5f, aw, ah, 5.0f); g.setColour (juce::Colour::fromRGB (220, 220, 228)); g.drawRoundedRectangle (gx - aw * 0.5f, gy - ah * 0.5f, aw, ah, 5.0f, 1.4f);
        }
    }
    else
    {
        float wallX = w * 0.025f, wallY = topH + visH * 0.03f, wallW = w * 0.95f, wallH = visH * 0.68f;
        juce::ColourGradient wallSlab (juce::Colour::fromRGB (46, 46, 52), wallX, wallY, juce::Colour::fromRGB (20, 20, 24), wallX, wallY + wallH, false);
        g.setGradientFill (wallSlab); g.fillRoundedRectangle (wallX, wallY, wallW, wallH, 6.0f);

        g.setColour (juce::Colours::black.withAlpha (0.28f * ease));
        for (int s = 1; s <= 3; ++s) g.drawVerticalLine ((int) (wallX + wallW * (s * 0.25f)), wallY + 2.0f, wallY + wallH - 2.0f);
        g.drawHorizontalLine ((int) (wallY + wallH * 0.5f), wallX + 2.0f, wallX + wallW - 2.0f);
        g.setColour (juce::Colours::white.withAlpha ((0.35f + modeSpec * 0.55f) * ease));
        g.drawRoundedRectangle (wallX, wallY, wallW, wallH, 6.0f, 1.2f + modeSpec * 1.2f);

        juce::Colour holeCoreCol = (wallColorMode == 1) ? juce::Colour::fromRGB (245, 36, 46) : juce::Colours::white;
        juce::Colour holeGlowCol = (wallColorMode == 1) ? juce::Colour::fromRGB (255, 25, 35) : juce::Colours::white;

        for (const auto& bh : bulletTargets)
        {
            if (! bh.shot) continue;
            float hx = wallX + bh.normX * wallW, hy = wallY + bh.normY * wallH, hr = bh.radius * scale;
            float glowRad = hr * (2.2f + bh.flash * 1.6f + high * 0.6f);
            juce::ColourGradient hg (holeGlowCol.withAlpha ((0.36f + bh.flash * 0.45f) * ease), hx, hy, juce::Colours::transparentBlack, hx + glowRad, hy + glowRad, true);
            g.setGradientFill (hg); g.fillEllipse (hx - glowRad, hy - glowRad, glowRad * 2.0f, glowRad * 2.0f);

            g.setColour (juce::Colours::black.withAlpha (0.72f * ease));
            for (int k = 0; k < 5; ++k)
            {
                float ca = bh.crackAngles[k], cl = hr * bh.crackLengths[k];
                g.drawLine (hx + std::cos (ca) * hr * 0.7f, hy + std::sin (ca) * hr * 0.7f, hx + std::cos (ca) * cl, hy + std::sin (ca) * cl, 1.1f);
            }
            g.setColour (juce::Colour::fromRGB (10, 10, 12).withAlpha (0.88f * ease));
            g.fillEllipse (hx - hr * 1.18f, hy - hr * 1.18f, hr * 2.36f, hr * 2.36f);
            g.setColour (holeCoreCol.withAlpha (ease));
            g.fillEllipse (hx - hr * 0.82f, hy - hr * 0.82f, hr * 1.64f, hr * 1.64f);
        }

        juce::Colour tracerCol = (wallColorMode == 1) ? juce::Colour::fromRGB (255, 90, 95) : juce::Colours::white;
        for (const auto& tr : tracers) { g.setColour (tracerCol.withAlpha (tr.life * ease)); g.drawLine (tr.x1, tr.y1, tr.x2, tr.y2, 2.0f + modeSpec * 1.5f); }
        for (const auto& d : debris) { juce::Graphics::ScopedSaveState state (g); g.addTransform (juce::AffineTransform::rotation (d.rot, d.x, d.y)); g.setColour (d.col.withAlpha (juce::jlimit (0.0f, 1.0f, d.life) * ease)); g.fillRect (d.x - d.size * 0.5f, d.y - d.size * 0.5f, d.size, d.size); }

        float gx = cx + (uziAimX - 0.5f) * (w * 0.44f), gy = topH + visH * 0.86f + uziRecoil * 8.0f * scale, aim = (uziAimX - 0.5f) * 0.42f;
        juce::Graphics::ScopedSaveState gun (g); g.addTransform (juce::AffineTransform::rotation (aim, gx, gy));
        if (modeSpec > 0.35f) { g.setColour (tracerCol.withAlpha ((modeSpec - 0.35f) * 0.65f * ease)); g.drawLine (gx + 6.0f * scale, gy - 20.0f * scale, gx + 6.0f * scale, gy - 220.0f * scale, 1.2f); }
        if (muzzleFlash > 0.08f) { float mfR = (18.0f + muzzleFlash * 22.0f + modeSpec * 12.0f) * scale; juce::Path star; star.addStar ({ gx, gy - 42.0f * scale }, 6, mfR * 0.3f, mfR, muzzleFlash * 0.5f); g.setColour (tracerCol.withAlpha (muzzleFlash * 0.85f)); g.fillPath (star); }
        g.setColour (juce::Colour::fromRGB (75, 75, 82)); g.fillRect (gx - 4.5f * scale, gy - 40.0f * scale, 9.0f * scale, 18.0f * scale);
        juce::ColourGradient body (juce::Colour::fromRGB (195, 195, 205), gx - 15.0f * scale, gy, juce::Colour::fromRGB (36, 36, 42), gx + 15.0f * scale, gy, false);
        g.setGradientFill (body); g.fillRoundedRectangle (gx - 15.0f * scale, gy - 22.0f * scale, 30.0f * scale, 42.0f * scale, 3.5f);
        g.setColour (juce::Colours::white); g.fillRoundedRectangle (gx - 5.5f * scale, gy + (-2.0f + uziRecoil * 10.0f) * scale, 11.0f * scale, 6.5f * scale, 2.0f);
        g.setColour (juce::Colour::fromRGB (28, 28, 32)); g.fillRect (gx - 7.5f * scale, gy + 20.0f * scale, 15.0f * scale, 26.0f * scale);
    }

    if (! isMiniMode)
    {
        float headerH = 84.0f;
        juce::ColourGradient topGlass (juce::Colours::white.withAlpha (0.16f), 0.0f, 0.0f, juce::Colour::fromRGB (16, 16, 20).withAlpha (0.88f), 0.0f, headerH, false);
        g.setGradientFill (topGlass); g.fillRect (0.0f, 0.0f, w, headerH);
        juce::ColourGradient botGlass (juce::Colour::fromRGB (16, 16, 20).withAlpha (0.92f), 0.0f, h - botH, juce::Colours::white.withAlpha (0.14f), 0.0f, h, false);
        g.setGradientFill (botGlass); g.fillRect (0.0f, h - botH, w, botH);
        g.setColour (juce::Colours::white.withAlpha (0.55f)); g.drawHorizontalLine ((int) headerH, 0.0f, w); g.drawHorizontalLine ((int) (h - botH), 0.0f, w);

        float deckX = 16.0f, colW = (w - 32.0f) / 4.0f;
        for (int i = 0; i < 4; ++i) { float bx = deckX + i * colW + 14.0f, bw = colW - 28.0f, by = h - botH + 4.0f; g.setColour (juce::Colours::white.withAlpha (0.15f)); g.fillRoundedRectangle (bx, by, bw, 2.0f, 1.0f); g.setColour (juce::Colours::white.withAlpha (0.85f)); g.fillRoundedRectangle (bx, by, juce::jlimit (0.0f, 1.0f, smoothKnobPos[i]) * bw, 2.0f, 1.0f); }

        juce::Path scope;
        for (int i = 0; i < 32; ++i) { float s = audioProcessor.waveform[(i * 8) % BlessMiniAudioProcessor::scopeSize].load (std::memory_order_relaxed), px = 212.0f + ((float) i / 31.0f) * 98.0f, py = 26.0f + juce::jlimit (-12.0f, 12.0f, s * 22.0f); if (i == 0) scope.startNewSubPath (px, py); else scope.lineTo (px, py); }
        g.setColour (juce::Colours::white.withAlpha (0.82f)); g.strokePath (scope, juce::PathStrokeType (1.3f));
        g.setFont (makeCalligraphy (19.0f, true)); g.setColour (juce::Colours::white); g.drawText ("blessmini", 322, 12, 105, 26, juce::Justification::centred);
    }

    if (modeTransitionAnim < 1.0f) { g.setColour (juce::Colours::white.withAlpha ((1.0f - modeTransitionAnim) * 0.22f)); g.fillRect (0.0f, topH, w, visH); }
    g.setColour (juce::Colours::white.withAlpha (0.78f)); g.drawRect (bounds.reduced (0.5f), 1.8f);
    float ro = 6.5f, rv[4][2] = { { ro, ro }, { w - ro, ro }, { ro, h - ro }, { w - ro, h - ro } };
    g.setColour (juce::Colours::white); for (auto& pt : rv) g.fillEllipse (pt[0] - 2.0f, pt[1] - 2.0f, 4.0f, 4.0f);
}

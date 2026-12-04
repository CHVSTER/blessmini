#include "PluginEditor.h"
#include <cmath>
#include <algorithm>
#include <string>

static juce::Font makeCalligraphy (float size, bool bold)
{
    juce::FontOptions opts ("Georgia", size, bold ? (juce::Font::bold | juce::Font::italic) : juce::Font::italic);
    return juce::Font (opts);
}

void MonochromeCalligraphyLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                                         juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (centre.x - radius + 1.5f, centre.y - radius + 2.5f, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient outerBezel (juce::Colour::fromRGB (245, 245, 248), centre.x - radius, centre.y - radius,
                                     juce::Colour::fromRGB (45, 45, 50), centre.x + radius, centre.y + radius, false);
    outerBezel.addColour (0.4, juce::Colour::fromRGB (175, 175, 182));
    outerBezel.addColour (0.7, juce::Colour::fromRGB (85, 85, 92));
    g.setGradientFill (outerBezel);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    for (int i = 0; i <= 10; ++i)
    {
        float frac = static_cast<float> (i) / 10.0f;
        float tickA = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle);
        bool lit = frac <= sliderPos + 0.01f;
        float rIn = radius * 0.80f;
        float rOut = radius * 0.94f;
        g.setColour (lit ? juce::Colours::white : juce::Colour::fromRGB (90, 90, 95));
        g.drawLine (centre.x + std::sin (tickA) * rIn, centre.y - std::cos (tickA) * rIn,
                    centre.x + std::sin (tickA) * rOut, centre.y - std::cos (tickA) * rOut, lit ? 1.6f : 1.0f);
    }

    float innerR = radius * 0.72f;
    juce::ColourGradient obsidianKnob (juce::Colour::fromRGB (58, 58, 64), centre.x - innerR * 0.5f, centre.y - innerR,
                                       juce::Colour::fromRGB (12, 12, 15), centre.x + innerR * 0.5f, centre.y + innerR, false);
    g.setGradientFill (obsidianKnob);
    g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);

    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.fillEllipse (centre.x - innerR * 0.62f, centre.y - innerR * 0.80f, innerR * 1.24f, innerR * 0.58f);

    juce::Path valueArc;
    valueArc.addCentredArc (centre.x, centre.y, radius * 0.87f, radius * 0.87f,
                            0.0f, rotaryStartAngle, angle, true);
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.strokePath (valueArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -innerR + 2.0f, 3.0f, innerR * 0.56f, 1.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (juce::Colours::white);
    g.fillPath (pointer);
}

void MonochromeCalligraphyLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                             const juce::Colour&,
                                                             bool isHighlighted, bool isDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    float corner = bounds.getHeight() * 0.48f;

    juce::ColourGradient pillGrad (juce::Colour::fromRGB (240, 240, 245).withAlpha (isHighlighted ? 0.34f : 0.20f),
                                   0.0f, bounds.getY(),
                                   juce::Colour::fromRGB (35, 35, 40).withAlpha (isDown ? 0.75f : 0.55f),
                                   0.0f, bounds.getBottom(), false);
    g.setGradientFill (pillGrad);
    g.fillRoundedRectangle (bounds, corner);

    auto gloss = bounds.reduced (3.0f, 1.5f);
    gloss.setHeight (gloss.getHeight() * 0.42f);
    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.fillRoundedRectangle (gloss, corner * 0.7f);

    g.setColour (juce::Colours::white.withAlpha (isHighlighted ? 0.90f : 0.60f));
    g.drawRoundedRectangle (bounds, corner, 1.1f);
}

BlessMiniAudioProcessorEditor::BlessMiniAudioProcessorEditor (BlessMiniAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&monoLnf);

    auto initKnob = [this] (juce::Slider& s, juce::Label& l, juce::Label& vl, int index)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.onValueChange = [this, &s, &vl, index]
        {
            double v = s.getValue();
            modeKnobValues[currentMode][index] = v;

            if (index == 0)      audioProcessor.paramVolume.store (static_cast<float> (v));
            else if (index == 1) audioProcessor.paramReverb.store (static_cast<float> (v));
            else if (index == 2) audioProcessor.paramPitch.store  (static_cast<float> (v));
            else if (index == 3) audioProcessor.paramModeSpec.store (static_cast<float> (v));

            if (index == 2)
                vl.setText ((v >= 0 ? "+" : "") + juce::String (v, 1) + " st", juce::dontSendNotification);
            else if (index == 1)
                vl.setText (juce::String (static_cast<int> (v * 100)) + "%", juce::dontSendNotification);
            else if (index == 3 && currentMode == 0)
                vl.setText ((v >= 0 ? "+" : "") + juce::String (static_cast<int> (v * 100)) + "%", juce::dontSendNotification);
            else if (index == 3)
                vl.setText (juce::String (static_cast<int> (v * 100)) + "%", juce::dontSendNotification);
            else
                vl.setText (juce::String (v, 2), juce::dontSendNotification);
        };
        addAndMakeVisible (s);

        l.setJustificationType (juce::Justification::centred);
        l.setFont (makeCalligraphy (13.0f, true));
        l.setColour (juce::Label::textColourId, juce::Colour::fromRGB (240, 240, 245));
        addAndMakeVisible (l);

        vl.setJustificationType (juce::Justification::centred);
        vl.setFont (makeCalligraphy (11.0f, false));
        vl.setColour (juce::Label::textColourId, juce::Colour::fromRGB (185, 185, 195));
        addAndMakeVisible (vl);
    };

    initKnob (knob1, label1, valLabel1, 0);
    initKnob (knob2, label2, valLabel2, 1);
    initKnob (knob3, label3, valLabel3, 2);
    initKnob (knob4, label4, valLabel4, 3);

    modeButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    modeButton.onClick = [this]
    {
        switchMode ((currentMode + 1) % 4);
    };
    addAndMakeVisible (modeButton);

    miniButton.setButtonText ("Mini");
    miniButton.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (230, 230, 235));
    miniButton.onClick = [this]
    {
        isMiniMode = ! isMiniMode;
        miniButton.setButtonText (isMiniMode ? "Full" : "Mini");
        modeTransitionAnim = 0.0f;
        setSize (isMiniMode ? 225 : 510, isMiniMode ? 225 : 565);
    };
    addAndMakeVisible (miniButton);

    initGlassPrism();
    initBrickWall (0);
    switchMode (0);

    setSize (510, 565);
    startTimerHz (60);
}

BlessMiniAudioProcessorEditor::~BlessMiniAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void BlessMiniAudioProcessorEditor::initGlassPrism()
{
    shards.clear();
    const int rings = 4;
    const int sectors = 8;
    const float maxR = 68.0f;
    const float maxH = 92.0f;

    auto getSurfacePoint = [&] (int ringIdx, int secIdx) -> Vec3
    {
        float t = static_cast<float> (ringIdx) / rings;
        float r = maxR * t;
        float y = maxH * (1.0f - t);
        float a = (static_cast<float> (secIdx) / sectors) * juce::MathConstants<float>::twoPi;
        return { std::cos (a) * r, y, std::sin (a) * r };
    };

    for (int hemi = 0; hemi < 2; ++hemi)
    {
        float ySign = (hemi == 0) ? -1.0f : 1.0f;
        for (int r = 0; r < rings; ++r)
        {
            for (int s = 0; s < sectors; ++s)
            {
                auto p00 = getSurfacePoint (r, s);
                auto p01 = getSurfacePoint (r, s + 1);
                auto p10 = getSurfacePoint (r + 1, s);
                auto p11 = getSurfacePoint (r + 1, s + 1);

                p00.y *= ySign; p01.y *= ySign;
                p10.y *= ySign; p11.y *= ySign;

                auto addTri = [&] (Vec3 a, Vec3 b, Vec3 c)
                {
                    PrismShard sh;
                    sh.homeVerts = { a, b, c };
                    sh.centerHome = (a + b + c) / 3.0f;
                    sh.offset = { 0.0f, 0.0f, 0.0f };
                    sh.vel = { 0.0f, 0.0f, 0.0f };
                    sh.rot = { 0.0f, 0.0f, 0.0f };
                    sh.vrot = { 0.0f, 0.0f, 0.0f };
                    sh.reflectivity = 0.45f + rng.nextFloat() * 0.55f;
                    shards.push_back (sh);
                };

                if (r == 0)
                {
                    addTri (p00, p10, p11);
                }
                else
                {
                    addTri (p00, p10, p11);
                    addTri (p00, p11, p01);
                }
            }
        }
    }
}

static bool getGlyphPixel (char ch, int gx, int gy)
{
    // 4x5 пиксельный шрифт (gx: 0..3, gy: 0..4)
    static const char* glyphs[26][5] = {
        { "0110", "1001", "1111", "1001", "1001" }, // A
        { "1110", "1001", "1110", "1001", "1110" }, // B
        { "0111", "1000", "1000", "1000", "0111" }, // C
        { "1110", "1001", "1001", "1001", "1110" }, // D
        { "1111", "1000", "1110", "1000", "1111" }, // E
        { "1111", "1000", "1110", "1000", "1000" }, // F
        { "0111", "1000", "1011", "1001", "0111" }, // G
        { "1001", "1001", "1111", "1001", "1001" }, // H
        { "1110", "0100", "0100", "0100", "1110" }, // I
        { "0011", "0001", "0001", "1001", "0110" }, // J
        { "1001", "1010", "1100", "1010", "1001" }, // K
        { "1000", "1000", "1000", "1000", "1111" }, // L
        { "1001", "1111", "1111", "1001", "1001" }, // M
        { "1001", "1101", "1011", "1001", "1001" }, // N
        { "0110", "1001", "1001", "1001", "0110" }, // O
        { "1110", "1001", "1110", "1000", "1000" }, // P
        { "0110", "1001", "1001", "1010", "0101" }, // Q
        { "1110", "1001", "1110", "1010", "1001" }, // R
        { "0111", "1000", "0110", "0001", "1110" }, // S
        { "1110", "0100", "0100", "0100", "0100" }, // T
        { "1001", "1001", "1001", "1001", "0110" }, // U
        { "1001", "1001", "1001", "0110", "0110" }, // V
        { "1001", "1001", "1111", "1111", "1001" }, // W
        { "1001", "0110", "0110", "0110", "1001" }, // X
        { "1001", "1001", "0110", "0100", "0100" }, // Y
        { "1111", "0010", "0100", "1000", "1111" }  // Z
    };

    if (ch < 'A' || ch > 'Z' || gx < 0 || gx >= 4 || gy < 0 || gy >= 5)
        return false;
    return glyphs[ch - 'A'][gy][gx] == '1';
}

void BlessMiniAudioProcessorEditor::initBrickWall (int phraseIndex)
{
    currentPhraseIndex = phraseIndex % 3;
    bricks.clear();

    // Большая стена: 34 столбца x 14 рядов кирпичей
    const int cols = 34;
    const int rows = 14;
    float bw = 1.0f / cols;
    float bh = 1.0f / rows;

    // 3 случайные надписи:
    // 0: "BLESS"
    // 1: "MAYDIE"
    // 2: "DM ME" (верхняя строка) + "FOR BEATS" (нижняя строка)
    auto checkPhraseBit = [&] (int c, int r) -> bool
    {
        if (currentPhraseIndex == 0)
        {
            // "BLESS" по центру (5 букв * 5 шагов = 25 колонок, старт с c=4, r=4..8)
            const std::string word = "BLESS";
            int relC = c - 4;
            int relR = r - 4;
            if (relC >= 0 && relC < 25 && relR >= 0 && relR < 5)
            {
                int charIdx = relC / 5;
                int gx = relC % 5;
                if (gx < 4)
                    return getGlyphPixel (word[charIdx], gx, relR);
            }
        }
        else if (currentPhraseIndex == 1)
        {
            // "MAYDIE" по центру (6 букв * 5 шагов = 30 колонок, старт с c=2, r=4..8)
            const std::string word = "MAYDIE";
            int relC = c - 2;
            int relR = r - 4;
            if (relC >= 0 && relC < 30 && relR >= 0 && relR < 5)
            {
                int charIdx = relC / 5;
                int gx = relC % 5;
                if (gx < 4)
                    return getGlyphPixel (word[charIdx], gx, relR);
            }
        }
        else
        {
            // "DM ME" сверху (r=1..5, c=6..27) и "FOR BEATS" снизу (r=8..12, c=1..33)
            const std::string topWord = "DM ME";
            int relC1 = c - 6;
            int relR1 = r - 1;
            if (relC1 >= 0 && relC1 < 24 && relR1 >= 0 && relR1 < 5)
            {
                int charIdx = relC1 / 5;
                int gx = relC1 % 5;
                if (charIdx < (int) topWord.size() && gx < 4)
                    return getGlyphPixel (topWord[charIdx], gx, relR1);
            }

            const std::string botWord = "FOR BEATS";
            // Используем 3-пиксельный шаг + 1 пробел (4 колонки на символ: 9 * 4 - 1 = 35 -> сдвинем)
            // Или 4-пиксельный глиф с шагом 4 (9 * 4 = 36, с c=0 уместим без последнего пробела)
            int relC2 = c;
            int relR2 = r - 8;
            if (relC2 >= 0 && relC2 < 34 && relR2 >= 0 && relR2 < 5)
            {
                // Для 9 символов в 34 колонках:
                // "FOR" (c=2..12), "BEATS" (c=15..33)
                if (c >= 2 && c <= 12)
                {
                    const std::string w1 = "FOR";
                    int idx = (c - 2) / 4;
                    int gx  = (c - 2) % 4;
                    if (idx < 3 && gx < 3)
                        return getGlyphPixel (w1[idx], gx == 2 ? 3 : gx, relR2);
                }
                if (c >= 15 && c <= 33)
                {
                    const std::string w2 = "BEATS";
                    int idx = (c - 15) / 4;
                    int gx  = (c - 15) % 4;
                    if (idx < 5 && gx < 3)
                        return getGlyphPixel (w2[idx], gx == 2 ? 3 : gx, relR2);
                }
            }
        }
        return false;
    };

    for (int r = 0; r < rows; ++r)
    {
        float rowOffset = (r % 2 == 1) ? (bw * 0.42f) : 0.0f;
        for (int c = 0; c < cols; ++c)
        {
            Brick b;
            b.normX = c * bw + rowOffset;
            b.normY = r * bh;
            b.normW = bw * 0.93f;
            b.normH = bh * 0.86f;
            b.damage = 0.0f;
            b.hitFlash = 0.0f;
            b.shadeVar = rng.nextFloat();
            b.isLetter = checkPhraseBit (c, r);
            bricks.push_back (b);
        }
    }
}

void BlessMiniAudioProcessorEditor::switchMode (int newMode)
{
    currentMode = newMode;
    audioProcessor.activeMode.store (currentMode);
    modeTransitionAnim = 0.0f;

    const char* modeTitles[4] = {
        "I. Glass Prism",
        "II. Chibi Stickers",
        "III. Sky Clash",
        "IV. Uzi Wall"
    };
    modeButton.setButtonText (modeTitles[currentMode]);

    label1.setText ("Volume", juce::dontSendNotification);
    label2.setText ("Reverb", juce::dontSendNotification);
    label3.setText ("Pitch",  juce::dontSendNotification);

    knob1.setRange (0.0, 2.0, 0.01);
    knob2.setRange (0.0, 1.0, 0.01);
    knob3.setRange (-12.0, 12.0, 0.5);

    if (currentMode == 0)
    {
        label4.setText ("EQ Tilt", juce::dontSendNotification);
        knob4.setRange (-1.0, 1.0, 0.01);
    }
    else if (currentMode == 1)
    {
        label4.setText ("Bitcrush", juce::dontSendNotification);
        knob4.setRange (0.0, 1.0, 0.01);
        stickers.clear();
    }
    else if (currentMode == 2)
    {
        label4.setText ("Hit Verb", juce::dontSendNotification);
        knob4.setRange (0.0, 1.0, 0.01);
        rockets.clear();
        sparks.clear();
        shockwaves.clear();
    }
    else
    {
        label4.setText ("Distort", juce::dontSendNotification);
        knob4.setRange (0.0, 1.0, 0.01);
        initBrickWall (rng.nextInt (3));
        debris.clear();
        tracers.clear();
    }

    knob1.setValue (modeKnobValues[currentMode][0], juce::sendNotification);
    knob2.setValue (modeKnobValues[currentMode][1], juce::sendNotification);
    knob3.setValue (modeKnobValues[currentMode][2], juce::sendNotification);
    knob4.setValue (modeKnobValues[currentMode][3], juce::sendNotification);
}

void BlessMiniAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    if (isMiniMode)
    {
        knob1.setVisible (false); knob2.setVisible (false);
        knob3.setVisible (false); knob4.setVisible (false);
        label1.setVisible (false); label2.setVisible (false);
        label3.setVisible (false); label4.setVisible (false);
        valLabel1.setVisible (false); valLabel2.setVisible (false);
        valLabel3.setVisible (false); valLabel4.setVisible (false);
        modeButton.setVisible (false);

        miniButton.setBounds (area.getWidth() - 52, 10, 42, 22);
        return;
    }

    knob1.setVisible (true); knob2.setVisible (true);
    knob3.setVisible (true); knob4.setVisible (true);
    label1.setVisible (true); label2.setVisible (true);
    label3.setVisible (true); label4.setVisible (true);
    valLabel1.setVisible (true); valLabel2.setVisible (true);
    valLabel3.setVisible (true); valLabel4.setVisible (true);
    modeButton.setVisible (true);

    auto topBar = area.removeFromTop (52).reduced (16, 11);
    modeButton.setBounds (topBar.removeFromLeft (185));
    miniButton.setBounds (topBar.removeFromRight (64));

    auto bottomDeck = area.removeFromBottom (114).reduced (16, 8);
    int colW = bottomDeck.getWidth() / 4;

    auto layoutCol = [&] (juce::Slider& s, juce::Label& l, juce::Label& vl)
    {
        auto col = bottomDeck.removeFromLeft (colW).reduced (4, 0);
        l.setBounds (col.removeFromBottom (16));
        vl.setBounds (col.removeFromBottom (14));
        s.setBounds (col);
    };

    layoutCol (knob1, label1, valLabel1);
    layoutCol (knob2, label2, valLabel2);
    layoutCol (knob3, label3, valLabel3);
    layoutCol (knob4, label4, valLabel4);
}

void BlessMiniAudioProcessorEditor::timerCallback()
{
    if (modeTransitionAnim < 1.0f)
        modeTransitionAnim = juce::jmin (1.0f, modeTransitionAnim + 0.065f);

    float vol      = static_cast<float> (knob1.getValue());
    float rev      = static_cast<float> (knob2.getValue());
    float pitch    = static_cast<float> (knob3.getValue());
    float modeSpec = static_cast<float> (knob4.getValue());

    float targetPos[4] = {
        vol / 2.0f,
        rev,
        (pitch + 12.0f) / 24.0f,
        static_cast<float> ((knob4.getValue() - knob4.getMinimum()) / (knob4.getMaximum() - knob4.getMinimum()))
    };
    for (int i = 0; i < 4; ++i)
        smoothKnobPos[i] += (targetPos[i] - smoothKnobPos[i]) * 0.25f;

    float sensMult = 0.85f + vol * 0.55f;
    float low  = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.8f * sensMult);
    float high = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.4f * sensMult);
    float lowDelta  = low - prevLow;
    float highDelta = high - prevHigh;

    float pitchSpeed = std::pow (2.0f, pitch / 24.0f);
    phase += (0.032f + high * 0.16f) * pitchSpeed;

    auto bounds = getLocalBounds().toFloat();
    float topH = isMiniMode ? 0.0f : 52.0f;
    float botH = isMiniMode ? 0.0f : 114.0f;
    float visW = bounds.getWidth();
    float visH = bounds.getHeight() - topH - botH;
    float cx = visW * 0.5f;
    float cy = topH + visH * 0.5f;

    // =========================================================================
    // РЕЖИМ 1: СТЕКЛЯННАЯ 3D-ПРИЗМА (EQ TILT МЕНЯЕТ СТИЛЬ: OBSIDIAN <-> DIAMOND)
    // =========================================================================
    if (currentMode == 0)
    {
        prismRotY += (0.016f + high * 0.055f) * pitchSpeed;
        prismRotX = 0.24f + std::sin (phase * 0.4f) * 0.18f;

        bool shatter = (lowDelta > 0.11f && low > 0.22f) || (highDelta > 0.13f && high > 0.28f);
        float springK = 0.045f * (1.15f - rev * 0.45f);
        float shatterForce = 1.25f + std::abs (modeSpec) * 0.65f;

        for (auto& sh : shards)
        {
            if (shatter && rng.nextFloat() < 0.82f)
            {
                float len = sh.centerHome.length() + 0.001f;
                Vec3 dir = sh.centerHome / len;
                float impulse = (3.5f + (low + high) * 6.5f) * shatterForce * (0.6f + rng.nextFloat() * 0.8f);

                sh.vel += dir * impulse + Vec3 { (rng.nextFloat() - 0.5f) * 2.2f,
                                                 (rng.nextFloat() - 0.5f) * 2.2f,
                                                 (rng.nextFloat() - 0.5f) * 2.2f };
                sh.vrot += Vec3 { (rng.nextFloat() - 0.5f) * 0.22f,
                                  (rng.nextFloat() - 0.5f) * 0.22f,
                                  (rng.nextFloat() - 0.5f) * 0.22f };
            }

            sh.vel = (sh.vel - sh.offset * springK) * 0.87f;
            sh.offset += sh.vel;

            sh.vrot = (sh.vrot - sh.rot * (springK * 1.3f)) * 0.85f;
            sh.rot += sh.vrot;
        }
    }
    // =========================================================================
    // РЕЖИМ 2: АНИМЕ ЧИБИ-ДЕВОЧКИ КИДАЮТ СТИКЕРЫ (BITCRUSHER -> 8-BIT СТИЛЬ)
    // =========================================================================
    else if (currentMode == 1)
    {
        chibiThrowLeft  *= 0.82f;
        chibiThrowRight *= 0.82f;

        bool spawn = (lowDelta > 0.09f || highDelta > 0.09f || rng.nextFloat() < (0.14f + (low + high) * 0.28f));
        if (spawn && stickers.size() < 28)
        {
            ChibiSticker st;
            bool fromLeft = nextThrowLeft;
            nextThrowLeft = ! nextThrowLeft;

            if (fromLeft) chibiThrowLeft = 1.0f;
            else          chibiThrowRight = 1.0f;

            float girlX = fromLeft ? (visW * 0.14f) : (visW * 0.86f);
            float girlY = topH + visH * 0.72f;

            st.x = girlX + (fromLeft ? 16.0f : -16.0f);
            st.y = girlY - 12.0f;

            float targetX = cx + (rng.nextFloat() - 0.5f) * (visW * 0.45f);
            float targetY = topH + visH * (0.22f + rng.nextFloat() * 0.45f);
            st.vx = (targetX - st.x) * 0.032f;
            st.vy = (targetY - st.y) * 0.032f - 1.2f;

            st.size = 6.0f;
            st.targetSize = (28.0f + low * 34.0f + rng.nextFloat() * 18.0f) * (isMiniMode ? 0.52f : 1.0f);
            st.rotation = (rng.nextFloat() - 0.5f) * 0.7f;
            st.rotSpeed = (rng.nextBool() ? 1.0f : -1.0f) * (0.015f + high * 0.045f) * pitchSpeed;
            st.life = 0.0f;
            st.shapeType = rng.nextInt (8); // 0..7: спираль, кривая, звезда, сердце, котик, крест, молния, вишенки
            st.seed = rng.nextFloat() * 10.0f;

            float spectralBalance = juce::jlimit (0.0f, 1.0f, high / (low + high + 0.001f));
            float hue = std::fmod (spectralBalance * 0.75f + phase * 0.15f + rng.nextFloat() * 0.14f, 1.0f);
            // При высоком Bitcrush цвета становятся неоново-кислотными 8-битными
            float sat = 0.78f + modeSpec * 0.22f;
            st.colour = juce::Colour::fromHSV (hue, sat, 1.0f, 1.0f);

            stickers.push_back (st);
        }

        float decay = 0.015f * (1.25f - rev * 0.6f);
        for (auto it = stickers.begin(); it != stickers.end();)
        {
            it->life += decay;
            it->x += it->vx;
            it->y += it->vy;
            it->vx *= 0.97f;
            it->vy = it->vy * 0.97f + 0.02f;
            it->rotation += it->rotSpeed;
            it->size += (it->targetSize - it->size) * 0.15f;

            if (it->life >= 1.0f)
                it = stickers.erase (it);
            else
                ++it;
        }
    }
    // =========================================================================
    // РЕЖИМ 3: ПУШКИ СТРЕЛЯЮТ ДРУГ В ДРУГА -> СТОЛКНОВЕНИЕ ПУЛЬ ВКЛЮЧАЕТ REVERB
    // =========================================================================
    else if (currentMode == 2)
    {
        for (auto& rec : batteryRecoil)
            rec *= 0.80f;

        // Затухание импульса реверберации от столкновения
        collisionPulse = juce::jmax (0.0f, collisionPulse - 0.018f * (1.2f - modeSpec * 0.6f));
        audioProcessor.collisionReverbPulse.store (collisionPulse, std::memory_order_relaxed);

        bool fire = (lowDelta > 0.10f && low > 0.20f) || (highDelta > 0.11f && high > 0.22f)
                    || (rng.nextFloat() < (low + high) * 0.14f);

        if (fire && rockets.size() < 24)
        {
            // Запускаем парный залп из противоположных углов навстречу друг другу
            int pair = batteryTurn % 2;
            batteryTurn++;

            int leftCorner  = (pair == 0) ? 0 : 2; // Верх-лево или Низ-лево
            int rightCorner = (pair == 0) ? 3 : 1; // Низ-право или Верх-право

            batteryRecoil[leftCorner]  = 1.0f;
            batteryRecoil[rightCorner] = 1.0f;

            float pad = isMiniMode ? 18.0f : 34.0f;
            float meetX = cx + (rng.nextFloat() - 0.5f) * 36.0f;
            float meetY = cy + (rng.nextFloat() - 0.5f) * 36.0f;

            auto spawnCannonShot = [&] (int cornerIdx, int teamId)
            {
                float sx = (cornerIdx == 0 || cornerIdx == 2) ? pad : (visW - pad);
                float sy = (cornerIdx == 0 || cornerIdx == 1) ? (topH + pad) : (topH + visH - pad);

                Rocket r;
                r.x = sx;
                r.y = sy;
                r.team = teamId;
                float dx = meetX - sx;
                float dy = meetY - sy;
                float dist = std::sqrt (dx * dx + dy * dy) + 0.001f;
                float spd = 9.5f + high * 6.5f;
                r.vx = (dx / dist) * spd;
                r.vy = (dy / dist) * spd;
                r.hue = std::fmod (phase * 0.2f + teamId * 0.45f, 1.0f);
                rockets.push_back (r);
            };

            spawnCannonShot (leftCorner, 0);
            spawnCannonShot (rightCorner, 1);
        }

        // Движение ракет и проверка столкновения пуль друг с другом
        for (size_t i = 0; i < rockets.size(); ++i)
        {
            rockets[i].trail.push_back ({ rockets[i].x, rockets[i].y });
            if (rockets[i].trail.size() > 10)
                rockets[i].trail.erase (rockets[i].trail.begin());

            rockets[i].x += rockets[i].vx;
            rockets[i].y += rockets[i].vy;
        }

        std::vector<bool> exploded (rockets.size(), false);
        for (size_t i = 0; i < rockets.size(); ++i)
        {
            if (exploded[i]) continue;
            for (size_t j = i + 1; j < rockets.size(); ++j)
            {
                if (exploded[j] || rockets[i].team == rockets[j].team) continue;

                float d = std::hypot (rockets[i].x - rockets[j].x, rockets[i].y - rockets[j].y);
                if (d < 22.0f)
                {
                    exploded[i] = exploded[j] = true;

                    float hitX = 0.5f * (rockets[i].x + rockets[j].x);
                    float hitY = 0.5f * (rockets[i].y + rockets[j].y);

                    // ВСПЛЕСК РЕВЕРБЕРАЦИИ ПРИ СТОЛКНОВЕНИИ ПУЛЬ!
                    collisionPulse = 1.0f;
                    audioProcessor.collisionReverbPulse.store (1.0f, std::memory_order_relaxed);

                    Shockwave sw;
                    sw.x = hitX;
                    sw.y = hitY;
                    sw.radius = 6.0f;
                    sw.maxRadius = (55.0f + modeSpec * 95.0f) * (isMiniMode ? 0.55f : 1.0f);
                    sw.life = 1.0f;
                    shockwaves.push_back (sw);

                    int sparkCount = static_cast<int> (30 + modeSpec * 36);
                    for (int s = 0; s < sparkCount; ++s)
                    {
                        if (sparks.size() >= 480)
                            sparks.erase (sparks.begin());

                        Spark sp;
                        sp.x = hitX;
                        sp.y = hitY;
                        float a = rng.nextFloat() * juce::MathConstants<float>::twoPi;
                        float spd = (1.8f + rng.nextFloat() * 6.0f) * (0.75f + modeSpec * 0.55f);
                        sp.vx = std::cos (a) * spd;
                        sp.vy = std::sin (a) * spd;
                        sp.life = 1.0f;
                        sp.size = (2.4f + rng.nextFloat() * 2.8f) * (isMiniMode ? 0.65f : 1.0f);
                        sp.colour = (modeSpec > 0.55f && rng.nextBool())
                                        ? juce::Colours::white
                                        : juce::Colour::fromHSV (std::fmod (rockets[i].hue + rng.nextFloat() * 0.25f, 1.0f),
                                                                 0.85f, 1.0f, 1.0f);
                        sparks.push_back (sp);
                    }
                    break;
                }
            }
        }

        std::vector<Rocket> remainingRockets;
        for (size_t i = 0; i < rockets.size(); ++i)
        {
            if (! exploded[i]
                && rockets[i].x > -20.0f && rockets[i].x < visW + 20.0f
                && rockets[i].y > topH - 20.0f && rockets[i].y < topH + visH + 20.0f)
            {
                remainingRockets.push_back (std::move (rockets[i]));
            }
        }
        rockets = std::move (remainingRockets);

        for (auto it = shockwaves.begin(); it != shockwaves.end();)
        {
            it->radius += (it->maxRadius - it->radius) * 0.14f;
            it->life -= 0.032f;
            if (it->life <= 0.0f) it = shockwaves.erase (it);
            else ++it;
        }

        float sparkDecay = 0.025f * (1.25f - modeSpec * 0.65f);
        for (auto it = sparks.begin(); it != sparks.end();)
        {
            it->x += it->vx;
            it->y += it->vy;
            it->vy += 0.08f;
            it->vx *= 0.96f;
            it->life -= sparkDecay;
            if (it->life <= 0.0f) it = sparks.erase (it);
            else ++it;
        }
    }
    // =========================================================================
    // РЕЖИМ 4: БОЛЬШАЯ СТЕНА (BLESS / MAYDIE / DM ME FOR BEATS) + DISTORTION
    // =========================================================================
    else
    {
        uziRecoil *= 0.72f;
        muzzleFlash *= 0.52f;
        if (shotCooldown > 0)
            shotCooldown--;

        for (auto& b : bricks)
            b.hitFlash *= 0.80f;

        float signal = std::max (low, high);
        int minDelay = juce::jmax (1, static_cast<int> (4.0f - modeSpec * 2.5f));

        if (signal > 0.14f && shotCooldown == 0)
        {
            shotCooldown = minDelay;
            uziRecoil = 1.0f;
            muzzleFlash = 1.0f;

            std::vector<int> targets;
            for (int i = 0; i < static_cast<int> (bricks.size()); ++i)
            {
                if (bricks[i].isLetter && bricks[i].damage < 1.0f)
                    targets.push_back (i);
            }

            if (targets.empty())
            {
                wallResetDelay++;
                if (wallResetDelay > 38)
                {
                    wallResetDelay = 0;
                    int nextPhrase = (currentPhraseIndex + 1 + rng.nextInt (2)) % 3;
                    initBrickWall (nextPhrase);
                }
            }
            else
            {
                wallResetDelay = 0;
                int targetIdx = targets[rng.nextInt (static_cast<int> (targets.size()))];
                Brick& tb = bricks[targetIdx];
                tb.damage = 1.0f;
                tb.hitFlash = 1.0f;

                float wallX = visW * 0.03f;
                float wallY = topH + visH * 0.04f;
                float wallW = visW * 0.94f;
                float wallH = visH * 0.64f;

                float hitX = wallX + (tb.normX + tb.normW * 0.5f) * wallW;
                float hitY = wallY + (tb.normY + tb.normH * 0.5f) * wallH;

                uziAimX += (tb.normX + tb.normW * 0.5f - uziAimX) * 0.52f;
                uziAimY += (tb.normY + tb.normH * 0.5f - uziAimY) * 0.52f;

                float gunX = cx + (uziAimX - 0.5f) * (visW * 0.42f);
                float gunY = topH + visH * 0.85f;

                tracers.push_back ({ gunX, gunY - 24.0f, hitX, hitY, 1.0f });

                Debris shell;
                shell.x = gunX + 14.0f;
                shell.y = gunY - 4.0f;
                shell.vx = 2.6f + rng.nextFloat() * 3.2f;
                shell.vy = -3.8f - rng.nextFloat() * 2.4f;
                shell.rot = 0.0f;
                shell.vrot = 0.38f;
                shell.size = isMiniMode ? 3.5f : 5.5f;
                shell.life = 1.0f;
                shell.kind = 1;
                shell.col = juce::Colour::fromRGB (240, 225, 165);
                debris.push_back (shell);

                int chipCount = 8 + static_cast<int> (modeSpec * 6.0f);
                for (int d = 0; d < chipCount; ++d)
                {
                    Debris chip;
                    chip.x = hitX;
                    chip.y = hitY;
                    chip.vx = (rng.nextFloat() - 0.5f) * (6.5f + modeSpec * 3.0f);
                    chip.vy = -1.6f - rng.nextFloat() * 3.8f;
                    chip.rot = rng.nextFloat() * 3.14f;
                    chip.vrot = (rng.nextFloat() - 0.5f) * 0.32f;
                    chip.size = (2.8f + rng.nextFloat() * 4.2f) * (isMiniMode ? 0.6f : 1.0f);
                    chip.life = 1.0f;
                    chip.kind = (d < 4) ? 2 : 0;
                    chip.col = (d < 4) ? juce::Colours::white
                                       : (d % 2 == 0 ? juce::Colour::fromRGB (115, 115, 122)
                                                     : juce::Colour::fromRGB (65, 65, 72));
                    debris.push_back (chip);
                }
            }
        }

        for (auto it = tracers.begin(); it != tracers.end();)
        {
            it->life -= 0.24f;
            if (it->life <= 0.0f) it = tracers.erase (it);
            else ++it;
        }

        for (auto it = debris.begin(); it != debris.end();)
        {
            it->x += it->vx;
            it->y += it->vy;
            it->vy += (it->kind == 2) ? 0.08f : 0.26f;
            it->rot += it->vrot;
            it->life -= (it->kind == 2) ? 0.06f : 0.026f;
            if (it->life <= 0.0f) it = debris.erase (it);
            else ++it;
        }
    }

    prevLow = low;
    prevHigh = high;
    repaint();
}

void BlessMiniAudioProcessorEditor::drawChibiGirl (juce::Graphics& g, float x, float y, float scale,
                                                   bool facingRight, float throwAnim, bool pixelMode, float alpha)
{
    juce::Graphics::ScopedSaveState state (g);
    float dir = facingRight ? 1.0f : -1.0f;
    g.addTransform (juce::AffineTransform::scale (dir * scale, scale).translated (x, y));

    juce::Colour lineCol = juce::Colours::white.withAlpha (alpha);
    juce::Colour fillDark = juce::Colour::fromRGB (22, 22, 26).withAlpha (alpha);
    juce::Colour hairCol  = pixelMode ? juce::Colour::fromRGB (235, 235, 245).withAlpha (alpha)
                                      : juce::Colour::fromRGB (175, 175, 185).withAlpha (alpha);

    // 1. Два пышных аниме-хвостика (twintails)
    juce::Path twinL, twinR;
    twinL.startNewSubPath (-14.0f, -24.0f);
    twinL.quadraticTo (-32.0f, -18.0f, -28.0f - throwAnim * 5.0f, 6.0f);
    twinL.quadraticTo (-18.0f, 2.0f, -15.0f, -14.0f);
    twinL.closeSubPath();

    twinR.startNewSubPath (14.0f, -24.0f);
    twinR.quadraticTo (30.0f, -16.0f, 25.0f + throwAnim * 4.0f, 5.0f);
    twinR.quadraticTo (16.0f, 1.0f, 14.0f, -14.0f);
    twinR.closeSubPath();

    g.setColour (hairCol);
    g.fillPath (twinL);
    g.fillPath (twinR);
    g.setColour (lineCol);
    g.strokePath (twinL, juce::PathStrokeType (1.5f));
    g.strokePath (twinR, juce::PathStrokeType (1.5f));

    // 2. Чиби-платьице / худи
    juce::Path body;
    body.startNewSubPath (-11.0f, 2.0f);
    body.lineTo (11.0f, 2.0f);
    body.lineTo (16.0f, 28.0f);
    body.lineTo (-16.0f, 28.0f);
    body.closeSubPath();
    g.setColour (fillDark);
    g.fillPath (body);
    g.setColour (lineCol);
    g.strokePath (body, juce::PathStrokeType (1.6f));

    // 3. Рука, кидающая стикер (взмах вперед при броске)
    float armAngle = -0.35f - throwAnim * 0.95f;
    {
        juce::Graphics::ScopedSaveState armState (g);
        g.addTransform (juce::AffineTransform::rotation (armAngle, 9.0f, 6.0f));
        g.setColour (lineCol);
        g.fillRoundedRectangle (8.0f, 3.0f, 17.0f, 5.5f, 2.5f);
    }

    // 4. Большая чиби-голова и челка
    g.setColour (fillDark);
    g.fillEllipse (-18.0f, -34.0f, 36.0f, 35.0f);
    g.setColour (lineCol);
    g.drawEllipse (-18.0f, -34.0f, 36.0f, 35.0f, 1.7f);

    // Острая аниме-челка сверху
    juce::Path bangs;
    bangs.startNewSubPath (-18.0f, -18.0f);
    bangs.quadraticTo (-16.0f, -35.0f, 0.0f, -35.0f);
    bangs.quadraticTo (16.0f, -35.0f, 18.0f, -18.0f);
    bangs.lineTo (9.0f, -24.0f);
    bangs.lineTo (3.0f, -17.0f);
    bangs.lineTo (-3.0f, -24.0f);
    bangs.lineTo (-10.0f, -17.0f);
    bangs.closeSubPath();
    g.setColour (hairCol);
    g.fillPath (bangs);
    g.setColour (lineCol);
    g.strokePath (bangs, juce::PathStrokeType (1.4f));

    // 5. Большие выразительные аниме-глаза с бликами (или пиксельные очки при Bitcrush)
    if (pixelMode)
    {
        g.setColour (lineCol);
        g.fillRect (-10.0f, -17.0f, 9.0f, 5.0f);
        g.fillRect (3.0f, -17.0f, 9.0f, 5.0f);
        g.drawLine (-1.0f, -15.0f, 3.0f, -15.0f, 1.5f);
    }
    else
    {
        g.setColour (lineCol);
        g.fillEllipse (-10.0f, -18.0f, 6.0f, 8.0f);
        g.fillEllipse (5.0f, -18.0f, 6.0f, 8.0f);

        g.setColour (fillDark);
        g.fillEllipse (-8.5f, -16.5f, 2.5f, 2.5f);
        g.fillEllipse (6.5f, -16.5f, 2.5f, 2.5f);

        // Кавайный ротик "w"
        g.setColour (lineCol);
        g.drawLine (-2.0f, -7.0f, 0.0f, -5.5f, 1.2f);
        g.drawLine (0.0f, -5.5f, 2.0f, -7.0f, 1.2f);
    }
}

void BlessMiniAudioProcessorEditor::drawMonochromeLiquidFrame (juce::Graphics& g, juce::Rectangle<float> bounds, float low, float high)
{
    float w = bounds.getWidth();
    float h = bounds.getHeight();

    juce::ColourGradient baseNoir (juce::Colour::fromRGB (28, 28, 32), 0.0f, 0.0f,
                                   juce::Colour::fromRGB (8, 8, 10), w, h, false);
    baseNoir.addColour (0.45, juce::Colour::fromRGB (40, 40, 46));
    baseNoir.addColour (0.55, juce::Colour::fromRGB (14, 14, 17));
    g.setGradientFill (baseNoir);
    g.fillAll();

    juce::Path liquidSilk;
    liquidSilk.startNewSubPath (0.0f, h * 0.36f);
    liquidSilk.cubicTo (w * 0.33f, h * (0.22f + low * 0.11f),
                        w * 0.66f, h * (0.54f - high * 0.11f),
                        w, h * 0.40f);
    liquidSilk.lineTo (w, h);
    liquidSilk.lineTo (0.0f, h);
    liquidSilk.closeSubPath();

    juce::ColourGradient silkSheen (juce::Colours::white.withAlpha (0.06f), 0.0f, h * 0.25f,
                                    juce::Colours::white.withAlpha (0.01f), w, h, false);
    g.setGradientFill (silkSheen);
    g.fillPath (liquidSilk);

    float topH = isMiniMode ? 0.0f : 52.0f;
    float botH = isMiniMode ? 0.0f : 114.0f;
    float visH = h - topH - botH;
    float cx = w * 0.5f;
    float cy

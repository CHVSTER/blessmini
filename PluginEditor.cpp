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
    valueArc.addCentredArc (centre.x, centre.y, radius * 0.87f, radius * 0.87f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.strokePath (valueArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -innerR + 2.0f, 3.0f, innerR * 0.56f, 1.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (juce::Colours::white);
    g.fillPath (pointer);
}

void MonochromeCalligraphyLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                             const juce::Colour&, bool isHighlighted, bool isDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    float corner = bounds.getHeight() * 0.48f;
    bool toggled = button.getToggleState();

    juce::ColourGradient pillGrad (juce::Colour::fromRGB (245, 245, 250).withAlpha (toggled ? 0.52f : (isHighlighted ? 0.34f : 0.20f)),
                                   0.0f, bounds.getY(),
                                   juce::Colour::fromRGB (35, 35, 40).withAlpha (isDown ? 0.75f : 0.55f),
                                   0.0f, bounds.getBottom(), false);
    g.setGradientFill (pillGrad);
    g.fillRoundedRectangle (bounds, corner);

    auto gloss = bounds.reduced (3.0f, 1.5f);
    gloss.setHeight (gloss.getHeight() * 0.42f);
    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.fillRoundedRectangle (gloss, corner * 0.7f);

    g.setColour (juce::Colours::white.withAlpha (toggled ? 1.0f : (isHighlighted ? 0.90f : 0.60f)));
    g.drawRoundedRectangle (bounds, corner, toggled ? 1.5f : 1.1f);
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
            else if (index == 1 || index == 3)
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
    modeButton.onClick = [this] { switchMode ((currentMode + 1) % 4); };
    addAndMakeVisible (modeButton);

    miniButton.setButtonText ("Mini");
    miniButton.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (230, 230, 235));
    miniButton.onClick = [this]
    {
        isMiniMode = ! isMiniMode;
        miniButton.setButtonText (isMiniMode ? "Full" : "Mini");
        modeTransitionAnim = 0.0f;
        setSize (isMiniMode ? 225 : 520, isMiniMode ? 225 : 580);
    };
    addAndMakeVisible (miniButton);

    auto setupPhraseBtn = [this] (juce::TextButton& btn, const juce::String& text, int idx)
    {
        btn.setButtonText (text);
        btn.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
        btn.onClick = [this, idx] { initBrickWall (idx); debris.clear(); tracers.clear(); };
        addChildComponent (btn);
    };
    setupPhraseBtn (phraseBtn1, "1. BLESSOUT", 0);
    setupPhraseBtn (phraseBtn2, "2. #MAYDIE", 1);
    setupPhraseBtn (phraseBtn3, "3. MORE BEATS IN BIO", 2);

    initGlassPrism();
    initBrickWall (0);
    switchMode (0);
    setSize (520, 580);
    startTimerHz (60);
}

BlessMiniAudioProcessorEditor::~BlessMiniAudioProcessorEditor() { setLookAndFeel (nullptr); }

void BlessMiniAudioProcessorEditor::initGlassPrism()
{
    shards.clear();
    const int rings = 4, sectors = 8;
    const float maxR = 68.0f, maxH = 92.0f;
    auto getPt = [&] (int ri, int si) -> Vec3
    {
        float t = static_cast<float> (ri) / rings;
        float a = (static_cast<float> (si) / sectors) * juce::MathConstants<float>::twoPi;
        return { std::cos (a) * maxR * t, maxH * (1.0f - t), std::sin (a) * maxR * t };
    };
    for (int hemi = 0; hemi < 2; ++hemi)
    {
        float ys = (hemi == 0) ? -1.0f : 1.0f;
        for (int r = 0; r < rings; ++r)
            for (int s = 0; s < sectors; ++s)
            {
                auto p00 = getPt (r, s), p01 = getPt (r, s + 1), p10 = getPt (r + 1, s), p11 = getPt (r + 1, s + 1);
                p00.y *= ys; p01.y *= ys; p10.y *= ys; p11.y *= ys;
                auto addTri = [&] (Vec3 a, Vec3 b, Vec3 c)
                {
                    PrismShard sh { { a, b, c }, (a + b + c) / 3.0f, {}, {}, {}, {}, 0.45f + rng.nextFloat() * 0.55f };
                    shards.push_back (sh);
                };
                addTri (p00, p10, p11);
                if (r > 0) addTri (p00, p11, p01);
            }
    }
}

static bool getGlyph3x5 (char ch, int gx, int gy)
{
    if (gx < 0 || gx >= 3 || gy < 0 || gy >= 5) return false;
    if (ch == '#') { static const char* h[5] = { "101", "111", "101", "111", "101" }; return h[gy][gx] == '1'; }
    static const char* a[26][5] = {
        {"010","101","111","101","101"},{"110","101","110","101","110"},{"011","100","100","100","011"},
        {"110","101","101","101","110"},{"111","100","110","100","111"},{"111","100","110","100","100"},
        {"011","100","101","101","011"},{"101","101","111","101","101"},{"111","010","010","010","111"},
        {"001","001","001","101","010"},{"101","101","110","101","101"},{"100","100","100","100","111"},
        {"101","111","111","101","101"},{"101","111","111","111","101"},{"111","101","101","101","111"},
        {"110","101","110","100","100"},{"111","101","101","111","001"},{"110","101","110","101","101"},
        {"011","100","010","001","110"},{"111","010","010","010","010"},{"101","101","101","101","111"},
        {"101","101","101","101","010"},{"101","101","111","111","101"},{"101","101","010","101","101"},
        {"101","101","010","010","010"},{"111","001","010","100","111"}
    };
    return (ch >= 'A' && ch <= 'Z') ? (a[ch - 'A'][gy][gx] == '1') : false;
}

void BlessMiniAudioProcessorEditor::initBrickWall (int phraseIndex)
{
    currentPhraseIndex = phraseIndex % 3;
    phraseBtn1.setToggleState (currentPhraseIndex == 0, juce::dontSendNotification);
    phraseBtn2.setToggleState (currentPhraseIndex == 1, juce::dontSendNotification);
    phraseBtn3.setToggleState (currentPhraseIndex == 2, juce::dontSendNotification);
    bricks.clear();

    const int cols = 42, rows = 15;
    float bw = 1.0f / cols, bh = 1.0f / rows;
    auto renderLine = [&] (const std::string& text, int c, int r, int startRow) -> bool
    {
        int relR = r - startRow;
        if (relR < 0 || relR >= 5) return false;
        int totalCols = static_cast<int> (text.size()) * 4 - 1;
        int relC = c - (cols - totalCols) / 2;
        if (relC < 0 || relC >= totalCols) return false;
        int idx = relC / 4, gx = relC % 4;
        return (gx < 3 && idx < static_cast<int> (text.size())) ? getGlyph3x5 (text[idx], gx, relR) : false;
    };

    for (int r = 0; r < rows; ++r)
    {
        float rowOffset = (r % 2 == 1) ? (bw * 0.42f) : 0.0f;
        for (int c = 0; c < cols; ++c)
        {
            bool bit = (currentPhraseIndex == 0) ? renderLine ("BLESSOUT", c, r, 5)
                     : (currentPhraseIndex == 1) ? renderLine ("#MAYDIE", c, r, 5)
                     : (renderLine ("MORE BEATS", c, r, 2) || renderLine ("IN BIO", c, r, 8));
            bricks.push_back ({ c * bw + rowOffset, r * bh, bw * 0.93f, bh * 0.87f, bit, 0.0f, 0.0f, rng.nextFloat() });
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

    knob1.setRange (0.0, 2.0, 0.01);
    knob2.setRange (0.0, 1.0, 0.01);
    knob3.setRange (-12.0, 12.0, 0.5);
    knob4.setRange (0.0, 1.0, 0.01);

    if (currentMode == 0)      label4.setText ("Reverb",    juce::dontSendNotification);
    else if (currentMode == 1) { label4.setText ("Bitcrush",  juce::dontSendNotification); stickers.clear(); }
    else if (currentMode == 2) { label4.setText ("Time/Fade", juce::dontSendNotification); rockets.clear(); sparks.clear(); shockwaves.clear(); }
    else                       { label4.setText ("Distort",   juce::dontSendNotification); initBrickWall (currentPhraseIndex); debris.clear(); tracers.clear(); }

    knob1.setValue (modeKnobValues[currentMode][0], juce::sendNotification);
    knob2.setValue (modeKnobValues[currentMode][1], juce::sendNotification);
    knob3.setValue (modeKnobValues[currentMode][2], juce::sendNotification);
    knob4.setValue (modeKnobValues[currentMode][3], juce::sendNotification);
    resized();
}

void BlessMiniAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    bool showPhraseBtns = (! isMiniMode && currentMode == 3);
    phraseBtn1.setVisible (showPhraseBtns);
    phraseBtn2.setVisible (showPhraseBtns);
    phraseBtn3.setVisible (showPhraseBtns);

    if (isMiniMode)
    {
        knob1.setVisible (false); knob2.setVisible (false); knob3.setVisible (false); knob4.setVisible (false);
        label1.setVisible (false); label2.setVisible (false); label3.setVisible (false); label4.setVisible (false);
        valLabel1.setVisible (false); valLabel2.setVisible (false); valLabel3.setVisible (false); valLabel4.setVisible (false);
        modeButton.setVisible (false);
        miniButton.setBounds (area.getWidth() - 52, 10, 42, 22);
        return;
    }

    knob1.setVisible (true); knob2.setVisible (true); knob3.setVisible (true); knob4.setVisible (true);
    label1.setVisible (true); label2.setVisible (true); label3.setVisible (true); label4.setVisible (true);
    valLabel1.setVisible (true); valLabel2.setVisible (true); valLabel3.setVisible (true); valLabel4.setVisible (true);
    modeButton.setVisible (true);

    auto topBar = area.removeFromTop (52).reduced (16, 11);
    modeButton.setBounds (topBar.removeFromLeft (185));
    miniButton.setBounds (topBar.removeFromRight (64));

    if (showPhraseBtns)
    {
        auto btnRow = area.removeFromTop (30).reduced (16, 3);
        phraseBtn1.setBounds (btnRow.removeFromLeft (112));
        btnRow.removeFromLeft (8);
        phraseBtn2.setBounds (btnRow.removeFromLeft (104));
        btnRow.removeFromLeft (8);
        phraseBtn3.setBounds (btnRow);
    }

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

    float vol = static_cast<float> (knob1.getValue());
    float rev = static_cast<float> (knob2.getValue());
    float pitch = static_cast<float> (knob3.getValue());
    float modeSpec = static_cast<float> (knob4.getValue());

    float targetPos[4] = { vol / 2.0f, rev, (pitch + 12.0f) / 24.0f, modeSpec };
    for (int i = 0; i < 4; ++i)
        smoothKnobPos[i] += (targetPos[i] - smoothKnobPos[i]) * 0.25f;

    float sensMult = 0.85f + vol * 0.55f;
    float low  = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.8f * sensMult);
    float high = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.4f * sensMult);
    float lowDelta = low - prevLow, highDelta = high - prevHigh;

    float pitchSpeed = std::pow (2.0f, pitch / 24.0f);
    phase += (0.032f + high * 0.16f) * pitchSpeed;

    auto bounds = getLocalBounds().toFloat();
    float topH = isMiniMode ? 0.0f : ((currentMode == 3) ? 82.0f : 52.0f);
    float botH = isMiniMode ? 0.0f : 114.0f;
    float visW = bounds.getWidth(), visH = bounds.getHeight() - topH - botH;
    float cx = visW * 0.5f, cy = topH + visH * 0.5f;

    if (currentMode == 0)
    {
        prismRotY += (0.016f + high * 0.055f) * pitchSpeed;
        prismRotX = 0.24f + std::sin (phase * 0.4f) * 0.18f;
        bool shatter = (lowDelta > 0.11f && low > 0.22f) || (highDelta > 0.13f && high > 0.28f);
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
            sh.vel = (sh.vel - sh.offset * springK) * (0.86f + modeSpec * 0.06f);
            sh.offset += sh.vel;
            sh.vrot = (sh.vrot - sh.rot * (springK * 1.3f)) * 0.85f;
            sh.rot += sh.vrot;
        }
    }
    else if (currentMode == 1)
    {
        chibiThrowLeft *= 0.82f;
        chibiThrowRight *= 0.82f;
        bool spawn = (lowDelta > 0

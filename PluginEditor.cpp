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
                                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&)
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
        g.setColour (lit ? juce::Colours::white : juce::Colour::fromRGB (90, 90, 95));
        g.drawLine (centre.x + std::sin (tickA) * radius * 0.80f, centre.y - std::cos (tickA) * radius * 0.80f,
                    centre.x + std::sin (tickA) * radius * 0.94f, centre.y - std::cos (tickA) * radius * 0.94f, lit ? 1.6f : 1.0f);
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
                    shards.push_back ({ { a, b, c }, (a + b + c) / 3.0f, {}, {}, {}, {}, 0.45f + rng.nextFloat() * 0.55f });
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
    if (modeTransitionAnim < 1.0f) modeTransitionAnim = juce::jmin (1.0f, modeTransitionAnim + 0.065f);

    float vol = static_cast<float> (knob1.getValue());
    float rev = static_cast<float> (knob2.getValue());
    float pitch = static_cast<float> (knob3.getValue());
    float modeSpec = static_cast<float> (knob4.getValue());

    float targetPos[4] = { vol / 2.0f, rev, (pitch + 12.0f) / 24.0f, modeSpec };
    for (int i = 0; i < 4; ++i) smoothKnobPos[i] += (targetPos[i] - smoothKnobPos[i]) * 0.25f;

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
        bool spawn = (lowDelta > 0.09f || highDelta > 0.09f || rng.nextFloat() < (0.14f + (low + high) * 0.28f));
        if (spawn && stickers.size() < 28)
        {
            ChibiSticker st;
            bool fromLeft = nextThrowLeft;
            nextThrowLeft = ! nextThrowLeft;
            if (fromLeft) chibiThrowLeft = 1.0f; else chibiThrowRight = 1.0f;

            float girlX = fromLeft ? (visW * 0.14f) : (visW * 0.86f);
            float girlY = topH + visH * 0.72f;
            st.x = girlX + (fromLeft ? 16.0f : -16.0f);
            st.y = girlY - 12.0f;
            float targetX = cx + (rng.nextFloat() - 0.5f) * (visW * 0.46f);
            float targetY = topH + visH * (0.20f + rng.nextFloat() * 0.46f);
            st.vx = (targetX - st.x) * 0.032f;
            st.vy = (targetY - st.y) * 0.032f - 1.2f;
            st.size = 6.0f;
            st.targetSize = (30.0f + low * 34.0f + rng.nextFloat() * 18.0f) * (isMiniMode ? 0.52f : 1.0f);
            st.rotation = (rng.nextFloat() - 0.5f) * 0.7f;
            st.rotSpeed = (rng.nextBool() ? 1.0f : -1.0f) * (0.015f + high * 0.045f) * pitchSpeed;
            st.life = 0.0f;
            st.shapeType = rng.nextInt (7); // 0=собачка, 1=котик, 2=звезда, 3=сердечко, 4=крест, 5=спираль, 6=молния
            st.seed = rng.nextFloat() * 10.0f;
            float specBal = juce::jlimit (0.0f, 1.0f, high / (low + high + 0.001f));
            st.colour = juce::Colour::fromHSV (std::fmod (specBal * 0.75f + phase * 0.15f + rng.nextFloat() * 0.14f, 1.0f),
                                               0.78f + modeSpec * 0.22f, 1.0f, 1.0f);
            stickers.push_back (st);
        }

        float decay = 0.015f * (1.25f - rev * 0.6f);
        for (auto it = stickers.begin(); it != stickers.end();)
        {
            it->life += decay; it->x += it->vx; it->y += it->vy;
            it->vx *= 0.97f; it->vy = it->vy * 0.97f + 0.02f;
            it->rotation += it->rotSpeed;
            it->size += (it->targetSize - it->size) * 0.15f;
            if (it->life >= 1.0f) it = stickers.erase (it); else ++it;
        }
    }
    else if (currentMode == 2)
    {
        for (auto& rec : batteryRecoil) rec *= 0.80f;
        collisionPulse = juce::jmax (0.0f, collisionPulse - 0.018f * (1.2f - modeSpec * 0.65f));
        audioProcessor.collisionTimePulse.store (collisionPulse, std::memory_order_relaxed);
        float slowFactor = 1.0f - collisionPulse * modeSpec * 0.68f;

        bool fire = (lowDelta > 0.10f && low > 0.20f) || (highDelta > 0.11f && high > 0.22f)
                    || (rng.nextFloat() < (low + high) * 0.14f * slowFactor);

        if (fire && rockets.size() < 24)
        {
            int pair = batteryTurn++ % 2;
            int cL = (pair == 0) ? 0 : 2, cR = (pair == 0) ? 3 : 1;
            batteryRecoil[cL] = batteryRecoil[cR] = 1.0f;
            float pad = isMiniMode ? 18.0f : 34.0f;
            float meetX = cx + (rng.nextFloat() - 0.5f) * 34.0f, meetY = cy + (rng.nextFloat() - 0.5f) * 34.0f;

            auto spawnShot = [&] (int ci, int team)
            {
                float sx = (ci == 0 || ci == 2) ? pad : (visW - pad);
                float sy = (ci == 0 || ci == 1) ? (topH + pad) : (topH + visH - pad);
                float dx = meetX - sx, dy = meetY - sy;
                float dist = std::sqrt (dx * dx + dy * dy) + 0.001f;
                float spd = 9.5f + high * 6.5f;
                rockets.push_back ({ sx, sy, (dx / dist) * spd, (dy / dist) * spd, std::fmod (phase * 0.2f + team * 0.45f, 1.0f), team, {} });
            };
            spawnShot (cL, 0);
            spawnShot (cR, 1);
        }

        for (auto& r : rockets)
        {
            r.trail.push_back ({ r.x, r.y });
            if (r.trail.size() > 10) r.trail.erase (r.trail.begin());
            r.x += r.vx * slowFactor;
            r.y += r.vy * slowFactor;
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
                    dead[i] = dead[j] = true;
                    float hx = 0.5f * (rockets[i].x + rockets[j].x), hy = 0.5f * (rockets[i].y + rockets[j].y);
                    collisionPulse = 1.0f;
                    audioProcessor.collisionTimePulse.store (1.0f, std::memory_order_relaxed);
                    shockwaves.push_back ({ hx, hy, 6.0f, (55.0f + modeSpec * 95.0f) * (isMiniMode ? 0.55f : 1.0f), 1.0f });

                    int cnt = static_cast<int> (28 + modeSpec * 34);
                    for (int s = 0; s < cnt; ++s)
                    {
                        if (sparks.size() >= 450) sparks.erase (sparks.begin());
                        float a = rng.nextFloat() * juce::MathConstants<float>::twoPi;
                        float spd = (1.8f + rng.nextFloat() * 5.8f) * (0.75f + modeSpec * 0.5f);
                        auto col = (modeSpec > 0.55f && rng.nextBool()) ? juce::Colours::white
                                 : juce::Colour::fromHSV (std::fmod (rockets[i].hue + rng.nextFloat() * 0.25f, 1.0f), 0.85f, 1.0f, 1.0f);
                        sparks.push_back ({ hx, hy, std::cos (a) * spd, std::sin (a) * spd, 1.0f, (2.4f + rng.nextFloat() * 2.6f) * (isMiniMode ? 0.65f : 1.0f), col });
                    }
                    break;
                }
            }
        }

        std::vector<Rocket> alive;
        for (size_t i = 0; i < rockets.size(); ++i)
            if (! dead[i] && rockets[i].x > -20.0f && rockets[i].x < visW + 20.0f && rockets[i].y > topH - 20.0f && rockets[i].y < topH + visH + 20.0f)
                alive.push_back (std::move (rockets[i]));
        rockets = std::move (alive);

        for (auto it = shockwaves.begin(); it != shockwaves.end();)
        {
            it->radius += (it->maxRadius - it->radius) * 0.14f;
            it->life -= 0.032f;
            if (it->life <= 0.0f) it = shockwaves.erase (it); else ++it;
        }
        float spDecay = 0.025f * (1.25f - modeSpec * 0.65f);
        for (auto it = sparks.begin(); it != sparks.end();)
        {
            it->x += it->vx * slowFactor; it->y += it->vy * slowFactor;
            it->vy += 0.08f * slowFactor; it->vx *= 0.96f; it->life -= spDecay;
            if (it->life <= 0.0f) it = sparks.erase (it); else ++it;
        }
    }
    else
    {
        uziRecoil *= 0.72f; muzzleFlash *= 0.52f;
        if (shotCooldown > 0) shotCooldown--;
        for (auto& b : bricks) b.hitFlash *= 0.80f;

        float signal = std::max (low, high);
        int minDelay = juce::jmax (1, static_cast<int> (4.0f - modeSpec * 2.5f));
        if (signal > 0.14f && shotCooldown == 0)
        {
            shotCooldown = minDelay; uziRecoil = 1.0f; muzzleFlash = 1.0f;
            std::vector<int> targets;
            for (int i = 0; i < static_cast<int> (bricks.size()); ++i)
                if (bricks[i].isLetter && bricks[i].damage < 1.0f) targets.push_back (i);

            if (! targets.empty())
            {
                Brick& tb = bricks[targets[rng.nextInt (static_cast<int> (targets.size()))]];
                tb.damage = 1.0f; tb.hitFlash = 1.0f;
                float wallX = visW * 0.025f, wallY = topH + visH * 0.03f, wallW = visW * 0.95f, wallH = visH * 0.68f;
                float hx = wallX + (tb.normX + tb.normW * 0.5f) * wallW, hy = wallY + (tb.normY + tb.normH * 0.5f) * wallH;
                uziAimX += (tb.normX + tb.normW * 0.5f - uziAimX) * 0.52f;
                uziAimY += (tb.normY + tb.normH * 0.5f - uziAimY) * 0.52f;
                float gx = cx + (uziAimX - 0.5f) * (visW * 0.44f), gy = topH + visH * 0.86f;
                tracers.push_back ({ gx, gy - 24.0f, hx, hy, 1.0f });
                debris.push_back ({ gx + 14.0f, gy - 4.0f, 2.6f + rng.nextFloat() * 3.2f, -3.8f - rng.nextFloat() * 2.4f, 0.0f, 0.38f, isMiniMode ? 3.5f : 5.5f, 1.0f, 1, juce::Colour::fromRGB (240, 225, 165) });

                int chips = 8 + static_cast<int> (modeSpec * 6.0f);
                for (int d = 0; d < chips; ++d)
                {
                    auto col = (d < 4) ? juce::Colours::white : (d % 2 == 0 ? juce::Colour::fromRGB (115, 115, 122) : juce::Colour::fromRGB (65, 65, 72));
                    debris.push_back ({ hx, hy, (rng.nextFloat() - 0.5f) * (6.5f + modeSpec * 3.0f), -1.6f - rng.nextFloat() * 3.8f,
                                        rng.nextFloat() * 3.14f, (rng.nextFloat() - 0.5f) * 0.32f, (2.8f + rng.nextFloat() * 4.2f) * (isMiniMode ? 0.6f : 1.0f), 1.0f, (d < 4) ? 2 : 0, col });
                }
            }
        }
        for (auto it = tracers.begin(); it != tracers.end();) { it->life -= 0.24f; if (it->life <= 0.0f) it = tracers.erase (it); else ++it; }
        for (auto it = debris.begin(); it != debris.end();)
        {
            it->x += it->vx; it->y += it->vy; it->vy += (it->kind == 2) ? 0.08f : 0.26f;
            it->rot += it->vrot; it->life -= (it->kind == 2) ? 0.06f : 0.026f;
            if (it->life <= 0.0f) it = debris.erase (it); else ++it;
        }
    }

    prevLow = low; prevHigh = high;
    repaint();
}

void BlessMiniAudioProcessorEditor::drawChibiGirl (juce::Graphics& g, float x, float y, float scale, bool facingRight, float throwAnim, bool pixelMode, float alpha)
{
    juce::Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::scale ((facingRight ? 1.0f : -1.0f) * scale, scale).translated (x, y));

    juce::Colour lineCol  = juce::Colours::white.withAlpha (alpha);
    juce::Colour fillDark = juce::Colour::fromRGB (22, 22, 26).withAlpha (alpha);
    juce::Colour hairCol  = (pixelMode ? juce::Colour::fromRGB (240, 240, 250) : juce::Colour::fromRGB (175, 175, 185)).withAlpha (alpha);

    juce::Path twinL, twinR;
    twinL.startNewSubPath (-14.0f, -24.0f); twinL.quadraticTo (-32.0f, -18.0f, -28.0f - throwAnim * 5.0f, 6.0f); twinL.quadraticTo (-18.0f, 2.0f, -15.0f, -14.0f); twinL.closeSubPath();
    twinR.startNewSubPath (14.0f, -24.0f);  twinR.quadraticTo (30.0f, -16.0f, 25.0f + throwAnim * 4.0f, 5.0f);  twinR.quadraticTo (16.0f, 1.0f, 14.0f, -14.0f);  twinR.closeSubPath();
    g.setColour (hairCol); g.fillPath (twinL); g.fillPath (twinR);
    g.setColour (lineCol); g.strokePath (twinL, juce::PathStrokeType (1.5f)); g.strokePath (twinR, juce::PathStrokeType (1.5f));

    juce::Path body;
    body.startNewSubPath (-11.0f, 2.0f); body.lineTo (11.0f, 2.0f); body.lineTo (16.0f, 28.0f); body.lineTo (-16.0f, 28.0f); body.closeSubPath();
    g.setColour (fillDark); g.fillPath (body);
    g.setColour (lineCol); g.strokePath (body, juce::PathStrokeType (1.6f));

    {
        juce::Graphics::ScopedSaveState arm (g);
        g.addTransform (juce::AffineTransform::rotation (-0.35f - throwAnim * 0.95f, 9.0f, 6.0f));
        g.setColour (lineCol);
        g.fillRoundedRectangle (8.0f, 3.0f, 17.0f, 5.5f, 2.5f);
    }

    g.setColour (fillDark); g.fillEllipse (-18.0f, -34

#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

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

    // 1. Внешняя мягкая тень и серебряный обод
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (centre.x - radius + 1.5f, centre.y - radius + 2.5f, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient outerBezel (juce::Colour::fromRGB (245, 245, 248), centre.x - radius, centre.y - radius,
                                     juce::Colour::fromRGB (45, 45, 50), centre.x + radius, centre.y + radius, false);
    outerBezel.addColour (0.4, juce::Colour::fromRGB (175, 175, 182));
    outerBezel.addColour (0.7, juce::Colour::fromRGB (85, 85, 92));
    g.setGradientFill (outerBezel);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    // 2. Шкала делений вокруг ручки (11 рисок)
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

    // 3. Внутренний обсидиановый диск ручки с сатиновым бликом
    float innerR = radius * 0.72f;
    juce::ColourGradient obsidianKnob (juce::Colour::fromRGB (58, 58, 64), centre.x - innerR * 0.5f, centre.y - innerR,
                                       juce::Colour::fromRGB (12, 12, 15), centre.x + innerR * 0.5f, centre.y + innerR, false);
    g.setGradientFill (obsidianKnob);
    g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);

    // Стеклянный блик сверху
    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.fillEllipse (centre.x - innerR * 0.62f, centre.y - innerR * 0.80f, innerR * 1.24f, innerR * 0.58f);

    // 4. Яркая белая дуга активного значения
    juce::Path valueArc;
    valueArc.addCentredArc (centre.x, centre.y, radius * 0.87f, radius * 0.87f,
                            0.0f, rotaryStartAngle, angle, true);
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.strokePath (valueArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // 5. Тонкая серебряная стрелка-индикатор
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

juce::Font BlessMiniAudioProcessorEditor::getCalligraphyFont (float size, bool bold) const
{
    return makeCalligraphy (size, bold);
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
        setSize (isMiniMode ? 225 : 490, isMiniMode ? 225 : 550);
    };
    addAndMakeVisible (miniButton);

    initGlassPrism();
    initBrickWall();
    switchMode (0);

    setSize (490, 550);
    startTimerHz (60);
}

BlessMiniAudioProcessorEditor::~BlessMiniAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void BlessMiniAudioProcessorEditor::initGlassPrism()
{
    shards.clear();
    // Строим детализированную двухпирамидальную (октаэдрическую) 3D-призму, разбитую на 64 треугольных осколка
    const int rings = 4;
    const int sectors = 8;
    const float maxR = 68.0f;
    const float maxH = 92.0f;

    auto getSurfacePoint = [&] (int ringIdx, int secIdx) -> juce::Vector3D<float>
    {
        float t = static_cast<float> (ringIdx) / rings; // 0..1 от вершины до экватора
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

                auto addTri = [&] (juce::Vector3D<float> a, juce::Vector3D<float> b, juce::Vector3D<float> c)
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

void BlessMiniAudioProcessorEditor::initBrickWall()
{
    bricks.clear();
    const int cols = 25;
    const int rows = 10;
    const char* blessMap[5] = {
        "11101000111100111001110",
        "10011000100001000010000",
        "11101000111000110001100",
        "10011000100000001000010",
        "11101110111101110011100"
    };

    float bw = 1.0f / cols;
    float bh = 1.0f / rows;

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
            b.isLetterBless = false;

            if (r >= 2 && r <= 6 && c >= 1 && c <= 23)
            {
                char ch = blessMap[r - 2][c - 1];
                if (ch == '1')
                    b.isLetterBless = true;
            }
            bricks.push_back (b);
        }
    }
}

void BlessMiniAudioProcessorEditor::switchMode (int newMode)
{
    currentMode = newMode;
    audioProcessor.activeMode.store (currentMode);
    modeTransitionAnim = 0.0f; // Запуск плавной анимации перехода

    const char* modeTitles[4] = {
        "I. Glass Prism",
        "II. Neo Pop-Sigils",
        "III. Sky Battery",
        "IV. Uzi Bless Wall"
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
        label4.setText ("Fracture", juce::dontSendNotification);
        knob4.setRange (0.3, 3.0, 0.01);
    }
    else if (currentMode == 1)
    {
        label4.setText ("Density", juce::dontSendNotification);
        knob4.setRange (0.4, 2.8, 0.01);
        sigils.clear();
    }
    else if (currentMode == 2)
    {
        label4.setText ("Burst", juce::dontSendNotification);
        knob4.setRange (0.4, 2.8, 0.01);
        rockets.clear();
        sparks.clear();
    }
    else
    {
        label4.setText ("FireRate", juce::dontSendNotification);
        knob4.setRange (0.4, 3.0, 0.01);
        initBrickWall();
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
    // Плавный прогресс анимации переключения режима
    if (modeTransitionAnim < 1.0f)
        modeTransitionAnim = juce::jmin (1.0f, modeTransitionAnim + 0.065f);

    float vol      = static_cast<float> (knob1.getValue());
    float rev      = static_cast<float> (knob2.getValue());
    float pitch    = static_cast<float> (knob3.getValue());
    float modeSpec = static_cast<float> (knob4.getValue());

    // Плавная инерция индикаторов микшеров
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
    // РЕЖИМ 1: СТЕКЛЯННАЯ 3D-ПРИЗМА (РАЗЛЕТАЕТСЯ НА ОСКОЛКИ В ТАКТ МЕЛОДИИ)
    // =========================================================================
    if (currentMode == 0)
    {
        prismRotY += (0.016f + high * 0.055f) * pitchSpeed;
        prismRotX = 0.24f + std::sin (phase * 0.4f) * 0.18f;

        bool shatter = (lowDelta > 0.11f && low > 0.22f) || (highDelta > 0.13f && high > 0.28f);
        float springK = 0.045f * (1.15f - rev * 0.45f);

        for (auto& sh : shards)
        {
            if (shatter && rng.nextFloat() < 0.82f)
            {
                float len = sh.centerHome.length() + 0.001f;
                auto dir = sh.centerHome / len;
                float impulse = (3.5f + (low + high) * 6.5f) * modeSpec * (0.6f + rng.nextFloat() * 0.8f);

                sh.vel += dir * impulse + juce::Vector3D<float> ((rng.nextFloat() - 0.5f) * 2.2f,
                                                                 (rng.nextFloat() - 0.5f) * 2.2f,
                                                                 (rng.nextFloat() - 0.5f) * 2.2f);
                sh.vrot += juce::Vector3D<float> ((rng.nextFloat() - 0.5f) * 0.22f,
                                                  (rng.nextFloat() - 0.5f) * 0.22f,
                                                  (rng.nextFloat() - 0.5f) * 0.22f);
            }

            sh.vel = (sh.vel - sh.offset * springK) * 0.87f;
            sh.offset += sh.vel;

            sh.vrot = (sh.vrot - sh.rot * (springK * 1.3f)) * 0.85f;
            sh.rot += sh.vrot;
        }
    }
    // =========================================================================
    // РЕЖИМ 2: СПИРАЛИ, КРИВЫЕ, ЗВЕЗДЫ, СЕРДЕЧКИ, КОТИКИ И КРЕСТЫ РАЗНЫХ ЦВЕТОВ
    // =========================================================================
    else if (currentMode == 1)
    {
        bool spawn = (lowDelta > 0.09f || highDelta > 0.09f || rng.nextFloat() < (0.16f + (low + high) * 0.35f) * modeSpec);
        if (spawn && sigils.size() < 26)
        {
            PopSigil sg;
            float angle = rng.nextFloat() * juce::MathConstants<float>::twoPi;
            float dist = rng.nextFloat() * (juce::jmin (visW, visH) * 0.36f);
            sg.x = cx + std::cos (angle) * dist;
            sg.y = cy + std::sin (angle) * dist;

            float drift = 0.6f + high * 1.8f;
            sg.vx = std::cos (angle) * drift;
            sg.vy = std::sin (angle) * drift;

            sg.size = 4.0f;
            sg.targetSize = (24.0f + low * 38.0f + rng.nextFloat() * 22.0f) * (isMiniMode ? 0.52f : 1.0f);
            sg.rotation = (rng.nextFloat() - 0.5f) * 0.9f;
            sg.rotSpeed = (rng.nextBool() ? 1.0f : -1.0f) * (0.012f + high * 0.045f) * pitchSpeed;
            sg.life = 0.0f;
            sg.shapeType = rng.nextInt (6); // 0..5: спираль, кривая, звезда, сердце, котик, крест
            sg.seed = rng.nextFloat() * 10.0f;

            // Цвет зависит от баланса низких/высоких частот и текущей фазы мелодии
            float spectralBalance = juce::jlimit (0.0f, 1.0f, high / (low + high + 0.001f));
            float hue = std::fmod (spectralBalance * 0.72f + phase * 0.14f + rng.nextFloat() * 0.12f, 1.0f);
            sg.colour = juce::Colour::fromHSV (hue, 0.85f, 1.0f, 1.0f);

            sigils.push_back (sg);
        }

        float decay = 0.017f * (1.25f - rev * 0.6f);
        for (auto it = sigils.begin(); it != sigils.end();)
        {
            it->life += decay;
            it->x += it->vx;
            it->y += it->vy;
            it->rotation += it->rotSpeed;
            it->size += (it->targetSize - it->size) * 0.14f;

            if (it->life >= 1.0f)
                it = sigils.erase (it);
            else
                ++it;
        }
    }
    // =========================================================================
    // РЕЖИМ 3: 4 УГЛОВЫЕ БАТАРЕИ ФЕЙЕРВЕРКОВ
    // =========================================================================
    else if (currentMode == 2)
    {
        for (auto& rec : batteryRecoil)
            rec *= 0.80f;

        bool fire = (lowDelta > 0.10f && low > 0.20f) || (highDelta > 0.11f && high > 0.22f)
                    || (rng.nextFloat() < (low + high) * 0.14f * modeSpec);

        if (fire && rockets.size() < 24)
        {
            int cornerIdx = batteryTurn % 4;
            batteryTurn++;
            batteryRecoil[cornerIdx] = 1.0f;

            float pad = isMiniMode ? 18.0f : 34.0f;
            float sx = (cornerIdx == 0 || cornerIdx == 2) ? pad : (visW - pad);
            float sy = (cornerIdx == 0 || cornerIdx == 1) ? (topH + pad) : (topH + visH - pad);

            Rocket r;
            r.x = sx;
            r.y = sy;
            r.targetX = cx + (rng.nextFloat() - 0.5f) * (visW * 0.55f);
            r.targetY = cy + (rng.nextFloat() - 0.5f) * (visH * 0.55f);

            float dx = r.targetX - sx;
            float dy = r.targetY - sy;
            float dist = std::sqrt (dx * dx + dy * dy) + 0.001f;
            float spd = (10.0f + high * 8.0f) * modeSpec;

            r.vx = (dx / dist) * spd;
            r.vy = (dy / dist) * spd;
            r.hue = std::fmod (phase * 0.2f + cornerIdx * 0.25f + rng.nextFloat() * 0.15f, 1.0f);
            rockets.push_back (r);
        }

        for (auto it = rockets.begin(); it != rockets.end();)
        {
            it->trail.push_back ({ it->x, it->y });
            if (it->trail.size() > 8)
                it->trail.erase (it->trail.begin());

            it->x += it->vx;
            it->y += it->vy;

            float distLeft = std::hypot (it->targetX - it->x, it->targetY - it->y);
            if (distLeft < 18.0f)
            {
                int sparkCount = static_cast<int> ((26 + low * 24) * std::min (1.8f, modeSpec));
                for (int s = 0; s < sparkCount; ++s)
                {
                    if (sparks.size() >= 450)
                        sparks.erase (sparks.begin());

                    Spark sp;
                    sp.x = it->x;
                    sp.y = it->y;
                    float a = rng.nextFloat() * juce::MathConstants<float>::twoPi;
                    float spd = (1.5f + rng.nextFloat() * 5.5f) * (0.7f + modeSpec * 0.4f);
                    sp.vx = std::cos (a) * spd;
                    sp.vy = std::sin (a) * spd;
                    sp.life = 1.0f;
                    sp.size = (2.2f + rng.nextFloat() * 2.5f) * (isMiniMode ? 0.65f : 1.0f);
                    sp.colour = juce::Colour::fromHSV (std::fmod (it->hue + (rng.nextFloat() - 0.5f) * 0.18f, 1.0f),
                                                       0.85f, 1.0f, 1.0f);
                    sparks.push_back (sp);
                }
                it = rockets.erase (it);
            }
            else
            {
                ++it;
            }
        }

        float sparkDecay = 0.024f * (1.2f - rev * 0.55f);
        for (auto it = sparks.begin(); it != sparks.end();)
        {
            it->x += it->vx;
            it->y += it->vy;
            it->vy += 0.09f;
            it->vx *= 0.96f;
            it->life -= sparkDecay;

            if (it->life <= 0.0f)
                it = sparks.erase (it);
            else
                ++it;
        }
    }
    // =========================================================================
    // РЕЖИМ 4: UZI ПРОБИВАЕТ ДЕТАЛИЗИРОВАННУЮ СТЕНУ -> НАДПИСЬ "BLESS"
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
        int minDelay = juce::jmax (1, static_cast<int> (5.0f / modeSpec));

        if (signal > 0.15f && shotCooldown == 0)
        {
            shotCooldown = minDelay;
            uziRecoil = 1.0f;
            muzzleFlash = 1.0f;

            std::vector<int> blessTargets;
            for (int i = 0; i < static_cast<int> (bricks.size()); ++i)
            {
                if (bricks[i].isLetterBless && bricks[i].damage < 1.0f)
                    blessTargets.push_back (i);
            }

            if (blessTargets.empty())
            {
                if (rng.nextFloat() < 0.04f)
                    initBrickWall();
            }
            else
            {
                int targetIdx = blessTargets[rng.nextInt (static_cast<int> (blessTargets.size()))];
                Brick& tb = bricks[targetIdx];
                tb.damage = 1.0f;
                tb.hitFlash = 1.0f;

                float wallX = visW * 0.07f;
                float wallY = topH + visH * 0.07f;
                float wallW = visW * 0.86f;
                float wallH = visH * 0.54f;

                float hitX = wallX + (tb.normX + tb.normW * 0.5f) * wallW;
                float hitY = wallY + (tb.normY + tb.normH * 0.5f) * wallH;

                uziAimX += (tb.normX + tb.normW * 0.5f - uziAimX) * 0.48f;
                uziAimY += (tb.normY + tb.normH * 0.5f - uziAimY) * 0.48f;

                float gunX = cx + (uziAimX - 0.5f) * (visW * 0.34f);
                float gunY = topH + visH * 0.83f;

                tracers.push_back ({ gunX, gunY - 24.0f, hitX, hitY, 1.0f });

                // Вылет гильзы из окна выброса затвора UZI вправо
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

                // Осколки кирпича и искры попадания
                for (int d = 0; d < 9; ++d)
                {
                    Debris chip;
                    chip.x = hitX;
                    chip.y = hitY;
                    chip.vx = (rng.nextFloat() - 0.5f) * 6.5f;
                    chip.vy = -1.6f - rng.nextFloat() * 3.8f;
                    chip.rot = rng.nextFloat() * 3.14f;
                    chip.vrot = (rng.nextFloat() - 0.5f) * 0.32f;
                    chip.size = (3.0f + rng.nextFloat() * 4.5f) * (isMiniMode ? 0.6f : 1.0f);
                    chip.life = 1.0f;
                    chip.kind = (d < 3) ? 2 : 0;
                    chip.col = (d < 3) ? juce::Colours::white
                                       : (d % 2 == 0 ? juce::Colour::fromRGB (110, 110, 118)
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

void BlessMiniAudioProcessorEditor::drawMonochromeLiquidFrame (juce::Graphics& g, juce::Rectangle<float> bounds, float low, float high)
{
    float w = bounds.getWidth();
    float h = bounds.getHeight();

    // 1. Обсидианово-серебряный градиент корпуса
    juce::ColourGradient baseNoir (juce::Colour::fromRGB (28, 28, 32), 0.0f, 0.0f,
                                   juce::Colour::fromRGB (8, 8, 10), w, h, false);
    baseNoir.addColour (0.45, juce::Colour::fromRGB (40, 40, 46));
    baseNoir.addColour (0.55, juce::Colour::fromRGB (14, 14, 17));
    g.setGradientFill (baseNoir);
    g.fillAll();

    // 2. Плавные шелковые переливы жидкого серебра на заднем плане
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

    // 3. Деликатные монохромные орбиты и виньетка фокуса
    float topH = isMiniMode ? 0.0f : 52.0f;
    float botH = isMiniMode ? 0.0f : 114.0f;
    float visH = h - topH - botH;
    float cx = w * 0.5f;
    float cy = topH + visH * 0.5f;

    juce::ColourGradient vignette (juce::Colours::transparentBlack, cx, cy,
                                   juce::Colours::black.withAlpha (0.55f), 0.0f, topH, true);
    g.setGradientFill (vignette);
    g.fillRect (0.0f, topH, w, visH);

    g.setColour (juce::Colours::white.withAlpha (0.07f));
    float r1 = juce::jmin (w, visH) * 0.41f + low * 8.0f;
    float r2 = r1 * 0.66f;
    g.drawEllipse (cx - r1, cy - r1, r1 * 2.0f, r1 * 2.0f, 1.0f);
    g.drawEllipse (cx - r2, cy - r2, r2 * 2.0f, r2 * 2.0f, 0.7f);
}

void BlessMiniAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    float w = bounds.getWidth();
    float h = bounds.getHeight();

    float vol   = static_cast<float> (knob1.getValue());
    float rev   = static_cast<float> (knob2.getValue());
    float low   = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.8f * (0.85f + vol * 0.55f));
    float high  = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.4f * (0.85f + vol * 0.55f));

    drawMonochromeLiquidFrame (g, bounds, low, high);

    float topH = isMiniMode ? 0.0f : 52.0f;
    float botH = isMiniMode ? 0.0f : 114.0f;
    float visH = h - topH - botH;
    float cx = w * 0.5f;
    float cy = topH + visH * 0.5f;

    // Плавный коэффициент масштаба и прозрачности при смене режимов
    float ease = 1.0f - std::pow (1.0f - modeTransitionAnim, 3.0f);
    float scale = (isMiniMode ? 0.52f : 1.0f) * (0.82f + 0.18f * ease);

    // =========================================================================
    // ОТРИСОВКА РЕЖИМА 1: СТЕКЛЯННАЯ 3D-ПРИЗМА (РАЗБИВАЕТСЯ ПО ОСКОЛКАМ)
    // =========================================================================
    if (currentMode == 0)
    {
        // Внутренний хрустальный блик-ядро
        float glowR = (38.0f + low * 42.0f) * scale;
        juce::ColourGradient crystalCore (juce::Colours::white.withAlpha (0.45f * ease), cx, cy,
                                          juce::Colours::transparentBlack, cx + glowR * 1.4f, cy + glowR * 1.4f, true);
        g.setGradientFill (crystalCore);
        g.fillEllipse (cx - glowR * 1.4f, cy - glowR * 1.4f, glowR * 2.8f, glowR * 2.8f);

        struct ProjShard
        {
            juce::Point<float> p[3];
            float depth;
            float brightness;
            float alpha;
        };
        std::vector<ProjShard> projList;
        projList.reserve (shards.size());

        float cosY = std::cos (prismRotY), sinY = std::sin (prismRotY);
        float cosX = std::cos (prismRotX), sinX = std::sin (prismRotX);
        float fov = 310.0f;

        for (const auto& sh : shards)
        {
            ProjShard ps;
            float avgZ = 0.0f;

            float crx = std::cos (sh.rot.x), srx = std::sin (sh.rot.x);
            float cry = std::cos (sh.rot.y), sry = std::sin (sh.rot.y);

            for (int i = 0; i < 3; ++i)
            {
                // Локальное вращение осколка вокруг своего центра
                auto local = sh.homeVerts[i] - sh.centerHome;
                float ly1 = local.y * crx - local.z * srx;
                float lz1 = local.y * srx + local.z * crx;
                float lx2 = local.x * cry - lz1 * sry;
                float lz2 = local.x * sry + lz1 * cry;

                auto world = sh.centerHome + sh.offset + juce::Vector3D<float> (lx2, ly1, lz2);

                // Глобальное вращение призмы
                float wx1 = world.x * cosY - world.z * sinY;
                float wz1 = world.x * sinY + world.z * cosY;
                float wy2 = world.y * cosX - wz1 * sinX;
                float wz2 = world.y * sinX + wz1 * cosX;

                float persp = fov / (fov + wz2 + 165.0f);
                ps.p[i] = { cx + wx1 * persp * scale * 1.55f,
                            cy + wy2 * persp * scale * 1.55f };
                avgZ += wz2;
            }

            ps.depth = avgZ / 3.0f;
            float light = juce::jlimit (0.25f, 1.0f, 0.72f - ps.depth / 150.0f);
            ps.brightness = light * sh.reflectivity;
            ps.alpha = (0.32f + 0.42f * light) * ease;
            projList.push_back (ps);
        }

        std::sort (projList.begin(), projList.end(), [] (const ProjShard& a, const ProjShard& b) { return a.depth > b.depth; });

        for (const auto& ps : projList)
        {
            juce::Path tri;
            tri.startNewSubPath (ps.p[0]);
            tri.lineTo (ps.p[1]);
            tri.lineTo (ps.p[2]);
            tri.closeSubPath();

            // Полупрозрачная грань граненого стекла
            juce::ColourGradient glassFace (juce::Colours::white.withAlpha (ps.alpha), ps.p[0].x, ps.p[0].y,
                                            juce::Colour::fromRGB (110, 115, 125).withAlpha (ps.alpha * 0.45f), ps.p[2].x, ps.p[2].y, false);
            g.setGradientFill (glassFace);
            g.fillPath (tri);

            // Острая хрустальная кромка осколка
            g.setColour (juce::Colours::white.withAlpha (juce::jlimit (0.15f, 0.92f, ps.brightness * 1.1f * ease)));
            g.strokePath (tri, juce::PathStrokeType (1.1f));
        }
    }
    // =========================================================================
    // ОТРИСОВКА РЕЖИМА 2: СПИРАЛИ, КРИВЫЕ, ЗВЕЗДЫ, СЕРДЕЧКИ, КОТИКИ И КРЕСТЫ
    // =========================================================================
    else if (currentMode == 1)
    {
        for (const auto& sg : sigils)
        {
            float alpha = std::sin (sg.life * juce::MathConstants<float>::pi) * ease;
            juce::Colour mainCol = sg.colour.withAlpha (alpha);
            juce::Colour glowCol = sg.colour.withAlpha (alpha * 0.25f);

            juce::Graphics::ScopedSaveState state (g);
            g.addTransform (juce::AffineTransform::rotation (sg.rotation, sg.x, sg.y));

            float r = sg.size * 0.5f;

            if (sg.shapeType == 0)
            {
                // 0. Резкая угловатая спираль (полигональная)
                juce::Path spiral;
                const int segs = 18;
                for (int i = 0; i <= segs; ++i)
                {
                    float frac = static_cast<float> (i) / segs;
                    float a = frac * juce::MathConstants<float>::twoPi * 2.5f;
                    float sr = r * frac;
                    float px = sg.x + std::cos (a) * sr;
                    float py = sg.y + std::sin (a) * sr;
                    if (i == 0) spiral.startNewSubPath (px, py);
                    else        spiral.lineTo (px, py);
                }
                g.setColour (glowCol);
                g.strokePath (spiral, juce::PathStrokeType (4.0f));
                g.setColour (mainCol);
                g.strokePath (spiral, juce::PathStrokeType (1.8f));
            }
            else if (sg.shapeType == 1)
            {
                // 1. Кривая экспрессивная линия (зигзаг-волна)
                juce::Path squiggle;
                for (int i = -4; i <= 4; ++i)
                {
                    float frac = static_cast<float> (i) / 4.0f;
                    float px = sg.x + frac * r * 1.3f;
                    float py = sg.y + std::sin (frac * 5.0f + sg.seed) * (r * 0.45f)
                                    + ((i % 2 == 0) ? -r * 0.18f : r * 0.18f);
                    if (i == -4) squiggle.startNewSubPath (px, py);
                    else         squiggle.lineTo (px, py);
                }
                g.setColour (mainCol);
                g.strokePath (squiggle, juce::PathStrokeType (2.2f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
            }
            else if (sg.shapeType == 2)
            {
                // 2. Острая 5-конечная звезда
                juce::Path star;
                star.addStar ({ sg.x, sg.y }, 5, r * 0.38f, r, 0.0f);
                g.setColour (glowCol);
                g.fillPath (star);
                g.setColour (mainCol);
                g.strokePath (star, juce::PathStrokeType (1.8f));
            }
            else if (sg.shapeType == 3)
            {
                // 3. Сердечко
                juce::Path heart;
                for (int i = 0; i <= 32; ++i)
                {
                    float t = (static_cast<float> (i) / 32.0f) * juce::MathConstants<float>::twoPi;
                    float hx = 16.0f * std::pow (std::sin (t), 3.0f);
                    float hy = -(13.0f * std::cos (t) - 5.0f * std::cos (2.0f * t)
                                 - 2.0f * std::cos (3.0f * t) - std::cos (4.0f * t));
                    float px = sg.x + (hx / 17.0f) * r;
                    float py = sg.y + (hy / 17.0f) * r;
                    if (i == 0) heart.startNewSubPath (px, py);
                    else        heart.lineTo (px, py);
                }
                heart.closeSubPath();
                g.setColour (glowCol);
                g.fillPath (heart);
                g.setColour (mainCol);
                g.strokePath (heart, juce::PathStrokeType (1.9f));
            }
            else if (sg.shapeType == 4)
            {
                // 4. Морда котика (контур головы с острыми ушками, глазами и усами)
                juce::Path cat;
                cat.startNewSubPath (sg.x - r * 0.72f, sg.y - r * 0.25f);
                cat.lineTo          (sg.x - r * 0.78f, sg.y - r * 0.92f); // Левое ухо
                cat.lineTo          (sg.x - r * 0.26f, sg.y - r * 0.55f);
                cat.lineTo          (sg.x + r * 0.26f, sg.y - r * 0.55f);
                cat.lineTo          (sg.x + r * 0.78f, sg.y - r * 0.92f); // Правое ухо
                cat.lineTo          (sg.x + r * 0.72f, sg.y - r * 0.25f);
                cat.quadraticTo     (sg.x + r * 0.85f, sg.y + r * 0.55f, sg.x, sg.y + r * 0.65f);
                cat.quadraticTo     (sg.x - r * 0.85f, sg.y + r * 0.55f, sg.x - r * 0.72f, sg.y - r * 0.25f);
                cat.closeSubPath();

                g.setColour (glowCol);
                g.fillPath (cat);
                g.setColour (mainCol);
                g.strokePath (cat, juce::PathStrokeType (1.8f));

                // Глаза котика
                g.fillEllipse (sg.x - r * 0.34f, sg.y - r * 0.14f, r * 0.16f, r * 0.22f);
                g.fillEllipse (sg.x + r * 0.18f, sg.y - r * 0.14f, r * 0.16f, r * 0.22f);

                // Носик и усы
                g.fillEllipse (sg.x - r * 0.07f, sg.y + r * 0.12f, r * 0.14f, r * 0.10f);
                g.drawLine (sg.x - r * 0.55f, sg.y + r * 0.14f, sg.x - r * 0.98f, sg.y + r * 0.08f, 1.2f);
                g.drawLine (sg.x - r * 0.55f, sg.y + r * 0.26f, sg.x - r * 0.95f, sg.y + r * 0.32f, 1.2f);
                g.drawLine (sg.x + r * 0.55f, sg.y + r * 0.14f, sg.x + r * 0.98f, sg.y + r * 0.08f, 1.2f);
                g.drawLine (sg.x + r * 0.55f, sg.y + r * 0.26f, sg.x + r * 0.95f, sg.y + r * 0.32f, 1.2f);
            }
            else
            {
                // 5. Готический крест
                float armW = r * 0.26f;
                juce::Path cross;
                cross.startNewSubPath (sg.x - armW * 0.5f, sg.y - r);
                cross.lineTo          (sg.x + armW * 0.5f, sg.y - r);
                cross.lineTo          (sg.x + armW * 0.5f, sg.y - r * 0.32f);
                cross.lineTo          (sg.x + r * 0.72f, sg.y - r * 0.32f);
                cross.lineTo          (sg.x + r * 0.72f, sg.y - r * 0.32f + armW);
                cross.lineTo          (sg.x + armW * 0.5f, sg.y - r * 0.32f + armW);
                cross.lineTo          (sg.x + armW * 0.5f, sg.y + r);
                cross.lineTo          (sg.x - armW * 0.5f, sg.y + r);
                cross.lineTo          (sg.x - armW * 0.5f, sg.y - r * 0.32f + armW);
                cross.lineTo          (sg.x - r * 0.72f, sg.y - r * 0.32f + armW);
                cross.lineTo          (sg.x - r * 0.72f, sg.y - r * 0.32f);
                cross.lineTo          (sg.x - armW * 0.5f, sg.y - r * 0.32f);
                cross.closeSubPath();

                g.setColour (glowCol);
                g.fillPath (cross);
                g.setColour (mainCol);
                g.strokePath (cross, juce::PathStrokeType (1.7f));
            }
        }
    }
    // =========================================================================
    // ОТРИСОВКА РЕЖИМА 3: 4 УГЛОВЫЕ БАТАРЕИ ФЕЙЕРВЕРКОВ
    // =========================================================================
    else if (currentMode == 2)
    {
        for (const auto& sp : sparks)
        {
            float a = juce::jlimit (0.0f, 1.0f, sp.life) * ease;
            g.setColour (sp.colour.withAlpha (a * 0.25f));
            g.fillEllipse (sp.x - sp.size * 2.2f, sp.y - sp.size * 2.2f, sp.size * 4.4f, sp.size * 4.4f);

            g.setColour (sp.colour.withAlpha (a));
            g.fillEllipse (sp.x - sp.size * 0.5f, sp.y - sp.size * 0.5f, sp.size, sp.size);
        }

        for (const auto& r : rockets)
        {
            for (size_t t = 1; t < r.trail.size(); ++t)
            {
                float frac = static_cast<float> (t) / r.trail.size();
                g.setColour (juce::Colour::fromHSV (r.hue, 0.7f, 1.0f, frac * 0.8f * ease));
                g.drawLine (r.trail[t - 1].x, r.trail[t - 1].y, r.trail[t].x, r.trail[t].y, 2.5f * frac);
            }
            g.setColour (juce::Colours::white.withAlpha (ease));
            g.fillEllipse (r.x - 3.0f, r.y - 3.0f, 6.0f, 6.0f);
        }

        float pad = isMiniMode ? 18.0f : 34.0f;
        float corners[4][2] = {
            { pad, topH + pad },
            { w - pad, topH + pad },
            { pad, topH + visH - pad },
            { w - pad, topH + visH - pad }
        };

        for (int i = 0; i < 4; ++i)
        {
            float gx = corners[i][0];
            float gy = corners[i][1];
            float aimAngle = std::atan2 (cy - gy, cx - gx);
            float rec = batteryRecoil[i] * 8.0f * scale;

            juce::Graphics::ScopedSaveState state (g);
            g.addTransform (juce::AffineTransform::rotation (aimAngle, gx, gy));

            for (int b = -1; b <= 1; ++b)
            {
                float bOffset = b * 7.5f * scale;
                float bLen = (28.0f - std::abs (b) * 3.0f) * scale;
                float bThick = 5.2f * scale;

                juce::ColourGradient barrelGrad (juce::Colour::fromRGB (240, 240, 245), gx, gy + bOffset - bThick * 0.5f,
                                                 juce::Colour::fromRGB (55, 55, 62), gx, gy + bOffset + bThick * 0.5f, false);
                g.setGradientFill (barrelGrad);
                g.fillRoundedRectangle (gx - rec, gy + bOffset - bThick * 0.5f, bLen, bThick, 1.5f);

                g.setColour (juce::Colours::white);
                g.fillRect (gx + bLen - 3.0f * scale - rec, gy + bOffset - bThick * 0.6f, 3.0f * scale, bThick * 1.2f);
            }

            float armorW = 22.0f * scale;
            float armorH = 26.0f * scale;
            g.setColour (juce::Colour::fromRGB (24, 24, 28));
            g.fillRoundedRectangle (gx - armorW * 0.5f, gy - armorH * 0.5f, armorW, armorH, 5.0f);
            g.setColour (juce::Colour::fromRGB (220, 220, 228));
            g.drawRoundedRectangle (gx - armorW * 0.5f, gy - armorH * 0.5f, armorW, armorH, 5.0f, 1.4f);

            g.setColour (juce::Colours::white);
            g.fillEllipse (gx - 3.0f * scale, gy - 3.0f * scale, 6.0f * scale, 6.0f * scale);
        }
    }
    // =========================================================================
    // ОТРИСОВКА РЕЖИМА 4: РЕАЛИСТИЧНАЯ СТЕНА, НАДПИСЬ "BLESS" И ДЕТАЛИЗИРОВАННЫЙ UZI
    // =========================================================================
    else
    {
        float wallX = w * 0.07f;
        float wallY = topH + visH * 0.07f;
        float wallW = w * 0.86f;
        float wallH = visH * 0.54f;

        // 1. Внутренняя ниша стены с глубокой тенью и световым ореолом за надписью BLESS
        g.setColour (juce::Colour::fromRGB (6, 6, 8));
        g.fillRoundedRectangle (wallX - 4.0f, wallY - 4.0f, wallW + 8.0f, wallH + 8.0f, 5.0f);
        g.setColour (juce::Colour::fromRGB (160, 160, 170).withAlpha (0.45f));
        g.drawRoundedRectangle (wallX - 4.0f, wallY - 4.0f, wallW + 8.0f, wallH + 8.0f, 5.0f, 1.2f);

        // 2. Реалистичная монохромная кирпичная кладка с фактурой и швами раствора
        for (const auto& b : bricks)
        {
            float bx = wallX + b.normX * wallW;
            float by = wallY + b.normY * wallH;
            float bw = b.normW * wallW;
            float bh = b.normH * wallH;

            if (b.damage >= 1.0f && b.isLetterBless)
            {
                // Выбитый кирпич открывает объемную светящуюся букву "BLESS"
                g.setColour (juce::Colours::white.withAlpha ((0.22f + high * 0.35f) * ease));
                g.fillRect (bx - 2.0f, by - 2.0f, bw + 4.0f, bh + 4.0f);

                juce::ColourGradient blessGlow (juce::Colours::white.withAlpha (ease), bx, by,
                                                juce::Colour::fromRGB (195, 195, 205).withAlpha (ease), bx, by + bh, false);
                g.setGradientFill (blessGlow);
                g.fillRoundedRectangle (bx + 0.8f, by + 0.8f, bw - 1.6f, bh - 1.6f, 1.5f);
            }
            else
            {
                int baseTone = static_cast<int> (52 + b.shadeVar * 28);
                juce::Colour brickCol = juce::Colour::fromRGB (baseTone, baseTone, baseTone + 3);
                if (b.hitFlash > 0.05f)
                    brickCol = brickCol.interpolatedWith (juce::Colours::white, b.hitFlash);

                g.setColour (brickCol.withAlpha (ease));
                g.fillRect (bx, by, bw, bh);

                // Реалистичная фаска кирпича: верхний свет, нижняя тень и зерно
                g.setColour (juce::Colours::white.withAlpha (0.18f * ease));
                g.fillRect (bx, by, bw, bh * 0.20f);
                g.setColour (juce::Colours::black.withAlpha (0.48f * ease));
                g.fillRect (bx, by + bh * 0.78f, bw, bh * 0.22f);
                g.fillRect (bx + bw * 0.88f, by, bw * 0.12f, bh);
            }
        }

        // 3. Трассеры пуль
        for (const auto& tr : tracers)
        {
            g.setColour (juce::Colours::white.withAlpha (tr.life * ease));
            g.drawLine (tr.x1, tr.y1, tr.x2, tr.y2, 2.0f);
        }

        // 4. Осколки кирпича, искры и гильзы
        for (const auto& d : debris)
        {
            juce::Graphics::ScopedSaveState state (g);
            g.addTransform (juce::AffineTransform::rotation (d.rot, d.x, d.y));
            g.setColour (d.col.withAlpha (juce::jlimit (0.0f, 1.0f, d.life) * ease));

            if (d.kind == 1)
                g.fillRoundedRectangle (d.x - d.size * 0.65f, d.y - d.size * 0.25f, d.size * 1.3f, d.size * 0.5f, 1.0f);
            else if (d.kind == 2)
                g.fillEllipse (d.x - d.size * 0.3f, d.y - d.size * 0.3f, d.size * 0.6f, d.size * 0.6f);
            else
                g.fillRect (d.x - d.size * 0.5f, d.y - d.size * 0.5f, d.size, d.size);
        }

        // 5. Высокодетализированный UZI в ракурсе от первого лица
        float gunX = cx + (uziAimX - 0.5f) * (w * 0.34f);
        float gunY = topH + visH * 0.83f + uziRecoil * 8.0f * scale;
        float aimAngle = (uziAimX - 0.5f) * 0.42f;

        juce::Graphics::ScopedSaveState gunState (g);
        g.addTransform (juce::AffineTransform::rotation (aimAngle, gunX, gunY));

        // Многолучевая дульная вспышка при выстреле
        if (muzzleFlash > 0.08f)
        {
            float mfR = (18.0f + muzzleFlash * 22.0f) * scale;
            juce::Path flashStar;
            flashStar.addStar ({ gunX, gunY - 42.0f * scale }, 6, mfR * 0.3f, mfR, muzzleFlash * 0.5f);
            g.setColour (juce::Colours::white.withAlpha (muzzleFlash * 0.85f));
            g.fillPath (flashStar);
        }

        // Перфорированный кожух ствола и гайка дульного среза
        g.setColour (juce::Colour::fromRGB (75, 75, 82));
        g.fillRect (gunX - 4.5f * scale, gunY - 40.0f * scale, 9.0f * scale, 18.0f * scale);
        g.setColour (juce::Colour::fromRGB (180, 180, 190));
        g.fillRect (gunX - 5.5f * scale, gunY - 26.0f * scale, 11.0f * scale, 4.0f * scale); // Накидная гайка ствола

        // Ствольная коробка UZI с продольными штампованными ребрами жесткости
        juce::ColourGradient uziBody (juce::Colour::fromRGB (195, 195, 205), gunX - 15.0f * scale, gunY,
                                      juce::Colour::fromRGB (36, 36, 42), gunX + 15.0f * scale, gunY, false);
        uziBody.addColour (0.5, juce::Colour::fromRGB (115, 115, 125));
        g.setGradientFill (uziBody);
        g.fillRoundedRectangle (gunX - 15.0f * scale, gunY - 22.0f * scale, 30.0f * scale, 42.0f * scale, 3.5f);

        // Защитные "уши" мушки и целика
        g.setColour (juce::Colour::fromRGB (210, 210, 220));
        g.fillRect (gunX - 7.0f * scale, gunY - 21.0f * scale, 2.5f * scale, 5.0f * scale);
        g.fillRect (gunX + 4.5f * scale, gunY - 21.0f * scale, 2.5f * scale, 5.0f * scale);
        g.fillRect (gunX - 7.0f * scale, gunY + 12.0f * scale, 2.5f * scale, 5.0f * scale);
        g.fillRect (gunX + 4.5f * scale, gunY + 12.0f * scale, 2.5f * scale, 5.0f * scale);

        // Штампованные ребра жесткости на крышке ствольной коробки
        g.setColour (juce::Colour::fromRGB (20, 20, 24));
        g.fillRect (gunX - 11.0f * scale, gunY - 14.0f * scale, 22.0f * scale, 3.0f * scale);
        g.fillRect (gunX - 11.0f * scale, gunY - 8.0f * scale,  22.0f * scale, 3.0f * scale);

        // Окно выброса гильз справа
        g.setColour (juce::Colour::fromRGB (12, 12, 14));
        g.fillRect (gunX + 8.0f * scale, gunY - 4.0f * scale, 6.0f * scale, 11.0f * scale);

        // Подвижная рукоятка взведения затвора сверху (ходит назад при выстреле)
        float boltY = gunY + (-2.0f + uziRecoil * 10.0f) * scale;
        g.setColour (juce::Colours::white);
        g.fillRoundedRectangle (gunX - 5.5f * scale, boltY, 11.0f * scale, 6.5f * scale, 2.0f);

        // Длинный металлический магазин на 32 патрона снизу
        g.setColour (juce::Colour::fromRGB (28, 28, 32));
        g.fillRect (gunX - 7.5f * scale, gunY + 20.0f * scale, 15.0f * scale, 26.0f * scale);
        g.setColour (juce::Colour::fromRGB (130, 130, 140));
        g.drawRect (gunX - 7.5f * scale, gunY + 20.0f * scale, 15.0f * scale, 26.0f * scale, 1.0f);
    }

    // =========================================================================
    // МОНОХРОМНЫЙ СЕРЕБРЯНЫЙ КОРПУС Y2K LIQUID GLASS И КАЛЛИГРАФИЯ
    // =========================================================================
    if (! isMiniMode)
    {
        // Верхняя стеклянная панель
        juce::ColourGradient topGlass (juce::Colours::white.withAlpha (0.16f), 0.0f, 0.0f,
                                       juce::Colour::fromRGB (16, 16, 20).withAlpha (0.88f), 0.0f, topH, false);
        g.setGradientFill (topGlass);
        g.fillRect (0.0f, 0.0f, w, topH);

        // Нижняя дека с микшерами
        juce::ColourGradient botGlass (juce::Colour::fromRGB (16, 16, 20).withAlpha (0.92f), 0.0f, h - botH,
                                       juce::Colours::white.withAlpha (0.14f), 0.0f, h, false);
        g.setGradientFill (botGlass);
        g.fillRect (0.0f, h - botH, w, botH);

        // Хромированные разделители
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.drawHorizontalLine (static_cast<int> (topH), 0.0f, w);
        g.drawHorizontalLine (static_cast<int> (h - botH), 0.0f, w);

        // Анимированная бегущая световая точка под каждой крутилкой (визуализатор движения микшера)
        float deckX = 16.0f;
        float colW = (w - 32.0f) / 4.0f;
        for (int i = 0; i < 4; ++i)
        {
            float barX = deckX + i * colW + 14.0f;
            float barW = colW - 28.0f;
            float barY = h - botH + 4.0f;
            g.setColour (juce::Colours::white.withAlpha (0.15f));
            g.fillRoundedRectangle (barX, barY, barW, 2.0f, 1.0f);

            float fillW = juce::jlimit (0.0f, 1.0f, smoothKnobPos[i]) * barW;
            g.setColour (juce::Colours::white.withAlpha (0.85f));
            g.fillRoundedRectangle (barX, barY, fillW, 2.0f, 1.0f);
        }

        // Тонкий монохромный мини-осциллограф в верхней шапке
        juce::Path miniScope;
        float scopeX = 212.0f;
        float scopeW = 92.0f;
        float scopeY = topH * 0.5f;
        for (int i = 0; i < 32; ++i)
        {
            float s = audioProcessor.waveform[(i * 8) % BlessMiniAudioProcessor::scopeSize].load (std::memory_order_relaxed);
            float px = scopeX + (static_cast<float> (i) / 31.0f) * scopeW;
            float py = scopeY + juce::jlimit (-12.0f, 12.0f, s * 22.0f);
            if (i == 0) miniScope.startNewSubPath (px, py);
            else        miniScope.lineTo (px, py);
        }
        g.setColour (juce::Colours::white.withAlpha (0.82f));
        g.strokePath (miniScope, juce::PathStrokeType (1.3f));

        // Каллиграфический логотип "blessmini"
        g.setFont (makeCalligraphy (19.0f, true));
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawText ("blessmini", 312, 13, 98, 26, juce::Justification::centred);
        g.setColour (juce::Colours::white);
        g.drawText ("blessmini", 311, 12, 98, 26, juce::Justification::centred);
    }

    // Вспышка перехода при переключении режима
    if (modeTransitionAnim < 1.0f)
    {
        float flashAlpha = (1.0f - modeTransitionAnim) * 0.22f;
        g.setColour (juce::Colours::white.withAlpha (flashAlpha));
        g.fillRect (0.0f, topH, w, visH);
    }

    // Полированная серебряная рамка и угловые заклепки
    g.setColour (juce::Colours::white.withAlpha (0.78f));
    g.drawRect (bounds.reduced (0.5f), 1.8f);

    float rivetOffset = 6.5f;
    float rivets[4][2] = {
        { rivetOffset, rivetOffset },
        { w - rivetOffset, rivetOffset },
        { rivetOffset, h - rivetOffset },
        { w - rivetOffset, h - rivetOffset }
    };
    for (auto& rv : rivets)
    {
        g.setColour (juce::Colours::white);
        g.fillEllipse (rv[0] - 2.0f, rv[1] - 2.0f, 4.0f, 4.0f);
    }
}

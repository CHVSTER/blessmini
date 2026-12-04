#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

void Y2KLiquidLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                             juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour (juce::Colour::fromRGB (180, 225, 255).withAlpha (0.14f));
    g.fillEllipse (centre.x - radius - 2.0f, centre.y - radius - 2.0f, (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f);

    juce::ColourGradient chromeRim (juce::Colour::fromRGB (255, 255, 255), centre.x - radius, centre.y - radius,
                                    juce::Colour::fromRGB (65, 78, 98), centre.x + radius, centre.y + radius, false);
    chromeRim.addColour (0.35, juce::Colour::fromRGB (195, 212, 232));
    chromeRim.addColour (0.65, juce::Colour::fromRGB (110, 126, 150));
    chromeRim.addColour (0.85, juce::Colour::fromRGB (235, 245, 255));
    g.setGradientFill (chromeRim);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    float innerR = radius * 0.72f;
    juce::ColourGradient glassGrad (juce::Colour::fromRGB (35, 45, 65), centre.x, centre.y - innerR,
                                    juce::Colour::fromRGB (10, 14, 22), centre.x, centre.y + innerR, false);
    g.setGradientFill (glassGrad);
    g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);

    g.setColour (juce::Colours::white.withAlpha (0.38f));
    g.fillEllipse (centre.x - innerR * 0.65f, centre.y - innerR * 0.82f, innerR * 1.3f, innerR * 0.65f);

    juce::Path valueArc;
    valueArc.addCentredArc (centre.x, centre.y, radius * 0.86f, radius * 0.86f,
                            0.0f, rotaryStartAngle, angle, true);
    g.setColour (juce::Colour::fromRGB (0, 245, 255));
    g.strokePath (valueArc, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.8f, -innerR + 1.5f, 3.6f, innerR * 0.58f, 1.8f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (juce::Colours::white);
    g.fillPath (pointer);
}

void Y2KLiquidLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                 const juce::Colour&,
                                                 bool isHighlighted, bool isDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    float corner = bounds.getHeight() * 0.45f;

    juce::ColourGradient glassBtn (juce::Colour::fromRGB (235, 244, 255).withAlpha (isHighlighted ? 0.45f : 0.30f),
                                   0.0f, bounds.getY(),
                                   juce::Colour::fromRGB (95, 115, 145).withAlpha (isDown ? 0.55f : 0.35f),
                                   0.0f, bounds.getBottom(), false);
    g.setGradientFill (glassBtn);
    g.fillRoundedRectangle (bounds, corner);

    auto gloss = bounds.reduced (2.0f, 1.5f);
    gloss.setHeight (gloss.getHeight() * 0.45f);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.fillRoundedRectangle (gloss, corner * 0.7f);

    g.setColour (juce::Colour::fromRGB (210, 230, 255).withAlpha (0.8f));
    g.drawRoundedRectangle (bounds, corner, 1.2f);
}

BlessMiniAudioProcessorEditor::BlessMiniAudioProcessorEditor (BlessMiniAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&y2kLnf);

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
                vl.setText ((v >= 0 ? "+" : "") + juce::String (v, 1) + "st", juce::dontSendNotification);
            else if (index == 1)
                vl.setText (juce::String (static_cast<int> (v * 100)) + "%", juce::dontSendNotification);
            else
                vl.setText (juce::String (v, 2), juce::dontSendNotification);
        };
        addAndMakeVisible (s);

        l.setJustificationType (juce::Justification::centred);
        l.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::bold)));
        l.setColour (juce::Label::textColourId, juce::Colour::fromRGB (235, 245, 255));
        addAndMakeVisible (l);

        vl.setJustificationType (juce::Justification::centred);
        vl.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 9.0f, juce::Font::plain)));
        vl.setColour (juce::Label::textColourId, juce::Colour::fromRGB (0, 245, 255));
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

    miniButton.setButtonText ("MINI");
    miniButton.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (0, 245, 255));
    miniButton.onClick = [this]
    {
        isMiniMode = ! isMiniMode;
        miniButton.setButtonText (isMiniMode ? "MAX" : "MINI");
        setSize (isMiniMode ? 220 : 480, isMiniMode ? 220 : 540);
    };
    addAndMakeVisible (miniButton);

    initVoxelSphere();
    initBrickWall();
    switchMode (0);

    setSize (480, 540);
    startTimerHz (60);
}

BlessMiniAudioProcessorEditor::~BlessMiniAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void BlessMiniAudioProcessorEditor::initVoxelSphere()
{
    voxels.clear();
    const int grid = 11;
    const float spacing = 10.2f;
    const float maxR = 50.0f;

    for (int x = -grid / 2; x <= grid / 2; ++x)
    {
        for (int y = -grid / 2; y <= grid / 2; ++y)
        {
            for (int z = -grid / 2; z <= grid / 2; ++z)
            {
                float fx = x * spacing;
                float fy = y * spacing;
                float fz = z * spacing;
                float dist = std::sqrt (fx * fx + fy * fy + fz * fz);

                if (dist <= maxR && dist >= maxR * 0.45f)
                {
                    Voxel v;
                    v.hx = v.x = fx;
                    v.hy = v.y = fy;
                    v.hz = v.z = fz;
                    v.vx = v.vy = v.vz = 0.0f;
                    v.size = 8.4f;
                    v.shade = (std::abs (x * 2) + std::abs (y) + std::abs (z * 3)) % 3;
                    voxels.push_back (v);
                }
            }
        }
    }
}

void BlessMiniAudioProcessorEditor::initBrickWall()
{
    bricks.clear();
    const int cols = 25;
    const int rows = 9;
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
        float rowOffset = (r % 2 == 1) ? (bw * 0.45f) : 0.0f;
        for (int c = 0; c < cols; ++c)
        {
            Brick b;
            b.normX = c * bw + rowOffset;
            b.normY = r * bh;
            b.normW = bw * 0.94f;
            b.normH = bh * 0.88f;
            b.damage = 0.0f;
            b.hitFlash = 0.0f;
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

    const char* modeTitles[4] = {
        "01 // 3D VOXEL ORB",
        "02 // SACRED KALEIDO",
        "03 // FIREWORK BATTERY",
        "04 // UZI BLESS WALL"
    };
    modeButton.setButtonText (modeTitles[currentMode]);

    label1.setText ("VOLUME", juce::dontSendNotification);
    label2.setText ("REVERB", juce::dontSendNotification);
    label3.setText ("PITCH",  juce::dontSendNotification);

    knob1.setRange (0.0, 2.0, 0.01);
    knob2.setRange (0.0, 1.0, 0.01);
    knob3.setRange (-12.0, 12.0, 0.5);

    if (currentMode == 0)
    {
        label4.setText ("SHATTER", juce::dontSendNotification);
        knob4.setRange (0.3, 3.0, 0.01);
    }
    else if (currentMode == 1)
    {
        label4.setText ("COMPLEX", juce::dontSendNotification);
        knob4.setRange (0.4, 2.8, 0.01);
        patterns.clear();
    }
    else if (currentMode == 2)
    {
        label4.setText ("BURST", juce::dontSendNotification);
        knob4.setRange (0.4, 2.8, 0.01);
        rockets.clear();
        sparks.clear();
    }
    else
    {
        label4.setText ("FIRERATE", juce::dontSendNotification);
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

    auto topBar = area.removeFromTop (48).reduced (14, 10);
    modeButton.setBounds (topBar.removeFromLeft (195));
    miniButton.setBounds (topBar.removeFromRight (64));

    auto bottomDeck = area.removeFromBottom (108).reduced (14, 8);
    int colW = bottomDeck.getWidth() / 4;

    auto layoutCol = [&] (juce::Slider& s, juce::Label& l, juce::Label& vl)
    {
        auto col = bottomDeck.removeFromLeft (colW).reduced (3, 0);
        l.setBounds (col.removeFromBottom (14));
        vl.setBounds (col.removeFromBottom (13));
        s.setBounds (col);
    };

    layoutCol (knob1, label1, valLabel1);
    layoutCol (knob2, label2, valLabel2);
    layoutCol (knob3, label3, valLabel3);
    layoutCol (knob4, label4, valLabel4);
}

void BlessMiniAudioProcessorEditor::timerCallback()
{
    float vol      = static_cast<float> (knob1.getValue());
    float rev      = static_cast<float> (knob2.getValue());
    float pitch    = static_cast<float> (knob3.getValue());
    float modeSpec = static_cast<float> (knob4.getValue());

    float sensMult = 0.85f + vol * 0.55f;
    float low  = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.8f * sensMult);
    float high = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.4f * sensMult);
    float lowDelta  = low - prevLow;
    float highDelta = high - prevHigh;

    float pitchSpeed = std::pow (2.0f, pitch / 24.0f);
    phase += (0.032f + high * 0.16f) * pitchSpeed;

    auto bounds = getLocalBounds().toFloat();
    float topH = isMiniMode ? 0.0f : 48.0f;
    float botH = isMiniMode ? 0.0f : 108.0f;
    float visW = bounds.getWidth();
    float visH = bounds.getHeight() - topH - botH;
    float cx = visW * 0.5f;
    float cy = topH + visH * 0.5f;

    if (currentMode == 0)
    {
        rotY += (0.020f + high * 0.065f) * pitchSpeed;
        rotX += (0.011f + low * 0.035f) * pitchSpeed;

        bool explode = (lowDelta > 0.12f && low > 0.25f);
        float springK = 0.042f * (1.1f - rev * 0.45f);

        for (auto& v : voxels)
        {
            if (explode && rng.nextFloat() < 0.78f)
            {
                float len = std::sqrt (v.hx * v.hx + v.hy * v.hy + v.hz * v.hz) + 0.001f;
                float impulse = (3.2f + low * 7.2f) * modeSpec * (0.65f + rng.nextFloat() * 0.7f);
                v.vx += (v.hx / len) * impulse + (rng.nextFloat() - 0.5f) * 2.5f;
                v.vy += (v.hy / len) * impulse + (rng.nextFloat() - 0.5f) * 2.5f;
                v.vz += (v.hz / len) * impulse + (rng.nextFloat() - 0.5f) * 2.5f;
            }

            v.vx = (v.vx + (v.hx - v.x) * springK) * 0.88f;
            v.vy = (v.vy + (v.hy - v.y) * springK) * 0.88f;
            v.vz = (v.vz + (v.hz - v.z) * springK) * 0.88f;

            v.x += v.vx;
            v.y += v.vy;
            v.z += v.vz;
        }
    }
    else if (currentMode == 1)
    {
        bool spawn = (lowDelta > 0.10f || highDelta > 0.10f || rng.nextFloat() < (0.14f + high * 0.35f) * modeSpec);
        if (spawn && patterns.size() < 16)
        {
            KaleidoPattern kp;
            kp.radius = (45.0f + low * 115.0f + rng.nextFloat() * 45.0f) * (isMiniMode ? 0.52f : 1.0f);
            kp.rotation = rng.nextFloat() * juce::MathConstants<float>::twoPi;
            kp.rotSpeed = (rng.nextBool() ? 1.0f : -1.0f) * (0.01f + high * 0.04f) * pitchSpeed;
            kp.petals = 5 + rng.nextInt (9);
            kp.maurerStep = 19 + rng.nextInt (65);
            kp.life = 0.01f;
            kp.hue = std::fmod (phase * 0.15f + rng.nextFloat() * 0.4f, 1.0f);
            kp.styleType = rng.nextInt (3);
            patterns.push_back (kp);
        }

        float decay = 0.016f * (1.25f - rev * 0.65f);
        for (auto it = patterns.begin(); it != patterns.end();)
        {
            it->life += decay;
            it->rotation += it->rotSpeed;
            if (it->life >= 1.0f)
                it = patterns.erase (it);
            else
                ++it;
        }
    }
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
    else
    {
        uziRecoil *= 0.72f;
        muzzleFlash *= 0.55f;
        if (shotCooldown > 0)
            shotCooldown--;

        for (auto& b : bricks)
            b.hitFlash *= 0.82f;

        float signal = std::max (low, high);
        int minDelay = juce::jmax (1, static_cast<int> (5.0f / modeSpec));

        if (signal > 0.16f && shotCooldown == 0)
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
                if (rng.nextFloat() < 0.05f)
                    initBrickWall();
            }
            else
            {
                int targetIdx = blessTargets[rng.nextInt (static_cast<int> (blessTargets.size()))];
                Brick& tb = bricks[targetIdx];
                tb.damage = 1.0f;
                tb.hitFlash = 1.0f;

                float wallX = visW * 0.08f;
                float wallY = topH + visH * 0.08f;
                float wallW = visW * 0.84f;
                float wallH = visH * 0.54f;

                float hitX = wallX + (tb.normX + tb.normW * 0.5f) * wallW;
                float hitY = wallY + (tb.normY + tb.normH * 0.5f) * wallH;

                uziAimX += (tb.normX + tb.normW * 0.5f - uziAimX) * 0.45f;
                uziAimY += (tb.normY + tb.normH * 0.5f - uziAimY) * 0.45f;

                float gunX = cx + (uziAimX - 0.5f) * (visW * 0.35f);
                float gunY = topH + visH * 0.84f;

                tracers.push_back ({ gunX, gunY - 18.0f, hitX, hitY, 1.0f });

                Debris shell;
                shell.x = gunX + 12.0f;
                shell.y = gunY - 4.0f;
                shell.vx = 2.5f + rng.nextFloat() * 3.0f;
                shell.vy = -3.5f - rng.nextFloat() * 2.5f;
                shell.rot = 0.0f;
                shell.vrot = 0.35f;
                shell.size = isMiniMode ? 3.5f : 5.5f;
                shell.life = 1.0f;
                shell.isBrassShell = true;
                shell.col = juce::Colour::fromRGB (255, 210, 60);
                debris.push_back (shell);

                for (int d = 0; d < 7; ++d)
                {
                    Debris chip;
                    chip.x = hitX;
                    chip.y = hitY;
                    chip.vx = (rng.nextFloat() - 0.5f) * 6.0f;
                    chip.vy = -1.5f - rng.nextFloat() * 3.5f;
                    chip.rot = rng.nextFloat() * 3.14f;
                    chip.vrot = (rng.nextFloat() - 0.5f) * 0.3f;
                    chip.size = (3.5f + rng.nextFloat() * 4.5f) * (isMiniMode ? 0.6f : 1.0f);
                    chip.life = 1.0f;
                    chip.isBrassShell = false;
                    chip.col = d % 2 == 0 ? juce::Colour::fromRGB (190, 75, 55) : juce::Colour::fromRGB (145, 55, 42);
                    debris.push_back (chip);
                }
            }
        }

        for (auto it = tracers.begin(); it != tracers.end();)
        {
            it->life -= 0.25f;
            if (it->life <= 0.0f) it = tracers.erase (it);
            else ++it;
        }

        for (auto it = debris.begin(); it != debris.end();)
        {
            it->x += it->vx;
            it->y += it->vy;
            it->vy += 0.25f;
            it->rot += it->vrot;
            it->life -= 0.028f;
            if (it->life <= 0.0f) it = debris.erase (it);
            else ++it;
        }
    }

    prevLow = low;
    prevHigh = high;
    repaint();
}

void BlessMiniAudioProcessorEditor::drawLiquidChromeFrame (juce::Graphics& g, juce::Rectangle<float> bounds, float low, float high)
{
    float w = bounds.getWidth();
    float h = bounds.getHeight();

    juce::ColourGradient baseChrome (juce::Colour::fromRGB (24, 30, 44), 0.0f, 0.0f,
                                     juce::Colour::fromRGB (10, 13, 20), w, h, false);
    baseChrome.addColour (0.45, juce::Colour::fromRGB (34, 42, 60));
    baseChrome.addColour (0.55, juce::Colour::fromRGB (15, 19, 29));
    g.setGradientFill (baseChrome);
    g.fillAll();

    juce::Path liquidWave;
    liquidWave.startNewSubPath (0.0f, h * 0.35f);
    liquidWave.cubicTo (w * 0.33f, h * (0.20f + low * 0.12f),
                        w * 0.66f, h * (0.55f - high * 0.12f),
                        w, h * 0.40f);
    liquidWave.lineTo (w, h);
    liquidWave.lineTo (0.0f, h);
    liquidWave.closeSubPath();

    juce::ColourGradient liquidSheen (juce::Colour::fromRGB (190, 220, 255).withAlpha (0.07f), 0.0f, h * 0.25f,
                                      juce::Colour::fromRGB (0, 245, 255).withAlpha (0.02f), w, h, false);
    g.setGradientFill (liquidSheen);
    g.fillPath (liquidWave);

    float topH = isMiniMode ? 0.0f : 48.0f;
    float botH = isMiniMode ? 0.0f : 108.0f;
    float visH = h - topH - botH;
    float cx = w * 0.5f;
    float cy = topH + visH * 0.5f;

    g.setColour (juce::Colour::fromRGB (185, 215, 250).withAlpha (0.06f));
    for (float gx = 24.0f; gx < w; gx += 32.0f)
        g.drawVerticalLine (static_cast<int> (gx), topH, topH + visH);
    for (float gy = topH + 16.0f; gy < topH + visH; gy += 32.0f)
        g.drawHorizontalLine (static_cast<int> (gy), 0.0f, w);

    g.setColour (juce::Colour::fromRGB (0, 245, 255).withAlpha (0.11f));
    float r1 = juce::jmin (w, visH) * 0.40f + low * 10.0f;
    float r2 = r1 * 0.68f;
    g.drawEllipse (cx - r1, cy - r1, r1 * 2.0f, r1 * 2.0f, 1.0f);
    g.drawEllipse (cx - r2, cy - r2, r2 * 2.0f, r2 * 2.0f, 0.8f);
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

    drawLiquidChromeFrame (g, bounds, low, high);

    float topH = isMiniMode ? 0.0f : 48.0f;
    float botH = isMiniMode ? 0.0f : 108.0f;
    float visH = h - topH - botH;
    float cx = w * 0.5f;
    float cy = topH + visH * 0.5f;
    float scale = isMiniMode ? 0.52f : 1.0f;

    if (currentMode == 0)
    {
        float coreR = (26.0f + low * 34.0f) * scale;
        juce::ColourGradient coreGrad (juce::Colour::fromRGB (0, 245, 255).withAlpha (0.75f), cx, cy,
                                       juce::Colours::transparentBlack, cx + coreR * 1.5f, cy + coreR * 1.5f, true);
        g.setGradientFill (coreGrad);
        g.fillEllipse (cx - coreR * 1.5f, cy - coreR * 1.5f, coreR * 3.0f, coreR * 3.0f);

        struct ProjVoxel { float sx, sy, depth, size; int shade; };
        std::vector<ProjVoxel> proj;
        proj.reserve (voxels.size());

        float cosY = std::cos (rotY), sinY = std::sin (rotY);
        float cosX = std::cos (rotX), sinX = std::sin (rotX);
        float fov = 270.0f;

        for (const auto& v : voxels)
        {
            float x1 = v.x * cosY - v.z * sinY;
            float z1 = v.x * sinY + v.z * cosY;
            float y2 = v.y * cosX - z1 * sinX;
            float z2 = v.y * sinX + z1 * cosX;

            float persp = fov / (fov + z2 + 135.0f);
            proj.push_back ({ cx + x1 * persp * scale * 1.48f,
                              cy + y2 * persp * scale * 1.48f,
                              z2,
                              v.size * persp * scale * 1.38f,
                              v.shade });
        }

        std::sort (proj.begin(), proj.end(), [] (const ProjVoxel& a, const ProjVoxel& b) { return a.depth > b.depth; });

        for (const auto& pv : proj)
        {
            float light = juce::jlimit (0.35f, 1.0f, 0.78f - pv.depth / 145.0f);
            juce::Colour col = pv.shade == 0 ? juce::Colour::fromRGB (215, 235, 255)
                             : pv.shade == 1 ? juce::Colour::fromRGB (0, 245, 255)
                                             : juce::Colour::fromRGB (185, 255, 40);

            float s = pv.size;
            float x = pv.sx - s * 0.5f;
            float y = pv.sy - s * 0.5f;

            g.setColour (col.withMultipliedBrightness (light));
            g.fillRect (x, y, s, s);

            g.setColour (juce::Colours::white.withAlpha (0.50f * light));
            g.fillRect (x, y, s, s * 0.25f);

            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRect (x + s * 0.78f, y, s * 0.22f, s);
            g.fillRect (x, y + s * 0.78f, s, s * 0.22f);
        }
    }
    else if (currentMode == 1)
    {
        for (const auto& kp : patterns)
        {
            float alpha = std::sin (kp.life * juce::MathConstants<float>::pi);
            float curR = kp.radius * (0.35f + kp.life * 0.75f);
            juce::Colour col1 = juce::Colour::fromHSV (kp.hue, 0.80f, 1.0f, alpha * 0.85f);
            juce::Colour col2 = juce::Colour::fromRGB (220, 240, 255).withAlpha (alpha * 0.65f);

            if (kp.styleType == 0)
            {
                juce::Path web;
                const int steps = 120;
                for (int i = 0; i <= steps; ++i)
                {
                    float k = static_cast<float> (i * kp.maurerStep) * juce::MathConstants<float>::pi / 180.0f;
                    float r = curR * std::sin (kp.petals * k);
                    float px = cx + std::cos (k + kp.rotation) * r;
                    float py = cy + std::sin (k + kp.rotation) * r;

                    if (i == 0) web.startNewSubPath (px, py);
                    else        web.lineTo (px, py);
                }
                g.setColour (col1);
                g.strokePath (web, juce::PathStrokeType (1.2f + rev * 1.2f));
            }
            else if (kp.styleType == 1)
            {
                juce::Path crown;
                const int pts = kp.petals * 12;
                for (int i = 0; i <= pts; ++i)
                {
                    float t = static_cast<float> (i) / pts * juce::MathConstants<float>::twoPi;
                    float mod = std::cos (kp.petals * t) * 0.55f + std::sin (kp.petals * 2.0f * t) * 0.45f;
                    float r = curR * (0.55f + 0.45f * mod);
                    float px = cx + std::cos (t + kp.rotation) * r;
                    float py = cy + std::sin (t + kp.rotation) * r;

                    if (i == 0) crown.startNewSubPath (px, py);
                    else        crown.lineTo (px, py);

                    if (i % 6 == 0)
                    {
                        g.setColour (col2);
                        g.fillEllipse (px - 2.2f, py - 2.2f, 4.4f, 4.4f);
                    }
                }
                crown.closeSubPath();
                g.setColour (col1);
                g.strokePath (crown, juce::PathStrokeType (1.8f));
            }
            else
            {
                for (int p = 0; p < kp.petals; ++p)
                {
                    float a = kp.rotation + (juce::MathConstants<float>::twoPi * p / kp.petals);
                    float ox = cx + std::cos (a) * (curR * 0.45f);
                    float oy = cy + std::sin (a) * (curR * 0.45f);
                    float subR = curR * 0.48f;

                    g.setColour (p % 2 == 0 ? col1 : col2);
                    g.drawEllipse (ox - subR, oy - subR, subR * 2.0f, subR * 2.0f, 1.1f);
                }
            }
        }
    }
    else if (currentMode == 2)
    {
        for (const auto& sp : sparks)
        {
            float a = juce::jlimit (0.0f, 1.0f, sp.life);
            g.setColour (sp.colour.withAlpha (a * 0.28f));
            g.fillEllipse (sp.x - sp.size * 2.2f, sp.y - sp.size * 2.2f, sp.size * 4.4f, sp.size * 4.4f);

            g.setColour (sp.colour.withAlpha (a));
            g.fillEllipse (sp.x - sp.size * 0.5f, sp.y - sp.size * 0.5f, sp.size, sp.size);
        }

        for (const auto& r : rockets)
        {
            for (size_t t = 1; t < r.trail.size(); ++t)
            {
                float frac = static_cast<float> (t) / r.trail.size();
                g.setColour (juce::Colour::fromHSV (r.hue, 0.7f, 1.0f, frac * 0.8f));
                g.drawLine (r.trail[t - 1].x, r.trail[t - 1].y, r.trail[t].x, r.trail[t].y, 2.5f * frac);
            }
            g.setColour (juce::Colours::white);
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

                juce::ColourGradient barrelGrad (juce::Colour::fromRGB (245, 250, 255), gx, gy + bOffset - bThick * 0.5f,
                                                 juce::Colour::fromRGB (85, 100, 125), gx, gy + bOffset + bThick * 0.5f, false);
                g.setGradientFill (barrelGrad);
                g.fillRoundedRectangle (gx - rec, gy + bOffset - bThick * 0.5f, bLen, bThick, 1.5f);

                g.setColour (juce::Colour::fromRGB (0, 245, 255));
                g.fillRect (gx + bLen - 3.0f * scale - rec, gy + bOffset - bThick * 0.6f, 3.0f * scale, bThick * 1.2f);
            }

            float armorW = 22.0f * scale;
            float armorH = 26.0f * scale;
            g.setColour (juce::Colour::fromRGB (35, 44, 62));
            g.fillRoundedRectangle (gx - armorW * 0.5f, gy - armorH * 0.5f, armorW, armorH, 5.0f);
            g.setColour (juce::Colour::fromRGB (210, 230, 255));
            g.drawRoundedRectangle (gx - armorW * 0.5f, gy - armorH * 0.5f, armorW, armorH, 5.0f, 1.5f);

            g.setColour (juce::Colour::fromRGB (204, 255, 0));
            g.fillEllipse (gx - 3.5f * scale, gy - 3.5f * scale, 7.0f * scale, 7.0f * scale);
        }
    }
    else
    {
        float wallX = w * 0.08f;
        float wallY = topH + visH * 0.08f;
        float wallW = w * 0.84f;
        float wallH = visH * 0.54f;

        g.setColour (juce::Colour::fromRGB (8, 12, 20));
        g.fillRoundedRectangle (wallX - 3.0f, wallY - 3.0f, wallW + 6.0f, wallH + 6.0f, 4.0f);

        for (const auto& b : bricks)
        {
            float bx = wallX + b.normX * wallW;
            float by = wallY + b.normY * wallH;
            float bw = b.normW * wallW;
            float bh = b.normH * wallH;

            if (b.damage >= 1.0f && b.isLetterBless)
            {
                g.setColour (juce::Colour::fromRGB (0, 245, 255).withAlpha (0.35f + high * 0.4f));
                g.fillRect (bx - 1.5f, by - 1.5f, bw + 3.0f, bh + 3.0f);

                g.setColour (juce::Colour::fromRGB (220, 255, 255));
                g.fillRect (bx + 1.0f, by + 1.0f, bw - 2.0f, bh - 2.0f);
            }
            else
            {
                juce::Colour brickBase = b.isLetterBless
                    ? juce::Colour::fromRGB (165, 62, 48)
                    : juce::Colour::fromRGB (130, 48, 38);

                if (b.hitFlash > 0.05f)
                    brickBase = brickBase.interpolatedWith (juce::Colours::white, b.hitFlash);

                g.setColour (brickBase);
                g.fillRect (bx, by, bw, bh);

                g.setColour (juce::Colours::white.withAlpha (0.16f));
                g.fillRect (bx, by, bw, bh * 0.22f);
                g.setColour (juce::Colours::black.withAlpha (0.35f));
                g.fillRect (bx, by + bh * 0.78f, bw, bh * 0.22f);
            }
        }

        for (const auto& tr : tracers)
        {
            g.setColour (juce::Colour::fromRGB (255, 235, 110).withAlpha (tr.life));
            g.drawLine (tr.x1, tr.y1, tr.x2, tr.y2, 2.2f);
        }

        for (const auto& d : debris)
        {
            juce::Graphics::ScopedSaveState state (g);
            g.addTransform (juce::AffineTransform::rotation (d.rot, d.x, d.y));
            g.setColour (d.col.withAlpha (juce::jlimit (0.0f, 1.0f, d.life)));

            if (d.isBrassShell)
                g.fillRect (d.x - d.size * 0.6f, d.y - d.size * 0.25f, d.size * 1.2f, d.size * 0.5f);
            else
                g.fillRect (d.x - d.size * 0.5f, d.y - d.size * 0.5f, d.size, d.size);
        }

        float gunX = cx + (uziAimX - 0.5f) * (w * 0.35f);
        float gunY = topH + visH * 0.84f + uziRecoil * 7.0f * scale;
        float aimAngle = (uziAimX - 0.5f) * 0.45f;

        juce::Graphics::ScopedSaveState gunState (g);
        g.addTransform (juce::AffineTransform::rotation (aimAngle, gunX, gunY));

        if (muzzleFlash > 0.1f)
        {
            float mfR = (16.0f + muzzleFlash * 18.0f) * scale;
            g.setColour (juce::Colour::fromRGB (255, 220, 80).withAlpha (muzzleFlash * 0.85f));
            g.fillEllipse (gunX - mfR, gunY - 34.0f * scale - mfR * 0.5f, mfR * 2.0f, mfR);
        }

        g.setColour (juce::Colour::fromRGB (95, 108, 128));
        g.fillRect (gunX - 4.0f * scale, gunY - 32.0f * scale, 8.0f * scale, 14.0f * scale);

        juce::ColourGradient uziMetal (juce::Colour::fromRGB (210, 225, 245), gunX - 14.0f * scale, gunY,
                                       juce::Colour::fromRGB (55, 65, 82), gunX + 14.0f * scale, gunY, false);
        g.setGradientFill (uziMetal);
        g.fillRoundedRectangle (gunX - 13.0f * scale, gunY - 18.0f * scale, 26.0f * scale, 36.0f * scale, 3.0f);

        g.setColour (juce::Colour::fromRGB (30, 36, 48));
        g.fillRect (gunX - 9.0f * scale, gunY - 12.0f * scale, 18.0f * scale, 4.0f * scale);
        g.fillRect (gunX - 9.0f * scale, gunY - 4.0f * scale,  18.0f * scale, 4.0f * scale);

        g.setColour (juce::Colour::fromRGB (0, 245, 255));
        g.fillRoundedRectangle (gunX - 5.0f * scale, gunY + (2.0f + uziRecoil * 8.0f) * scale, 10.0f * scale, 6.0f * scale, 2.0f);

        g.setColour (juce::Colour::fromRGB (40, 46, 58));
        g.fillRect (gunX - 7.0f * scale, gunY + 18.0f * scale, 14.0f * scale, 22.0f * scale);
    }

    if (! isMiniMode)
    {
        juce::ColourGradient topGlass (juce::Colour::fromRGB (225, 238, 255).withAlpha (0.24f), 0.0f, 0.0f,
                                       juce::Colour::fromRGB (30, 38, 54).withAlpha (0.85f), 0.0f, topH, false);
        g.setGradientFill (topGlass);
        g.fillRect (0.0f, 0.0f, w, topH);

        juce::ColourGradient botGlass (juce::Colour::fromRGB (28, 36, 52).withAlpha (0.90f), 0.0f, h - botH,
                                       juce::Colour::fromRGB (180, 205, 235).withAlpha (0.22f), 0.0f, h, false);
        g.setGradientFill (botGlass);
        g.fillRect (0.0f, h - botH, w, botH);

        g.setColour (juce::Colour::fromRGB (220, 238, 255).withAlpha (0.75f));
        g.drawHorizontalLine (static_cast<int> (topH), 0.0f, w);
        g.drawHorizontalLine (static_cast<int> (h - botH), 0.0f, w);

        juce::Path miniScope;
        float scopeX = 218.0f;
        float scopeW = 96.0f;
        float scopeY = topH * 0.5f;
        for (int i = 0; i < 32; ++i)
        {
            float s = audioProcessor.waveform[(i * 8) % BlessMiniAudioProcessor::scopeSize].load (std::memory_order_relaxed);
            float px = scopeX + (static_cast<float> (i) / 31.0f) * scopeW;
            float py = scopeY + juce::jlimit (-12.0f, 12.0f, s * 22.0f);
            if (i == 0) miniScope.startNewSubPath (px, py);
            else        miniScope.lineTo (px, py);
        }
        g.setColour (juce::Colour::fromRGB (0, 245, 255).withAlpha (0.85f));
        g.strokePath (miniScope, juce::PathStrokeType (1.4f));

        g.setColour (juce::Colour::fromRGB (240, 248, 255));
        g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::bold)));
        g.drawText ("BLESSMINI // LIQUID Y2K", 318, 14, 92, 20, juce::Justification::centred);
    }

    g.setColour (juce::Colour::fromRGB (215, 232, 255).withAlpha (0.85f));
    g.drawRect (bounds.reduced (0.5f), 2.0f);

    float rivetOffset = 6.0f;
    float rivets[4][2] = {
        { rivetOffset, rivetOffset },
        { w - rivetOffset, rivetOffset },
        { rivetOffset, h - rivetOffset },
        { w - rivetOffset, h - rivetOffset }
    };
    for (auto& rv : rivets)
    {
        g.setColour (juce::Colour::fromRGB (235, 245, 255));
        g.fillEllipse (rv[0] - 2.0f, rv[1] - 2.0f, 4.0f, 4.0f);
    }
}

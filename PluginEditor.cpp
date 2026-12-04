#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

void Y2KLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                       juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (5.0f);
    float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Внешнее хромированное кольцо Y2K
    juce::ColourGradient chromeGrad (juce::Colour::fromRGB (240, 248, 255), centre.x - radius, centre.y - radius,
                                     juce::Colour::fromRGB (70, 82, 105), centre.x + radius, centre.y + radius, false);
    chromeGrad.addColour (0.5, juce::Colour::fromRGB (165, 180, 205));
    g.setGradientFill (chromeGrad);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    // Внутренняя темная капсула
    float innerR = radius * 0.74f;
    g.setColour (juce::Colour::fromRGB (14, 17, 26));
    g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);

    // Кислотно-лаймовая дуга прогресса
    juce::Path valueArc;
    valueArc.addCentredArc (centre.x, centre.y, radius * 0.87f, radius * 0.87f,
                            0.0f, rotaryStartAngle, angle, true);
    g.setColour (juce::Colour::fromRGB (204, 255, 0));
    g.strokePath (valueArc, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Индикатор-указатель
    juce::Path pointer;
    pointer.addRoundedRectangle (-2.0f, -innerR + 2.0f, 4.0f, innerR * 0.55f, 2.0f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (juce::Colour::fromRGB (0, 240, 255));
    g.fillPath (pointer);
}

BlessMiniAudioProcessorEditor::BlessMiniAudioProcessorEditor (BlessMiniAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&y2kLnf);

    auto initKnob = [this] (juce::Slider& s, juce::Label& l, int index)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.onValueChange = [this, &s, index]
        {
            modeKnobValues[currentMode][index] = s.getValue();
        };
        addAndMakeVisible (s);

        l.setJustificationType (juce::Justification::centred);
        l.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 10.5f, juce::Font::bold));
        l.setColour (juce::Label::textColourId, juce::Colour::fromRGB (210, 230, 255));
        addAndMakeVisible (l);
    };

    initKnob (knob1, label1, 0);
    initKnob (knob2, label2, 1);
    initKnob (knob3, label3, 2);

    modeButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (20, 26, 38));
    modeButton.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (204, 255, 0));
    modeButton.onClick = [this]
    {
        switchMode ((currentMode + 1) % 4);
    };
    addAndMakeVisible (modeButton);

    miniButton.setButtonText ("MINI");
    miniButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (26, 32, 48));
    miniButton.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (0, 240, 255));
    miniButton.onClick = [this]
    {
        isMiniMode = ! isMiniMode;
        miniButton.setButtonText (isMiniMode ? "MAX" : "MINI");
        setSize (isMiniMode ? 200 : 440, isMiniMode ? 200 : 500);
    };
    addAndMakeVisible (miniButton);

    initVoxelSphere();
    switchMode (0);

    setSize (440, 500);
    startTimerHz (60);
}

BlessMiniAudioProcessorEditor::~BlessMiniAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void BlessMiniAudioProcessorEditor::initVoxelSphere()
{
    voxels.clear();
    const int grid = 9; // Сетка 9x9x9 -> формируем сферу
    const float spacing = 11.5f;
    const float maxR = 46.0f;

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

                // Оставляем оболочку и внутреннее ядро шара
                if (dist <= maxR && dist >= maxR * 0.42f)
                {
                    Voxel v;
                    v.hx = v.x = fx;
                    v.hy = v.y = fy;
                    v.hz = v.z = fz;
                    v.vx = v.vy = v.vz = 0.0f;
                    v.size = 9.0f;
                    v.shade = (std::abs (x) + std::abs (y) + std::abs (z)) % 3;
                    voxels.push_back (v);
                }
            }
        }
    }
}

void BlessMiniAudioProcessorEditor::switchMode (int newMode)
{
    currentMode = newMode;
    const char* modeTitles[4] = {
        "01 // VOXEL ORB",
        "02 // AETHER FLOW",
        "03 // CHROMA CANNONS",
        "04 // CHROME WHEEL"
    };
    modeButton.setButtonText (modeTitles[currentMode]);

    // Настройка названий и диапазонов персональных крутилок под каждый режим
    if (currentMode == 0)
    {
        label1.setText ("SENS", juce::dontSendNotification);
        label2.setText ("BLAST", juce::dontSendNotification);
        label3.setText ("MAGNET", juce::dontSendNotification);
        knob1.setRange (0.2, 3.5, 0.01);
        knob2.setRange (0.2, 3.0, 0.01);
        knob3.setRange (0.2, 2.0, 0.01);
    }
    else if (currentMode == 1)
    {
        label1.setText ("SENS", juce::dontSendNotification);
        label2.setText ("FLOW", juce::dontSendNotification);
        label3.setText ("CURL", juce::dontSendNotification);
        knob1.setRange (0.2, 3.5, 0.01);
        knob2.setRange (0.3, 2.5, 0.01);
        knob3.setRange (0.2, 3.0, 0.01);
        ribbons.clear();
    }
    else if (currentMode == 2)
    {
        label1.setText ("SENS", juce::dontSendNotification);
        label2.setText ("RATE", juce::dontSendNotification);
        label3.setText ("SPLAT", juce::dontSendNotification);
        knob1.setRange (0.2, 3.5, 0.01);
        knob2.setRange (0.3, 2.5, 0.01);
        knob3.setRange (0.4, 2.5, 0.01);
        paintDrops.clear();
    }
    else
    {
        label1.setText ("SENS", juce::dontSendNotification);
        label2.setText ("SPIKES", juce::dontSendNotification);
        label3.setText ("RPM", juce::dontSendNotification);
        knob1.setRange (0.2, 3.5, 0.01);
        knob2.setRange (0.2, 2.8, 0.01);
        knob3.setRange (0.1, 3.0, 0.01);
    }

    knob1.setValue (modeKnobValues[currentMode][0], juce::dontSendNotification);
    knob2.setValue (modeKnobValues[currentMode][1], juce::dontSendNotification);
    knob3.setValue (modeKnobValues[currentMode][2], juce::dontSendNotification);
}

void BlessMiniAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    if (isMiniMode)
    {
        knob1.setVisible (false);
        knob2.setVisible (false);
        knob3.setVisible (false);
        label1.setVisible (false);
        label2.setVisible (false);
        label3.setVisible (false);
        modeButton.setVisible (false);

        miniButton.setBounds (area.getWidth() - 48, 8, 40, 20);
        return;
    }

    knob1.setVisible (true);
    knob2.setVisible (true);
    knob3.setVisible (true);
    label1.setVisible (true);
    label2.setVisible (true);
    label3.setVisible (true);
    modeButton.setVisible (true);

    auto topBar = area.removeFromTop (42).reduced (12, 8);
    modeButton.setBounds (topBar.removeFromLeft (165));
    miniButton.setBounds (topBar.removeFromRight (62));

    auto bottomDeck = area.removeFromBottom (96).reduced (16, 8);
    int colW = bottomDeck.getWidth() / 3;

    auto c1 = bottomDeck.removeFromLeft (colW);
    label1.setBounds (c1.removeFromBottom (16));
    knob1.setBounds (c1);

    auto c2 = bottomDeck.removeFromLeft (colW);
    label2.setBounds (c2.removeFromBottom (16));
    knob2.setBounds (c2);

    auto c3 = bottomDeck;
    label3.setBounds (c3.removeFromBottom (16));
    knob3.setBounds (c3);
}

void BlessMiniAudioProcessorEditor::timerCallback()
{
    float sens = static_cast<float> (knob1.getValue());
    float param2 = static_cast<float> (knob2.getValue());
    float param3 = static_cast<float> (knob3.getValue());

    float low  = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.6f * sens);
    float high = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.2f * sens);
    float lowDelta = low - prevLow;
    float highDelta = high - prevHigh;

    phase += 0.035f + high * 0.16f;

    auto bounds = getLocalBounds().toFloat();
    float topH = isMiniMode ? 0.0f : 42.0f;
    float botH = isMiniMode ? 0.0f : 96.0f;
    float visW = bounds.getWidth();
    float visH = bounds.getHeight() - topH - botH;
    float cx = visW * 0.5f;
    float cy = topH + visH * 0.5f;

    // --- ЛОГИКА РЕЖИМА 1: 3D ВОКСЕЛЬНЫЙ ШАР (РАЗРУШЕНИЕ И СБОРКА) ---
    if (currentMode == 0)
    {
        rotY += 0.022f + high * 0.06f;
        rotX += 0.011f + low * 0.03f;

        bool triggerExplosion = (lowDelta > 0.13f && low > 0.28f);
        float springK = 0.035f * param3; // MAGNET: сила возврата кубов в шар

        for (auto& v : voxels)
        {
            if (triggerExplosion && rng.nextFloat() < 0.72f)
            {
                float len = std::sqrt (v.hx * v.hx + v.hy * v.hy + v.hz * v.hz) + 0.001f;
                float impulse = (2.8f + low * 6.5f) * param2 * (0.7f + rng.nextFloat() * 0.6f);
                v.vx += (v.hx / len) * impulse + (rng.nextFloat() - 0.5f) * 2.0f;
                v.vy += (v.hy / len) * impulse + (rng.nextFloat() - 0.5f) * 2.0f;
                v.vz += (v.hz / len) * impulse + (rng.nextFloat() - 0.5f) * 2.0f;
            }

            // Пружинное притяжение обратно к форме шара + затухание скорости
            v.vx = (v.vx + (v.hx - v.x) * springK) * 0.88f;
            v.vy = (v.vy + (v.hy - v.y) * springK) * 0.88f;
            v.vz = (v.vz + (v.hz - v.z) * springK) * 0.88f;

            v.x += v.vx;
            v.y += v.vy;
            v.z += v.vz;
        }
    }
    // --- ЛОГИКА РЕЖИМА 2: ПЛАВНЫЕ ЛИНИИ ИЗ НИОТКУДА ---
    else if (currentMode == 1)
    {
        if ((highDelta > 0.08f || lowDelta > 0.10f || rng.nextFloat() < (0.18f + high * 0.45f) * param2)
            && ribbons.size() < 42)
        {
            AetherRibbon r;
            r.angle = rng.nextFloat() * juce::MathConstants<float>::twoPi;
            r.speed = (0.025f + high * 0.05f) * param2;
            r.curveFreq = (1.5f + rng.nextFloat() * 3.0f) * param3;
            r.life = 0.01f;
            r.maxLen = (65.0f + low * 95.0f) * (isMiniMode ? 0.52f : 1.0f);
            r.hue = std::fmod (phase * 0.12f + rng.nextFloat() * 0.25f, 1.0f);
            r.thickness = 1.6f + low * 2.4f;
            ribbons.push_back (r);
        }

        for (auto it = ribbons.begin(); it != ribbons.end();)
        {
            it->life += it->speed;
            it->angle += 0.018f * param3;
            if (it->life >= 1.0f)
                it = ribbons.erase (it);
            else
                ++it;
        }
    }
    // --- ЛОГИКА РЕЖИМА 3: 4 ПУШКИ С КРАСКОЙ ---
    else if (currentMode == 2)
    {
        for (auto& rec : cannonRecoil)
            rec *= 0.82f;

        bool shoot = (lowDelta > 0.11f && low > 0.22f) || (highDelta > 0.12f && high > 0.24f)
                     || (rng.nextFloat() < (low + high) * 0.16f * param2);

        if (shoot && paintDrops.size() < 90)
        {
            int cIdx = cannonTurn % 4;
            cannonTurn++;
            cannonRecoil[cIdx] = 1.0f;

            float pad = isMiniMode ? 18.0f : 32.0f;
            float sx = (cIdx == 0 || cIdx == 2) ? pad : (visW - pad);
            float sy = (cIdx == 0 || cIdx == 1) ? (topH + pad) : (topH + visH - pad);

            float targetX = cx + (rng.nextFloat() - 0.5f) * (visW * 0.45f);
            float targetY = cy + (rng.nextFloat() - 0.5f) * (visH * 0.45f);
            float dx = targetX - sx;
            float dy = targetY - sy;
            float dist = std::sqrt (dx * dx + dy * dy) + 0.001f;
            float spd = (6.5f + low * 7.5f) * param2;

            juce::Colour palette[4] = {
                juce::Colour::fromRGB (204, 255, 0),   // Кислотный лайм
                juce::Colour::fromRGB (0, 240, 255),   // Кибер-циан
                juce::Colour::fromRGB (255, 45, 165),  // Y2K маджента
                juce::Colour::fromRGB (150, 90, 255)   // Электрик-фиолетовый
            };

            PaintDrop d;
            d.x = sx + (dx / dist) * 22.0f;
            d.y = sy + (dy / dist) * 22.0f;
            d.vx = (dx / dist) * spd;
            d.vy = (dy / dist) * spd;
            d.radius = (5.0f + low * 8.0f) * param3 * (isMiniMode ? 0.6f : 1.0f);
            d.life = 1.0f;
            d.splatted = false;
            d.colour = palette[cIdx];
            paintDrops.push_back (d);
        }

        for (auto it = paintDrops.begin(); it != paintDrops.end();)
        {
            if (! it->splatted)
            {
                it->x += it->vx;
                it->y += it->vy;
                it->vx *= 0.94f;
                it->vy *= 0.94f;

                if (std::hypot (it->vx, it->vy) < 1.6f)
                {
                    it->splatted = true;
                    it->radius *= 1.65f;
                }
            }
            else
            {
                it->y += 0.18f; // Краска медленно стекает вниз по стеклу
                it->life -= 0.014f;
            }

            if (it->life <= 0.0f)
                it = paintDrops.erase (it);
            else
                ++it;
        }
    }
    // --- ЛОГИКА РЕЖИМА 4: ХРОМИРОВАННОЕ КОЛЕСО С ШИПАМИ ---
    else
    {
        float tempoFactor = 0.4f + low * 1.4f + high * 1.1f;
        wheelAngle += 0.025f * param3 * tempoFactor;

        for (int i = 0; i < numSpikes; ++i)
        {
            int waveIdx = (i * 10) % BlessMiniAudioProcessor::scopeSize;
            float sample = std::abs (audioProcessor.waveform[waveIdx].load (std::memory_order_relaxed)) * sens;
            float beatWave = std::sin (phase * 2.5f + i * 0.7f) * 0.5f + 0.5f;
            float targetLen = (sample * 55.0f + low * 38.0f * beatWave + high * 28.0f) * param2;

            if (targetLen > spikeLengths[i])
                spikeLengths[i] += (targetLen - spikeLengths[i]) * 0.45f; // Резкий выброс шипа
            else
                spikeLengths[i] *= 0.86f; // Плавное втягивание
        }
    }

    prevLow = low;
    prevHigh = high;
    repaint();
}

void BlessMiniAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Базовый глубокий Y2K фон с металлическим градиентом
    juce::ColourGradient bgGrad (juce::Colour::fromRGB (16, 20, 32), 0.0f, 0.0f,
                                 juce::Colour::fromRGB (8, 10, 16), bounds.getWidth(), bounds.getHeight(), false);
    g.setGradientFill (bgGrad);
    g.fillAll();

    float topH = isMiniMode ? 0.0f : 42.0f;
    float botH = isMiniMode ? 0.0f : 96.0f;
    float visW = bounds.getWidth();
    float visH = bounds.getHeight() - topH - botH;
    float cx = visW * 0.5f;
    float cy = topH + visH * 0.5f;
    float scale = isMiniMode ? 0.54f : 1.0f;

    float sens = static_cast<float> (knob1.getValue());
    float low  = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.6f * sens);
    float high = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.2f * sens);

    // Y2K техническая сетка и прицельные дуги визора
    g.setColour (juce::Colour::fromRGB (0, 240, 255).withAlpha (0.07f));
    float ringR = (115.0f + low * 18.0f) * scale;
    g.drawEllipse (cx - ringR, cy - ringR, ringR * 2.0f, ringR * 2.0f, 1.0f);
    g.drawLine (16.0f, cy, visW - 16.0f, cy, 1.0f);
    g.drawLine (cx, topH + 12.0f, cx, topH + visH - 12.0f, 1.0f);

    // =========================================================================
    // РЕЖИМ 1: 3D ВОКСЕЛЬНЫЙ ШАР (РАЗРУШЕНИЕ И СБОРКА)
    // =========================================================================
    if (currentMode == 0)
    {
        struct ProjectedVoxel
        {
            float sx, sy, depth, size;
            int shade;
        };
        std::vector<ProjectedVoxel> proj;
        proj.reserve (voxels.size());

        float cosY = std::cos (rotY), sinY = std::sin (rotY);
        float cosX = std::cos (rotX), sinX = std::sin (rotX);
        float fov = 260.0f;

        for (const auto& v : voxels)
        {
            // Вращение по Y и X
            float x1 = v.x * cosY - v.z * sinY;
            float z1 = v.x * sinY + v.z * cosY;
            float y2 = v.y * cosX - z1 * sinX;
            float z2 = v.y * sinX + z1 * cosX;

            float persp = fov / (fov + z2 + 130.0f);
            ProjectedVoxel pv;
            pv.sx = cx + x1 * persp * scale * 1.45f;
            pv.sy = cy + y2 * persp * scale * 1.45f;
            pv.depth = z2;
            pv.size = v.size * persp * scale * 1.35f;
            pv.shade = v.shade;
            proj.push_back (pv);
        }

        // Сортировка от дальних вокселей к ближним (алгоритм художника)
        std::sort (proj.begin(), proj.end(), [] (const ProjectedVoxel& a, const ProjectedVoxel& b)
        {
            return a.depth > b.depth;
        });

        for (const auto& pv : proj)
        {
            float light = juce::jlimit (0.35f, 1.0f, 0.75f - pv.depth / 140.0f);
            juce::Colour baseCol = pv.shade == 0 ? juce::Colour::fromRGB (204, 255, 0)
                                 : pv.shade == 1 ? juce::Colour::fromRGB (0, 240, 255)
                                                 : juce::Colour::fromRGB (215, 228, 245);

            float s = pv.size;
            float x = pv.sx - s * 0.5f;
            float y = pv.sy - s * 0.5f;

            // Основная грань вокселя
            g.setColour (baseCol.withMultipliedBrightness (light));
            g.fillRect (x, y, s, s);

            // Объемная 3D-фаска сверху и снизу куба
            g.setColour (juce::Colours::white.withAlpha (0.35f * light));
            g.fillRect (x, y, s, s * 0.24f);
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRect (x, y + s * 0.78f, s, s * 0.22f);
        }
    }
    // =========================================================================
    // РЕЖИМ 2: ПЛАВНЫЕ ЛИНИИ ИЗ НИОТКУДА (ВЕКТОРНЫЕ КРИВЫЕ БЕЗЬЕ)
    // =========================================================================
    else if (currentMode == 1)
    {
        for (const auto& r : ribbons)
        {
            // Плавное появление из пустоты и растворение (синусоида жизни)
            float alpha = std::sin (r.life * juce::MathConstants<float>::pi);
            float distProgress = r.life * r.maxLen;

            juce::Path p;
            const int segments = 28;
            for (int i = 0; i <= segments; ++i)
            {
                float t = static_cast<float> (i) / segments;
                float curDist = distProgress * t;
                float waveOffset = std::sin (t * r.curveFreq * 3.14f + phase) * (24.0f * t * (1.0f + high));
                float a = r.angle + waveOffset * 0.025f;

                float px = cx + std::cos (a) * curDist;
                float py = cy + std::sin (a) * curDist;

                if (i == 0) p.startNewSubPath (px, py);
                else        p.lineTo (px, py);
            }

            juce::Colour lineCol = juce::Colour::fromHSV (r.hue, 0.85f, 1.0f, alpha * 0.9f);
            g.setColour (lineCol);
            g.strokePath (p, juce::PathStrokeType (r.thickness * alpha,
                          juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Светящееся ядро зарождения линий в центре
        float coreR = (8.0f + low * 18.0f) * scale;
        g.setColour (juce::Colour::fromRGB (0, 240, 255).withAlpha (0.35f));
        g.fillEllipse (cx - coreR, cy - coreR, coreR * 2.0f, coreR * 2.0f);
    }
    // =========================================================================
    // РЕЖИМ 3: 4 ПУШКИ С КРАСКОЙ ПО УГЛАМ
    // =========================================================================
    else if (currentMode == 2)
    {
        // Сначала рисуем капли и брызги краски на экране
        for (const auto& d : paintDrops)
        {
            g.setColour (d.colour.withAlpha (juce::jlimit (0.0f, 1.0f, d.life * 0.9f)));
            g.fillEllipse (d.x - d.radius, d.y - d.radius, d.radius * 2.0f, d.radius * 2.0f);

            if (d.splatted)
            {
                // Глянцевый Y2K-блик на кляксе краски
                g.setColour (juce::Colours::white.withAlpha (d.life * 0.55f));
                g.fillEllipse (d.x - d.radius * 0.45f, d.y - d.radius * 0.45f,
                               d.radius * 0.55f, d.radius * 0.35f);
            }
        }

        // Рисуем 4 хромированные пушки в углах визора
        float pad = isMiniMode ? 18.0f : 32.0f;
        float corners[4][2] = {
            { pad, topH + pad },
            { visW - pad, topH + pad },
            { pad, topH + visH - pad },
            { visW - pad, topH + visH - pad }
        };

        for (int i = 0; i < 4; ++i)
        {
            float gx = corners[i][0];
            float gy = corners[i][1];
            float angleToCenter = std::atan2 (cy - gy, cx - gx);
            float recoilOffset = cannonRecoil[i] * 7.0f * scale;

            juce::Graphics::ScopedSaveState state (g);
            g.addTransform (juce::AffineTransform::rotation (angleToCenter, gx, gy));

            // Ствол пушки с откатом
            float barrelW = 24.0f * scale;
            float barrelH = 11.0f * scale;
            g.setColour (juce::Colour::fromRGB (185, 200, 225));
            g.fillRoundedRectangle (gx - recoilOffset, gy - barrelH * 0.5f, barrelW, barrelH, 3.0f);

            // Неоновый индикатор заряда на стволе
            g.setColour (i % 2 == 0 ? juce::Colour::fromRGB (204, 255, 0) : juce::Colour::fromRGB (0, 240, 255));
            g.fillRect (gx + barrelW * 0.3f - recoilOffset, gy - 2.0f, barrelW * 0.45f, 4.0f);

            // Башня-основание пушки
            float baseR = 12.0f * scale;
            g.setColour (juce::Colour::fromRGB (35, 42, 58));
            g.fillEllipse (gx - baseR, gy - baseR, baseR * 2.0f, baseR * 2.0f);
            g.setColour (juce::Colour::fromRGB (220, 235, 255));
            g.drawEllipse (gx - baseR, gy - baseR, baseR * 2.0f, baseR * 2.0f, 1.8f);
        }
    }
    // =========================================================================
    // РЕЖИМ 4: ХРОМИРОВАННОЕ КОЛЕСО С ВЫРАСТАЮЩИМИ ШИПАМИ
    // =========================================================================
    else
    {
        float wheelR = (66.0f + low * 12.0f) * scale;

        // 1. Острые хромированные шипы, вырастающие из обода
        for (int i = 0; i < numSpikes; ++i)
        {
            float a = wheelAngle + (juce::MathConstants<float>::twoPi * i / numSpikes);
            float sLen = spikeLengths[i] * scale;
            if (sLen < 2.0f)
                continue;

            float baseWidth = 0.085f;
            float x1 = cx + std::cos (a - baseWidth) * (wheelR - 2.0f);
            float y1 = cy + std::sin (a - baseWidth) * (wheelR - 2.0f);
            float x2 = cx + std::cos (a + baseWidth) * (wheelR - 2.0f);
            float y2 = cy + std::sin (a + baseWidth) * (wheelR - 2.0f);
            float tipX = cx + std::cos (a) * (wheelR + sLen);
            float tipY = cy + std::sin (a) * (wheelR + sLen);

            juce::Path spike;
            spike.startNewSubPath (x1, y1);
            spike.lineTo (tipX, tipY);
            spike.lineTo (x2, y2);
            spike.closeSubPath();

            juce::ColourGradient spikeGrad (juce::Colour::fromRGB (245, 250, 255), x1, y1,
                                            juce::Colour::fromRGB (0, 240, 255), tipX, tipY, false);
            g.setGradientFill (spikeGrad);
            g.fillPath (spike);
        }

        // 2. Внешний хромированный обод колеса
        juce::ColourGradient rimGrad (juce::Colour::fromRGB (250, 252, 255), cx - wheelR, cy - wheelR,
                                      juce::Colour::fromRGB (75, 88, 112), cx + wheelR, cy + wheelR, false);
        rimGrad.addColour (0.45, juce::Colour::fromRGB (140, 155, 180));
        rimGrad.addColour (0.55, juce::Colour::fromRGB (255, 255, 255));
        g.setGradientFill (rimGrad);
        g.fillEllipse (cx - wheelR, cy - wheelR, wheelR * 2.0f, wheelR * 2.0f);

        // Внутренняя темная чаша диска
        float innerRimR = wheelR * 0.78f;
        g.setColour (juce::Colour::fromRGB (15, 18, 28));
        g.fillEllipse (cx - innerRimR, cy - innerRimR, innerRimR * 2.0f, innerRimR * 2.0f);

        // 3. 5 сдвоенных литых Y2K-спиц
        int spokes = 5;
        for (int s = 0; s < spokes; ++s)
        {
            float sa = wheelAngle + (juce::MathConstants<float>::twoPi * s / spokes);
            juce::Graphics::ScopedSaveState state (g);
            g.addTransform (juce::AffineTransform::rotation (sa, cx, cy));

            g.setColour (juce::Colour::fromRGB (210, 225, 245));
            g.fillRoundedRectangle (cx - 4.5f * scale, cy - innerRimR, 3.5f * scale, innerRimR, 1.5f);
            g.fillRoundedRectangle (cx + 1.0f * scale, cy - innerRimR, 3.5f * scale, innerRimR, 1.5f);
        }

        // Центральная ступица с кислотным кольцом
        float hubR = wheelR * 0.24f;
        g.setColour (juce::Colour::fromRGB (204, 255, 0));
        g.fillEllipse (cx - hubR, cy - hubR, hubR * 2.0f, hubR * 2.0f);
        g.setColour (juce::Colour::fromRGB (20, 24, 34));
        g.fillEllipse (cx - hubR * 0.55f, cy - hubR * 0.55f, hubR * 1.1f, hubR * 1.1f);
    }

    // =========================================================================
    // Y2K ХРОМИРОВАННАЯ РАМКА И ПАНЕЛИ ИНТЕРФЕЙСА
    // =========================================================================
    if (! isMiniMode)
    {
        // Верхняя плашка
        g.setColour (juce::Colour::fromRGB (20, 24, 36).withAlpha (0.92f));
        g.fillRect (0.0f, 0.0f, visW, topH);

        // Нижняя дека с ручками
        g.setColour (juce::Colour::fromRGB (18, 22, 33).withAlpha (0.95f));
        g.fillRect (0.0f, bounds.getHeight() - botH, visW, botH);

        // Хромированные разделители
        g.setColour (juce::Colour::fromRGB (120, 140, 175).withAlpha (0.55f));
        g.drawHorizontalLine (static_cast<int> (topH), 0.0f, visW);
        g.drawHorizontalLine (static_cast<int> (bounds.getHeight() - botH), 0.0f, visW);

        // Логотип BLESSMINI в стиле Y2K
        g.setColour (juce::Colour::fromRGB (225, 240, 255));
        g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::bold));
        g.drawText ("BLESSMINI // Y2K", 180, 11, 130, 20, juce::Justification::centred);
    }

    // Внешняя серебристо-неоновая окантовка корпуса
    g.setColour (juce::Colour::fromRGB (160, 180, 210).withAlpha (0.65f));
    g.drawRect (bounds.reduced (0.5f), 1.5f);
}

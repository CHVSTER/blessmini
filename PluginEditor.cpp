#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

BlessMiniAudioProcessorEditor::BlessMiniAudioProcessorEditor (BlessMiniAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto setupKnob = [this] (juce::Slider& s, juce::Label& l, const juce::String& name,
                             double minVal, double maxVal, double defVal)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRange (minVal, maxVal, 0.01);
        s.setValue (defVal);
        s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour::fromRGB (0, 255, 170));
        s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour::fromRGB (45, 48, 62));
        s.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        addAndMakeVisible (s);

        l.setText (name, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::bold));
        l.setColour (juce::Label::textColourId, juce::Colour::fromRGB (170, 180, 200));
        addAndMakeVisible (l);
    };

    setupKnob (sensSlider,    sensLabel,    "SENS",    0.2, 4.0, 1.2);
    setupKnob (shatterSlider, shatterLabel, "SHATTER", 0.0, 2.5, 1.0);
    setupKnob (pixelSlider,   pixelLabel,   "PIXEL",   3.0, 10.0, 5.0);

    styleButton.setButtonText ("01 CORE");
    styleButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (30, 34, 48));
    styleButton.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (0, 255, 170));
    styleButton.onClick = [this]
    {
        currentStyle = (currentStyle + 1) % 6;
        const char* names[6] = { "01 CORE", "02 RAIN", "03 ORBIT", "04 WAVE", "05 VORTEX", "06 GLITCH" };
        styleButton.setButtonText (names[currentStyle]);
        fragments.clear();
    };
    addAndMakeVisible (styleButton);

    miniButton.setButtonText ("MINI");
    miniButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (42, 30, 52));
    miniButton.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (255, 110, 180));
    miniButton.onClick = [this]
    {
        isMiniMode = ! isMiniMode;
        miniButton.setButtonText (isMiniMode ? "MAX" : "MINI");
        if (isMiniMode)
            setSize (190, 190);
        else
            setSize (420, 480);
    };
    addAndMakeVisible (miniButton);

    setSize (420, 480);
    startTimerHz (60);
}

void BlessMiniAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    if (isMiniMode)
    {
        sensSlider.setVisible (false);
        shatterSlider.setVisible (false);
        pixelSlider.setVisible (false);
        sensLabel.setVisible (false);
        shatterLabel.setVisible (false);
        pixelLabel.setVisible (false);
        styleButton.setVisible (false);

        miniButton.setBounds (area.getWidth() - 46, 6, 40, 20);
        return;
    }

    sensSlider.setVisible (true);
    shatterSlider.setVisible (true);
    pixelSlider.setVisible (true);
    sensLabel.setVisible (true);
    shatterLabel.setVisible (true);
    pixelLabel.setVisible (true);
    styleButton.setVisible (true);

    auto topBar = area.removeFromTop (36).reduced (8, 6);
    styleButton.setBounds (topBar.removeFromLeft (110));
    miniButton.setBounds (topBar.removeFromRight (64));

    auto bottomPanel = area.removeFromBottom (88).reduced (12, 6);
    int colW = bottomPanel.getWidth() / 3;

    auto col1 = bottomPanel.removeFromLeft (colW);
    sensLabel.setBounds (col1.removeFromBottom (16));
    sensSlider.setBounds (col1);

    auto col2 = bottomPanel.removeFromLeft (colW);
    shatterLabel.setBounds (col2.removeFromBottom (16));
    shatterSlider.setBounds (col2);

    auto col3 = bottomPanel;
    pixelLabel.setBounds (col3.removeFromBottom (16));
    pixelSlider.setBounds (col3);
}

juce::Colour BlessMiniAudioProcessorEditor::getStyleColour (int styleIdx, int variant) const
{
    switch (styleIdx)
    {
        case 0: // 01 CORE - кибер-мята и неон
            return variant == 0 ? juce::Colour::fromRGB (0, 255, 170)
                 : variant == 1 ? juce::Colour::fromRGB (0, 185, 255)
                                : juce::Colour::fromRGB (255, 255, 255);
        case 1: // 02 RAIN - матричный зеленый / лайм
            return variant == 0 ? juce::Colour::fromRGB (60, 255, 90)
                 : variant == 1 ? juce::Colour::fromRGB (20, 170, 60)
                                : juce::Colour::fromRGB (200, 255, 200);
        case 2: // 03 ORBIT - синтвейв маджента / оранж
            return variant == 0 ? juce::Colour::fromRGB (255, 55, 150)
                 : variant == 1 ? juce::Colour::fromRGB (255, 165, 40)
                                : juce::Colour::fromRGB (130, 80, 255);
        case 3: // 04 WAVE - электрик синий / голубой
            return variant == 0 ? juce::Colour::fromRGB (50, 150, 255)
                 : variant == 1 ? juce::Colour::fromRGB (120, 230, 255)
                                : juce::Colour::fromRGB (255, 230, 80);
        case 4: // 05 VORTEX - фиолетовый / ультрафиолет
            return variant == 0 ? juce::Colour::fromRGB (185, 75, 255)
                 : variant == 1 ? juce::Colour::fromRGB (255, 90, 200)
                                : juce::Colour::fromRGB (90, 240, 255);
        default: // 06 GLITCH - красный / тревожный белый
            return variant == 0 ? juce::Colour::fromRGB (255, 45, 75)
                 : variant == 1 ? juce::Colour::fromRGB (0, 245, 255)
                                : juce::Colour::fromRGB (255, 255, 255);
    }
}

void BlessMiniAudioProcessorEditor::spawnFragments (float x, float y, int count, float force, int colorType)
{
    float shatterMult = static_cast<float> (shatterSlider.getValue());
    int total = static_cast<int> (count * shatterMult);
    if (total <= 0)
        return;

    for (int i = 0; i < total; ++i)
    {
        if (fragments.size() >= 380)
            fragments.erase (fragments.begin());

        Fragment f;
        f.x = x + (rng.nextFloat() - 0.5f) * 18.0f;
        f.y = y + (rng.nextFloat() - 0.5f) * 18.0f;
        float angle = rng.nextFloat() * juce::MathConstants<float>::twoPi;
        float speed = (1.5f + rng.nextFloat() * 4.5f) * force * std::max (0.3f, shatterMult);
        f.vx = std::cos (angle) * speed;
        f.vy = std::sin (angle) * speed - 1.2f;
        f.size = static_cast<float> (pixelSlider.getValue()) * (rng.nextBool() ? 1.0f : 1.5f);
        f.life = 1.0f;
        f.colorType = colorType;
        fragments.push_back (f);
    }
}

void BlessMiniAudioProcessorEditor::drawPixelRect (juce::Graphics& g, float x, float y, float size, int pixelStep, juce::Colour col)
{
    float gx = std::floor (x / pixelStep) * pixelStep;
    float gy = std::floor (y / pixelStep) * pixelStep;
    float gs = std::max (static_cast<float> (pixelStep), std::floor (size / pixelStep) * pixelStep);

    g.setColour (col);
    g.fillRect (gx, gy, gs, gs);
}

void BlessMiniAudioProcessorEditor::timerCallback()
{
    float sens = static_cast<float> (sensSlider.getValue());
    float low  = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.5f * sens);
    float high = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.0f * sens);

    phase += 0.04f + high * 0.2f;

    auto bounds = getLocalBounds().toFloat();
    float topOffset = isMiniMode ? 0.0f : 36.0f;
    float bottomOffset = isMiniMode ? 0.0f : 88.0f;
    float cx = bounds.getCentreX();
    float cy = topOffset + (bounds.getHeight() - topOffset - bottomOffset) * 0.5f;

    // Детектор ударов (транзиентов) для откалывания кубов
    float lowDelta = low - prevLow;
    float highDelta = high - prevHigh;

    if (lowDelta > 0.12f && low > 0.25f)
    {
        spawnFragments (cx, cy, static_cast<int> (12 + low * 18), 1.0f + low, 0);
    }
    if (highDelta > 0.14f && high > 0.22f)
    {
        float rx = cx + (rng.nextFloat() - 0.5f) * 90.0f;
        float ry = cy + (rng.nextFloat() - 0.5f) * 90.0f;
        spawnFragments (rx, ry, static_cast<int> (8 + high * 14), 0.9f + high, 1);
    }

    prevLow = low;
    prevHigh = high;

    // Физика осколков кубов
    for (auto it = fragments.begin(); it != fragments.end();)
    {
        it->x += it->vx;
        it->y += it->vy;
        it->vy += 0.14f; // гравитация падения пикселей
        it->vx *= 0.97f;
        it->life -= 0.025f;

        if (it->life <= 0.0f)
            it = fragments.erase (it);
        else
            ++it;
    }

    repaint();
}

void BlessMiniAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.fillAll (juce::Colour::fromRGB (11, 12, 17));

    if (! isMiniMode)
    {
        // Панель управления снизу
        g.setColour (juce::Colour::fromRGB (18, 20, 28));
        g.fillRect (0.0f, bounds.getHeight() - 88.0f, bounds.getWidth(), 88.0f);
        g.setColour (juce::Colour::fromRGB (35, 39, 54));
        g.drawHorizontalLine (static_cast<int> (bounds.getHeight() - 88.0f), 0.0f, bounds.getWidth());
    }

    int px = static_cast<int> (pixelSlider.getValue());
    float sens = static_cast<float> (sensSlider.getValue());
    float low  = juce::jlimit (0.0f, 1.5f, audioProcessor.lowEnergy.load() * 3.5f * sens);
    float high = juce::jlimit (0.0f, 1.5f, audioProcessor.highEnergy.load() * 5.0f * sens);

    float topOffset = isMiniMode ? 0.0f : 36.0f;
    float bottomOffset = isMiniMode ? 0.0f : 88.0f;
    float visH = bounds.getHeight() - topOffset - bottomOffset;
    float cx = bounds.getCentreX();
    float cy = topOffset + visH * 0.5f;
    float scale = isMiniMode ? 0.55f : 1.0f;

    // Фоновая пиксельная сетка
    g.setColour (juce::Colour::fromRGB (22, 25, 34));
    int gridStep = px * 4;
    for (int x = 0; x < bounds.getWidth(); x += gridStep)
        g.drawVerticalLine (x, topOffset, topOffset + visH);
    for (int y = static_cast<int> (topOffset); y < topOffset + visH; y += gridStep)
        g.drawHorizontalLine (y, 0.0f, bounds.getWidth());

    // Отрисовка выбранного стиля (1 из 6)
    juce::Colour cMain = getStyleColour (currentStyle, 0);
    juce::Colour cSub  = getStyleColour (currentStyle, 1);
    juce::Colour cPeak = getStyleColour (currentStyle, 2);

    if (currentStyle == 0) // 01 CORE: разрушающийся центральный куб
    {
        float cubeSize = (54.0f + low * 75.0f) * scale;
        int blocks = 6;
        float step = cubeSize / blocks;
        float shatterGap = low * 16.0f * scale;

        for (int ix = 0; ix < blocks; ++ix)
        {
            for (int iy = 0; iy < blocks; ++iy)
            {
                float nx = (ix - (blocks - 1) * 0.5f);
                float ny = (iy - (blocks - 1) * 0.5f);
                float bx = cx + nx * (step + shatterGap * 0.35f) - step * 0.45f;
                float by = cy + ny * (step + shatterGap * 0.35f) - step * 0.45f;

                bool isEdge = (ix == 0 || iy == 0 || ix == blocks - 1 || iy == blocks - 1);
                drawPixelRect (g, bx, by, step * 0.85f, px, isEdge ? cMain : cSub);
            }
        }
    }
    else if (currentStyle == 1) // 02 RAIN: падающие колонки блоков по волне
    {
        int cols = isMiniMode ? 12 : 20;
        float colW = bounds.getWidth() / cols;
        for (int i = 0; i < cols; ++i)
        {
            int idx = (i * 11) % BlessMiniAudioProcessor::scopeSize;
            float sample = std::abs (audioProcessor.waveform[idx].load (std::memory_order_relaxed)) * sens;
            int stack = juce::jlimit (1, 14, static_cast<int> (sample * 24.0f + low * 5.0f));
            for (int b = 0; b < stack; ++b)
            {
                float bx = i * colW + colW * 0.25f;
                float by = topOffset + visH - (b + 1) * (px * 2.2f);
                drawPixelRect (g, bx, by, px * 1.8f, px, b == stack - 1 ? cPeak : cMain);
            }
        }
    }
    else if (currentStyle == 2) // 03 ORBIT: орбита из вращающихся кубов
    {
        int count = 16;
        float radius = (48.0f + low * 55.0f) * scale;
        for (int i = 0; i < count; ++i)
        {
            float a = phase + (juce::MathConstants<float>::twoPi * i / count);
            float sample = audioProcessor.waveform[(i * 15) % BlessMiniAudioProcessor::scopeSize].load() * sens;
            float r = radius + sample * 40.0f * scale;
            float bx = cx + std::cos (a) * r;
            float by = cy + std::sin (a) * r;
            drawPixelRect (g, bx, by, (10.0f + high * 12.0f) * scale, px, i % 2 == 0 ? cMain : cSub);
        }
    }
    else if (currentStyle == 3) // 04 WAVE: зеркальная пиксельная волна мелодии
    {
        int points = isMiniMode ? 24 : 44;
        float stepX = bounds.getWidth() / points;
        for (int i = 0; i < points; ++i)
        {
            int idx = (i * 5) % BlessMiniAudioProcessor::scopeSize;
            float s = audioProcessor.waveform[idx].load (std::memory_order_relaxed) * sens;
            float h = juce::jlimit (4.0f, visH * 0.45f, std::abs (s) * visH * 0.8f);
            float bx = i * stepX;
            drawPixelRect (g, bx, cy - h, stepX * 0.75f, px, cMain);
            drawPixelRect (g, bx, cy + h - px, stepX * 0.75f, px, cSub);
        }
    }
    else if (currentStyle == 4) // 05 VORTEX: спираль распадающихся пикселей
    {
        int arms = 28;
        for (int i = 0; i < arms; ++i)
        {
            float frac = static_cast<float> (i) / arms;
            float a = phase * 1.5f + frac * juce::MathConstants<float>::twoPi * 2.0f;
            float r = frac * (95.0f + low * 50.0f) * scale;
            float bx = cx + std::cos (a) * r;
            float by = cy + std::sin (a) * r;
            drawPixelRect (g, bx, by, (6.0f + high * 14.0f * (1.0f - frac)) * scale, px, frac > 0.7f ? cPeak : cMain);
        }
    }
    else // 06 GLITCH: разрушающаяся матрица со сдвигами
    {
        int rows = 10;
        float rowH = visH / rows;
        for (int r = 0; r < rows; ++r)
        {
            float s = audioProcessor.waveform[(r * 23) % BlessMiniAudioProcessor::scopeSize].load() * sens;
            float shift = s * 90.0f * scale;
            float w = (60.0f + low * 110.0f) * scale;
            drawPixelRect (g, cx - w * 0.5f + shift, topOffset + r * rowH + 4.0f, w, px, r % 2 == 0 ? cMain : cSub);
        }
    }

    // Отрисовка разлетающихся осколков кубов поверх сцены
    for (const auto& f : fragments)
    {
        juce::Colour col = getStyleColour (currentStyle, f.colorType).withAlpha (juce::jlimit (0.0f, 1.0f, f.life));
        drawPixelRect (g, f.x, f.y, f.size * f.life, px, col);
    }

    // Пиксельный заголовок в углу
    if (! isMiniMode)
    {
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::bold));
        g.drawText ("BLESSMINI // 8-BIT", 126, 8, 160, 20, juce::Justification::centred);
    }
}

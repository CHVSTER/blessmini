#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

BlessMiniAudioProcessor::BlessMiniAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

BlessMiniAudioProcessor::~BlessMiniAudioProcessor() = default;

void BlessMiniAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    lpState = 0.0f;
    envLow = 0.0f;
    envHigh = 0.0f;
    pitchWritePos = 0;
    pitchPhase = 0.0f;
    eqLowStateL = eqLowStateR = 0.0f;
    crushHoldL = crushHoldR = 0.0f;
    crushCounter = 0.0f;

    for (auto& c : combL) c.fill (0.0f);
    for (auto& c : combR) c.fill (0.0f);
    pitchBufL.fill (0.0f);
    pitchBufR.fill (0.0f);
}

void BlessMiniAudioProcessor::releaseResources() {}

void BlessMiniAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    const int   mode       = activeMode.load (std::memory_order_relaxed);
    const float vol        = paramVolume.load   (std::memory_order_relaxed);
    const float baseRev    = paramReverb.load   (std::memory_order_relaxed);
    const float pitchSemi  = paramPitch.load    (std::memory_order_relaxed);
    const float spec       = paramModeSpec.load (std::memory_order_relaxed);
    const float hitPulse   = collisionReverbPulse.load (std::memory_order_relaxed);

    const float dt = 1.0f / static_cast<float> (currentSampleRate);
    const float alphaLow = dt / (0.00106f + dt);
    const float alphaEq  = dt / (0.00045f + dt); // ~350 Hz кроссовер для EQ Tilt

    const float pitchRatio = std::pow (2.0f, pitchSemi / 12.0f);
    const float lfoRate = (1.0f - pitchRatio) * (static_cast<float> (currentSampleRate) / 1024.0f);

    const int combDelaysL[4] = { 1117, 1357, 1613, 1931 };
    const int combDelaysR[4] = { 1181, 1423, 1697, 1999 };
    const float feedback = 0.42f + baseRev * 0.42f;

    // Эффективный микс реверберации: в 3-м режиме усиливается при столкновении пуль
    float effectiveRev = baseRev;
    if (mode == 2)
        effectiveRev = juce::jlimit (0.0f, 1.0f, baseRev * 0.35f + hitPulse * spec);

    float* chL = buffer.getWritePointer (0);
    float* chR = numChannels > 1 ? buffer.getWritePointer (1) : chL;

    float maxLow = 0.0f;
    float maxHigh = 0.0f;
    int wPos = scopeWritePos.load (std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        float inL = chL[i];
        float inR = chR[i];
        float mono = 0.5f * (inL + inR);

        // 1. Анализ частот для визуализатора
        lpState += alphaLow * (mono - lpState);
        float lowSample  = lpState;
        float highSample = mono - lpState;

        float absLow  = std::abs (lowSample);
        float absHigh = std::abs (highSample);
        envLow  = absLow  > envLow  ? absLow  : envLow  * 0.9992f;
        envHigh = absHigh > envHigh ? absHigh : envHigh * 0.9990f;

        if (envLow  > maxLow)  maxLow  = envLow;
        if (envHigh > maxHigh) maxHigh = envHigh;

        // 2. Питч-шифтер
        pitchBufL[pitchWritePos] = inL;
        pitchBufR[pitchWritePos] = inR;

        float pL = inL;
        float pR = inR;

        if (std::abs (pitchSemi) > 0.05f)
        {
            float p1 = pitchPhase;
            float p2 = pitchPhase + 0.5f;
            if (p2 >= 1.0f) p2 -= 1.0f;

            float d1 = p1 * 1024.0f;
            float d2 = p2 * 1024.0f;

            float w1 = 1.0f - std::abs (2.0f * p1 - 1.0f);
            float w2 = 1.0f - std::abs (2.0f * p2 - 1.0f);

            int idx1 = (pitchWritePos - static_cast<int> (d1) + pitchBufSize) & (pitchBufSize - 1);
            int idx2 = (pitchWritePos - static_cast<int> (d2) + pitchBufSize) & (pitchBufSize - 1);

            pL = pitchBufL[idx1] * w1 + pitchBufL[idx2] * w2;
            pR = pitchBufR[idx1] * w1 + pitchBufR[idx2] * w2;

            pitchPhase += lfoRate * dt;
            while (pitchPhase >= 1.0f) pitchPhase -= 1.0f;
            while (pitchPhase < 0.0f)  pitchPhase += 1.0f;
        }

        pitchWritePos = (pitchWritePos + 1) & (pitchBufSize - 1);

        // 3. Уникальная DSP-обработка для выбранного режима
        float fxL = pL;
        float fxR = pR;

        if (mode == 0)
        {
            // Режим 1: EQ Tilt (-1 = Bass Boost / Dark, +1 = Treble Boost / Crystal)
            eqLowStateL += alphaEq * (fxL - eqLowStateL);
            eqLowStateR += alphaEq * (fxR - eqLowStateR);
            float hiL = fxL - eqLowStateL;
            float hiR = fxR - eqLowStateR;

            float lowGain  = std::pow (10.0f, (-spec * 9.0f) / 20.0f);
            float highGain = std::pow (10.0f, ( spec * 9.0f) / 20.0f);

            fxL = eqLowStateL * lowGain + hiL * highGain;
            fxR = eqLowStateR * lowGain + hiR * highGain;
        }
        else if (mode == 1)
        {
            // Режим 2: Bitcrusher (spec: 0..1)
            if (spec > 0.01f)
            {
                float stepHold = 1.0f + spec * spec * 28.0f; // Даунсэмплинг до ~1.5 кГц
                crushCounter += 1.0f;
                if (crushCounter >= stepHold)
                {
                    crushCounter -= stepHold;
                    float bits = 16.0f - spec * 12.2f; // От 16 бит до 3.8 бит
                    float levels = std::pow (2.0f, bits);
                    crushHoldL = std::round (fxL * levels) / levels;
                    crushHoldR = std::round (fxR * levels) / levels;
                }
                fxL = crushHoldL;
                fxR = crushHoldR;
            }
        }
        else if (mode == 3)
        {
            // Режим 4: Distortion (spec: 0..1)
            if (spec > 0.01f)
            {
                float drive = 1.0f + spec * 16.0f;
                float norm  = 1.0f / std::tanh (drive);
                fxL = std::tanh (fxL * drive) * norm;
                fxR = std::tanh (fxR * drive) * norm;
            }
        }

        // 4. Стерео реверберация
        float wetL = 0.0f;
        float wetR = 0.0f;

        if (effectiveRev > 0.001f)
        {
            for (int c = 0; c < 4; ++c)
            {
                int iL = combIdx[c] % combDelaysL[c];
                int iR = combIdx[c] % combDelaysR[c];

                float yL = combL[c][iL];
                float yR = combR[c][iR];

                combL[c][iL] = fxL + yL * feedback;
                combR[c][iR] = fxR + yR * feedback;

                wetL += yL;
                wetR += yR;
                combIdx[c]++;
            }
            wetL *= 0.25f;
            wetR *= 0.25f;
        }

        float outL = (fxL * (1.0f - effectiveRev * 0.45f) + wetL * effectiveRev) * vol;
        float outR = (fxR * (1.0f - effectiveRev * 0.45f) + wetR * effectiveRev) * vol;

        chL[i] = outL;
        if (numChannels > 1)
            chR[i] = outR;

        if ((i & 3) == 0)
        {
            waveform[wPos].store (0.5f * (outL + outR), std::memory_order_relaxed);
            wPos = (wPos + 1) % scopeSize;
        }
    }

    scopeWritePos.store (wPos, std::memory_order_relaxed);
    lowEnergy.store  (maxLow,  std::memory_order_relaxed);
    highEnergy.store (maxHigh, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* BlessMiniAudioProcessor::createEditor()
{
    return new BlessMiniAudioProcessorEditor (*this);
}

void BlessMiniAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream (destData, true);
    stream.writeInt (activeMode.load());
    stream.writeFloat (paramVolume.load());
    stream.writeFloat (paramReverb.load());
    stream.writeFloat (paramPitch.load());
    stream.writeFloat (paramModeSpec.load());
}

void BlessMiniAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::MemoryInputStream stream (data, static_cast<size_t> (sizeInBytes), false);
    if (sizeInBytes >= 20)
    {
        activeMode.store (stream.readInt());
        paramVolume.store (stream.readFloat());
        paramReverb.store (stream.readFloat());
        paramPitch.store (stream.readFloat());
        paramModeSpec.store (stream.readFloat());
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BlessMiniAudioProcessor();
}

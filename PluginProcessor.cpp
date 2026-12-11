#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

static inline float fastTanh (float x) noexcept
{
    if (x < -3.0f) return -1.0f;
    if (x >  3.0f) return  1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

juce::AudioProcessorValueTreeState::ParameterLayout BlessMiniAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "volume",   1 }, "Volume",      juce::NormalisableRange<float> (0.0f, 2.0f, 0.01f),   1.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "space",    1 }, "Space",       juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),   0.25f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "pitch",    1 }, "Pitch",       juce::NormalisableRange<float> (-12.0f, 12.0f, 0.5f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "modespec", 1 }, "Mode FX",     juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),   0.45f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode",     1 }, "Active Mode", juce::StringArray { "I. Glass Prism", "II. Singularity", "III. Sky Clash", "IV. Uzi Wall", "V. Media Deck" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { "submode",  1 }, "Sub-Mode",    0, 5, 0));
    return { params.begin(), params.end() };
}

BlessMiniAudioProcessor::BlessMiniAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

BlessMiniAudioProcessor::~BlessMiniAudioProcessor() = default;

void BlessMiniAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    lpState = envLow = envHigh = 0.0f;
    warmLpL = warmLpR = 0.0f;
    phaserStateL = phaserStateR = 0.0f;
    pitchWritePos = 0; pitchPhase = 0.0f; pullLfoPhase = 0.0f;
    for (auto& c : combL) c.fill (0.0f);
    for (auto& c : combR) c.fill (0.0f);
    pitchBufL.fill (0.0f); pitchBufR.fill (0.0f);
}

void BlessMiniAudioProcessor::releaseResources() {}

void BlessMiniAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0) return;

    const int   mode      = static_cast<int> (apvts.getRawParameterValue ("mode")->load (std::memory_order_relaxed));
    const float vol       = apvts.getRawParameterValue ("volume")->load (std::memory_order_relaxed);
    const float baseRev   = apvts.getRawParameterValue ("space")->load (std::memory_order_relaxed);
    const float pitchSemi = apvts.getRawParameterValue ("pitch")->load (std::memory_order_relaxed);
    const float spec      = apvts.getRawParameterValue ("modespec")->load (std::memory_order_relaxed);
    const float timePulse = collisionTimePulse.load (std::memory_order_relaxed);

    const float dt = 1.0f / static_cast<float> (currentSampleRate);
    const float alphaLow = dt / (0.00106f + dt);

    // Mode 1 (Singularity): Black hole gravitational pitch pull down
    float effectivePitch = pitchSemi;
    if (mode == 1 && spec > 0.01f)
        effectivePitch -= spec * spec * 2.2f;
    else if (mode == 2 && timePulse > 0.01f)
        effectivePitch -= timePulse * spec * 10.0f;

    const bool  hasPitch   = std::abs (effectivePitch) > 0.05f;
    const float pitchRatio = hasPitch ? std::pow (2.0f, effectivePitch / 12.0f) : 1.0f;
    const float lfoStep    = (1.0f - pitchRatio) * (static_cast<float> (currentSampleRate) / 1024.0f) * dt;
    const float effectiveRev = (mode == 0) ? juce::jlimit (0.0f, 1.0f, baseRev * 0.35f + spec * 0.85f) : baseRev;
    const bool  hasReverb  = effectiveRev > 0.001f;

    // Mode 1 (Singularity): Warm analog suction (warmth + low-end velvet + vacuum compression)
    const float warmDrive  = 1.0f + spec * 5.2f;
    const float warmNorm   = (mode == 1 && spec > 0.01f) ? (1.0f / fastTanh (warmDrive)) : 1.0f;
    const float warmCutoff = juce::jlimit (0.06f, 0.96f, 0.92f - spec * 0.78f);
    const float pullStep   = (1.2f + spec * 3.5f) * dt;

    // Mode 2 (Sky Clash): Time fade
    const float fadeGain = (mode == 2) ? (1.0f - juce::jlimit (0.0f, 0.88f, timePulse * spec * 0.85f)) : 1.0f;

    // Mode 3 (Uzi Wall): Hard distortion
    const float distDrive = 1.0f + spec * 18.0f;
    const float distNorm  = (mode == 3 && spec > 0.01f) ? (1.0f / fastTanh (distDrive)) : 1.0f;

    const int combDelaysL[4] = { 1117, 1357, 1613, 1931 };
    const int combDelaysR[4] = { 1181, 1423, 1697, 1999 };
    const float feedback = 0.42f + effectiveRev * 0.44f;
    const float dryMix = (1.0f - effectiveRev * 0.45f) * vol;
    const float wetMix = effectiveRev * vol * 0.25f;

    float* chL = buffer.getWritePointer (0);
    float* chR = numChannels > 1 ? buffer.getWritePointer (1) : chL;
    float maxLow = 0.0f, maxHigh = 0.0f;
    int wPos = scopeWritePos.load (std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        float inL = chL[i], inR = chR[i], mono = 0.5f * (inL + inR);
        lpState += alphaLow * (mono - lpState);
        float absLow = std::abs (lpState), absHigh = std::abs (mono - lpState);
        envLow  = absLow  > envLow  ? absLow  : envLow  * 0.9992f;
        envHigh = absHigh > envHigh ? absHigh : envHigh * 0.9990f;
        if (envLow  > maxLow)  maxLow  = envLow;
        if (envHigh > maxHigh) maxHigh = envHigh;

        pitchBufL[pitchWritePos] = inL;
        pitchBufR[pitchWritePos] = inR;
        float fxL = inL, fxR = inR;

        if (hasPitch)
        {
            float p1 = pitchPhase, p2 = pitchPhase + 0.5f;
            if (p2 >= 1.0f) p2 -= 1.0f;
            float w1 = 1.0f - std::abs (2.0f * p1 - 1.0f);
            float w2 = 1.0f - std::abs (2.0f * p2 - 1.0f);
            int idx1 = (pitchWritePos - static_cast<int> (p1 * 1024.0f) + pitchBufSize) & (pitchBufSize - 1);
            int idx2 = (pitchWritePos - static_cast<int> (p2 * 1024.0f) + pitchBufSize) & (pitchBufSize - 1);
            fxL = pitchBufL[idx1] * w1 + pitchBufL[idx2] * w2;
            fxR = pitchBufR[idx1] * w1 + pitchBufR[idx2] * w2;
            pitchPhase += lfoStep;
            if (pitchPhase >= 1.0f) pitchPhase -= 1.0f;
            else if (pitchPhase < 0.0f) pitchPhase += 1.0f;
        }
        pitchWritePos = (pitchWritePos + 1) & (pitchBufSize - 1);

        if (mode == 1 && spec > 0.01f)
        {
            // Gravitational suction: pulls stereo image inward + warm velvet filter + tube saturation
            pullLfoPhase += pullStep;
            if (pullLfoPhase >= 1.0f) pullLfoPhase -= 1.0f;
            float vortexMod = 1.0f - spec * 0.14f * (0.5f + 0.5f * std::sin (pullLfoPhase * 6.28318f));

            float mid  = 0.5f * (fxL + fxR);
            float side = 0.5f * (fxL - fxR) * (1.0f - spec * 0.55f); // Sucks stereo field into center singularity
            float mL = mid + side, mR = mid - side;

            warmLpL += warmCutoff * (mL - warmLpL);
            warmLpR += warmCutoff * (mR - warmLpR);

            float satL = fastTanh ((warmLpL + 0.16f * spec * warmLpL * warmLpL) * warmDrive) * warmNorm;
            float satR = fastTanh ((warmLpR + 0.16f * spec * warmLpR * warmLpR) * warmDrive) * warmNorm;

            // Gentle suction ducking at extreme singularity pull
            float eventHorizonAtten = 1.0f - (spec * spec * 0.28f);
            fxL = (fxL * (1.0f - spec * 0.5f) + satL * (0.5f + spec * 0.5f)) * vortexMod * eventHorizonAtten;
            fxR = (fxR * (1.0f - spec * 0.5f) + satR * (0.5f + spec * 0.5f)) * vortexMod * eventHorizonAtten;
        }
        else if (mode == 2)
        {
            fxL *= fadeGain; fxR *= fadeGain;
        }
        else if (mode == 3 && spec > 0.01f)
        {
            fxL = fastTanh (fxL * distDrive) * distNorm;
            fxR = fastTanh (fxR * distDrive) * distNorm;
        }

        float outL = fxL * dryMix, outR = fxR * dryMix;
        if (hasReverb)
        {
            float wetL = 0.0f, wetR = 0.0f;
            for (int c = 0; c < 4; ++c)
            {
                int iL = combIdx[c] % combDelaysL[c], iR = combIdx[c] % combDelaysR[c];
                float yL = combL[c][iL], yR = combR[c][iR];
                combL[c][iL] = fxL + yL * feedback;
                combR[c][iR] = fxR + yR * feedback;
                wetL += yL; wetR += yR;
                combIdx[c]++;
            }
            outL += wetL * wetMix;
            outR += wetR * wetMix;
        }

        chL[i] = outL;
        if (numChannels > 1) chR[i] = outR;

        if ((i & 7) == 0)
        {
            waveform[wPos].store (0.5f * (outL + outR), std::memory_order_relaxed);
            wPos = (wPos + 1) % scopeSize;
        }
    }

    scopeWritePos.store (wPos, std::memory_order_relaxed);
    lowEnergy.store (maxLow, std::memory_order_relaxed);
    highEnergy.store (maxHigh, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* BlessMiniAudioProcessor::createEditor() { return new BlessMiniAudioProcessorEditor (*this); }

void BlessMiniAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("customWallText", customWallText, nullptr);
    state.setProperty ("savedVideoPath", savedVideoPath, nullptr);
    state.setProperty ("uiThemeIndex", uiThemeIndex, nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void BlessMiniAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        apvts.replaceState (tree);
        customWallText = tree.getProperty ("customWallText", "BLESSOUT").toString();
        savedVideoPath = tree.getProperty ("savedVideoPath", "").toString();
        uiThemeIndex = (int) tree.getProperty ("uiThemeIndex", 0);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BlessMiniAudioProcessor(); }

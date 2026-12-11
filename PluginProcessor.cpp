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

static inline float nextWhiteNoise (uint32_t& seed) noexcept
{
    seed = seed * 1664525u + 1013904223u;
    return ((float) (seed >> 9) / 4194304.0f) - 1.0f;
}

juce::AudioProcessorValueTreeState::ParameterLayout BlessMiniAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "volume",   1 }, "Output",      juce::NormalisableRange<float> (0.0f, 2.0f, 0.01f), 1.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "modespec", 1 }, "Mode FX",     juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.45f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode",     1 }, "Active Mode", juce::StringArray { "I. Glass Prism", "II. Singularity", "III. Pocket Phone", "IV. Uzi Wall", "V. Video Deck" }, 0));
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
    softSatLpL = softSatLpR = 0.0f;
    phoneLpL = phoneLpR = 0.0f;
    phoneHpL = phoneHpR = 0.0f;
    modPhase = 0.0f;
    modWritePos = 0;
    for (auto& c : combL) c.fill (0.0f);
    for (auto& c : combR) c.fill (0.0f);
    modBufL.fill (0.0f);
    modBufR.fill (0.0f);
}

void BlessMiniAudioProcessor::releaseResources() {}

void BlessMiniAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0) return;

    const int   mode    = static_cast<int> (apvts.getRawParameterValue ("mode")->load (std::memory_order_relaxed));
    const int   subMode = static_cast<int> (apvts.getRawParameterValue ("submode")->load (std::memory_order_relaxed));
    const float vol     = apvts.getRawParameterValue ("volume")->load (std::memory_order_relaxed);
    const float spec    = apvts.getRawParameterValue ("modespec")->load (std::memory_order_relaxed);

    const float dt = 1.0f / static_cast<float> (currentSampleRate);
    const float alphaLow = dt / (0.00106f + dt);

    // Mode 0 (Glass Prism): Crystalline Reverb controlled by Mode FX
    const float prismRev = (mode == 0) ? (0.12f + spec * 0.85f) : ((mode == 2 && subMode == 3) ? (0.18f + spec * 0.42f) : 0.0f);
    const bool  hasReverb = prismRev > 0.001f;

    // Mode 1 (Singularity): Soft Warm Saturation + Gentle Gravitational Pull
    const float softDrive = 1.0f + spec * 3.8f;
    const float softNorm  = (mode == 1 && spec > 0.01f) ? (1.0f / fastTanh (softDrive)) : 1.0f;
    const float softWarmLp = juce::jlimit (0.14f, 0.96f, 0.94f - spec * 0.65f);

    // Mode 3 (Uzi Wall): Hard Distortion
    const float distDrive = 1.0f + spec * 18.0f;
    const float distNorm  = (mode == 3 && spec > 0.01f) ? (1.0f / fastTanh (distDrive)) : 1.0f;

    const int combDelaysL[4] = { 1117, 1357, 1613, 1931 };
    const int combDelaysR[4] = { 1181, 1423, 1697, 1999 };
    const float feedback = 0.44f + prismRev * 0.44f;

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

        float fxL = inL, fxR = inR;

        if (mode == 1 && spec > 0.005f)
        {
            // Soft Saturation + Velvet Silk Roll-off + Subtle Center Pull
            float mid  = 0.5f * (fxL + fxR);
            float side = 0.5f * (fxL - fxR) * (1.0f - spec * 0.30f);
            float sL = mid + side, sR = mid - side;

            softSatLpL += softWarmLp * (sL - softSatLpL);
            softSatLpR += softWarmLp * (sR - softSatLpR);

            // Soft tube-style even-harmonic saturation
            float satL = fastTanh ((softSatLpL + 0.14f * spec * softSatLpL * softSatLpL) * softDrive) * softNorm;
            float satR = fastTanh ((softSatLpR + 0.14f * spec * softSatLpR * softSatLpR) * softDrive) * softNorm;

            fxL = fxL * (1.0f - spec * 0.65f) + satL * (0.35f + spec * 0.65f);
            fxR = fxR * (1.0f - spec * 0.65f) + satR * (0.35f + spec * 0.65f);
        }
        else if (mode == 2)
        {
            // Pocket Phone 6 Environmental FX
            int phoneFx = subMode % 6;
            float amt = 0.25f + spec * 0.75f;
            float wn = nextWhiteNoise (noiseSeed);

            if (phoneFx == 0)
            {
                // 1. Walkie-Talkie (Bandpass 450Hz-2.8kHz + squelch grit + radio compression)
                phoneHpL += 0.07f * (fxL - phoneHpL);
                phoneHpR += 0.07f * (fxR - phoneHpR);
                float bpL = fxL - phoneHpL, bpR = fxR - phoneHpR;
                phoneLpL += 0.28f * (bpL - phoneLpL);
                phoneLpR += 0.28f * (bpR - phoneLpR);
                float grit = wn * 0.012f * amt;
                float radL = fastTanh ((phoneLpL + grit) * (2.5f + amt * 4.5f)) * 0.75f;
                float radR = fastTanh ((phoneLpR + grit) * (2.5f + amt * 4.5f)) * 0.75f;
                fxL = fxL * (1.0f - amt) + radL * amt;
                fxR = fxR * (1.0f - amt) + radR * amt;
            }
            else if (phoneFx == 1)
            {
                // 2. Underwater (Deep submerged LPF + liquid chorus modulation)
                modBufL[modWritePos] = fxL;
                modBufR[modWritePos] = fxR;
                modPhase += (0.85f + amt * 1.6f) * dt;
                if (modPhase >= 1.0f) modPhase -= 1.0f;
                float dOff = 180.0f + std::sin (modPhase * 6.28318f) * (75.0f * amt);
                int rIdx = (modWritePos - (int) dOff + modBufSize) & (modBufSize - 1);
                float subL = 0.5f * (fxL + modBufL[rIdx]);
                float subR = 0.5f * (fxR + modBufR[rIdx]);
                float cut = juce::jlimit (0.03f, 0.22f, 0.20f - amt * 0.16f);
                phoneLpL += cut * (subL - phoneLpL);
                phoneLpR += cut * (subR - phoneLpR);
                fxL = fxL * (1.0f - amt) + phoneLpL * amt * 1.35f;
                fxR = fxR * (1.0f - amt) + phoneLpR * amt * 1.35f;
            }
            else if (phoneFx == 2)
            {
                // 3. Old Vinyl (Warm saturation + dust crackles & hiss)
                float crackle = (std::abs (wn) > (0.9965f - amt * 0.004f)) ? (wn * 0.26f * amt) : (wn * 0.003f * amt);
                phoneLpL += (0.45f - amt * 0.22f) * (fxL - phoneLpL);
                phoneLpR += (0.45f - amt * 0.22f) * (fxR - phoneLpR);
                float vL = fastTanh ((phoneLpL + crackle) * (1.4f + amt * 1.6f)) * 0.88f;
                float vR = fastTanh ((phoneLpR - crackle * 0.8f) * (1.4f + amt * 1.6f)) * 0.88f;
                fxL = fxL * (1.0f - amt * 0.85f) + vL * (amt * 0.85f);
                fxR = fxR * (1.0f - amt * 0.85f) + vR * (amt * 0.85f);
            }
            else if (phoneFx == 3)
            {
                // 4. Soft Walls (Padded room damping + dense warm absorption)
                float dampCut = juce::jlimit (0.08f, 0.45f, 0.42f - amt * 0.30f);
                phoneLpL += dampCut * (fxL - phoneLpL);
                phoneLpR += dampCut * (fxR - phoneLpR);
                fxL = fxL * (1.0f - amt * 0.85f) + phoneLpL * (amt * 0.85f);
                fxR = fxR * (1.0f - amt * 0.85f) + phoneLpR * (amt * 0.85f);
            }
            else if (phoneFx == 4)
            {
                // 5. Rainy Weather (Muffled outdoor air + gentle stereo rain patter)
                phoneLpL += (0.36f - amt * 0.18f) * (fxL - phoneLpL);
                phoneLpR += (0.36f - amt * 0.18f) * (fxR - phoneLpR);
                float rainL = wn * 0.014f * amt;
                float rainR = nextWhiteNoise (noiseSeed) * 0.014f * amt;
                fxL = phoneLpL + rainL;
                fxR = phoneLpR + rainR;
            }
            else
            {
                // 6. Open Air (Wide stereo Haas air + crisp high-shelf breeze)
                modBufL[modWritePos] = fxL;
                modBufR[modWritePos] = fxR;
                int haasIdx = (modWritePos - 420 + modBufSize) & (modBufSize - 1);
                phoneHpL += 0.22f * (fxL - phoneHpL);
                phoneHpR += 0.22f * (fxR - phoneHpR);
                float airL = fxL + (fxL - phoneHpL) * 0.45f * amt + (modBufR[haasIdx] - fxL) * 0.28f * amt;
                float airR = fxR + (fxR - phoneHpR) * 0.45f * amt + (modBufL[haasIdx] - fxR) * 0.28f * amt;
                fxL = airL; fxR = airR;
            }
            modWritePos = (modWritePos + 1) & (modBufSize - 1);
        }
        else if (mode == 3 && spec > 0.01f)
        {
            fxL = fastTanh (fxL * distDrive) * distNorm;
            fxR = fastTanh (fxR * distDrive) * distNorm;
        }

        float outL = fxL * (1.0f - prismRev * 0.38f) * vol;
        float outR = fxR * (1.0f - prismRev * 0.38f) * vol;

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
            outL += wetL * prismRev * vol * 0.24f;
            outR += wetR * prismRev * vol * 0.24f;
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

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
    params.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode",     1 }, "Active Mode", juce::StringArray { "I. Glass Prism", "II. Singularity", "III. Pocket Phone", "IV. Floral Bloom", "V. Cracked Glass" }, 0));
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
    gritLpL = gritLpR = 0.0f;
    transientFastEnv = 0.0f;
    transientSlowEnv = 0.0f;
    softFadeGain = 1.0f;
    waterLpL = waterLpR = 0.0f;
    modPhase = 0.0f;
    modWritePos = 0;
    dropSpawnCounter = 0;
    for (auto& d : dropVoices) d.active = false;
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

    const float prismRev = (mode == 0) ? (0.12f + spec * 0.85f)
                         : ((mode == 2 && subMode == 3) ? (0.18f + spec * 0.42f)
                         : ((mode == 3) ? (0.08f + spec * 0.35f)
                         : ((mode == 4) ? (0.14f + spec * 0.38f) : 0.0f)));
    const bool  hasReverb = prismRev > 0.001f;

    const float softDrive  = 1.0f + spec * 3.8f;
    const float softNorm   = (mode == 1 && spec > 0.01f) ? (1.0f / fastTanh (softDrive)) : 1.0f;
    const float softWarmLp = juce::jlimit (0.14f, 0.96f, 0.94f - spec * 0.65f);

    const float fadeDecayRate = (1.6f + spec * 14.0f) * dt;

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
            float mid  = 0.5f * (fxL + fxR);
            float side = 0.5f * (fxL - fxR) * (1.0f - spec * 0.30f);
            float sL = mid + side, sR = mid - side;

            softSatLpL += softWarmLp * (sL - softSatLpL);
            softSatLpR += softWarmLp * (sR - softSatLpR);

            float satL = fastTanh ((softSatLpL + 0.14f * spec * softSatLpL * softSatLpL) * softDrive) * softNorm;
            float satR = fastTanh ((softSatLpR + 0.14f * spec * softSatLpR * softSatLpR) * softDrive) * softNorm;

            fxL = fxL * (1.0f - spec * 0.65f) + satL * (0.35f + spec * 0.65f);
            fxR = fxR * (1.0f - spec * 0.65f) + satR * (0.35f + spec * 0.65f);
        }
        else if (mode == 2)
        {
            int phoneFx = subMode % 6;
            float amt = 0.25f + spec * 0.75f;
            float wn = nextWhiteNoise (noiseSeed);

            if (phoneFx == 0)
            {
                // 1. Walkie-Talkie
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
                // 2. Underwater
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
                // 3. Soft Warm & Gritty Analog Vinyl
                gritLpL += 0.18f * (wn - gritLpL);
                float softDust = (std::abs (wn) > 0.9982f) ? (gritLpL * 0.14f * amt) : (gritLpL * 0.018f * amt);
                float warmCut = juce::jlimit (0.14f, 0.48f, 0.44f - amt * 0.26f);
                phoneLpL += warmCut * (fxL - phoneLpL);
                phoneLpR += warmCut * (fxR - phoneLpR);
                float vDrive = 1.25f + amt * 1.85f;
                float vNorm  = 1.0f / fastTanh (vDrive);
                float warmL  = fastTanh ((phoneLpL + 0.16f * phoneLpL * phoneLpL + softDust) * vDrive) * vNorm;
                float warmR  = fastTanh ((phoneLpR + 0.16f * phoneLpR * phoneLpR - softDust * 0.85f) * vDrive) * vNorm;
                fxL = fxL * (1.0f - amt * 0.88f) + warmL * (amt * 0.88f);
                fxR = fxR * (1.0f - amt * 0.88f) + warmR * (amt * 0.88f);
            }
            else if (phoneFx == 3)
            {
                // 4. Soft Walls
                float dampCut = juce::jlimit (0.08f, 0.45f, 0.42f - amt * 0.30f);
                phoneLpL += dampCut * (fxL - phoneLpL);
                phoneLpR += dampCut * (fxR - phoneLpR);
                fxL = fxL * (1.0f - amt * 0.85f) + phoneLpL * (amt * 0.85f);
                fxR = fxR * (1.0f - amt * 0.85f) + phoneLpR * (amt * 0.85f);
            }
            else if (phoneFx == 4)
            {
                // 5. Rainy Weather with Bubbling & Dripping Raindrops
                phoneLpL += (0.42f - amt * 0.18f) * (fxL - phoneLpL);
                phoneLpR += (0.42f - amt * 0.18f) * (fxR - phoneLpR);
                gritLpL += 0.14f * (wn - gritLpL);
                float rainBedL = gritLpL * 0.018f * amt;
                float rainBedR = nextWhiteNoise (noiseSeed) * 0.008f * amt;

                if (--dropSpawnCounter <= 0)
                {
                    float r1 = 0.5f + 0.5f * nextWhiteNoise (noiseSeed);
                    dropSpawnCounter = (int) (currentSampleRate * (0.035f + r1 * (0.18f - amt * 0.11f)));
                    for (auto& d : dropVoices)
                    {
                        if (! d.active)
                        {
                            float rPitch = 0.5f + 0.5f * nextWhiteNoise (noiseSeed);
                            d.active    = true;
                            d.phase     = 0.0f;
                            d.freq      = 580.0f + rPitch * 1150.0f;
                            d.freqSweep = 2600.0f + rPitch * 3400.0f;
                            d.env       = (0.055f + 0.055f * rPitch) * amt;
                            d.pan       = 0.15f + 0.70f * (0.5f + 0.5f * nextWhiteNoise (noiseSeed));
                            break;
                        }
                    }
                }

                float dropsL = 0.0f, dropsR = 0.0f;
                for (auto& d : dropVoices)
                {
                    if (! d.active) continue;
                    float sig = std::sin (d.phase * 6.2831853f) * d.env;
                    dropsL += sig * (1.0f - d.pan);
                    dropsR += sig * d.pan;
                    d.phase += d.freq * dt;
                    if (d.phase >= 1.0f) d.phase -= 1.0f;
                    d.freq  += d.freqSweep * dt;
                    d.env   *= (1.0f - 34.0f * dt);
                    if (d.env < 0.0004f) d.active = false;
                }
                fxL = phoneLpL + rainBedL + dropsL;
                fxR = phoneLpR + rainBedR + dropsR;
            }
            else
            {
                // 6. Open Air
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
            float bloomWarm  = fastTanh (fxL * (1.0f + spec * 1.4f)) / fastTanh (1.0f + spec * 1.4f);
            float bloomWarmR = fastTanh (fxR * (1.0f + spec * 1.4f)) / fastTanh (1.0f + spec * 1.4f);
            fxL = fxL * (1.0f - spec * 0.35f) + bloomWarm * (spec * 0.35f);
            fxR = fxR * (1.0f - spec * 0.35f) + bloomWarmR * (spec * 0.35f);
        }
        else if (mode == 4)
        {
            // V. Cracked Glass & Water: Soft fade-out envelope for every individual sound/note
            float absIn = std::max (std::abs (fxL), std::abs (fxR));
            float fastCoeff = (absIn > transientFastEnv) ? 0.04f : (18.0f * dt);
            float slowCoeff = (absIn > transientSlowEnv) ? 0.0015f : (3.5f * dt);
            transientFastEnv += fastCoeff * (absIn - transientFastEnv);
            transientSlowEnv += slowCoeff * (absIn - transientSlowEnv);

            if (transientFastEnv > transientSlowEnv * 1.38f + 0.004f)
            {
                softFadeGain += 0.025f * (1.0f - softFadeGain);
            }
            else
            {
                float floorLevel = 0.12f * (1.0f - spec * 0.85f);
                softFadeGain = floorLevel + (softFadeGain - floorLevel) * std::max (0.0f, 1.0f - fadeDecayRate);
            }

            float waterCut = juce::jlimit (0.08f, 0.92f, 0.22f + softFadeGain * 0.70f);
            waterLpL += waterCut * (fxL - waterLpL);
            waterLpR += waterCut * (fxR - waterLpR);

            float blend = spec * 0.90f;
            float shapedL = waterLpL * softFadeGain;
            float shapedR = waterLpR * softFadeGain;
            fxL = fxL * (1.0f - blend) + shapedL * blend;
            fxR = fxR * (1.0f - blend) + shapedR * blend;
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
    state.setProperty ("customBloomText", customBloomText, nullptr);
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
        customBloomText = tree.getProperty ("customBloomText", "BLESSOUT").toString();
        uiThemeIndex = (int) tree.getProperty ("uiThemeIndex", 0);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BlessMiniAudioProcessor(); }

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

BlessMiniAudioProcessor::BlessMiniAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    for (auto& s : waveform)
        s.store (0.0f);
}

void BlessMiniAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    lowPassState = 0.0f;

    const int baseDelays[numCombs] = { 1557, 1617, 1491, 1422 };
    double scale = currentSampleRate / 44100.0;

    for (int c = 0; c < numCombs; ++c)
    {
        int lenL = static_cast<int> (baseDelays[c] * scale) + 1;
        int lenR = static_cast<int> ((baseDelays[c] + 23) * scale) + 1;
        combBuffersL[c].assign (lenL, 0.0f);
        combBuffersR[c].assign (lenR, 0.0f);
        combPosL[c] = combPosR[c] = 0;
        combFilterStateL[c] = combFilterStateR[c] = 0.0f;
    }

    int apLen = static_cast<int> (556 * scale) + 1;
    allpassL.assign (apLen, 0.0f);
    allpassR.assign (apLen + 17, 0.0f);
    apPosL = apPosR = 0;

    pitchRingL.fill (0.0f);
    pitchRingR.fill (0.0f);
    pitchWritePos = 0;
    pitchReadPhase = 0.0f;
}

void BlessMiniAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    if (numSamples == 0 || totalNumInputChannels == 0)
        return;

    float* left  = buffer.getWritePointer (0);
    float* right = totalNumInputChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    const float vol       = paramVolume.load();
    const float revMix    = paramReverb.load();
    const float semitones = paramPitch.load();
    const float modeSpec  = paramModeSpec.load();
    const int   mode      = activeMode.load();

    // Коэффициент скорости чтения для питч-шифтера
    const float pitchRatio = std::pow (2.0f, semitones / 12.0f);
    const bool  pitchActive = std::abs (semitones) > 0.05f;
    const float grainLen = 1024.0f;

    float lowAcc = 0.0f;
    float highAcc = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float inL = left[i];
        float inR = right != nullptr ? right[i] : inL;

        // 1. Гранулярный Pitch Shifter (с двойным окном Ханна без щелчков)
        pitchRingL[pitchWritePos] = inL;
        pitchRingR[pitchWritePos] = inR;

        float procL = inL;
        float procR = inR;

        if (pitchActive)
        {
            pitchReadPhase += (1.0f - pitchRatio);
            while (pitchReadPhase >= grainLen) pitchReadPhase -= grainLen;
            while (pitchReadPhase < 0.0f)      pitchReadPhase += grainLen;

            float phase1 = pitchReadPhase;
            float phase2 = std::fmod (pitchReadPhase + grainLen * 0.5f, grainLen);

            auto readGrain = [&] (const std::array<float, pitchBufSize>& ring, float ph) -> float
            {
                float readIdx = static_cast<float> (pitchWritePos) - ph;
                while (readIdx < 0.0f) readIdx += pitchBufSize;
                int i0 = static_cast<int> (readIdx) % pitchBufSize;
                int i1 = (i0 + 1) % pitchBufSize;
                float frac = readIdx - std::floor (readIdx);
                return ring[i0] * (1.0f - frac) + ring[i1] * frac;
            };

            float w1 = 0.5f * (1.0f - std::cos (2.0f * juce::MathConstants<float>::pi * (phase1 / grainLen)));
            float w2 = 0.5f * (1.0f - std::cos (2.0f * juce::MathConstants<float>::pi * (phase2 / grainLen)));

            procL = readGrain (pitchRingL, phase1) * w1 + readGrain (pitchRingL, phase2) * w2;
            procR = readGrain (pitchRingR, phase1) * w1 + readGrain (pitchRingR, phase2) * w2;
        }
        pitchWritePos = (pitchWritePos + 1) % pitchBufSize;

        // 2. Режимно-зависимый окрас (в 4-м режиме UZI добавляет легкий хруст/драйв)
        if (mode == 3 && modeSpec > 1.2f)
        {
            float drive = 1.0f + (modeSpec - 1.2f) * 1.4f;
            procL = std::tanh (procL * drive);
            procR = std::tanh (procR * drive);
        }

        // 3. Стерео Reverb (Шредер: 4 comb + 1 allpass)
        float outL = procL;
        float outR = procR;

        if (revMix > 0.005f && ! combBuffersL[0].empty())
        {
            float wetL = 0.0f, wetR = 0.0f;
            float feedback = 0.76f + revMix * 0.16f;
            float damp = 0.35f;

            for (int c = 0; c < numCombs; ++c)
            {
                float bufL = combBuffersL[c][combPosL[c]];
                combFilterStateL[c] = bufL * (1.0f - damp) + combFilterStateL[c] * damp;
                combBuffersL[c][combPosL[c]] = procL + combFilterStateL[c] * feedback;
                combPosL[c] = (combPosL[c] + 1) % static_cast<int> (combBuffersL[c].size());
                wetL += bufL;

                float bufR = combBuffersR[c][combPosR[c]];
                combFilterStateR[c] = bufR * (1.0f - damp) + combFilterStateR[c] * damp;
                combBuffersR[c][combPosR[c]] = procR + combFilterStateR[c] * feedback;
                combPosR[c] = (combPosR[c] + 1) % static_cast<int> (combBuffersR[c].size());
                wetR += bufR;
            }

            wetL *= 0.25f;
            wetR *= 0.25f;

            // Allpass диффузия
            float apOutL = -wetL + allpassL[apPosL];
            allpassL[apPosL] = wetL + allpassL[apPosL] * 0.5f;
            apPosL = (apPosL + 1) % static_cast<int> (allpassL.size());

            float apOutR = -wetR + allpassR[apPosR];
            allpassR[apPosR] = wetR + allpassR[apPosR] * 0.5f;
            apPosR = (apPosR + 1) % static_cast<int> (allpassR.size());

            outL = procL * (1.0f - revMix * 0.45f) + apOutL * revMix * 0.9f;
            outR = procR * (1.0f - revMix * 0.45f) + apOutR * revMix * 0.9f;
        }

        // 4. Громкость (Volume) и мягкий лимитер
        outL = std::tanh (outL * vol);
        outR = std::tanh (outR * vol);

        left[i] = outL;
        if (right != nullptr)
            right[i] = outR;

        // 5. Анализ сигнала для визуализатора
        float mono = 0.5f * (outL + outR);
        lowPassState += 0.055f * (mono - lowPassState);
        float highPass = mono - lowPassState;

        lowAcc  += lowPassState * lowPassState;
        highAcc += highPass * highPass;

        if (i % 2 == 0)
        {
            waveform[writeIndex].store (mono, std::memory_order_relaxed);
            writeIndex = (writeIndex + 1) % scopeSize;
        }
    }

    float rmsLow  = std::sqrt (lowAcc / static_cast<float> (numSamples));
    float rmsHigh = std::sqrt (highAcc / static_cast<float> (numSamples));

    lowEnergy.store  (std::max (rmsLow,  lowEnergy.load()  * 0.84f));
    highEnergy.store (std::max (rmsHigh, highEnergy.load() * 0.84f));
}

juce::AudioProcessorEditor* BlessMiniAudioProcessor::createEditor()
{
    return new BlessMiniAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BlessMiniAudioProcessor();
}

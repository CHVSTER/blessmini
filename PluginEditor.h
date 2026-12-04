#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>

class BlessMiniAudioProcessor : public juce::AudioProcessor
{
public:
    BlessMiniAudioProcessor();
    ~BlessMiniAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "blessmini"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    // Аудио-данные для визуализации
    static constexpr int scopeSize = 256;
    std::array<std::atomic<float>, scopeSize> waveform {};
    std::atomic<float> lowEnergy { 0.0f };
    std::atomic<float> highEnergy { 0.0f };

    // DSP-параметры в реальном времени (управляются из GUI)
    std::atomic<float> paramVolume   { 1.0f };  // 0.0 .. 2.0
    std::atomic<float> paramReverb   { 0.0f };  // 0.0 .. 1.0
    std::atomic<float> paramPitch    { 0.0f };  // -12 .. +12 полутонов
    std::atomic<float> paramModeSpec { 1.0f };  // Спец-параметр (Drive / Ширина / Скорость)
    std::atomic<int>   activeMode    { 0 };     // 0..3

private:
    double currentSampleRate = 44100.0;
    float lowPassState = 0.0f;
    int writeIndex = 0;

    // Буферы для стерео-ревербератора (4 гребенчатых + 2 allpass)
    static constexpr int numCombs = 4;
    std::array<std::vector<float>, numCombs> combBuffersL, combBuffersR;
    std::array<int, numCombs> combPosL {}, combPosR {};
    std::array<float, numCombs> combFilterStateL {}, combFilterStateR {};

    std::vector<float> allpassL, allpassR;
    int apPosL = 0, apPosR = 0;

    // Буфер для гранулярного питч-шифтера
    static constexpr int pitchBufSize = 4096;
    std::array<float, pitchBufSize> pitchRingL {}, pitchRingR {};
    int pitchWritePos = 0;
    float pitchReadPhase = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessor)
};

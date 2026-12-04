#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <array>

class BlessMiniAudioProcessor : public juce::AudioProcessor
{
public:
    BlessMiniAudioProcessor();
    ~BlessMiniAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "blessmini"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // 0: Glass Prism (EQ Tilt)
    // 1: Chibi Stickers (Bitcrusher)
    // 2: Sky Clash (Collision Reverb)
    // 3: Uzi Wall (Distortion)
    std::atomic<int> activeMode { 0 };

    std::atomic<float> paramVolume   { 1.0f };
    std::atomic<float> paramReverb   { 0.25f };
    std::atomic<float> paramPitch    { 0.0f };
    std::atomic<float> paramModeSpec { 0.0f }; // Уникальный микшер режима

    // Импульс от столкновения пуль в режиме 3 (0..1)
    std::atomic<float> collisionReverbPulse { 0.0f };

    // Анализатор частот для визуализатора
    std::atomic<float> lowEnergy  { 0.0f };
    std::atomic<float> highEnergy { 0.0f };

    static constexpr int scopeSize = 256;
    std::array<std::atomic<float>, scopeSize> waveform {};
    std::atomic<int> scopeWritePos { 0 };

private:
    double currentSampleRate = 44100.0;

    // Анализатор
    float lpState = 0.0f;
    float envLow  = 0.0f;
    float envHigh = 0.0f;

    // Реверберация (стерео гребенчатые фильтры)
    static constexpr int maxCombLen = 4096;
    std::array<std::array<float, maxCombLen>, 4> combL {};
    std::array<std::array<float, maxCombLen>, 4> combR {};
    std::array<int, 4> combIdx { 0, 0, 0, 0 };

    // Питч-шифтер (модулированная линия задержки)
    static constexpr int pitchBufSize = 8192;
    std::array<float, pitchBufSize> pitchBufL {};
    std::array<float, pitchBufSize> pitchBufR {};
    int pitchWritePos = 0;
    float pitchPhase = 0.0f;

    // Режим 1: EQ Tilt фильтр
    float eqLowStateL = 0.0f, eqLowStateR = 0.0f;

    // Режим 2: Bitcrusher (Sample & Hold)
    float crushHoldL = 0.0f, crushHoldR = 0.0f;
    float crushCounter = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessor)
};

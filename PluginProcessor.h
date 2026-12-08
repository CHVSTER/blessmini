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

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

    std::atomic<int> activeMode { 0 };
    std::atomic<float> collisionTimePulse { 0.0f };
    juce::String customWallText { "BLESSOUT" };
    int wallBulletColorMode { 0 }; // 0 = White, 1 = Red
    int uiThemeIndex { 0 };        // 0 = Mono, 1 = Pastel, 2 = Neon, 3 = Cold

    std::atomic<float> lowEnergy  { 0.0f };
    std::atomic<float> highEnergy { 0.0f };

    static constexpr int scopeSize = 256;
    std::array<std::atomic<float>, scopeSize> waveform {};
    std::atomic<int> scopeWritePos { 0 };

private:
    double currentSampleRate = 44100.0;
    float lpState = 0.0f, envLow = 0.0f, envHigh = 0.0f;

    static constexpr int maxCombLen = 4096;
    std::array<std::array<float, maxCombLen>, 4> combL {}, combR {};
    std::array<int, 4> combIdx { 0, 0, 0, 0 };

    static constexpr int pitchBufSize = 16384;
    std::array<float, pitchBufSize> pitchBufL {}, pitchBufR {};
    int pitchWritePos = 0;
    float pitchPhase = 0.0f;

    float crushHoldL = 0.0f, crushHoldR = 0.0f, crushCounter = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessor)
};

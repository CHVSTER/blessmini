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

    juce::String customBloomText { "BLESSOUT" };
    int uiThemeIndex { 0 };

    std::atomic<float> lowEnergy  { 0.0f };
    std::atomic<float> highEnergy { 0.0f };

    static constexpr int scopeSize = 256;
    std::array<std::atomic<float>, scopeSize> waveform {};
    std::atomic<int> scopeWritePos { 0 };

private:
    double currentSampleRate = 44100.0;
    float lpState = 0.0f, envLow = 0.0f, envHigh = 0.0f;

    // Singularity & Phone DSP state
    float softSatLpL = 0.0f, softSatLpR = 0.0f;
    float phoneLpL = 0.0f, phoneLpR = 0.0f;
    float phoneHpL = 0.0f, phoneHpR = 0.0f;
    float gritLpL = 0.0f, gritLpR = 0.0f;
    float modPhase = 0.0f;
    uint32_t noiseSeed = 22222;

    // Mode 4 (Cracked Glass & Water): Soft per-sound fade-out envelope state
    float transientFastEnv = 0.0f;
    float transientSlowEnv = 0.0f;
    float softFadeGain     = 1.0f;
    float waterLpL = 0.0f, waterLpR = 0.0f;

    // Rain droplet bubble synthesis state
    struct RainDropVoice
    {
        bool active = false;
        float phase = 0.0f;
        float freq = 800.0f;
        float freqSweep = 0.0f;
        float env = 0.0f;
        float pan = 0.5f;
    };
    std::array<RainDropVoice, 8> dropVoices {};
    int dropSpawnCounter = 0;

    static constexpr int maxCombLen = 4096;
    std::array<std::array<float, maxCombLen>, 4> combL {}, combR {};
    std::array<int, 4> combIdx { 0, 0, 0, 0 };

    static constexpr int modBufSize = 2048;
    std::array<float, modBufSize> modBufL {}, modBufR {};
    int modWritePos = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlessMiniAudioProcessor)
};

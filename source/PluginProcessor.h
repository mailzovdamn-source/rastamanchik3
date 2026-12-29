#pragma once
#include <JuceHeader.h>
#include <array>

class RastamanchikAudioProcessor final : public juce::AudioProcessor {
public:
    RastamanchikAudioProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Rastamanchik"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 228; }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;
    juce::MidiKeyboardState keyboardState;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    int currentPreset = 0;
    float getOutputLevel() const noexcept { return outputLevel.load(std::memory_order_relaxed); }
    void copyScopeData(float* destination, int count) const noexcept;
private:
    static constexpr int scopeBufferSize = 256;
    std::array<std::atomic<float>, scopeBufferSize> scopeBuffer{};
    std::atomic<uint32_t> scopeWritePosition{0};
    std::atomic<float> outputLevel{0.0f};
    float oscPhaseA = 0.0f, oscPhaseB = 0.0f;
    juce::dsp::StateVariableTPTFilter<float> filterL, filterR;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delay{96000};
    juce::dsp::Reverb reverb;
    juce::ADSR adsr;
    double sampleRate = 44100.0;
    float phase = 0.0f;
    float lfoPhase = 0.0f;
    int activeNote = -1;
    bool gate = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RastamanchikAudioProcessor)
};

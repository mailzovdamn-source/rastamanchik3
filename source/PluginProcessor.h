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
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    int currentPreset = 0;
    float getOutputLevel() const noexcept { return outputLevel.load(); }
    float getOscilloscopeSample() const noexcept { return oscilloscopeSample.load(); }
private:
    std::atomic<float> outputLevel{0.0f};
    std::atomic<float> oscilloscopeSample{0.0f};
    float oscPhaseA = 0.0f, oscPhaseB = 0.0f;
    juce::dsp::StateVariableTPTFilter<float> filterL, filterR;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delay{96000};
    juce::dsp::Reverb reverb;
    juce::dsp::Limiter<float> masterLimiter;
    juce::ADSR adsr;
    double sampleRate = 44100.0;
    float phase = 0.0f;
    float lfoPhase = 0.0f;
    int activeNote = -1;
    bool gate = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RastamanchikAudioProcessor)
};

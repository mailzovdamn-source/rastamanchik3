#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>

class RastamanchikAudioProcessor final : public juce::AudioProcessor
{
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
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    juce::MidiKeyboardState keyboardState;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();

    /** Safe state application used by the editor's undo/load actions too. */
    void applyStateSafely(const juce::ValueTree& state) noexcept;

    float getOutputLevel() const noexcept { return outputLevel.load(std::memory_order_relaxed); }
    void copyScopeData(float* destination, int count) const noexcept;
    float getPoseX() const noexcept { return poseX.load(std::memory_order_relaxed); }
    float getPoseY() const noexcept { return poseY.load(std::memory_order_relaxed); }
    void setPose(float x, float y) noexcept { poseX.store(juce::jlimit(-35.0f,35.0f,x)); poseY.store(juce::jlimit(-35.0f,35.0f,y)); }
    bool hasHeldKeys() const noexcept { return heldKeyCount.load(std::memory_order_relaxed) > 0; }
    uint32_t getReleaseSerial() const noexcept { return releaseSerial.load(std::memory_order_relaxed); }

private:
    static constexpr int totalPresets = 67;
    static constexpr int scopeBufferSize = 256;
    static const std::array<const char*, 38>& parameterIds() noexcept;
    static float finiteOr(float value, float fallback) noexcept;
    float parameterValue(const char* id, float fallback) const noexcept;
    void setParameterValue(const char* id, float value) noexcept;
    void resetToSafeDefaults() noexcept;

    std::array<std::atomic<float>, scopeBufferSize> scopeBuffer{};
    std::atomic<uint32_t> scopeWritePosition{0};
    std::atomic<float> outputLevel{0.0f};
    std::atomic<float> poseX{0}, poseY{0};
    std::array<std::array<uint16_t, 128>, 16> heldNotes{};
    std::atomic<int> heldKeyCount{0};
    std::atomic<uint32_t> releaseSerial{0};
    struct Voice { juce::ADSR envelope; float a = 0, b = 0, sub = 0; int note = -1; uint64_t age = 0; bool held = false; };
    std::array<Voice, 8> voices{};
    struct UnisonPhase { float a=0, b=0, sub=0; };
    std::array<std::array<UnisonPhase,16>,9> unisonPhases{};
    float pitchWheel=0.0f;
    uint64_t voiceAge = 0;
    bool wasPoly = false;
    float oscPhaseA = 0.0f;
    float oscPhaseB = 0.0f;
    float phase = 0.0f;
    float lfoPhase = 0.0f;
    int activeNote = -1;
    bool gate = false;
    juce::dsp::StateVariableTPTFilter<float> filterL, filterR;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Phaser<float> phaser;
    juce::dsp::StateVariableTPTFilter<float> wahL, wahR;
    juce::ADSR filterEnv;
    float wahPhase=0.0f, pitchLfoPhase=0.0f;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delay{96000};
    juce::dsp::Reverb reverb;
    juce::ADSR adsr;
    double sampleRate = 44100.0;
    std::atomic<int> currentPreset{0};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RastamanchikAudioProcessor)
};

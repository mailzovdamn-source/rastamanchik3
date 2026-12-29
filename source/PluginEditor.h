#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class RastamanchikAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit RastamanchikAudioProcessorEditor(RastamanchikAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    float smoothedLevel = 0.0f;
    float puffPhase = 0.0f;
    std::unique_ptr<juce::Drawable> characterArt;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    RastamanchikAudioProcessor& processor;
    juce::ComboBox presetBox, waveBox;
    juce::Label brand, subtitle, presetLabel;
    juce::Slider attack, decay, sustain, release, cutoff, resonance, drive, sub, width, chorus, delay, reverb, master;
    juce::ToggleButton chorusOn{"CHORUS"}, delayOn{"DUB DELAY"}, reverbOn{"REVERB"};
    std::vector<std::unique_ptr<SliderAttachment>> attachments;
    std::unique_ptr<ButtonAttachment> chorusAttachment, delayAttachment, reverbAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAttachment;
    void addKnob(juce::Slider&, const juce::String&, const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RastamanchikAudioProcessorEditor)
};

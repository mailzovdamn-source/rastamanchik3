#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class RastamanchikAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                               private juce::Timer,
                                               private juce::ListBoxModel {
public:
    explicit RastamanchikAudioProcessorEditor(RastamanchikAudioProcessor&);
    ~RastamanchikAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class RastaLookAndFeel final : public juce::LookAndFeel_V4 {
    public:
        RastaLookAndFeel();
        void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
        juce::Label* createSliderTextBox(juce::Slider&) override;
    } lookAndFeel;

    int getNumRows() override;
    void paintListBoxItem(int, juce::Graphics&, int, int, bool) override;
    void listBoxItemClicked(int, const juce::MouseEvent&) override;
    void timerCallback() override;
    void addKnob(juce::Slider&, juce::Label&, const juce::String&, const juce::String&, juce::Colour);
    void addSectionTitle(juce::Label&, const juce::String&, juce::Colour);
    void updatePresetList();
    void selectPreset(int);
    void mutateSound();
    void undoMutation();
    juce::String categoryForPreset(int) const;

    RastamanchikAudioProcessor& processor;
    juce::Label brand, subtitle, presetLabel, browserTitle, countLabel, displayLabel;
    juce::ComboBox presetBox, waveBox;
    juce::TextEditor searchBox;
    juce::TextButton previousButton{"<"}, nextButton{">"}, saveButton{"SAVE"}, initButton{"INIT"};
    juce::TextButton tripMutateButton{"TRIP / MUTATE"}, undoButton{"UNDO"};
    juce::TextButton allButton{"ALL"}, leadsButton{"LEADS"}, synthsButton{"SYNTHS"}, bassButton{"BASS"}, guitarButton{"GUITAR & DUB FX"}, tripButton{"TRIP / SFX"};
    juce::ListBox presetList;
    juce::Slider attack, decay, sustain, release, cutoff, resonance, drive, sub, width, chorus, delay, reverb, master;
    juce::Label attackLabel, decayLabel, sustainLabel, releaseLabel, cutoffLabel, resonanceLabel, driveLabel, subLabel, widthLabel, chorusLabel, delayLabel, reverbLabel, masterLabel;
    juce::ToggleButton chorusOn{"CHORUS"}, delayOn{"DUB DELAY"}, reverbOn{"REVERB"};
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chorusAttachment, delayAttachment, reverbAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAttachment;
    juce::String activeCategory{"ALL"};
    juce::StringArray filteredPresets;
    juce::Array<int> filteredIndices;
    juce::MemoryBlock savedState;
    std::vector<juce::MemoryBlock> mutationHistory;
    juce::Random random;
    float displayPhase = 0.0f;
    float smoothedLevel = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RastamanchikAudioProcessorEditor)
};

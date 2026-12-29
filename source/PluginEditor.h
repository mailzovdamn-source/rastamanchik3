#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class RastamanchikAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                               private juce::Timer,
                                               private juce::ListBoxModel {
public:
    explicit RastamanchikAudioProcessorEditor(RastamanchikAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    int getNumRows() override;
    void paintListBoxItem(int, juce::Graphics&, int, int, bool) override;
    void listBoxItemClicked(int, const juce::MouseEvent&) override;
    void listBoxItemDoubleClicked(int, const juce::MouseEvent&) override;
    void refreshPresetList();
    void selectPreset(int);
    void addKnob(juce::Slider&, const juce::String&, const juce::String&);
    juce::String categoryForPreset(int) const;

    RastamanchikAudioProcessor& processor;
    juce::ComboBox presetBox, waveBox, categoryBox, bankBox, sortBox;
    juce::TextEditor searchBox;
    juce::TextButton browserButton{"BROWSER"}, favouriteButton{"☆"}, previousButton{"‹"}, nextButton{"›"};
    juce::TextButton mutateButton{"MUTATE"}, undoMutationButton{"UNDO"}, savePresetButton{"SAVE PATCH"}, favouritesOnlyButton{"FAVOURITES"};
    juce::ComboBox mutateModeBox;
    juce::Slider mutateIntensity;
    juce::ValueTree mutationSnapshot;
    std::unique_ptr<juce::FileChooser> presetChooser;
    juce::ListBox presetList;
    juce::MidiKeyboardComponent keyboard;
    juce::Label brand, subtitle, presetLabel, presetInfo;
    juce::Slider attack, decay, sustain, release, cutoff, resonance, drive, sub;
    juce::Slider width, chorus, delay, reverb, master, lfoRate, lfoDepth;
    juce::ToggleButton chorusOn{"CHORUS"}, delayOn{"DUB DELAY"}, reverbOn{"REVERB"};
    std::vector<std::unique_ptr<SliderAttachment>> attachments;
    std::unique_ptr<ButtonAttachment> chorusAttachment, delayAttachment, reverbAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAttachment;
    std::unique_ptr<juce::Drawable> characterArt;
    juce::StringArray presetNames;
    std::vector<bool> favourites;
    std::vector<int> visiblePresets;
    juce::String selectedCategory{"All"}, searchText;
    int sortMode = 0;
    bool favouritesOnly = false, browserOpen = false;
    std::array<float, 256> scopeSamples{};
    float smoothedLevel = 0.0f, puffPhase = 0.0f;
    juce::Colour ink{0xff10110f}, panel{0xff191b18}, panel2{0xff252822};
    juce::Colour red{0xffe33425}, gold{0xfff2b72f}, green{0xff20a34a};
    juce::Colour cream{0xffe9e7df}, muted{0xff92958c};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RastamanchikAudioProcessorEditor)
};

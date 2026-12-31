#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>
#include <vector>

class RastamanchikAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                               private juce::Timer
{
public:
    explicit RastamanchikAudioProcessorEditor(RastamanchikAudioProcessor&);
    ~RastamanchikAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using APVTS = juce::AudioProcessorValueTreeState;
    struct Knob final : juce::Component
    {
        Knob(APVTS&, const char* id, const juce::String& caption, juce::Colour accent, int diameter);
        void resized() override;
        void mouseDown(const juce::MouseEvent&) override;
        juce::Label label;
        juce::Slider slider;
        std::unique_ptr<APVTS::SliderAttachment> attachment;
        int size;
        bool valueVisible = false;
    };
    class Theme final : public juce::LookAndFeel_V4
    {
    public:
        Theme();
        juce::Typeface::Ptr bodyFace;
        juce::Font getLabelFont(juce::Label&) override;
        juce::Font getComboBoxFont(juce::ComboBox&) override;
        juce::Font getTextButtonFont(juce::TextButton&, int) override;
        juce::Font getPopupMenuFont() override;
        void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
        void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
        void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    };
    class Hud final : public juce::Component, private juce::Timer
    {
    public:
        explicit Hud(RastamanchikAudioProcessor&);
        void paint(juce::Graphics&) override;
        void setPoseOffset(float x, float y) { processor.setPose(x,y); repaint(); }
        float getPoseX() const noexcept { return processor.getPoseX(); }
        float getPoseY() const noexcept { return processor.getPoseY(); }
    private:
        void timerCallback() override;
        RastamanchikAudioProcessor& processor;
        juce::Image character, badge;
        struct Puff { float x = 0, y = 0, life = 0, drift = 0, radius = 0; };
        std::array<Puff, 64> puffs{};
        juce::Random random;
        float level = 0, approach = 0, phase = 0;
        float cycle = 0, exhale = 0, pallor = 0;

        uint32_t lastRelease = 0;
        int tick = 0;
    };
    void timerCallback() override;
    bool keyPressed(const juce::KeyPress&) override;
    void changeVoiceMode();
    void showChaos();
    void saveFavourite();
    void rebuildPresets();
    void selectPreset(int);
    void mutate(int mode = 0);
    void undo();
    void savePatch();
    void loadPatch();
    void placeCard(int index, juce::Rectangle<int> area, const std::vector<int>& controls);
    void selectPage(int page);
    int activePage=0;
    std::array<juce::TextButton,3> pageButtons{{juce::TextButton("ENVELOPE"),juce::TextButton("MODULATION"),juce::TextButton("DUB FX")}};
    RastamanchikAudioProcessor& processor;
    std::array<juce::Image, 4> backgrounds;
    juce::Typeface::Ptr titleFace, bodyFace;
    juce::Image chassisCache;
    Theme theme;
    Hud hud;
    class Piano final : public juce::MidiKeyboardComponent
    {
    public:
        explicit Piano(juce::MidiKeyboardState& state) : MidiKeyboardComponent(state, horizontalKeyboard) {}
        void drawWhiteNote(int, juce::Graphics&, juce::Rectangle<float>, bool, bool, juce::Colour, juce::Colour) override;
        void drawBlackNote(int, juce::Graphics&, juce::Rectangle<float>, bool, bool, juce::Colour) override;
    };
    Piano keyboard;
    juce::ComboBox patchBox, categoryBox, waveBox;
    juce::TextButton voiceButton{"MONO"};

    juce::TextButton poseButton{"POSE"};
    void showPoseControls();
    void showBrowser();
    void showSettings();
    void toggleFavourite();
    void refreshHeader();
    void bankAction(int);
    juce::String presetTag(int) const;
    juce::TextButton browserButton{"PRESETS  v"}, favouriteButton{"FAV"}, diceButton{"RND"}, settingsButton{"SET"};
    juce::StringArray favourites;
    juce::ApplicationProperties uiProperties;
    juce::TextButton prev{"<"}, next{">"}, save{"SAVE"}, init{"INIT"}, trip{"TRIP / MUTATE"}, undoButton{"UNDO"}, load{"LOAD"};
    juce::ToggleButton chorusOn{"ON"}, delayOn{"ON"}, reverbOn{"ON"};
    std::vector<std::unique_ptr<Knob>> knobs;
    std::array<std::unique_ptr<APVTS::ButtonAttachment>, 3> fxAttachments;
    std::unique_ptr<APVTS::ComboBoxAttachment> waveAttachment;
    std::unique_ptr<juce::FileChooser> chooser;
    std::vector<int> visiblePrograms;
    std::vector<juce::ValueTree> history;
    juce::Random random;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RastamanchikAudioProcessorEditor)
};

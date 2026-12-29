#include "PluginEditor.h"
#include <BinaryData.h>
#include <cmath>

namespace {
const juce::Colour background{0xff111316};
const juce::Colour card{0xff181b20};
const juce::Colour border{0xff282c34};
const juce::Colour text{0xffe7e9ed};
const juce::Colour muted{0xff8d949f};
const juce::Colour red{0xffe53935};
const juce::Colour gold{0xffffb300};
const juce::Colour green{0xff00c853};

juce::Colour colourForId(const juce::String& id) {
    if (id == "drive" || id == "resonance") return red;
    if (id == "attack" || id == "decay" || id == "sustain" || id == "release" || id == "chorus" || id == "delay" || id == "reverb") return green;
    return gold;
}
}

RastamanchikAudioProcessorEditor::RastaLookAndFeel::RastaLookAndFeel() {
    setColour(juce::Slider::textBoxTextColourId, text);
    setColour(juce::Slider::textBoxBackgroundColourId, card);
    setColour(juce::TextEditor::backgroundColourId, card);
    setColour(juce::TextEditor::textColourId, text);
    setColour(juce::TextEditor::outlineColourId, border);
    setColour(juce::ComboBox::backgroundColourId, card);
    setColour(juce::ComboBox::textColourId, text);
    setColour(juce::ComboBox::outlineColourId, border);
    setColour(juce::PopupMenu::backgroundColourId, card);
    setColour(juce::PopupMenu::textColourId, text);
}

void RastamanchikAudioProcessorEditor::RastaLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                                                                          float sliderPos, float startAngle, float endAngle,
                                                                          juce::Slider& slider) {
    const auto colour = colourForId(slider.getName().toLowerCase());
    const auto bounds = juce::Rectangle<float>((float) x + 7.0f, (float) y + 5.0f,
                                               (float) w - 14.0f, (float) w - 14.0f);
    const auto centre = bounds.getCentre();
    const float radius = bounds.getWidth() * 0.5f;
    g.setColour(border);
    g.drawEllipse(bounds, 2.0f);
    juce::Path track;
    track.addCentredArc(centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle, endAngle, true);
    g.setColour(border.brighter(0.15f));
    g.strokePath(track, juce::PathStrokeType(3.0f));
    juce::Path progress;
    progress.addCentredArc(centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle,
                           startAngle + sliderPos * (endAngle - startAngle), true);
    g.setColour(colour.withAlpha(slider.isMouseOverOrDragging() ? 1.0f : 0.9f));
    g.strokePath(progress, juce::PathStrokeType(slider.isMouseOverOrDragging() ? 4.0f : 3.0f));
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    g.setColour(text);
    g.fillEllipse(centre.x + std::cos(angle) * (radius - 7.0f) - 2.5f,
                  centre.y + std::sin(angle) * (radius - 7.0f) - 2.5f, 5.0f, 5.0f);
}

juce::Label* RastamanchikAudioProcessorEditor::RastaLookAndFeel::createSliderTextBox(juce::Slider& slider) {
    auto* label = LookAndFeel_V4::createSliderTextBox(slider);
    label->setJustificationType(juce::Justification::centred);
    label->setFont(juce::Font(juce::FontOptions(10.0f)));
    return label;
}

RastamanchikAudioProcessorEditor::RastamanchikAudioProcessorEditor(RastamanchikAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setLookAndFeel(&lookAndFeel);
    setSize(1120, 760);
    setResizable(true, true);

    brand.setText("RASTAMANCHIK", juce::dontSendNotification);
    brand.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    brand.setColour(juce::Label::textColourId, gold);
    addAndMakeVisible(brand);
    subtitle.setText("ROOTS / DUB / PSYCHEDELIC SYNTH", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    subtitle.setColour(juce::Label::textColourId, muted);
    addAndMakeVisible(subtitle);

    presetLabel.setText("PATCH", juce::dontSendNotification);
    presetLabel.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    presetLabel.setColour(juce::Label::textColourId, muted);
    addAndMakeVisible(presetLabel);
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem(processor.getProgramName(i), i + 1);
    presetBox.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { selectPreset(presetBox.getSelectedId() - 1); };
    addAndMakeVisible(presetBox);

    waveBox.addItemList({"SAW", "PULSE", "TRIANGLE", "SINE"}, 1);
    waveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters, "wave", waveBox);
    addAndMakeVisible(waveBox);

    addKnob(attack, attackLabel, "ATTACK", "attack", green);
    addKnob(decay, decayLabel, "DECAY", "decay", green);
    addKnob(sustain, sustainLabel, "SUSTAIN", "sustain", green);
    addKnob(release, releaseLabel, "RELEASE", "release", green);
    addKnob(cutoff, cutoffLabel, "CUTOFF", "cutoff", gold);
    addKnob(resonance, resonanceLabel, "RESO", "resonance", red);
    addKnob(drive, driveLabel, "DRIVE", "drive", red);
    addKnob(sub, subLabel, "SUB", "sub", gold);
    addKnob(width, widthLabel, "WIDTH", "width", gold);
    addKnob(chorus, chorusLabel, "CHORUS", "chorus", green);
    addKnob(delay, delayLabel, "DELAY", "delay", green);
    addKnob(reverb, reverbLabel, "REVERB", "reverb", green);
    addKnob(master, masterLabel, "MASTER", "master", gold);

    chorusAttachment = std::make_unique<ButtonAttachment>(processor.parameters, "chorusOn", chorusOn);
    delayAttachment = std::make_unique<ButtonAttachment>(processor.parameters, "delayOn", delayOn);
    reverbAttachment = std::make_unique<ButtonAttachment>(processor.parameters, "reverbOn", reverbOn);
    for (auto* button : { &chorusOn, &delayOn, &reverbOn }) {
        button->setColour(juce::ToggleButton::textColourId, text);
        button->setColour(juce::ToggleButton::tickColourId, green);
        addAndMakeVisible(*button);
    }

    browserTitle.setText("PRESET BROWSER", juce::dontSendNotification);
    addSectionTitle(browserTitle, "PRESET BROWSER", gold);
    addAndMakeVisible(browserTitle);
    searchBox.setTextToShowWhenEmpty("SEARCH PATCHES", muted);
    searchBox.setFont(juce::Font(juce::FontOptions(11.0f)));
    searchBox.onTextChange = [this] { updatePresetList(); };
    addAndMakeVisible(searchBox);
    for (auto* button : { &allButton, &leadsButton, &synthsButton, &bassButton, &guitarButton, &tripButton }) {
        button->setClickingTogglesState(false);
        button->setColour(juce::TextButton::textColourOffId, text);
        addAndMakeVisible(*button);
    }
    allButton.onClick = [this] { activeCategory = "ALL"; updatePresetList(); };
    leadsButton.onClick = [this] { activeCategory = "LEADS"; updatePresetList(); };
    synthsButton.onClick = [this] { activeCategory = "SYNTHS"; updatePresetList(); };
    bassButton.onClick = [this] { activeCategory = "BASS"; updatePresetList(); };
    guitarButton.onClick = [this] { activeCategory = "GUITAR & DUB FX"; updatePresetList(); };
    tripButton.onClick = [this] { activeCategory = "TRIP / SFX"; updatePresetList(); };

    presetList.setModel(this);
    presetList.setColour(juce::ListBox::backgroundColourId, card);
    presetList.setColour(juce::ListBox::outlineColourId, border);
    presetList.setRowHeight(24);
    addAndMakeVisible(presetList);
    countLabel.setColour(juce::Label::textColourId, muted);
    countLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(countLabel);
    for (auto* button : { &previousButton, &nextButton, &saveButton, &initButton }) {
        button->setColour(juce::TextButton::textColourOffId, text);
        addAndMakeVisible(*button);
    }
    tripMutateButton.setColour(juce::TextButton::buttonColourId, red);
    tripMutateButton.setColour(juce::TextButton::textColourOffId, text);
    undoButton.setColour(juce::TextButton::buttonColourId, border);
    undoButton.setColour(juce::TextButton::textColourOffId, text);
    addAndMakeVisible(tripMutateButton);
    addAndMakeVisible(undoButton);
    tripMutateButton.onClick = [this] { mutateSound(); };
    undoButton.onClick = [this] { undoMutation(); };
    previousButton.onClick = [this] { selectPreset(juce::jmax(0, processor.getCurrentProgram() - 1)); };
    nextButton.onClick = [this] { selectPreset(juce::jmin(processor.getNumPrograms() - 1, processor.getCurrentProgram() + 1)); };
    saveButton.onClick = [this] { processor.getStateInformation(savedState); };
    initButton.onClick = [this] { processor.setCurrentProgram(0); presetBox.setSelectedId(1, juce::dontSendNotification); updatePresetList(); };

    displayLabel.setText("AUDIO SCOPE", juce::dontSendNotification);
    displayLabel.setColour(juce::Label::textColourId, muted);
    addAndMakeVisible(displayLabel);
    startTimerHz(30);
    updatePresetList();
}

void RastamanchikAudioProcessorEditor::addSectionTitle(juce::Label& label, const juce::String& title, juce::Colour colour) {
    label.setText(title, juce::dontSendNotification);
    label.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    label.setColour(juce::Label::textColourId, colour);
}

void RastamanchikAudioProcessorEditor::addKnob(juce::Slider& slider, juce::Label& label, const juce::String& name,
                                               const juce::String& id, juce::Colour colour) {
    slider.setName(id);
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 66, 18);
    slider.setColour(juce::Slider::rotarySliderFillColourId, colour);
    slider.setColour(juce::Slider::rotarySliderOutlineColourId, border);
    slider.setColour(juce::Slider::thumbColourId, colour);
    addAndMakeVisible(slider);
    attachments.push_back(std::make_unique<SliderAttachment>(processor.parameters, id, slider));
    label.setText(name, juce::dontSendNotification);
    label.setFont(juce::Font(juce::FontOptions(9.0f, juce::Font::bold)));
    label.setColour(juce::Label::textColourId, text);
    label.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(label);
}

juce::String RastamanchikAudioProcessorEditor::categoryForPreset(int index) const {
    if (index < 48) return "LEADS";
    if (index < 96) return "SYNTHS";
    if (index < 136) return "BASS";
    if (index < 184) return "GUITAR & DUB FX";
    return "TRIP / SFX";
}

void RastamanchikAudioProcessorEditor::updatePresetList() {
    filteredIndices.clear();
    filteredPresets.clear();
    const auto query = searchBox.getText().trim().toLowerCase();
    for (int i = 0; i < processor.getNumPrograms(); ++i) {
        const auto name = processor.getProgramName(i);
        if (activeCategory != "ALL" && categoryForPreset(i) != activeCategory) continue;
        if (query.isNotEmpty() && !name.toLowerCase().contains(query)) continue;
        filteredIndices.add(i);
        filteredPresets.add(name);
    }
    countLabel.setText(juce::String(filteredIndices.size()) + " / " + juce::String(processor.getNumPrograms()), juce::dontSendNotification);
    presetList.updateContent();
    presetList.repaint();
}

void RastamanchikAudioProcessorEditor::selectPreset(int index) {
    if (index < 0 || index >= processor.getNumPrograms()) return;
    processor.setCurrentProgram(index);
    presetBox.setSelectedId(index + 1, juce::dontSendNotification);
    updatePresetList();
    for (int row = 0; row < filteredIndices.size(); ++row)
        if (filteredIndices[row] == index) presetList.selectRow(row, juce::dontSendNotification);
}

void RastamanchikAudioProcessorEditor::mutateSound() {
    juce::MemoryBlock state;
    processor.getStateInformation(state);
    mutationHistory.push_back(std::move(state));
    if (mutationHistory.size() > 16)
        mutationHistory.erase(mutationHistory.begin());

    auto setValue = [this](const char* id, float value) {
        if (auto* parameter = processor.parameters.getParameter(id))
            parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
    };
    auto value = [this](const char* id) {
        return processor.parameters.getRawParameterValue(id)->load();
    };
    setValue("attack", juce::jlimit(0.008f, 0.65f, value("attack") * random.nextFloat(0.72f, 1.35f)));
    setValue("decay", juce::jlimit(0.04f, 2.4f, value("decay") * random.nextFloat(0.72f, 1.28f)));
    setValue("cutoff", juce::jlimit(180.0f, 14500.0f, value("cutoff") * random.nextFloat(0.58f, 1.42f)));
    setValue("resonance", juce::jlimit(0.12f, 0.92f, value("resonance") + random.nextFloat(-0.12f, 0.18f)));
    setValue("drive", juce::jlimit(0.05f, 0.82f, value("drive") + random.nextFloat(-0.08f, 0.18f)));
    setValue("width", juce::jlimit(0.08f, 0.86f, value("width") + random.nextFloat(-0.16f, 0.2f)));
    setValue("chorus", juce::jlimit(0.0f, 0.72f, value("chorus") + random.nextFloat(0.08f, 0.28f)));
    setValue("delay", juce::jlimit(0.0f, 0.78f, value("delay") + random.nextFloat(0.1f, 0.3f)));
    setValue("reverb", juce::jlimit(0.0f, 0.72f, value("reverb") + random.nextFloat(0.06f, 0.24f)));
    if (auto* parameter = processor.parameters.getParameter("chorusOn"))
        parameter->setValueNotifyingHost(parameter->convertTo0to1(1.0f));
    if (auto* parameter = processor.parameters.getParameter("delayOn"))
        parameter->setValueNotifyingHost(parameter->convertTo0to1(1.0f));
    if (auto* parameter = processor.parameters.getParameter("reverbOn"))
        parameter->setValueNotifyingHost(parameter->convertTo0to1(1.0f));
}

void RastamanchikAudioProcessorEditor::undoMutation() {
    if (mutationHistory.empty()) return;
    processor.setStateInformation(mutationHistory.back().getData(), (int) mutationHistory.back().getSize());
    mutationHistory.pop_back();
}

int RastamanchikAudioProcessorEditor::getNumRows() {
    return filteredIndices.size();
}

void RastamanchikAudioProcessorEditor::paintListBoxItem(int row, juce::Graphics& g, int rowWidth, int height, bool rowIsSelected) {
    if (row < 0 || row >= filteredIndices.size()) return;
    const bool current = filteredIndices[row] == processor.getCurrentProgram();
    g.fillAll(rowIsSelected || current ? border : card);
    g.setColour(current ? gold : text);
    g.setFont(juce::Font(juce::FontOptions(11.0f, current ? juce::Font::bold : juce::Font::plain)));
    g.drawText(filteredPresets[row], 10, 0, rowWidth - 20, height, juce::Justification::centredLeft);
}

void RastamanchikAudioProcessorEditor::listBoxItemClicked(int row, const juce::MouseEvent&) {
    if (row >= 0 && row < filteredIndices.size()) selectPreset(filteredIndices[row]);
}

void RastamanchikAudioProcessorEditor::timerCallback() {
    smoothedLevel = smoothedLevel * 0.78f + processor.getOutputLevel() * 0.22f;
    displayPhase += 0.08f + smoothedLevel * 0.2f;
    repaint();
}

void RastamanchikAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(background);
    auto section = [&g](juce::Rectangle<float> bounds, juce::Colour accent) {
        g.setColour(card); g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(border); g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
        g.setColour(accent); g.fillRect(bounds.getX(), bounds.getY(), 3.0f, bounds.getHeight());
    };
    section({16.0f, 12.0f, 1088.0f, 72.0f}, gold);
    section({16.0f, 96.0f, 748.0f, 250.0f}, gold);
    section({16.0f, 358.0f, 748.0f, 190.0f}, green);
    section({16.0f, 560.0f, 748.0f, 170.0f}, green);
    section({780.0f, 96.0f, 324.0f, 634.0f}, gold);

    g.setColour(border);
    g.drawRoundedRectangle(juce::Rectangle<float>(468.0f, 24.0f, 280.0f, 48.0f), 3.0f, 1.0f);
    g.setColour(juce::Colour(0xff0b0d10));
    g.fillRoundedRectangle(juce::Rectangle<float>(478.0f, 34.0f, 260.0f, 28.0f), 2.0f);
    g.setColour(red.withAlpha(0.85f));
    juce::Path scope;
    for (int x = 0; x < 248; ++x) {
        const float t = (float) x / 247.0f;
        const float wave = std::sin(t * juce::MathConstants<float>::twoPi * 2.0f + displayPhase) * (8.0f + smoothedLevel * 15.0f);
        const float y = 48.0f + wave;
        if (x == 0) scope.startNewSubPath(484.0f, y); else scope.lineTo(484.0f + (float) x, y);
    }
    g.strokePath(scope, juce::PathStrokeType(1.5f));
    g.setColour(gold.withAlpha(0.25f));
    g.drawLine(484.0f, 48.0f, 732.0f, 48.0f, 1.0f);
}

void RastamanchikAudioProcessorEditor::resized() {
    brand.setBounds(32, 22, 260, 30);
    subtitle.setBounds(34, 52, 300, 16);
    presetLabel.setBounds(312, 28, 48, 18);
    presetBox.setBounds(360, 22, 96, 28);
    displayLabel.setBounds(478, 16, 120, 16);
    waveBox.setBounds(32, 108, 130, 26);

    const int topX[] = { 36, 126, 216, 306, 396, 486, 576, 666 };
    juce::Slider* top[] = { &attack, &decay, &sustain, &release, &cutoff, &resonance, &drive, &sub };
    juce::Label* topLabels[] = { &attackLabel, &decayLabel, &sustainLabel, &releaseLabel, &cutoffLabel, &resonanceLabel, &driveLabel, &subLabel };
    for (int i = 0; i < 8; ++i) { top[i]->setBounds(topX[i], 154, 78, 116); topLabels[i]->setBounds(topX[i], 136, 78, 16); }

    const int midX[] = { 70, 214, 358, 502, 646 };
    juce::Slider* mid[] = { &width, &chorus, &delay, &reverb, &master };
    juce::Label* midLabels[] = { &widthLabel, &chorusLabel, &delayLabel, &reverbLabel, &masterLabel };
    for (int i = 0; i < 5; ++i) { mid[i]->setBounds(midX[i], 408, 92, 106); midLabels[i]->setBounds(midX[i], 390, 92, 16); }
    chorusOn.setBounds(74, 512, 105, 22); delayOn.setBounds(218, 512, 115, 22); reverbOn.setBounds(362, 512, 105, 22);

    browserTitle.setBounds(798, 112, 200, 20); searchBox.setBounds(798, 140, 288, 28);
    tripMutateButton.setBounds(798, 178, 142, 28); undoButton.setBounds(946, 178, 64, 28);
    allButton.setBounds(798, 212, 64, 25); leadsButton.setBounds(866, 212, 66, 25); synthsButton.setBounds(936, 212, 70, 25); bassButton.setBounds(1010, 212, 60, 25);
    guitarButton.setBounds(798, 244, 142, 25); tripButton.setBounds(946, 244, 124, 25);
    previousButton.setBounds(798, 280, 32, 25); nextButton.setBounds(834, 280, 32, 25); saveButton.setBounds(874, 280, 66, 25); initButton.setBounds(944, 280, 66, 25); countLabel.setBounds(1012, 280, 74, 25);
    presetList.setBounds(798, 316, 288, 396);
}

#include "PluginEditor.h"
#include <BinaryData.h>
#include <algorithm>

namespace {
constexpr int presetCount = 228;
const juce::StringArray families{"All", "Nyabinghi Dawn", "Kingston Dub", "Red Earth", "Congo Moon", "Dubwise Sub", "Lion's Step", "Roots Ritual", "Golden Hour", "Savanna Pulse", "Mystic Market", "Bass Garden", "Dread Carnival", "Sunset Skank", "Echo Nomad", "Riddim Machine"};
}

RastamanchikAudioProcessorEditor::RastamanchikAudioProcessorEditor(RastamanchikAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p), keyboard(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard) {
    setSize(1100, 760);
    setResizable(true, true);
    setResizeLimits(850, 620, 1500, 1000);
    presetNames.ensureStorageAllocated(presetCount);
    favourites.resize(presetCount, false);
    for (int i = 0; i < presetCount; ++i) presetNames.add(p.getProgramName(i));

    brand.setText("RASTAMANCHIK", juce::dontSendNotification);
    brand.setFont(juce::Font(juce::FontOptions(28.0f, juce::Font::bold)));
    brand.setColour(juce::Label::textColourId, cream);
    addAndMakeVisible(brand);
    subtitle.setText("ROOTS  /  DUB  /  PSYCHEDELIC SYNTH", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    subtitle.setColour(juce::Label::textColourId, muted);
    addAndMakeVisible(subtitle);
    presetLabel.setText("PATCH", juce::dontSendNotification);
    presetLabel.setColour(juce::Label::textColourId, muted);
    presetLabel.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    addAndMakeVisible(presetLabel);
    presetBox.setColour(juce::ComboBox::backgroundColourId, panel2);
    presetBox.setColour(juce::ComboBox::textColourId, cream);
    presetBox.setColour(juce::ComboBox::outlineColourId, ink.brighter(0.35f));
    for (int i = 0; i < presetCount; ++i) presetBox.addItem(presetNames[i], i + 1);
    presetBox.setSelectedId(p.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { selectPreset(presetBox.getSelectedId() - 1); };
    addAndMakeVisible(presetBox);

    browserButton.onClick = [this] { browserOpen = !browserOpen; resized(); repaint(); };
    favouriteButton.onClick = [this] {
        const int i = processor.getCurrentProgram();
        if (i >= 0 && i < presetCount) {
            favourites[(size_t)i] = !favourites[(size_t)i];
            favouriteButton.setButtonText(favourites[(size_t)i] ? "★" : "☆");
            refreshPresetList();
        }
    };
    previousButton.onClick = [this] { selectPreset(juce::jmax(0, processor.getCurrentProgram() - 1)); };
    nextButton.onClick = [this] { selectPreset(juce::jmin(presetCount - 1, processor.getCurrentProgram() + 1)); };
    for (auto* b : {&browserButton, &favouriteButton, &previousButton, &nextButton}) {
        b->setColour(juce::TextButton::buttonColourId, panel2);
        b->setColour(juce::TextButton::textColourOffId, cream);
        addAndMakeVisible(*b);
    }

    mutateModeBox.addItemList({"SUBTLE", "CREATIVE", "EXTREME", "PSYCHEDELIC", "DUB", "ORGANIC"}, 1);
    mutateModeBox.setSelectedId(2, juce::dontSendNotification);
    mutateModeBox.setColour(juce::ComboBox::backgroundColourId, panel2);
    mutateModeBox.setColour(juce::ComboBox::textColourId, cream);
    mutateIntensity.setSliderStyle(juce::Slider::LinearHorizontal);
    mutateIntensity.setRange(0.0, 1.0, 0.01);
    mutateIntensity.setValue(0.35, juce::dontSendNotification);
    mutateIntensity.setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 20);
    mutateIntensity.setColour(juce::Slider::trackColourId, green);
    mutateIntensity.setColour(juce::Slider::thumbColourId, gold);
    mutateIntensity.setColour(juce::Slider::textBoxTextColourId, cream);
    mutateIntensity.setColour(juce::Slider::textBoxBackgroundColourId, panel2);
    mutateButton.onClick = [this] {
        mutationSnapshot = processor.parameters.copyState();
        const auto mode = mutateModeBox.getSelectedId();
        const float amount = (float)mutateIntensity.getValue();
        juce::Random random;
        const std::array<const char*, 14> ids{"attack", "decay", "sustain", "release", "cutoff", "resonance", "drive", "sub", "width", "chorus", "delay", "reverb", "lfoRate", "lfoDepth"};
        for (size_t n = 0; n < ids.size(); ++n) {
            auto* parameter = processor.parameters.getParameter(ids[n]);
            if (parameter == nullptr) continue;
            const float current = parameter->getValue();
            float spread = amount * 0.22f;
            if (mode == 1) spread *= 0.35f;                         // subtle
            else if (mode == 3) spread = juce::jmin(1.0f, amount); // extreme
            else if (mode == 4) spread = juce::jmin(0.8f, amount * 0.7f); // psychedelic
            else if (mode == 5) spread *= 0.6f;                    // dub
            else if (mode == 6) spread *= 0.45f;                   // organic
            const float delta = (random.nextFloat() * 2.0f - 1.0f) * spread;
            float target = juce::jlimit(0.0f, 1.0f, current + delta);
            if (mode == 4 && n == 12) target = juce::jlimit(0.0f, 1.0f, amount * (0.25f + random.nextFloat() * 0.75f));
            if (mode == 5 && (n == 9 || n == 10 || n == 11)) target = juce::jmax(target, 0.2f + random.nextFloat() * amount * 0.6f);
            if (mode == 6 && (n == 0 || n == 3)) target = juce::jlimit(0.0f, 1.0f, current * (0.8f + random.nextFloat() * 0.4f));
            parameter->setValueNotifyingHost(target);
        }
        undoMutationButton.setEnabled(true);
    };
    undoMutationButton.setEnabled(false);
    undoMutationButton.onClick = [this] {
        if (mutationSnapshot.isValid()) {
            processor.parameters.replaceState(mutationSnapshot.createCopy());
            mutationSnapshot = {};
            undoMutationButton.setEnabled(false);
        }
    };
    savePresetButton.onClick = [this] {
        presetChooser = std::make_unique<juce::FileChooser>("Save Rastamanchik patch", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.xml");
        juce::Component::SafePointer<RastamanchikAudioProcessorEditor> safeThis(this);
        presetChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
            [safeThis](const juce::FileChooser& chooser) {
                if (safeThis == nullptr) return;
                const auto file = chooser.getResult();
                if (file == juce::File{}) return;
                auto xml = safeThis->processor.parameters.copyState().createXml();
                if (xml != nullptr) xml->writeTo(file.withFileExtension(".xml"));
            }, nullptr);
    };
    favouritesOnlyButton.onClick = [this] {
        favouritesOnly = !favouritesOnly;
        favouritesOnlyButton.setToggleState(favouritesOnly, juce::dontSendNotification);
        refreshPresetList();
    };
    for (auto* b : {&mutateButton, &undoMutationButton, &savePresetButton, &favouritesOnlyButton}) {
        b->setColour(juce::TextButton::buttonColourId, panel2);
        b->setColour(juce::TextButton::textColourOffId, cream);
        b->setClickingTogglesState(false);
        addAndMakeVisible(*b);
    }
    addAndMakeVisible(mutateModeBox);
    addAndMakeVisible(mutateIntensity);

    categoryBox.addItemList(families, 1);
    categoryBox.setColour(juce::ComboBox::backgroundColourId, panel2);
    categoryBox.setColour(juce::ComboBox::textColourId, cream);
    categoryBox.onChange = [this] { selectedCategory = categoryBox.getText(); refreshPresetList(); };
    sortBox.addItem("Sort: preset order", 1);
    sortBox.addItem("Sort: name A-Z", 2);
    sortBox.addItem("Sort: family", 3);
    sortBox.setColour(juce::ComboBox::backgroundColourId, panel2);
    sortBox.setColour(juce::ComboBox::textColourId, cream);
    sortBox.onChange = [this] { sortMode = sortBox.getSelectedId() - 1; refreshPresetList(); };
    for (auto* box : {&categoryBox, &sortBox}) addChildComponent(*box);

    searchBox.setTextToShowWhenEmpty("Search 228 patches...", muted);
    searchBox.setColour(juce::TextEditor::backgroundColourId, panel2);
    searchBox.setColour(juce::TextEditor::textColourId, cream);
    searchBox.setColour(juce::TextEditor::outlineColourId, ink.brighter(0.35f));
    searchBox.onTextChange = [this] { searchText = searchBox.getText().trim(); refreshPresetList(); };
    addChildComponent(searchBox);
    presetList.setModel(this);
    presetList.setColour(juce::ListBox::backgroundColourId, panel);
    presetList.setRowHeight(34);
    addChildComponent(presetList);
    presetInfo.setText("228 procedural programs  /  family labels are derived from program names", juce::dontSendNotification);
    presetInfo.setColour(juce::Label::textColourId, muted);
    presetInfo.setFont(juce::Font(juce::FontOptions(11.0f)));
    addChildComponent(presetInfo);

    waveBox.addItemList({"SAW", "PULSE", "TRIANGLE", "SINE"}, 1);
    waveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters, "wave", waveBox);
    addAndMakeVisible(waveBox);
    addKnob(attack, "ATTACK", "attack"); addKnob(decay, "DECAY", "decay");
    addKnob(sustain, "SUSTAIN", "sustain"); addKnob(release, "RELEASE", "release");
    addKnob(cutoff, "CUTOFF", "cutoff"); addKnob(resonance, "RESONANCE", "resonance");
    addKnob(drive, "DRIVE", "drive"); addKnob(sub, "SUB", "sub");
    addKnob(lfoRate, "LFO RATE", "lfoRate"); addKnob(lfoDepth, "LFO DEPTH", "lfoDepth");
    addKnob(width, "WIDTH", "width"); addKnob(chorus, "CHORUS MIX", "chorus");
    addKnob(delay, "DUB SEND", "delay"); addKnob(reverb, "REVERB MIX", "reverb");
    addKnob(master, "OUTPUT", "master");
    chorusAttachment = std::make_unique<ButtonAttachment>(processor.parameters, "chorusOn", chorusOn);
    delayAttachment = std::make_unique<ButtonAttachment>(processor.parameters, "delayOn", delayOn);
    reverbAttachment = std::make_unique<ButtonAttachment>(processor.parameters, "reverbOn", reverbOn);
    for (auto* b : {&chorusOn, &delayOn, &reverbOn}) {
        b->setColour(juce::ToggleButton::textColourId, cream);
        b->setColour(juce::ToggleButton::tickColourId, green);
        addAndMakeVisible(*b);
    }
    keyboard.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, cream);
    keyboard.setColour(juce::MidiKeyboardComponent::blackNoteColourId, ink);
    keyboard.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId, panel2);
    keyboard.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, green.withAlpha(0.5f));
    keyboard.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, red.withAlpha(0.65f));
    addAndMakeVisible(keyboard);
    characterArt = juce::Drawable::createFromImageData(BinaryData::rastaman_svg, BinaryData::rastaman_svgSize);
    refreshPresetList();
    startTimerHz(30);
}

juce::String RastamanchikAudioProcessorEditor::categoryForPreset(int index) const {
    if (index < 0 || index >= presetCount)
        return {};
    // These are the existing name families in the procedural 228-program list,
    // not inferred sound categories or independently stored preset metadata.
    return families[(index / 16) + 1];
}

void RastamanchikAudioProcessorEditor::refreshPresetList() {
    visiblePresets.clear();
    for (int i = 0; i < presetCount; ++i) {
        const auto category = categoryForPreset(i);
        if (selectedCategory != "All" && selectedCategory != category) continue;
        if (favouritesOnly && !favourites[(size_t)i]) continue;
        if (searchText.isNotEmpty() && !presetNames[i].containsIgnoreCase(searchText) && !category.containsIgnoreCase(searchText)) continue;
        visiblePresets.push_back(i);
    }
    if (sortMode == 1) std::stable_sort(visiblePresets.begin(), visiblePresets.end(), [this](int a, int b) { return presetNames[a].compareIgnoreCase(presetNames[b]) < 0; });
    else if (sortMode == 2) std::stable_sort(visiblePresets.begin(), visiblePresets.end(), [this](int a, int b) { return categoryForPreset(a) < categoryForPreset(b); });
    presetList.updateContent();
    presetList.repaint();
    presetInfo.setText(juce::String(visiblePresets.size()) + " patches  /  screamsouljah & sinnydreamboy", juce::dontSendNotification);
}

void RastamanchikAudioProcessorEditor::selectPreset(int index) {
    if (index < 0 || index >= presetCount) return;
    processor.setCurrentProgram(index);
    presetBox.setSelectedId(index + 1, juce::dontSendNotification);
    favouriteButton.setButtonText(favourites[(size_t)index] ? "★" : "☆");
    repaint();
}

int RastamanchikAudioProcessorEditor::getNumRows() { return (int)visiblePresets.size(); }

void RastamanchikAudioProcessorEditor::paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) {
    if (row < 0 || row >= (int)visiblePresets.size()) return;
    const int i = visiblePresets[(size_t)row];
    const bool current = i == processor.getCurrentProgram();
    g.fillAll(selected || current ? panel2 : panel);
    if (current) { g.setColour(green); g.fillRect(0, 0, 3, h); }
    g.setColour(favourites[(size_t)i] ? gold : cream);
    g.setFont(juce::Font(juce::FontOptions(12.0f, current ? juce::Font::bold : juce::Font::plain)));
    g.drawText(presetNames[i], 12, 0, juce::jmax(90, w - 260), h, juce::Justification::centredLeft, true);
    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(10.0f)));
    g.drawText(categoryForPreset(i), w - 118, 0, 110, h, juce::Justification::centredLeft, true);
}

void RastamanchikAudioProcessorEditor::listBoxItemClicked(int row, const juce::MouseEvent&) {
    if (row >= 0 && row < (int)visiblePresets.size()) selectPreset(visiblePresets[(size_t)row]);
}
void RastamanchikAudioProcessorEditor::listBoxItemDoubleClicked(int row, const juce::MouseEvent&) {
    if (row >= 0 && row < (int)visiblePresets.size()) { selectPreset(visiblePresets[(size_t)row]); browserOpen = false; resized(); repaint(); }
}

void RastamanchikAudioProcessorEditor::addKnob(juce::Slider& s, const juce::String& name, const juce::String& id) {
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 66, 18);
    s.setColour(juce::Slider::rotarySliderFillColourId, green);
    s.setColour(juce::Slider::rotarySliderOutlineColourId, muted.withAlpha(0.22f));
    s.setColour(juce::Slider::thumbColourId, gold);
    s.setColour(juce::Slider::textBoxTextColourId, cream);
    s.setColour(juce::Slider::textBoxBackgroundColourId, panel2);
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.setName(name);
    addAndMakeVisible(s);
    attachments.push_back(std::make_unique<SliderAttachment>(processor.parameters, id, s));
}

void RastamanchikAudioProcessorEditor::timerCallback() {
    processor.copyScopeData(scopeSamples.data(), static_cast<int>(scopeSamples.size()));
    const float level = processor.getOutputLevel();
    smoothedLevel = smoothedLevel * 0.72f + level * 0.28f;
    puffPhase += 0.075f + smoothedLevel * 0.45f;
    if (puffPhase > juce::MathConstants<float>::twoPi) puffPhase -= juce::MathConstants<float>::twoPi;
    repaint(0, 0, getWidth(), 118);
}

void RastamanchikAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(ink);
    auto area = getLocalBounds();
    g.setColour(panel);
    g.fillRoundedRectangle(16.0f, 122.0f, (float)getWidth() - 32.0f, 198.0f, 9.0f);
    g.fillRoundedRectangle(16.0f, 332.0f, (float)getWidth() - 32.0f, 218.0f, 9.0f);
    g.fillRoundedRectangle(16.0f, 562.0f, (float)getWidth() - 32.0f, 106.0f, 9.0f);
    g.setColour(panel2);
    g.fillRoundedRectangle(28.0f, 150.0f, (float)getWidth() - 56.0f, 1.0f, 0.5f);
    g.setColour(green); g.fillRect(16.0f, 116.0f, 3.0f, 198.0f);
    g.setColour(red); g.fillRect(16.0f, 326.0f, 3.0f, 218.0f);
    g.setColour(gold); g.fillRect(16.0f, 556.0f, 3.0f, 106.0f);
    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("SYNTH ENGINE  /  OSCILLATOR + FILTER + ENVELOPE", 30, 128, 420, 18, juce::Justification::left);
    g.drawText("MOVEMENT  /  LFO + WIDTH + DUB EFFECTS", 30, 338, 390, 18, juce::Justification::left);
    g.drawText("PERFORMANCE  /  MIDI KEYBOARD", 30, 568, 280, 18, juce::Justification::left);

    // Real-time mono output scope: samples are copied from the processor's post-FX ring buffer.
    const juce::Rectangle<float> scope(28.0f, 76.0f, juce::jmax(180.0f, (float)getWidth() - 200.0f), 32.0f);
    g.setColour(panel);
    g.fillRoundedRectangle(scope, 4.0f);
    g.setColour(green.withAlpha(0.28f));
    g.drawHorizontalLine((int)(scope.getCentreY()), scope.getX() + 4.0f, scope.getRight() - 4.0f);
    juce::Path waveform;
    const float amplitude = scope.getHeight() * 0.43f;
    const float xStep = scope.getWidth() / (float)(scopeSamples.size() - 1);
    for (size_t i = 0; i < scopeSamples.size(); ++i) {
        const float x = scope.getX() + (float)i * xStep;
        const float y = scope.getCentreY() - juce::jlimit(-1.0f, 1.0f, scopeSamples[i]) * amplitude;
        if (i == 0) waveform.startNewSubPath(x, y); else waveform.lineTo(x, y);
    }
    g.setColour(green.brighter(0.25f));
    g.strokePath(waveform, juce::PathStrokeType(1.35f));

    const auto character = juce::Rectangle<int>(getWidth() - 145, 8, 118, 102);
    g.setColour(panel); g.fillRoundedRectangle(character.toFloat(), 8.0f);
    g.setColour(gold.withAlpha(0.3f)); g.drawRoundedRectangle(character.toFloat(), 8.0f, 1.0f);
    if (characterArt != nullptr) characterArt->drawWithin(g, juce::Rectangle<float>((float)getWidth() - 138.0f, 11.0f, 104.0f, 92.0f), juce::RectanglePlacement::centred, 1.0f);
    if (smoothedLevel > 0.008f) {
        const float puff = 3.0f + 8.0f * (0.5f + 0.5f * std::sin(puffPhase));
        const float sx = (float)getWidth() - 68.0f + 2.0f * std::sin(puffPhase * 0.7f);
        const float sy = 62.0f - std::fmod(puffPhase * 4.0f, 23.0f);
        g.setColour(cream.withAlpha(juce::jlimit(0.08f, 0.4f, smoothedLevel * 1.8f)));
        g.drawEllipse(sx, sy, puff, puff, 1.2f);
    }

    if (browserOpen) {
        const auto overlay = getLocalBounds().reduced(18).withTop(118).withBottom(getHeight() - 22);
        g.setColour(ink.withAlpha(0.985f)); g.fillRoundedRectangle(overlay.toFloat(), 10.0f);
        g.setColour(green.withAlpha(0.65f)); g.drawRoundedRectangle(overlay.toFloat(), 10.0f, 1.2f);
        g.setColour(cream); g.setFont(juce::Font(juce::FontOptions(14.0f, juce::Font::bold)));
        g.drawText("PATCH LIBRARY", overlay.getX() + 14, overlay.getY() + 8, 190, 22, juce::Justification::left);
        g.setColour(muted); g.setFont(juce::Font(juce::FontOptions(10.0f)));
        g.drawText("NAME", overlay.getX() + 18, overlay.getY() + 92, 250, 20, juce::Justification::left);
        g.drawText("PROGRAM FAMILY", overlay.getRight() - 250, overlay.getY() + 92, 110, 20, juce::Justification::left);
        g.drawText("AUTHOR / BANK / DATE: NOT STORED", overlay.getRight() - 140, overlay.getY() + 92, 130, 20, juce::Justification::left);
    }
}

void RastamanchikAudioProcessorEditor::resized() {
    const int w = getWidth();
    brand.setBounds(24, 10, 290, 34);
    subtitle.setBounds(27, 44, 315, 17);
    presetLabel.setBounds(330, 16, 46, 18);
    previousButton.setBounds(376, 13, 30, 28);
    const int presetWidth = juce::jlimit(150, 280, w - 690);
    presetBox.setBounds(410, 12, presetWidth, 30);
    nextButton.setBounds(presetBox.getRight() + 4, 13, 30, 28);
    favouriteButton.setBounds(nextButton.getRight() + 4, 13, 34, 28);
    browserButton.setBounds(favouriteButton.getRight() + 6, 13, 86, 28);
    waveBox.setBounds(330, 47, 110, 26);
    mutateModeBox.setBounds(448, 47, 112, 26);
    mutateIntensity.setBounds(566, 47, 120, 26);
    mutateButton.setBounds(692, 47, 72, 26);
    undoMutationButton.setBounds(770, 47, 58, 26);
    savePresetButton.setBounds(834, 47, 112, 26);
    favouritesOnlyButton.setBounds(950, 47, 120, 26);
    keyboard.setBounds(30, 591, w - 60, 59);

    const int left = 28, gap = 6;
    const int cell = (w - 56 - 7 * gap) / 8;
    juce::Slider* top[]{&attack, &decay, &sustain, &release, &cutoff, &resonance, &drive, &sub};
    for (int i = 0; i < 8; ++i) top[i]->setBounds(left + i * (cell + gap), 164, cell, 142);
    const int cell2 = (w - 56 - 6 * gap) / 7;
    juce::Slider* lower[]{&lfoRate, &lfoDepth, &width, &chorus, &delay, &reverb, &master};
    for (int i = 0; i < 7; ++i) lower[i]->setBounds(left + i * (cell2 + gap), 370, cell2, 145);
    chorusOn.setBounds(30 + cell2 * 3 + gap * 3, 514, 98, 22);
    delayOn.setBounds(30 + cell2 * 4 + gap * 4, 514, 110, 22);
    reverbOn.setBounds(30 + cell2 * 5 + gap * 5, 514, 100, 22);

    const auto overlay = getLocalBounds().reduced(18).withTop(118).withBottom(getHeight() - 22);
    const int ox = overlay.getX(), oy = overlay.getY(), ow = overlay.getWidth();
    categoryBox.setBounds(ox + 14, oy + 38, 150, 28);
    bankBox.setBounds(ox + 172, oy + 38, 160, 28);
    searchBox.setBounds(ox + 340, oy + 38, juce::jmax(120, ow - 560), 28);
    sortBox.setBounds(ox + ow - 210, oy + 38, 196, 28);
    presetList.setBounds(ox + 12, oy + 116, ow - 24, juce::jmax(100, overlay.getHeight() - 158));
    presetInfo.setBounds(ox + 14, overlay.getBottom() - 30, ow - 28, 20);
    categoryBox.setVisible(browserOpen); bankBox.setVisible(browserOpen); searchBox.setVisible(browserOpen);
    sortBox.setVisible(browserOpen); presetList.setVisible(browserOpen); presetInfo.setVisible(browserOpen);
}

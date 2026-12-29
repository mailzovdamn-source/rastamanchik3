#include "PluginEditor.h"
#include <BinaryData.h>
#include <juce_graphics/juce_graphics.h>

namespace {
const juce::Colour ink{0xff171713}, panel{0xff24251d}, gold{0xffe6b83f}, green{0xff72964d}, red{0xffb94e3d}, cream{0xffeee6ce};
}

RastamanchikAudioProcessorEditor::RastamanchikAudioProcessorEditor(RastamanchikAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(820, 600);
    brand.setText("RASTAMANCHIK", juce::dontSendNotification);
    brand.setFont(juce::Font(juce::FontOptions(34.0f, juce::Font::bold)));
    brand.setColour(juce::Label::textColourId, gold);
    addAndMakeVisible(brand);
    subtitle.setText("ROOTS • DUB • PSYCHEDELIC SYNTH", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    subtitle.setColour(juce::Label::textColourId, cream.withAlpha(0.7f));
    addAndMakeVisible(subtitle);
    presetLabel.setText("PATCH", juce::dontSendNotification);
    presetLabel.setColour(juce::Label::textColourId, cream);
    addAndMakeVisible(presetLabel);
    for (int i=0;i<processor.getNumPrograms();++i) presetBox.addItem(processor.getProgramName(i), i+1);
    presetBox.setSelectedId(processor.getCurrentProgram()+1, juce::dontSendNotification);
    presetBox.onChange = [this] { const int i=presetBox.getSelectedId()-1; processor.setCurrentProgram(i); presetBox.setText(processor.getProgramName(i), juce::dontSendNotification); };
    addAndMakeVisible(presetBox);
    waveBox.addItemList({"SAW", "PULSE", "TRIANGLE", "SINE"}, 1);
    waveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters, "wave", waveBox);
    addAndMakeVisible(waveBox);
    addKnob(attack, "ATTACK", "attack"); addKnob(decay, "DECAY", "decay"); addKnob(sustain, "SUSTAIN", "sustain"); addKnob(release, "RELEASE", "release");
    addKnob(cutoff, "FILTER", "cutoff"); addKnob(resonance, "RESONANCE", "resonance"); addKnob(drive, "DRIVE", "drive"); addKnob(sub, "SUB BASS", "sub");
    addKnob(width, "WIDTH", "width"); addKnob(chorus, "CHORUS MIX", "chorus"); addKnob(delay, "DUB SEND", "delay"); addKnob(reverb, "REVERB MIX", "reverb"); addKnob(master, "OUTPUT", "master");
    chorusAttachment=std::make_unique<ButtonAttachment>(processor.parameters,"chorusOn",chorusOn);
    delayAttachment=std::make_unique<ButtonAttachment>(processor.parameters,"delayOn",delayOn);
    reverbAttachment=std::make_unique<ButtonAttachment>(processor.parameters,"reverbOn",reverbOn);
    for(auto* b:{&chorusOn,&delayOn,&reverbOn}) { b->setColour(juce::ToggleButton::textColourId,cream); addAndMakeVisible(*b); }
    characterArt = juce::Drawable::createFromImageData(BinaryData::rastaman_svg, BinaryData::rastaman_svgSize);
    startTimerHz(30);
}
void RastamanchikAudioProcessorEditor::addKnob(juce::Slider& s,const juce::String& name,const juce::String& id) {
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,64,18);
    s.setColour(juce::Slider::rotarySliderFillColourId,green);
    s.setColour(juce::Slider::rotarySliderOutlineColourId,cream.withAlpha(0.16f));
    s.setColour(juce::Slider::thumbColourId,gold);
    s.setColour(juce::Slider::textBoxTextColourId,cream);
    s.setColour(juce::Slider::textBoxBackgroundColourId,panel);
    s.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
    s.setName(name); addAndMakeVisible(s);
    attachments.push_back(std::make_unique<SliderAttachment>(processor.parameters,id,s));
}
void RastamanchikAudioProcessorEditor::timerCallback() {
    const float level = processor.getOutputLevel();
    smoothedLevel = smoothedLevel * 0.72f + level * 0.28f;
    puffPhase += 0.075f + smoothedLevel * 0.45f;
    if (puffPhase > juce::MathConstants<float>::twoPi)
        puffPhase -= juce::MathConstants<float>::twoPi;
    repaint(672, 8, 118, 132);
}
void RastamanchikAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(ink);
    g.setColour(green.withAlpha(0.17f));
    for(int x=-80;x<getWidth()+80;x+=24) g.drawLine((float)x,0.0f,(float)(x+200),600.0f,1.0f);
    g.setColour(panel); g.fillRoundedRectangle(18.0f,112.0f,784.0f,244.0f,12.0f);
    g.fillRoundedRectangle(18.0f,372.0f,784.0f,128.0f,12.0f);
    g.setColour(gold); g.fillRect(18.0f,106.0f,784.0f,3.0f);
    g.setColour(cream.withAlpha(0.7f)); g.setFont(juce::Font(juce::FontOptions(11.0f,juce::Font::bold)));
    g.drawText("ENVELOPE & TONE",30,118,180,18,juce::Justification::left);
    g.drawText("MOVEMENT / FX — OFF BY DEFAULT",30,378,360,18,juce::Justification::left);
    // Draw the original roots character. Puff rings drift while the synth output is active.
    const auto character = getLocalBounds().withPosition(0, 0).withSize(112, 132).withPosition(672, 8);
    g.setColour(panel.withAlpha(0.96f));
    g.fillRoundedRectangle(character.toFloat(), 10.0f);
    g.setColour(gold.withAlpha(0.42f));
    g.drawRoundedRectangle(character.toFloat(), 10.0f, 1.0f);
    if (characterArt != nullptr)
        characterArt->drawWithin(g, juce::Rectangle<float>(681.0f, 12.0f, 94.0f, 111.0f), juce::RectanglePlacement::centred, 1.0f);
    if (smoothedLevel > 0.008f) {
        const float puff = 4.0f + 10.0f * (0.5f + 0.5f * std::sin(puffPhase));
        const float smokeX = 744.0f + 3.0f * std::sin(puffPhase * 0.7f);
        const float smokeY = 76.0f - std::fmod(puffPhase * 5.0f, 28.0f);
        g.setColour(cream.withAlpha(juce::jlimit(0.08f, 0.55f, smoothedLevel * 2.4f)));
        g.drawEllipse(smokeX, smokeY, puff, puff, 1.7f);
        g.drawEllipse(smokeX + 8.0f, smokeY - 9.0f, puff * 0.7f, puff * 0.7f, 1.3f);
    }
    g.setColour(gold.withAlpha(0.9f)); g.setFont(juce::Font(juce::FontOptions(10.0f)));
    g.drawText("228 ORIGINAL PATCHES  •  NO INCLUDED SAMPLES",24,555,400,20,juce::Justification::left);
    g.drawText("made by screamsouljah & sinnydreamboy",450,555,350,20,juce::Justification::right);
}
void RastamanchikAudioProcessorEditor::resized() {
    brand.setBounds(24,16,360,46); subtitle.setBounds(27,62,330,20);
    presetLabel.setBounds(430,25,55,22); presetBox.setBounds(488,22,285,30); waveBox.setBounds(488,61,140,26);
    const int topXs[]{28,128,228,328,428,528,628,728};
    juce::Slider* top[]{&attack,&decay,&sustain,&release,&cutoff,&resonance,&drive,&sub};
    for(int i=0;i<8;++i) top[i]->setBounds(topXs[i],145,76,185);
    const int botXs[]{55,190,325,460,595,710};
    juce::Slider* bot[]{&width,&chorus,&delay,&reverb,&master};
    for(int i=0;i<5;++i) bot[i]->setBounds(botXs[i],397,94,92);
    chorusOn.setBounds(165,482,100,20); delayOn.setBounds(300,482,110,20); reverbOn.setBounds(435,482,100,20);
}

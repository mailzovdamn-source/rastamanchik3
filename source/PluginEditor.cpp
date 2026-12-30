#include "PluginEditor.h"
#include <BinaryData.h>
#include <cmath>
#include <algorithm>

namespace {
const juce::Colour bg{0xff121417}, card{0xff171a1f}, edge{0xff2a2f38}, ink{0xfff1f3f5}, muted{0xff939da9};
const juce::Colour red{0xffe53935}, gold{0xffffb300}, green{0xff00c853};
juce::Image asset(const char* name) {
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i) {
        const auto original = juce::String(BinaryData::originalFilenames[i]);
        if (original == name) {
            int bytes = 0;
            const auto* data = BinaryData::getNamedResource(BinaryData::namedResourceList[i], bytes);
            if (data != nullptr && bytes > 0)
                return juce::ImageFileFormat::loadFrom(data, static_cast<size_t>(bytes));
        }
    }
    return {};
}
void imageIn(juce::Graphics& g, const juce::Image& image, juce::Rectangle<float> r, float opacity) {
    if (!image.isValid()) return;
    g.setOpacity(opacity);
    g.drawImageWithin(image, (int)r.getX(), (int)r.getY(), (int)r.getWidth(), (int)r.getHeight(),
                      juce::RectanglePlacement::centred);
    g.setOpacity(1.0f);
}
juce::Image keyWhite(juce::Image image) {
    if (!image.isValid()) return {};
    juce::Image out(juce::Image::ARGB, image.getWidth(), image.getHeight(), true);
    for (int y = 0; y < image.getHeight(); ++y)
        for (int x = 0; x < image.getWidth(); ++x) {
            auto c = image.getPixelAt(x,y);
            const float lo = juce::jmin(c.getFloatRed(), juce::jmin(c.getFloatGreen(), c.getFloatBlue()));
            out.setPixelAt(x,y,c.withMultipliedAlpha(juce::jlimit(0.0f,1.0f,(0.98f-lo)/0.22f)));
        }
    return out;
}
}

RastamanchikAudioProcessorEditor::Theme::Theme() {
    setColour(juce::ComboBox::backgroundColourId, card);
    setColour(juce::ComboBox::textColourId, ink);
    setColour(juce::ComboBox::outlineColourId, edge);
    setColour(juce::PopupMenu::backgroundColourId, card);
    setColour(juce::PopupMenu::textColourId, ink);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, edge);
    setColour(juce::TextButton::buttonColourId, card);
    setColour(juce::TextButton::textColourOffId, ink);
    setColour(juce::Slider::textBoxTextColourId, ink);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}
void RastamanchikAudioProcessorEditor::Theme::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
    float pos, float start, float end, juce::Slider& s) {
    auto r = juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h).reduced(3.0f);
    const float radius = juce::jmin(r.getWidth(),r.getHeight()) * 0.5f;
    if (radius < 3.0f) return;
    const auto c = r.getCentre();
    const float angle = start + pos * (end-start);
    auto arc = [&](float to, juce::Colour col) {
        juce::Path p;
        p.addCentredArc(c.x,c.y,radius-1.5f,radius-1.5f,0.0f,start,to,true);
        g.setColour(col); g.strokePath(p,juce::PathStrokeType(3.0f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    };
    arc(end,edge);
    if (pos > 0.001f) arc(angle,s.findColour(juce::Slider::rotarySliderFillColourId));
    g.setColour(bg); g.fillEllipse(r.reduced(5.0f));
    juce::Path pointer; pointer.addRoundedRectangle(-1.25f,-radius+7.0f,2.5f,radius*0.42f,1.0f);
    g.setColour(ink); g.fillPath(pointer,juce::AffineTransform::rotation(angle).translated(c.x,c.y));
}
RastamanchikAudioProcessorEditor::Knob::Knob(APVTS& state, const char* id, const juce::String& caption,
    juce::Colour accent, int diameter) : size(diameter) {
    label.setText(caption,juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(11.0f).withStyle("Bold"));
    label.setColour(juce::Label::textColourId,ink);
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,64,16);
    slider.setColour(juce::Slider::rotarySliderFillColourId,accent);
    slider.setName(caption);
    addAndMakeVisible(label); addAndMakeVisible(slider);
    attachment = std::make_unique<APVTS::SliderAttachment>(state,id,slider);
}
void RastamanchikAudioProcessorEditor::Knob::resized() {
    label.setBounds(0,0,getWidth(),16);
    const int h = size + 17;
    slider.setBounds((getWidth() - (size+8))/2,17,size+8,h);
}
RastamanchikAudioProcessorEditor::Hud::Hud(RastamanchikAudioProcessor& p) : processor(p) {
    if (auto svg = juce::Drawable::createFromImageData(BinaryData::mascot_svg, BinaryData::mascot_svgSize)) {
        mascot = juce::Image(juce::Image::ARGB, 480, 360, true);
        juce::Graphics g(mascot); svg->drawWithin(g, {0,0,480,360}, juce::RectanglePlacement::centred, 1.0f);
    }
    joint = keyWhite(asset("joint.png"));
    sun = asset("bg_rasta2.jpg"); badge = asset("badge_advisory.jpg");
    startTimerHz(45);
}
void RastamanchikAudioProcessorEditor::Hud::timerCallback() {
    const float target = juce::jlimit(0.0f,1.0f,processor.getOutputLevel());
    level += (target-level)*0.22f;
    approach += ((level > 0.012f ? 1.0f : 0.0f)-approach)*0.10f;
    phase = std::fmod(phase+0.12f,juce::MathConstants<float>::twoPi);
    ++tick;
    for (auto& p : puffs) {
        if (p.life > 0) { p.life -= 0.024f; p.y -= 0.012f; p.x += std::sin(phase+p.y*9.0f)*0.002f; }
    }
    if (level > 0.02f && tick % 3 == 0) {
        for (auto& p : puffs) if (p.life <= 0) {
            p = {0.57f+random.nextFloat()*0.03f,0.58f,0.75f+random.nextFloat()*0.25f}; break;
        }
    }
    repaint();
}
void RastamanchikAudioProcessorEditor::Hud::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat();
    g.setColour(card); g.fillRoundedRectangle(r,7.0f);
    g.saveState();
    juce::Path clip; clip.addRoundedRectangle(r.reduced(1.0f),7.0f); g.reduceClipRegion(clip);
    imageIn(g,sun,r.reduced(5.0f),0.12f);
    juce::Path wave;
    for (int i=0;i<130;++i) {
        const float t=(float)i/129.0f;
        const float x=8.0f+t*(r.getWidth()-16.0f);
        const float y=r.getHeight()*0.55f + std::sin(t*20.0f+phase)*(2.0f+level*22.0f)*std::sin(t*juce::MathConstants<float>::pi);
        if (i==0) wave.startNewSubPath(x,y); else wave.lineTo(x,y);
    }
    g.setColour(green.withAlpha(0.65f)); g.strokePath(wave,juce::PathStrokeType(1.5f));
    if (!mascot.isValid()) {
        g.setColour(gold); g.setFont(juce::FontOptions(15.0f).withStyle("Bold"));
        g.drawText("RASTA / SIGNAL",r.toNearestInt(),juce::Justification::centred,false);
    }
    imageIn(g,mascot,{r.getWidth()*0.12f,3.0f,r.getWidth()*0.66f,r.getHeight()-6.0f},1.0f);
    auto j = juce::Rectangle<float>(r.getWidth()*(0.48f+(1.0f-approach)*0.09f),r.getHeight()*0.52f,r.getWidth()*0.20f,r.getHeight()*0.24f);
    imageIn(g,joint,j,1.0f);
    const auto tip=juce::Point<float>(j.getRight()-4.0f,j.getCentreY());
    g.setColour(juce::Colour(0xffff6d00).withAlpha(0.18f+level*0.7f)); g.fillEllipse(tip.x-7,tip.y-7,14,14);
    g.setColour(gold.withAlpha(0.2f+level*0.7f)); g.fillEllipse(tip.x-3,tip.y-3,6,6);
    for (const auto& p : puffs) if (p.life>0) {
        g.setColour(ink.withAlpha(0.22f*p.life));
        g.fillEllipse(p.x*r.getWidth(),p.y*r.getHeight(),3.0f+(1.0f-p.life)*4.0f,3.0f+(1.0f-p.life)*4.0f);
    }
    imageIn(g,badge,{r.getRight()-66.0f,5.0f,60.0f,27.0f},0.9f);
    g.restoreState(); g.setColour(edge); g.drawRoundedRectangle(r.reduced(0.5f),7.0f,1.0f);
}

RastamanchikAudioProcessorEditor::RastamanchikAudioProcessorEditor(RastamanchikAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p), hud(p),
      keyboard(p.keyboardState,juce::MidiKeyboardComponent::horizontalKeyboard) {
    backgrounds = {asset("bg_clef.jpg"), asset("bg_rasta.jpg"), asset("bg_rasta2.jpg"), asset("bg_runner.jpg")};
    setLookAndFeel(&theme); setResizable(false,false);
    addAndMakeVisible(hud); addAndMakeVisible(keyboard);
    const char* ids[] = {"attack","decay","sustain","release","cutoff","resonance","drive","sub","width","chorus","delay","reverb","master","lfoRate","lfoDepth","cutoff","drive","reverb","width","delay","master"};
    const char* labels[] = {"ATTACK","DECAY","SUSTAIN","RELEASE","CUTOFF","RESONANCE","DRIVE","SUB","WIDTH","CHORUS","DUB DELAY","REVERB","MASTER","LFO RATE","LFO DEPTH","TONE","DRIVE","SPACE","WIDTH","DUB FX","MASTER"};
    for (int i=0;i<21;++i) {
        knobs.push_back(std::make_unique<Knob>(p.parameters,ids[i],labels[i],
            i>=15 ? gold : (i<4 ? green : (i==6 ? red : gold)),i>=15 ? 54 : 38));
        addAndMakeVisible(*knobs.back());
    }
    voiceBox.addItemList({"MONO", "POLY"}, 1);
    voiceAttachment = std::make_unique<APVTS::ComboBoxAttachment>(p.parameters,"voiceMode",voiceBox);
    addAndMakeVisible(voiceBox);
    waveBox.addItemList({"SAW","PULSE","TRIANGLE","SINE"},1);
    waveAttachment = std::make_unique<APVTS::ComboBoxAttachment>(p.parameters,"wave",waveBox);
    addAndMakeVisible(waveBox);
    categoryBox.addItemList({"All","Leads","Synths","Bass","Guitar & Dub FX","Trip"},1);
    categoryBox.setSelectedId(1,juce::dontSendNotification);
    categoryBox.onChange = [this] { rebuildPresets(); };
    patchBox.onChange = [this] { selectPreset(patchBox.getSelectedId()-1); };
    for (auto* c : std::array<juce::Component*,10>{&patchBox,&categoryBox,&prev,&next,&save,&init,&trip,&undoButton,&load,&chorusOn}) addAndMakeVisible(*c);
    addAndMakeVisible(delayOn); addAndMakeVisible(reverbOn);
    fxAttachments[0] = std::make_unique<APVTS::ButtonAttachment>(p.parameters,"chorusOn",chorusOn);
    fxAttachments[1] = std::make_unique<APVTS::ButtonAttachment>(p.parameters,"delayOn",delayOn);
    fxAttachments[2] = std::make_unique<APVTS::ButtonAttachment>(p.parameters,"reverbOn",reverbOn);
    prev.onClick = [this] { auto it=std::find(visiblePrograms.begin(),visiblePrograms.end(),processor.getCurrentProgram());
        if (it!=visiblePrograms.end() && it!=visiblePrograms.begin()) selectPreset(*(it-1)); };
    next.onClick = [this] { auto it=std::find(visiblePrograms.begin(),visiblePrograms.end(),processor.getCurrentProgram());
        if (it!=visiblePrograms.end() && it+1!=visiblePrograms.end()) selectPreset(*(it+1)); };
    init.onClick = [this] { selectPreset(0); };
    trip.onClick = [this] { mutate(); }; undoButton.onClick = [this] { undo(); };
    save.onClick = [this] { savePatch(); }; load.onClick = [this] { loadPatch(); };
    rebuildPresets();
    setSize(1120,720);
    startTimerHz(20);
}
RastamanchikAudioProcessorEditor::~RastamanchikAudioProcessorEditor() {
    stopTimer(); if (chooser) chooser.reset(); setLookAndFeel(nullptr);
}
void RastamanchikAudioProcessorEditor::rebuildPresets() {
    patchBox.clear(juce::dontSendNotification); visiblePrograms.clear();
    const int category=categoryBox.getSelectedId()-1;
    for (int i=0;i<processor.getNumPrograms();++i) {
        const int group=juce::jmin(4,i*5/juce::jmax(1,processor.getNumPrograms()));
        if (category>0 && group!=category-1) continue;
        visiblePrograms.push_back(i); patchBox.addItem(processor.getProgramName(i),i+1);
    }
    patchBox.setSelectedId(processor.getCurrentProgram()+1,juce::dontSendNotification);
}
void RastamanchikAudioProcessorEditor::selectPreset(int i) {
    if (i<0 || i>=processor.getNumPrograms()) return;
    processor.setCurrentProgram(i);
    if (patchBox.getItemText(0).isEmpty() || patchBox.getSelectedId()!=i+1) {
        bool found=false; for (int n : visiblePrograms) if (n==i) found=true;
        if (!found) { categoryBox.setSelectedId(1,juce::dontSendNotification); rebuildPresets(); }
        patchBox.setSelectedId(i+1,juce::dontSendNotification);
    }
}
void RastamanchikAudioProcessorEditor::mutate() {
    history.push_back(processor.parameters.copyState());
    if (history.size()>16) history.erase(history.begin());
    const std::array<const char*,9> ids{"cutoff","resonance","drive","sub","width","chorus","delay","reverb","lfoDepth"};
    for (const auto* id : ids) if (auto* p=processor.parameters.getParameter(id)) {
        const float delta=(random.nextFloat()-0.5f)*0.28f;
        p->beginChangeGesture(); p->setValueNotifyingHost(juce::jlimit(0.0f,1.0f,p->getValue()+delta+(juce::String(id)=="delay" ? 0.12f : 0.0f))); p->endChangeGesture();
    }
    for (const auto* id : {"chorusOn","delayOn","reverbOn"}) if (auto* p=processor.parameters.getParameter(id)) {
        p->beginChangeGesture(); p->setValueNotifyingHost(1.0f); p->endChangeGesture();
    }
}
void RastamanchikAudioProcessorEditor::undo() {
    if (history.empty()) return;
    processor.applyStateSafely(history.back()); history.pop_back();
}
void RastamanchikAudioProcessorEditor::savePatch() {
    chooser=std::make_unique<juce::FileChooser>("Save patch",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Rastamanchik.rasta"),"*.rasta");
    juce::Component::SafePointer<RastamanchikAudioProcessorEditor> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,
        [safe](const juce::FileChooser& fc) { if (safe==nullptr) return; const auto f=fc.getResult();
            if (f!=juce::File{}) { auto xml=safe->processor.parameters.copyState().createXml(); if (xml) xml->writeTo(f); } });
}
void RastamanchikAudioProcessorEditor::loadPatch() {
    chooser=std::make_unique<juce::FileChooser>("Load patch",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),"*.rasta");
    juce::Component::SafePointer<RastamanchikAudioProcessorEditor> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
        [safe](const juce::FileChooser& fc) { if (safe==nullptr) return; auto xml=juce::XmlDocument::parse(fc.getResult());
            if (xml && xml->hasTagName(safe->processor.parameters.state.getType())) {
                safe->history.push_back(safe->processor.parameters.copyState());
                safe->processor.applyStateSafely(juce::ValueTree::fromXml(*xml)); } });
}
void RastamanchikAudioProcessorEditor::timerCallback() {
    const int current=processor.getCurrentProgram();
    if (patchBox.getSelectedId()!=current+1 && std::find(visiblePrograms.begin(),visiblePrograms.end(),current)!=visiblePrograms.end())
        patchBox.setSelectedId(current+1,juce::dontSendNotification);
    undoButton.setEnabled(!history.empty());
}
void RastamanchikAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(bg);
    for (size_t i=0; i<backgrounds.size(); ++i) {
        const auto& im=backgrounds[i]; if (im.isValid()) { g.setOpacity(0.06f); g.drawImageWithin(im,static_cast<int>(i)*280,44,280,594,juce::RectanglePlacement::centred); g.setOpacity(1.0f); }
    }
    auto panel=[&g](juce::Rectangle<float> r,const juce::String& title,juce::Colour accent) {
        g.setColour(card); g.fillRoundedRectangle(r,5.0f); g.setColour(edge); g.drawRoundedRectangle(r.reduced(0.5f),5.0f,1.0f);
        g.setColour(accent); g.setFont(juce::FontOptions(11.0f).withStyle("Bold"));
        g.drawText(title,(int)r.getX()+10,(int)r.getY()+4,(int)r.getWidth()-20,18,juce::Justification::centredLeft); };
    panel({0,0,1120,44},"",gold);
    g.setColour(gold); g.setFont(juce::FontOptions(20.0f).withStyle("Bold"));
    g.drawText("RASTAMANCHIK",12,0,190,44,juce::Justification::centredLeft);
    panel({12,52,318,167},"MACROS / A",gold); panel({790,52,318,167},"MACROS / B",green);
    panel({12,229,1096,194},"01 / SYNTHESIS",gold);
    panel({12,433,1096,194},"02 / MODULATION & FX",green);
    panel({12,635,1096,81},"",gold);
    const char* titles[]={"AMP ENV","FILTER","TONE SHAPER","OSCILLATOR","LFO","CHORUS","DUB DELAY","REVERB"};
    for (int i=0;i<8;++i) {
        const int x=20+(i%4)*272, y=i<4 ? 253 : 457;
        panel({(float)x,(float)y,264, i<4 ? 162.0f : 162.0f},titles[i],i<4 ? gold : green);
    }
}
void RastamanchikAudioProcessorEditor::placeCard(int index,juce::Rectangle<int> area,const std::vector<int>& controls) {
    juce::ignoreUnused(index);
    const int cell=area.getWidth()/juce::jmax(1,(int)controls.size());
    for (size_t i=0;i<controls.size();++i) {
        const int controlIndex = controls[i];
        if (controlIndex < 0 || static_cast<size_t>(controlIndex) >= knobs.size() || !knobs[static_cast<size_t>(controlIndex)])
            continue;
        knobs[static_cast<size_t>(controlIndex)]->setBounds(area.getX()+static_cast<int>(i)*cell,area.getY(),cell,area.getHeight());
    }
}
void RastamanchikAudioProcessorEditor::resized() {
    voiceBox.setBounds(998,7,110,30);
    prev.setBounds(204,7,27,30); patchBox.setBounds(234,7,205,30); next.setBounds(442,7,27,30);
    categoryBox.setBounds(475,7,130,30); save.setBounds(610,7,54,30); init.setBounds(668,7,48,30);
    load.setBounds(720,7,50,30); trip.setBounds(778,7,145,30); undoButton.setBounds(929,7,64,30);
    placeCard(0,{20,84,302,124},{15,16,17});
    placeCard(0,{798,84,302,124},{18,19,20});
    hud.setBounds(340,52,440,167);
    placeCard(0,{24,275,252,130},{0,1,2,3});
    placeCard(1,{296,275,252,130},{4,5});
    placeCard(2,{568,275,252,130},{6,7,8});
    waveBox.setBounds(851,296,222,30);
    placeCard(4,{296,480,252,108},{13,14});
    placeCard(5,{568,480,252,108},{9});
    placeCard(6,{840,480,252,108},{10});
    placeCard(7,{24,480,252,108},{11,12});
    chorusOn.setBounds(641,591,104,22); delayOn.setBounds(913,591,104,22); reverbOn.setBounds(95,591,104,22);
    keyboard.setBounds(20,639,1080,74);
}

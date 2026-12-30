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
juce::Typeface::Ptr loadFace(const char* name) {
    for (int i=0;i<BinaryData::namedResourceListSize;++i) {
        if (juce::String(BinaryData::originalFilenames[i])!=name) continue;
        int bytes=0;
        if (const auto* data=BinaryData::getNamedResource(BinaryData::namedResourceList[i],bytes))
            if (bytes>0) return juce::Typeface::createSystemTypefaceFor(data,static_cast<size_t>(bytes));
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
juce::Font RastamanchikAudioProcessorEditor::Theme::getLabelFont(juce::Label& label) {
    return bodyFace != nullptr ? juce::Font(juce::FontOptions(bodyFace).withHeight(11.0f)) : juce::LookAndFeel_V4::getLabelFont(label);
}
juce::Font RastamanchikAudioProcessorEditor::Theme::getComboBoxFont(juce::ComboBox& box) {
    return bodyFace != nullptr ? juce::Font(juce::FontOptions(bodyFace).withHeight(12.0f)) : juce::LookAndFeel_V4::getComboBoxFont(box);
}
juce::Font RastamanchikAudioProcessorEditor::Theme::getTextButtonFont(juce::TextButton& button, int height) {
    return bodyFace != nullptr ? juce::Font(juce::FontOptions(bodyFace).withHeight(12.0f)) : juce::LookAndFeel_V4::getTextButtonFont(button,height);
}
juce::Font RastamanchikAudioProcessorEditor::Theme::getPopupMenuFont() {
    return bodyFace != nullptr ? juce::Font(juce::FontOptions(bodyFace).withHeight(12.0f)) : juce::LookAndFeel_V4::getPopupMenuFont();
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
    slider.setTextBoxStyle(juce::Slider::NoTextBox,false,64,16);
    slider.addMouseListener(this, true);
    slider.setColour(juce::Slider::rotarySliderFillColourId,accent);
    slider.setName(caption);
    addAndMakeVisible(label); addAndMakeVisible(slider);
    attachment = std::make_unique<APVTS::SliderAttachment>(state,id,slider);
}
void RastamanchikAudioProcessorEditor::Knob::mouseDown(const juce::MouseEvent& e) {
    if (e.mods.isPopupMenu()) {
        valueVisible = !valueVisible;
        slider.setTextBoxStyle(valueVisible ? juce::Slider::TextBoxBelow : juce::Slider::NoTextBox, false, 64, 16);
        resized(); repaint();
    }
}
void RastamanchikAudioProcessorEditor::Knob::resized() {
    label.setBounds(0,0,getWidth(),16);
    const int h = size + (valueVisible ? 19 : 4);
    slider.setBounds((getWidth() - (size+8))/2,17,size+8,h);
}
RastamanchikAudioProcessorEditor::Hud::Hud(RastamanchikAudioProcessor& p) : processor(p) {
    auto render=[](const void* data, size_t bytes) {
        juce::Image image;
        if (auto svg=juce::Drawable::createFromImageData(data,bytes)) {
            image=juce::Image(juce::Image::ARGB,480,360,true);
            juce::Graphics g(image);
            svg->drawWithin(g,{0,0,480,360},juce::RectanglePlacement::centred,1.0f);
        }
        return image;
    };
    mascot=render(BinaryData::mascot_svg,BinaryData::mascot_svgSize);
    hand=render(BinaryData::mascot_hand_svg,BinaryData::mascot_hand_svgSize);
    sun=asset("bg_rasta2.jpg"); badge=asset("badge_advisory.jpg");
    lastRelease=processor.getReleaseSerial();
    startTimerHz(45);
}
void RastamanchikAudioProcessorEditor::Hud::timerCallback() {
    const bool held=processor.hasHeldKeys();
    const auto serial=processor.getReleaseSerial();
    const bool released=serial!=lastRelease;
    lastRelease=serial;
    // One continuous pose, even during fast retriggers or chords.
    const float goal=held ? 1.0f : 0.0f;
    approach+=(goal-approach)*(held ? 0.12f : 0.14f);
    if (std::abs(goal-approach)<0.001f) approach=goal;
    if (held) exhale=0.0f;
    else if (released) exhale=1.0f;
    else exhale=juce::jmax(0.0f,exhale-1.0f/65.0f);
    phase=std::fmod(phase+0.10f,juce::MathConstants<float>::twoPi);
    tick=(tick+1)%3600;
    for (auto& p:puffs) if (p.life>0) {
        p.life-=0.018f; p.x+=p.drift+std::sin(phase+p.y*0.09f)*0.045f;
        p.y-=0.22f; p.radius+=0.045f;
    }
    if (!held && exhale>0.08f && tick%2==0) {
        for (auto& p:puffs) if (p.life<=0) {
            p={119.0f+random.nextFloat()*2.0f,112.0f,0.7f+random.nextFloat()*0.3f,
               0.10f+random.nextFloat()*0.12f,1.5f+random.nextFloat()*2.5f};
            break;
        }
    }
    repaint();
}
void RastamanchikAudioProcessorEditor::Hud::paint(juce::Graphics& g) {
    const auto r=getLocalBounds().toFloat();
    g.setColour(card); g.fillRoundedRectangle(r,7.0f);
    g.saveState();
    juce::Path clip; clip.addRoundedRectangle(r.reduced(1.0f),7.0f); g.reduceClipRegion(clip);
    if (sun.isValid()) {
        g.setOpacity(0.14f); g.drawImageWithin(sun,0,0,getWidth(),getHeight(),juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination); g.setOpacity(1.0f);
    }
    const float floorY=std::round(r.getBottom()-12.0f);
    g.setColour(juce::Colour(0xff101316).withAlpha(0.82f)); g.fillRect(1.0f,floorY,r.getWidth()-2.0f,r.getBottom()-floorY);
    g.setColour(gold.withAlpha(0.36f)); g.drawHorizontalLine(static_cast<int>(floorY),1.0f,r.getWidth()-1.0f);
    const float artH=juce::jmax(1.0f,r.getHeight()-8.0f), scale=artH/180.0f;
    const float artW=240.0f*scale, artX=std::round((r.getWidth()-artW)*0.5f), artY=std::round(floorY-artH+3.0f);
    g.saveState();
    g.addTransform(juce::AffineTransform::scale(scale).translated(artX,artY));
    if (mascot.isValid()) g.drawImage(mascot,{0.0f,0.0f,240.0f,180.0f});
    // Shoulder stays fixed at the lower right. The wrist follows the grip;
    // only the paper mouthpiece touches the original lip contour at (115,111).
    if (hand.isValid()) {
        const float down=1.0f-juce::jlimit(0.0f,1.0f,approach);
        const float dx=down*27.0f + 5.0f*std::sin(down*juce::MathConstants<float>::pi) + processor.getPoseX();
        const float dy=down*33.0f + processor.getPoseY();
        const juce::Point<float> wrist{174.0f+dx,148.0f+dy};
        const juce::Point<float> shoulder{169.0f,176.0f};
        // A tapered forearm connects the moving wrist to the fixed shoulder.
        juce::Path arm;
        arm.startNewSubPath(shoulder.x-11.0f,shoulder.y+6.0f);
        arm.quadraticTo(shoulder.x-4.0f,shoulder.y-9.0f,wrist.x-7.0f,wrist.y-3.0f);
        arm.lineTo(wrist.x+6.0f,wrist.y-1.0f);
        arm.quadraticTo(shoulder.x+19.0f,shoulder.y-4.0f,shoulder.x+14.0f,shoulder.y+6.0f);
        arm.closeSubPath();
        g.setColour(juce::Colour(0xffad6945)); g.fillPath(arm);
        g.setColour(juce::Colour(0xff171820)); g.strokePath(arm,juce::PathStrokeType(2.2f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        g.saveState();
        g.addTransform(juce::AffineTransform::translation(dx,dy));
        g.drawImage(hand,{0.0f,0.0f,240.0f,180.0f});
        g.restoreState();
    }
    // Exhale particles originate at the lips; no separate glow overlay.
    for (const auto& p:puffs) if (p.life>0.0f) {
        const float radius=p.radius*2.2f;
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffe0e4e6).withAlpha(0.34f*p.life),p.x,p.y,
            juce::Colour(0xffc4cbd0).withAlpha(0.0f),p.x+radius,p.y,true));
        g.fillEllipse(p.x-radius,p.y-radius,radius*2,radius*2);
    }
    g.restoreState();
    imageIn(g,badge,{r.getRight()-66.0f,5.0f,60.0f,27.0f},0.9f);
    g.restoreState(); g.setColour(edge); g.drawRoundedRectangle(r.reduced(0.5f),7.0f,1.0f);
}
RastamanchikAudioProcessorEditor::RastamanchikAudioProcessorEditor(RastamanchikAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p), hud(p),
      keyboard(p.keyboardState,juce::MidiKeyboardComponent::horizontalKeyboard) {
    backgrounds = {asset("bg_clef.jpg"), asset("bg_rasta.jpg"), asset("bg_rasta2.jpg"), asset("bg_runner.jpg")};
    titleFace=loadFace("funhouse-unicode.ttf"); if (titleFace==nullptr) titleFace=loadFace("funhouse-unicode.otf");
    bodyFace=loadFace("new-salum-gothic.ttf"); if (bodyFace==nullptr) bodyFace=loadFace("new-salum-gothic.otf");
    theme.bodyFace=bodyFace;
    addAndMakeVisible(poseButton);
    poseButton.onClick=[this] { showPoseControls(); };
    setLookAndFeel(&theme); setResizable(false,false);
    addAndMakeVisible(hud); addAndMakeVisible(keyboard);
    const char* ids[] = {"attack","decay","sustain","release","cutoff","resonance","drive","sub","width","chorus","delay","reverb","master","lfoRate","lfoDepth","cutoff","drive","reverb","width","delay","master"};
    const char* labels[] = {"ATTACK","DECAY","SUSTAIN","RELEASE","CUTOFF","RESONANCE","DRIVE","SUB","WIDTH","CHORUS","DUB DELAY","REVERB","MASTER","LFO RATE","LFO DEPTH","TONE","DRIVE","SPACE","WIDTH","DUB FX","MASTER"};
    for (size_t i=0;i<std::size(ids);++i) {
        knobs.push_back(std::make_unique<Knob>(p.parameters,ids[i],labels[i],
            i>=15 ? gold : (i<4 ? green : (i==6 ? red : gold)),i>=15 ? 54 : 38));
        if (bodyFace!=nullptr) knobs.back()->label.setFont(juce::Font(juce::FontOptions(bodyFace).withHeight(11.0f)));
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
void RastamanchikAudioProcessorEditor::showPoseControls()
{
    struct PosePanel final : juce::Component
    {
        juce::Component::SafePointer<Hud> hud;
        juce::Slider x, y;
        juce::Label title{"", "HAND POSITION"}, xLabel{"", "LEFT / RIGHT"}, yLabel{"", "UP / DOWN"};
        juce::TextButton reset{"RESET"};
        explicit PosePanel(Hud& h) : hud(&h)
        {
            for (auto* l : {&title, &xLabel, &yLabel}) { l->setColour(juce::Label::textColourId, ink); addAndMakeVisible(*l); }
            for (auto* slider : {&x, &y}) {
                slider->setSliderStyle(juce::Slider::LinearHorizontal);
                slider->setTextBoxStyle(juce::Slider::TextBoxRight,false,52,22);
                slider->setRange(-35.0,35.0,0.5);
                addAndMakeVisible(*slider);
            }
            x.setValue(hud->getPoseX(),juce::dontSendNotification);
            y.setValue(hud->getPoseY(),juce::dontSendNotification);
            auto update=[this] { if (hud != nullptr) hud->setPoseOffset(static_cast<float>(x.getValue()),static_cast<float>(y.getValue())); };
            x.onValueChange=update; y.onValueChange=update;
            reset.onClick=[this] { x.setValue(0); y.setValue(0); };
            addAndMakeVisible(reset); setSize(300,150);
        }
        void paint(juce::Graphics& g) override { g.fillAll(card); }
        void resized() override {
            title.setBounds(12,5,270,24); xLabel.setBounds(12,31,110,18); x.setBounds(12,49,276,26);
            yLabel.setBounds(12,76,110,18); y.setBounds(12,94,276,26); reset.setBounds(206,123,82,23);
        }
    };
    auto panel=std::make_unique<PosePanel>(hud);
    juce::CallOutBox::launchAsynchronously(std::move(panel),poseButton.getScreenBounds(),nullptr);
}
void RastamanchikAudioProcessorEditor::timerCallback() {
    const int current=processor.getCurrentProgram();
    if (patchBox.getSelectedId()!=current+1 && std::find(visiblePrograms.begin(),visiblePrograms.end(),current)!=visiblePrograms.end())
        patchBox.setSelectedId(current+1,juce::dontSendNotification);
    undoButton.setEnabled(!history.empty());
}
void RastamanchikAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(bg);
    for (size_t i=0;i<backgrounds.size();++i) {
        if (!backgrounds[i].isValid()) continue;
        g.setOpacity(0.22f);
        g.drawImageWithin(backgrounds[i],static_cast<int>(i)*280,0,280,720,
                          juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
        g.setOpacity(1.0f);
    }
    auto panel=[&](juce::Rectangle<float> r,const juce::String& title,juce::Colour accent) {
        g.setColour(card.withAlpha(0.68f)); g.fillRoundedRectangle(r,5.0f);
        g.setColour(edge); g.drawRoundedRectangle(r.reduced(0.5f),5.0f,1.0f);
        g.setColour(accent);
        g.setFont(bodyFace!=nullptr ? juce::Font(juce::FontOptions(bodyFace).withHeight(11.0f)) : juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText(title,(int)r.getX()+10,(int)r.getY()+4,(int)r.getWidth()-20,18,juce::Justification::centredLeft);
    };
    panel({0,0,1120,44},"",gold);
    g.setColour(gold);
    g.setFont(titleFace!=nullptr ? juce::Font(juce::FontOptions(titleFace).withHeight(23.0f)) : juce::Font(juce::FontOptions(20.0f).withStyle("Bold")));
    g.drawText("RASTAMANCHIK",12,0,190,44,juce::Justification::centredLeft,true);
    panel({12,52,535,167},"MACROS / A",gold); panel({559,52,549,167},"MACROS / B",green);
    panel({12,229,1096,194},"01 / SYNTHESIS",gold);
    panel({12,433,1096,194},"02 / MODULATION & FX",green);
    panel({12,635,1096,81},"",gold);
    panel({20,253,230,162},"AMP ENV",gold);
    panel({258,253,142,162},"FILTER",gold);
    panel({408,253,142,162},"TONE SHAPER",gold);
    panel({846,253,258,162},"OSCILLATOR",gold);
    const char* titles[]={"REVERB / MASTER","LFO","CHORUS","DUB DELAY"};
    for (int i=0;i<4;++i) panel({(float)(20+i*272),457,264,162},titles[i],green);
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
    poseButton.setBounds(712,185,68,27);
    prev.setBounds(204,7,27,30); patchBox.setBounds(234,7,205,30); next.setBounds(442,7,27,30);
    categoryBox.setBounds(475,7,130,30); save.setBounds(610,7,54,30); init.setBounds(668,7,48,30);
    load.setBounds(720,7,50,30); trip.setBounds(778,7,145,30); undoButton.setBounds(929,7,64,30);
    placeCard(0,{24,88,510,122},{15,16,17});
    placeCard(0,{570,88,526,122},{18,19,20});
    hud.setBounds(558,253,280,162);
    placeCard(0,{26,275,218,130},{0,1,2,3});
    placeCard(1,{263,275,132,130},{4,5});
    placeCard(2,{413,275,132,130},{6});
    waveBox.setBounds(858,282,226,30);
    placeCard(3,{848,315,246,92},{7,8});
    placeCard(4,{24,480,252,108},{11,12});
    placeCard(5,{296,480,252,108},{13,14});
    placeCard(6,{568,480,252,108},{9});
    placeCard(7,{840,480,252,108},{10});
    chorusOn.setBounds(641,591,104,22); delayOn.setBounds(913,591,104,22); reverbOn.setBounds(95,591,104,22);
    keyboard.setBounds(20,639,1080,74);
}

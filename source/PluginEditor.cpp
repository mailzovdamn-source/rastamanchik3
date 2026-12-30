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
void RastamanchikAudioProcessorEditor::Theme::drawButtonText(juce::Graphics& g,juce::TextButton& b,bool over,bool down)
{
    const auto name=b.getButtonText();
    if (name!="FAV_ICON" && name!="FAV_ON" && name!="DICE_ICON" && name!="SETTINGS_ICON") {
        juce::LookAndFeel_V4::drawButtonText(g,b,over,down); return;
    }
    const auto r=b.getLocalBounds().toFloat().withSizeKeepingCentre(17.0f,17.0f);
    g.setColour(down ? green : over ? gold : ink);
    juce::Path p;
    if (name=="FAV_ICON" || name=="FAV_ON") {
        p.startNewSubPath(0.5f,0.9f); p.cubicTo(0.3f,0.73f,0.02f,0.52f,0.06f,0.27f);
        p.cubicTo(0.10f,0.02f,0.38f,0.02f,0.5f,0.25f); p.cubicTo(0.62f,0.02f,0.90f,0.02f,0.94f,0.27f);
        p.cubicTo(0.98f,0.52f,0.70f,0.73f,0.5f,0.9f); p.closeSubPath();
        p.applyTransform(juce::AffineTransform::scale(r.getWidth(),r.getHeight()).translated(r.getX(),r.getY()));
        if (name=="FAV_ON") { g.setColour(red); g.fillPath(p); } else g.strokePath(p,juce::PathStrokeType(1.8f));
    } else if (name=="DICE_ICON") {
        g.drawRoundedRectangle(r,3.0f,1.6f);
        for (const auto pt : {juce::Point<float>{0.25f,0.25f},{0.75f,0.25f},{0.5f,0.5f},{0.25f,0.75f},{0.75f,0.75f}})
            g.fillEllipse(r.getX()+pt.x*r.getWidth()-1.4f,r.getY()+pt.y*r.getHeight()-1.4f,2.8f,2.8f);
    } else {
        const auto c=r.getCentre();
        for (int i=0;i<8;++i) {
            const float a=juce::MathConstants<float>::twoPi*static_cast<float>(i)/8.0f;
            g.drawLine(c.x+5*std::cos(a),c.y+5*std::sin(a),c.x+8*std::cos(a),c.y+8*std::sin(a),2.5f);
        }
        g.drawEllipse(r.reduced(3.0f),1.8f); g.drawEllipse(r.reduced(6.0f),1.4f);
    }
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
    // Recolour only exposed skin. The hat, glasses, hair and clothing stay unchanged.
    auto sickSvg=juce::String::createStringFromData(BinaryData::mascot_svg,BinaryData::mascot_svgSize)
        .replace("#ad6945","#827968").replace("#c58254","#938874");
    // Replace the smile with a strained, downturned mouth in the sick pose.
    sickSvg=sickSvg.replace("M100 81L95 98 106 99M91 112Q106 120 119 108",
                           "M100 81L95 98 106 99M94 118Q104 106 118 116");
    // Add muted under-eye shadows and a crease around the mouth only in the sick pose.
    sickSvg=sickSvg.replace("</svg>",
        "<g fill=\"#625d56\" opacity=\"0.55\"><path d=\"M72 91 Q83 98 94 91 Q83 103 73 95Z\"/>"
        "<path d=\"M110 91 Q122 96 133 89 Q126 100 112 95Z\"/></g>"
        "<path d=\"M91 121 Q104 126 119 120\" fill=\"none\" stroke=\"#66554e\" stroke-width=\"2\" stroke-linecap=\"round\"/></svg>");
    const auto sickBytes=sickSvg.toRawUTF8();
    unwellMascot=render(sickBytes,static_cast<size_t>(sickSvg.getNumBytesAsUTF8()));
    sun=asset("bg_rasta2.jpg"); badge=asset("badge_advisory.jpg");
    lastRelease=processor.getReleaseSerial();
    startTimerHz(45);
}
void RastamanchikAudioProcessorEditor::Hud::timerCallback() {
    const bool held=processor.hasHeldKeys();
    pallor=juce::jlimit(0.0f,1.0f,pallor+(held ? 1.0f/360.0f : -1.0f/180.0f));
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

    g.saveState();
    juce::Path clip; clip.addRoundedRectangle(r.reduced(1.0f),7.0f); g.reduceClipRegion(clip);
    if (sun.isValid()) {
        g.setOpacity(0.14f); g.drawImageWithin(sun,0,0,getWidth(),getHeight(),juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
        g.setOpacity(1.0f);
    }
    // No overlay or stage: the original Rasta image remains visible behind the figure.
    const float floorY=r.getBottom()-2.0f;

    const float artH=juce::jmax(1.0f,r.getHeight()-4.0f), scale=artH/180.0f;
    const float artW=240.0f*scale, artX=std::round((r.getWidth()-artW)*0.5f), artY=std::round(floorY-artH);
    g.saveState();
    g.addTransform(juce::AffineTransform::scale(scale).translated(artX,artY));
    // Crossfade between two skin/expression poses; no white wash over the artwork.
    if (mascot.isValid()) {
        g.setOpacity(1.0f); g.drawImage(mascot,{0.0f,0.0f,240.0f,180.0f});
        if (unwellMascot.isValid() && pallor>0.0f) {
            g.setOpacity(pallor); g.drawImage(unwellMascot,{0.0f,0.0f,240.0f,180.0f}); g.setOpacity(1.0f);
        }
    }
    // Mouth endpoint (108,113), below the glasses. No hand layer.
    g.saveState();
    g.addTransform(juce::AffineTransform::translation(0.0f,(1.0f-approach)*3.0f));
    juce::Path paper; paper.startNewSubPath(107,112); paper.lineTo(138,116); paper.lineTo(138,121); paper.lineTo(107,115); paper.closeSubPath();
    g.setColour(juce::Colour(0xffd9be87)); g.fillPath(paper); g.setColour(juce::Colour(0xff171820)); g.strokePath(paper,juce::PathStrokeType(1.4f));
    g.setColour(juce::Colour(0xff927445)); g.drawLine(118,114,120,117,0.8f); g.drawLine(128,116,130,119,0.8f);
    g.setColour(juce::Colour(0xff697344)); g.fillEllipse(135,116,4,5); g.restoreState();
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
      keyboard(p.keyboardState) {
    backgrounds = {asset("bg_clef.jpg"), asset("bg_rasta.jpg"), asset("bg_rasta2.jpg"), asset("bg_runner.jpg")};
    titleFace=loadFace("funhouse-unicode.ttf"); if (titleFace==nullptr) titleFace=loadFace("funhouse-unicode.otf");
    bodyFace=loadFace("new-salum-gothic.ttf"); if (bodyFace==nullptr) bodyFace=loadFace("new-salum-gothic.otf");
    theme.bodyFace=bodyFace;
    favouriteButton.setButtonText("FAV_ICON"); diceButton.setButtonText("DICE_ICON"); settingsButton.setButtonText("SETTINGS_ICON");
    favouriteButton.setTooltip("Toggle favourite"); diceButton.setTooltip("Randomize sound"); settingsButton.setTooltip("Global settings");
    juce::PropertiesFile::Options opts; opts.applicationName="Rastamanchik"; opts.filenameSuffix="settings"; opts.osxLibrarySubFolder="Application Support";
    uiProperties.setStorageParameters(opts);
    if (auto* props=uiProperties.getUserSettings()) favourites.addTokens(props->getValue("favourites"),";","");
    addAndMakeVisible(browserButton); addAndMakeVisible(favouriteButton); addAndMakeVisible(diceButton); addAndMakeVisible(settingsButton);
    browserButton.onClick=[this] { showBrowser(); }; favouriteButton.onClick=[this] { toggleFavourite(); };
    diceButton.onClick=[this] { showChaos(); }; settingsButton.onClick=[this] { showSettings(); };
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
    addAndMakeVisible(voiceButton);
    voiceButton.onClick=[this] { changeVoiceMode(); };
    setWantsKeyboardFocus(true);
    addKeyListener(this);
    keyboard.setKeyPressesToPassThrough(true);
    waveBox.addItemList({"SAW","PULSE","TRIANGLE","SINE"},1);
    waveAttachment = std::make_unique<APVTS::ComboBoxAttachment>(p.parameters,"wave",waveBox);
    addAndMakeVisible(waveBox);
    categoryBox.addItemList({"All","Leads","Synths","Bass","Guitar & Dub FX","Trip"},1);
    categoryBox.setSelectedId(1,juce::dontSendNotification);
    categoryBox.onChange = [this] { rebuildPresets(); };
    patchBox.onChange = [this] { selectPreset(patchBox.getSelectedId()-1); };
    for (auto* c : std::array<juce::Component*,4>{&browserButton,&prev,&next,&chorusOn}) addAndMakeVisible(*c);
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
    rebuildPresets(); refreshHeader();
    setSize(1120,720);
    startTimerHz(20);
}
RastamanchikAudioProcessorEditor::~RastamanchikAudioProcessorEditor() {
    stopTimer(); removeKeyListener(this); if (chooser) chooser.reset(); setLookAndFeel(nullptr);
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
    processor.setCurrentProgram(i); refreshHeader();
    if (patchBox.getItemText(0).isEmpty() || patchBox.getSelectedId()!=i+1) {
        bool found=false; for (int n : visiblePrograms) if (n==i) found=true;
        if (!found) { categoryBox.setSelectedId(1,juce::dontSendNotification); rebuildPresets(); }
        patchBox.setSelectedId(i+1,juce::dontSendNotification);
    }
}
void RastamanchikAudioProcessorEditor::Piano::drawWhiteNote(int note,juce::Graphics& g,juce::Rectangle<float> r,bool down,bool over,const juce::Colour& line,const juce::Colour& text)
{
    const auto top=down ? juce::Colour(0xffe7b741) : over ? juce::Colour(0xfff4e5b7) : juce::Colour(0xffeee9dc);
    g.setGradientFill(juce::ColourGradient(top,r.getX(),r.getY(),juce::Colour(0xffb5ad99),r.getX(),r.getBottom(),false)); g.fillRect(r);
    g.setColour(line.withAlpha(0.7f)); g.drawLine(r.getRight()-0.5f,r.getY(),r.getRight()-0.5f,r.getBottom(),1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.6f)); g.drawLine(r.getX()+1,r.getBottom()-3,r.getRight()-1,r.getBottom()-3,1);
    juce::ignoreUnused(text);
    if (note%12==0) { g.setColour(juce::Colour(0xff37342c)); g.setFont(9.0f); g.drawText("C"+juce::String(note/12-1),r.toNearestInt().removeFromBottom(14),juce::Justification::centred); }
}
void RastamanchikAudioProcessorEditor::Piano::drawBlackNote(int,juce::Graphics& g,juce::Rectangle<float> r,bool down,bool over,const juce::Colour&)
{
    auto face=r.reduced(1.0f,0.5f);
    g.setColour(juce::Colour(0xff0b0d0f)); g.fillRoundedRectangle(r,2.0f);
    g.setGradientFill(juce::ColourGradient(down ? gold : over ? green : juce::Colour(0xff424749),face.getX(),face.getY(),juce::Colour(0xff151719),face.getX(),face.getBottom(),false));
    g.fillRoundedRectangle(face.reduced(1.0f,1.0f).withTrimmedBottom(3.0f),2.0f);
    g.setColour(juce::Colours::white.withAlpha(0.16f)); g.drawLine(face.getX()+2,face.getY()+2,face.getRight()-2,face.getY()+2,1);
}
void RastamanchikAudioProcessorEditor::changeVoiceMode()
{
    if (auto* p=processor.parameters.getParameter("voiceMode")) {
        p->beginChangeGesture(); p->setValueNotifyingHost(p->getValue()>0.5f ? 0.0f : 1.0f); p->endChangeGesture();
    }
}
bool RastamanchikAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    if (key.getModifiers().isCommandDown() && key.getKeyCode()=='Z') { undo(); return true; }
    return false;
}
void RastamanchikAudioProcessorEditor::saveFavourite()
{
    toggleFavourite();
    // Save the current sound as a user patch as well as favouriting the factory slot.
    savePatch();
}
void RastamanchikAudioProcessorEditor::showChaos()
{
    struct Chaos final : juce::Component {
        RastamanchikAudioProcessorEditor& e;
        juce::TextButton subtle{"SUBTLE MUTATE"}, dub{"DUB CHAOS"}, glitch{"GLITCH CHAOS"}, undo{"UNDO"};
        explicit Chaos(RastamanchikAudioProcessorEditor& ed) : e(ed) {
            for (auto* b:{&subtle,&dub,&glitch,&undo}) addAndMakeVisible(*b);
            auto close=[this] { if (auto* box=findParentComponentOfClass<juce::CallOutBox>()) box->dismiss(); };
            subtle.onClick=[this,close] { e.mutate(0); close(); };
            dub.onClick=[this,close] { e.mutate(1); close(); };
            glitch.onClick=[this,close] { e.mutate(2); close(); };
            undo.onClick=[this,close] { e.undo(); close(); }; setSize(220,150);
        }
        void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff14161b)); }
        void resized() override { int y=8; for (auto* b:{&subtle,&dub,&glitch,&undo}) { b->setBounds(10,y,200,28); y+=34; } }
    };
    juce::CallOutBox::launchAsynchronously(std::make_unique<Chaos>(*this),diceButton.getScreenBounds(),nullptr);
}
void RastamanchikAudioProcessorEditor::mutate(int mode) {
    history.push_back(processor.parameters.copyState());
    if (history.size()>16) history.erase(history.begin());
    const std::array<const char*,9> ids{"cutoff","resonance","drive","sub","width","chorus","delay","reverb","lfoDepth"};
    for (const auto* id : ids) if (auto* p=processor.parameters.getParameter(id)) {
        const float delta=(random.nextFloat()-0.5f)*(mode==2 ? 1.0f : mode==1 ? 0.55f : 0.20f);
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
juce::String RastamanchikAudioProcessorEditor::presetTag(int i) const
{
    static const juce::StringArray tags{"LEAD","SYNTH","BASS","GUITAR FX","DUB FX","TRIP","KEYS","SFX"};
    return tags[(juce::jmax(0,i)/16)%tags.size()];
}
void RastamanchikAudioProcessorEditor::refreshHeader()
{
    const int i=processor.getCurrentProgram();
    browserButton.setButtonText(presetTag(i)+"  /  "+processor.getProgramName(i)+"  v");
    favouriteButton.setButtonText(favourites.contains(juce::String(i)) ? "FAV_ON" : "FAV_ICON");
}
void RastamanchikAudioProcessorEditor::toggleFavourite()
{
    const auto id=juce::String(processor.getCurrentProgram());
    if (favourites.contains(id)) favourites.removeString(id); else favourites.add(id);
    if (auto* p=uiProperties.getUserSettings()) { p->setValue("favourites",favourites.joinIntoString(";")); p->saveIfNeeded(); }
    refreshHeader();
}
void RastamanchikAudioProcessorEditor::showBrowser()
{
    struct Browser final : juce::Component, juce::ListBoxModel
    {
        RastamanchikAudioProcessorEditor& e;
        juce::TextEditor search;
        juce::OwnedArray<juce::TextButton> tags;
        juce::ListBox list;
        juce::TextButton save{"SAVE"}, folder{"FOLDER"}, import{"IMPORT BANK"}, exp{"EXPORT BANK"};
        std::vector<int> rows;
        juce::String tag="ALL";
        explicit Browser(RastamanchikAudioProcessorEditor& ed) : e(ed)
        {
            search.setTextToShowWhenEmpty("SEARCH PRESETS",juce::Colour(0xff939da9));
            search.onTextChange=[this] { rebuild(); }; addAndMakeVisible(search);
            for (const auto* name : {"ALL","FAV","LEADS","SYNTHS","BASS","GUITAR FX","DUB FX","TRIP","KEYS","SFX","USER"}) {
                auto* b=tags.add(new juce::TextButton(name)); addAndMakeVisible(b);
                b->onClick=[this,name] { tag=name; rebuild(); };
            }
            list.setModel(this); list.setRowHeight(25); addAndMakeVisible(list);
            for (auto* b : {&save,&folder,&import,&exp}) addAndMakeVisible(*b);
            save.onClick=[this] { e.savePatch(); }; folder.onClick=[] { juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).revealToUser(); };
            import.onClick=[this] { e.bankAction(0); }; exp.onClick=[this] { e.bankAction(1); };
            setSize(460,430); rebuild();
        }
        ~Browser() override { list.setModel(nullptr); }
        void rebuild() {
            rows.clear(); auto q=search.getText().trim();
            const juce::String normalized=tag=="LEADS" ? "LEAD" : tag=="SYNTHS" ? "SYNTH" : tag;
            for (int i=0;i<e.processor.getNumPrograms();++i) {
                if (tag=="FAV" && !e.favourites.contains(juce::String(i))) continue;
                if (tag!="ALL" && tag!="FAV" && e.presetTag(i)!=normalized) continue;
                if (q.isNotEmpty() && !e.processor.getProgramName(i).containsIgnoreCase(q)) continue;
                rows.push_back(i);
            }
            list.updateContent(); list.repaint();
        }
        int getNumRows() override { return static_cast<int>(rows.size()); }
        void paintListBoxItem(int row,juce::Graphics& g,int w,int h,bool selected) override {
            if (row<0 || static_cast<size_t>(row)>=rows.size()) return;
            int i=rows[static_cast<size_t>(row)]; g.fillAll(selected ? edge : card);
            g.setColour(ink); g.setFont(12.0f); g.drawText(e.processor.getProgramName(i),8,0,w-100,h,juce::Justification::centredLeft);
            g.setColour(gold); g.drawText(e.presetTag(i),w-96,0,70,h,juce::Justification::centredRight);
            juce::Path heart; const float x=static_cast<float>(w-18), y=static_cast<float>(h)*0.5f;
            heart.startNewSubPath(x,y+5); heart.cubicTo(x-12,y-1,x-6,y-10,x,y-4); heart.cubicTo(x+6,y-10,x+12,y-1,x,y+5); heart.closeSubPath();
            if (e.favourites.contains(juce::String(i))) { g.setColour(red); g.fillPath(heart); } else g.strokePath(heart,juce::PathStrokeType(1.5f));
        }
        void listBoxItemClicked(int row,const juce::MouseEvent& event) override {
            if (row<0 || static_cast<size_t>(row)>=rows.size()) return;
            if (event.x>list.getWidth()-25) {
                const auto id=juce::String(rows[static_cast<size_t>(row)]);
                if (e.favourites.contains(id)) e.favourites.removeString(id); else e.favourites.add(id);
                if (auto* p=e.uiProperties.getUserSettings()) { p->setValue("favourites",e.favourites.joinIntoString(";")); p->saveIfNeeded(); }
                e.refreshHeader(); rebuild(); return;
            }
            e.selectPreset(rows[static_cast<size_t>(row)]);
            if (auto* box=findParentComponentOfClass<juce::CallOutBox>()) box->dismiss();
        }
        void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff14161b)); g.setColour(green); g.fillRect(0,0,getWidth()/3,3); g.setColour(gold); g.fillRect(getWidth()/3,0,getWidth()/3,3); g.setColour(red); g.fillRect(getWidth()*2/3,0,getWidth()/3,3); g.setColour(edge); g.drawRect(getLocalBounds(),1); }
        void resized() override {
            search.setBounds(10,10,440,28);
            for (int i=0;i<tags.size();++i) tags[i]->setBounds(10+(i%6)*73,43+(i/6)*25,70,22);
            list.setBounds(10,96,440,292);
            save.setBounds(10,396,70,26); folder.setBounds(85,396,75,26); import.setBounds(165,396,140,26); exp.setBounds(310,396,140,26);
        }
    };
    juce::CallOutBox::launchAsynchronously(std::make_unique<Browser>(*this),browserButton.getScreenBounds(),nullptr);
}
void RastamanchikAudioProcessorEditor::bankAction(int mode)
{
    chooser=std::make_unique<juce::FileChooser>(mode==0 ? "Import bank" : "Export bank",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),"*.rastabank");
    juce::Component::SafePointer<RastamanchikAudioProcessorEditor> safe(this);
    chooser->launchAsync(mode==0 ? juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles
                               : juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,
        [safe,mode](const juce::FileChooser& fc) {
            if (safe==nullptr) return;
            auto file=fc.getResult(); if (file==juce::File{}) return;
            if (mode==0) {
                auto xml=juce::XmlDocument::parse(file);
                if (xml && xml->hasTagName("RASTA_BANK")) {
                    juce::ValueTree bank=juce::ValueTree::fromXml(*xml);
                    for (int i=0;i<bank.getNumChildren();++i) safe->processor.applyStateSafely(bank.getChild(i));
                }
            } else {
                juce::ValueTree bank("RASTA_BANK"); bank.appendChild(safe->processor.parameters.copyState(),nullptr);
                if (auto xml=bank.createXml()) xml->writeTo(file.withFileExtension("rastabank"));
            }
        });
}
void RastamanchikAudioProcessorEditor::showSettings()
{
    struct Settings final : juce::Component
    {
        using APVTS=juce::AudioProcessorValueTreeState;
        std::vector<std::unique_ptr<juce::Slider>> sliders;
        std::vector<std::unique_ptr<juce::Label>> labels;
        std::vector<std::unique_ptr<APVTS::SliderAttachment>> links;
        juce::ComboBox curve;
        std::unique_ptr<APVTS::ComboBoxAttachment> curveLink;
        juce::Label founders{"","FOUNDERS"};
        juce::TextButton first{"SINNYDREAMBOY"}, second{"SCREAMSOULJAH"};
        explicit Settings(APVTS& p) {
            const char* ids[]={"unisonVoices","detuneRange","detuneBlend","unisonWidth","bendUp","bendDown","masterTune"};
            const char* names[]={"UNISON VOICES","DETUNE (CENTS)","DETUNE BLEND","STEREO WIDTH","PITCH BEND UP","PITCH BEND DOWN","MASTER TUNE (Hz)"};
            for (int i=0;i<7;++i) {
                auto l=std::make_unique<juce::Label>("",names[i]); l->setColour(juce::Label::textColourId,ink); addAndMakeVisible(*l); labels.push_back(std::move(l));
                auto s=std::make_unique<juce::Slider>(); s->setSliderStyle(juce::Slider::LinearHorizontal); s->setTextBoxStyle(juce::Slider::TextBoxRight,false,48,22);
                addAndMakeVisible(*s); links.push_back(std::make_unique<APVTS::SliderAttachment>(p,ids[i],*s)); sliders.push_back(std::move(s));
            }
            curve.addItemList({"Linear","Exponential","Super"},1); curveLink=std::make_unique<APVTS::ComboBoxAttachment>(p,"detuneCurve",curve); addAndMakeVisible(curve);
            founders.setJustificationType(juce::Justification::centred); founders.setColour(juce::Label::textColourId,gold); addAndMakeVisible(founders);
            first.onClick=[] { juce::URL("https://t.me/SinnyDreamBoyBeats").launchInDefaultBrowser(); };
            second.onClick=[] { juce::URL("https://t.me/screamsouljah").launchInDefaultBrowser(); };
            addAndMakeVisible(first); addAndMakeVisible(second); setSize(410,390);
        }
        void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff14161b)); g.setColour(green); g.fillRect(0,0,getWidth()/3,3); g.setColour(gold); g.fillRect(getWidth()/3,0,getWidth()/3,3); g.setColour(red); g.fillRect(getWidth()*2/3,0,getWidth()/3,3); }
        void resized() override {
            for (int i=0;i<7;++i) { labels[static_cast<size_t>(i)]->setBounds(14,8+i*40,145,22); sliders[static_cast<size_t>(i)]->setBounds(160,8+i*40,235,24); }
            curve.setBounds(160,290,235,25); founders.setBounds(0,320,410,25);
            first.setBounds(45,350,155,32); second.setBounds(210,350,155,32);
        }
    };
    juce::CallOutBox::launchAsynchronously(std::make_unique<Settings>(processor.parameters),settingsButton.getScreenBounds(),nullptr);
}
void RastamanchikAudioProcessorEditor::timerCallback() {
    const int current=processor.getCurrentProgram();
    refreshHeader();
    if (patchBox.getSelectedId()!=current+1 && std::find(visiblePrograms.begin(),visiblePrograms.end(),current)!=visiblePrograms.end())
        patchBox.setSelectedId(current+1,juce::dontSendNotification);
    if (auto* p=processor.parameters.getRawParameterValue("voiceMode")) voiceButton.setButtonText(p->load()>0.5f ? "POLY" : "MONO");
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
    voiceButton.setBounds(20,684,64,28);
    poseButton.setBounds(712,185,68,27);
    prev.setBounds(240,7,30,30); browserButton.setBounds(274,7,300,30); next.setBounds(578,7,30,30);
    favouriteButton.setBounds(612,7,34,30); diceButton.setBounds(650,7,34,30);

    settingsButton.setBounds(954,7,34,30);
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
    keyboard.setBounds(92,639,1008,74);
}

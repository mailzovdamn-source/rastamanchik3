#include "PluginEditor.h"
#include <BinaryData.h>
#include <cmath>
#include <algorithm>

namespace {
const juce::Colour bg{0xff111316}, card{0xff1b2023}, edge{0xff343a3e}, ink{0xffede6d6}, muted{0xffa59d8a};
const juce::Colour red{0xffc83e31}, gold{0xffdca028}, green{0xff1f935c};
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
void RastamanchikAudioProcessorEditor::Theme::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,
    float pos,float start,float end,juce::Slider& slider)
{
    auto r=juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h);
    const auto c=r.getCentre(); const float radius=juce::jmin(r.getWidth(),r.getHeight())*0.5f;
    if (radius<5.0f) return;
    const auto accent=slider.findColour(juce::Slider::rotarySliderFillColourId);
    const float a=start+pos*(end-start), ring=radius-2.0f;
    // Engraved scale and inset bearing.
    for (int i=0;i<=12;++i) {
        const float t=start+(end-start)*static_cast<float>(i)/12.0f;
        const float in=ring-(i%3==0 ? 3.0f : 1.5f);
        g.setColour(i<=pos*12.0f ? accent : muted.withAlpha(0.48f));
        g.drawLine(c.x+std::sin(t)*in,c.y-std::cos(t)*in,
                   c.x+std::sin(t)*ring,c.y-std::cos(t)*ring,1.0f);
    }
    const float body=radius*0.72f;
    auto face=juce::Rectangle<float>(c.x-body,c.y-body,body*2,body*2);
    g.setColour(juce::Colours::black.withAlpha(0.65f)); g.fillEllipse(face.translated(0,2.5f).expanded(2));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff555952),c.x,c.y-body,
                                          juce::Colour(0xff171a1b),c.x,c.y+body,false));
    g.fillEllipse(face.expanded(1.0f));
    for (int i=0;i<48;++i) {
        const float t=juce::MathConstants<float>::twoPi*static_cast<float>(i)/48.0f;
        g.setColour(i%2==0 ? juce::Colour(0xff626258).withAlpha(0.7f) : juce::Colour(0xff101315));
        g.drawLine(c.x+std::sin(t)*(body-1.5f),c.y+std::cos(t)*(body-1.5f),
                   c.x+std::sin(t)*(body+0.5f),c.y+std::cos(t)*(body+0.5f),0.8f);
    }
    auto cap=face.reduced(2.3f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff414441),c.x-body,c.y-body,
                                          juce::Colour(0xff181c1d),c.x+body,c.y+body,false)); g.fillEllipse(cap);
    juce::Path arc; arc.addCentredArc(c.x,c.y,ring-4.0f,ring-4.0f,0,start,a,true);
    if (pos>0.001f) {
        g.setColour(accent.withAlpha(0.24f)); g.strokePath(arc,juce::PathStrokeType(4.0f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        g.setColour(accent); g.strokePath(arc,juce::PathStrokeType(1.8f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    }
    juce::Path pointer; pointer.addRoundedRectangle(-1.1f,-body+4.0f,2.2f,body*0.52f,1.0f);
    g.setColour(ink); g.fillPath(pointer,juce::AffineTransform::rotation(a).translated(c.x,c.y));
}
void RastamanchikAudioProcessorEditor::Theme::drawToggleButton(juce::Graphics& g,juce::ToggleButton& b,bool over,bool down)
{
    auto r=b.getLocalBounds().toFloat().reduced(1.5f); const bool on=b.getToggleState();
    g.setColour(juce::Colours::black.withAlpha(0.6f)); g.fillRoundedRectangle(r.translated(0,1.5f),5.0f);
    g.setGradientFill(juce::ColourGradient(on ? green.brighter(0.22f) : juce::Colour(0xff393d3b),r.getX(),r.getY(),
                                          on ? green.darker(0.65f) : bg,r.getX(),r.getBottom(),false));
    g.fillRoundedRectangle(r,5.0f); g.setColour(on ? green : over || down ? gold : edge); g.drawRoundedRectangle(r,5.0f,1.0f);
    g.setColour(on ? gold : muted); g.fillEllipse(r.getX()+7,r.getCentreY()-2.5f,5,5);
    g.setColour(ink); g.setFont(juce::FontOptions(10.0f).withStyle("Bold"));
    g.drawText(b.getButtonText(),r.toNearestInt().withTrimmedLeft(16),juce::Justification::centred);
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
    badge=asset("badge_advisory.jpg");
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
void RastamanchikAudioProcessorEditor::Hud::paint(juce::Graphics& g)
{
    const auto bounds=getLocalBounds().toFloat();
    if (bounds.isEmpty()) return;
    g.saveState();
    juce::Path clip; clip.addRoundedRectangle(bounds.reduced(1),8); g.reduceClipRegion(clip);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff27312c),0,0,juce::Colour(0xff101719),0,bounds.getBottom(),false));
    g.fillRect(bounds);
    // Fine etched display grid.
    g.setColour(juce::Colour(0xffb5a575).withAlpha(0.07f));
    for (int x=8;x<getWidth();x+=10) g.drawVerticalLine(x,0,bounds.getBottom());
    for (int y=8;y<getHeight();y+=10) g.drawHorizontalLine(y,0,bounds.getRight());
    const float scale=juce::jmin(bounds.getWidth()/240.0f,bounds.getHeight()/180.0f);
    g.addTransform(juce::AffineTransform::scale(scale).translated((bounds.getWidth()-240*scale)*0.5f,(bounds.getHeight()-180*scale)*0.5f));
    // Warm studio lamp behind the portrait, not a solid backdrop.
    g.setGradientFill(juce::ColourGradient(gold.withAlpha(0.17f),105,82,juce::Colours::transparentBlack,208,82,true));
    g.fillEllipse(0,0,210,170);
    g.saveState();
    g.addTransform(juce::AffineTransform::rotation(std::sin(phase*0.7f)*0.022f*approach,105,147));
    auto shape=[&](juce::Path& p,juce::Colour top,juce::Colour bottom,float y1,float y2) {
        g.setGradientFill(juce::ColourGradient(top,85,y1,bottom,115,y2,false)); g.fillPath(p);
        g.setColour(juce::Colour(0xff161817)); g.strokePath(p,juce::PathStrokeType(1.6f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    };
    juce::Path body; body.startNewSubPath(16,180); body.quadraticTo(21,145,65,134); body.lineTo(134,132); body.quadraticTo(176,143,190,180); body.closeSubPath();
    shape(body,juce::Colour(0xff39835a),juce::Colour(0xff123e31),132,180);
    g.setColour(gold); g.drawLine(48,157,82,174,2); g.drawLine(82,174,149,153,2);
    // Dreadlocks: layered tapered strands with directional highlights.
    for (int i=0;i<13;++i) {
        const float x=43.0f+static_cast<float>(i)*9.0f;
        const float end=124.0f+static_cast<float>((i*17)%25);
        juce::Path lock; lock.startNewSubPath(x,48); lock.cubicTo(x-14,75,x+9,105,x-3,end);
        g.setColour(juce::Colour(0xff201a17)); g.strokePath(lock,juce::PathStrokeType(10,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(i%3==0 ? 0xff67503b : 0xff49392e)); g.strokePath(lock,juce::PathStrokeType(6,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    }
    juce::Path face; face.startNewSubPath(63,53); face.cubicTo(78,38,126,40,143,57); face.cubicTo(144,89,137,123,105,137); face.cubicTo(76,132,66,109,63,53); face.closeSubPath();
    shape(face,juce::Colour(0xffc28b60).interpolatedWith(juce::Colour(0xff948977),pallor),juce::Colour(0xff80553c).interpolatedWith(juce::Colour(0xff746b60),pallor),48,139);
    juce::Path nose; nose.startNewSubPath(103,79); nose.quadraticTo(98,93,94,100); nose.quadraticTo(102,105,110,100);
    g.setColour(juce::Colour(0xff533c30)); g.strokePath(nose,juce::PathStrokeType(2,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    juce::Path mouth; mouth.startNewSubPath(92,115); mouth.quadraticTo(105,120-pallor*11,119,111+pallor*5);
    g.strokePath(mouth,juce::PathStrokeType(2.6f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    // Knitted cap with a rolled brim and ribbing.
    juce::Path cap; cap.startNewSubPath(40,50); cap.cubicTo(37,17,61,5,94,4); cap.cubicTo(128,2,150,20,154,47); cap.closeSubPath();
    shape(cap,red.brighter(0.15f),red.darker(0.5f),5,53);
    g.setColour(green); juce::Path band; band.startNewSubPath(41,35); band.quadraticTo(93,13,151,33); band.lineTo(154,43); band.quadraticTo(96,26,40,47); band.closeSubPath(); g.fillPath(band);
    g.setColour(gold); juce::Path brim; brim.startNewSubPath(40,46); brim.quadraticTo(95,26,155,43); brim.lineTo(157,55); brim.quadraticTo(100,39,42,60); brim.closeSubPath(); g.fillPath(brim);
    g.setColour(juce::Colour(0xff654b29).withAlpha(0.5f));
    for (int i=0;i<25;++i) { float x=45+static_cast<float>(i)*4.2f; float y=45.0f-6.0f*std::sin((x-40)*0.026f); g.drawLine(x,y,x+1,y+7,0.7f); }
    // Dark lenses with live reflections.
    for (int i=0;i<2;++i) {
        const float x=65.0f+static_cast<float>(i)*45.0f;
        auto lens=juce::Rectangle<float>(x,68,36,20);
        g.setColour(juce::Colour(0xff161a1a)); g.fillRoundedRectangle(lens.expanded(2),5);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff40504a),x,68,juce::Colour(0xff14191a),x,88,false)); g.fillRoundedRectangle(lens,4);
        g.saveState(); g.reduceClipRegion(lens.toNearestInt());
        juce::Path wave; for (int j=0;j<36;++j) { float xx=x+static_cast<float>(j); float yy=79+approach*4*std::sin(j*0.35f+phase); if(j==0) wave.startNewSubPath(xx,yy); else wave.lineTo(xx,yy); }
        g.setColour(gold.withAlpha(0.25f+approach*0.55f)); g.strokePath(wave,juce::PathStrokeType(1)); g.restoreState();
    }
    // Mouthpiece is fixed to the lip; the ember sits at the outer end.
    juce::Path roll; roll.startNewSubPath(111,114); roll.lineTo(138,109); roll.lineTo(140,114); roll.lineTo(112,117); roll.closeSubPath();
    shape(roll,juce::Colour(0xffe4cd99),juce::Colour(0xff9e8053),109,118);
    g.setColour(juce::Colour(0xff94754c)); g.drawLine(123,112,125,115,0.8f); g.drawLine(131,110,133,114,0.8f);
    const float glow=4+approach*6;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffff8b32).withAlpha(0.28f+approach*0.65f),139,111,juce::Colours::transparentBlack,139+glow,111,true));
    g.fillEllipse(139-glow,111-glow,glow*2,glow*2);
    // Layered translucent smoke ribbons from the ember.
    for (int i=0;i<4;++i) {
        juce::Path smoke; smoke.startNewSubPath(140,110);
        for (int j=1;j<=36;++j) { float t=static_cast<float>(j)/36; float xx=140+t*18*std::sin(t*5+phase*0.6f+i*0.7f); smoke.lineTo(xx,110-t*76); }
        g.setColour(juce::Colour(0xffd9d9c9).withAlpha(0.035f+approach*0.025f));
        g.strokePath(smoke,juce::PathStrokeType(1.5f+static_cast<float>(i)*1.4f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    }
    g.restoreState(); g.restoreState();
    g.setColour(gold.withAlpha(0.5f)); g.drawRoundedRectangle(bounds.reduced(1),8,1);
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
    keyboard.setWantsKeyboardFocus(false);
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
    for (int i=0;i<3;++i) {
        auto& tab=pageButtons[static_cast<size_t>(i)]; addAndMakeVisible(tab);
        tab.onClick=[this,i] { selectPage(i); };
    }
    rebuildPresets(); refreshHeader(); selectPage(0);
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
    processor.setCurrentProgram(i); refreshHeader();
    if (patchBox.getItemText(0).isEmpty() || patchBox.getSelectedId()!=i+1) {
        bool found=false; for (int n : visiblePrograms) if (n==i) found=true;
        if (!found) { categoryBox.setSelectedId(1,juce::dontSendNotification); rebuildPresets(); }
        patchBox.setSelectedId(i+1,juce::dontSendNotification);
    }
}
void RastamanchikAudioProcessorEditor::Piano::drawWhiteNote(int note,juce::Graphics& g,juce::Rectangle<float> r,bool down,bool over,juce::Colour line,juce::Colour text)
{
    const auto top=down ? juce::Colour(0xffe7b741) : over ? juce::Colour(0xfff4e5b7) : juce::Colour(0xffeee9dc);
    g.setGradientFill(juce::ColourGradient(top,r.getX(),r.getY(),juce::Colour(0xffb5ad99),r.getX(),r.getBottom(),false)); g.fillRect(r);
    g.setColour(line.withAlpha(0.7f)); g.drawLine(r.getRight()-0.5f,r.getY(),r.getRight()-0.5f,r.getBottom(),1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.6f)); g.drawLine(r.getX()+1,r.getBottom()-3,r.getRight()-1,r.getBottom()-3,1);
    juce::ignoreUnused(text);
    if (note%12==0) { g.setColour(juce::Colour(0xff37342c)); g.setFont(9.0f); g.drawText("C"+juce::String(note/12-1),r.toNearestInt().removeFromBottom(14),juce::Justification::centred); }
}
void RastamanchikAudioProcessorEditor::Piano::drawBlackNote(int,juce::Graphics& g,juce::Rectangle<float> r,bool down,bool over,juce::Colour)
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
void RastamanchikAudioProcessorEditor::mutate(int mode)
{
    history.push_back(processor.parameters.copyState());
    if (history.size()>16) history.erase(history.begin());
    auto set=[this](const char* id,float value) {
        if (auto* p=processor.parameters.getParameter(id)) {
            const auto& range=p->getNormalisableRange();
            p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(range.start,range.end,value))); p->endChangeGesture();
        }
    };
    auto change=[this,&set](const char* id,float amount) {
        if (auto* p=processor.parameters.getParameter(id)) {
            const float n=juce::jlimit(0.0f,1.0f,p->getValue()+(random.nextFloat()*2.0f-1.0f)*amount);
            set(id,p->convertFrom0to1(n));
        }
    };
    if (mode<2) {
        const float amount=mode==0 ? 0.15f+random.nextFloat()*0.15f : 0.35f;
        for (const auto* id : {"cutoff","detuneRange","lfoDepth","delay","reverb"}) change(id,amount);
        if (mode==1) { set("delayOn",1); set("reverbOn",1); change("lfoRate",0.3f); }
    } else {
        for (const auto* id : {"cutoff","resonance","drive","sub","width","chorus","delay","reverb","lfoRate","lfoDepth","detuneRange","unisonWidth"})
            change(id,0.6f+random.nextFloat()*0.4f);
        set("resonance",0.65f+random.nextFloat()*0.5f); set("drive",0.55f+random.nextFloat()*0.4f);
        set("lfoDepth",0.65f+random.nextFloat()*0.35f); set("filterEnvAmount",0.4f+random.nextFloat()*0.6f);
        set("phaserMix",0.4f+random.nextFloat()*0.6f); set("wahAmount",random.nextFloat()); set("pitchLfo",random.nextFloat()*4.0f); set("chorusOn",1); set("delayOn",1); set("reverbOn",1);
    }
    // Leave master unchanged; wet controls remain bounded to the existing engine ranges.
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
    if (processor.getNumPrograms()<=0) return {};
    const auto name=processor.getProgramName(juce::jlimit(0,processor.getNumPrograms()-1,i));
    return name.upToFirstOccurrenceOf(" / ",false,false);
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
            const juce::String normalized=tag=="GUITAR FX" ? "GUITAR FX" : tag;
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
            const char* ids[]={"unisonVoices","detuneRange","detuneBlend","unisonWidth","bendUp","bendDown","masterTune","filterAttack","filterDecay","filterSustain","filterRelease","filterEnvAmount","phaserMix","phaserRate","wahAmount","wahRate","pitchLfo"};
            const char* names[]={"UNISON VOICES","DETUNE (CENTS)","DETUNE BLEND","STEREO WIDTH","PITCH BEND UP","PITCH BEND DOWN","MASTER TUNE (Hz)","FILTER ATTACK","FILTER DECAY","FILTER SUSTAIN","FILTER RELEASE","FILTER ENV AMOUNT","PHASER MIX","PHASER RATE","AUTO WAH","WAH RATE","PITCH LFO (st)"};
            for (int i=0;i<17;++i) {
                auto l=std::make_unique<juce::Label>("",names[i]); l->setColour(juce::Label::textColourId,ink); addAndMakeVisible(*l); labels.push_back(std::move(l));
                auto s=std::make_unique<juce::Slider>(); s->setSliderStyle(juce::Slider::LinearHorizontal); s->setTextBoxStyle(juce::Slider::TextBoxRight,false,48,22);
                addAndMakeVisible(*s); links.push_back(std::make_unique<APVTS::SliderAttachment>(p,ids[i],*s)); sliders.push_back(std::move(s));
            }
            curve.addItemList({"Linear","Exponential","Super"},1); curveLink=std::make_unique<APVTS::ComboBoxAttachment>(p,"detuneCurve",curve); addAndMakeVisible(curve);
            founders.setJustificationType(juce::Justification::centred); founders.setColour(juce::Label::textColourId,gold); addAndMakeVisible(founders);
            first.onClick=[] { juce::URL("https://t.me/SinnyDreamBoyBeats").launchInDefaultBrowser(); };
            second.onClick=[] { juce::URL("https://t.me/screamsouljah").launchInDefaultBrowser(); };
            addAndMakeVisible(first); addAndMakeVisible(second); setSize(410,760);
        }
        void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff14161b)); g.setColour(green); g.fillRect(0,0,getWidth()/3,3); g.setColour(gold); g.fillRect(getWidth()/3,0,getWidth()/3,3); g.setColour(red); g.fillRect(getWidth()*2/3,0,getWidth()/3,3); }
        void resized() override {
            for (int i=0;i<17;++i) { labels[static_cast<size_t>(i)]->setBounds(14,8+i*40,145,22); sliders[static_cast<size_t>(i)]->setBounds(160,8+i*40,235,24); }
            curve.setBounds(160,690,235,25); founders.setBounds(0,718,410,20);
            first.setBounds(45,738,155,20); second.setBounds(210,738,155,20);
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
void RastamanchikAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto full=getLocalBounds().toFloat();
    if (!chassisCache.isValid() || chassisCache.getWidth()!=getWidth() || chassisCache.getHeight()!=getHeight()) {
        chassisCache=juce::Image(juce::Image::RGB,juce::jmax(1,getWidth()),juce::jmax(1,getHeight()),true);
        juce::Graphics t(chassisCache);
        t.setGradientFill(juce::ColourGradient(juce::Colour(0xff303432),0,0,bg,0,full.getBottom(),false)); t.fillRect(full);
        juce::Random grain(1873);
        for (int i=0;i<18000;++i) {
            t.setColour((i%2 ? juce::Colours::white : juce::Colours::black).withAlpha(0.045f));
            t.fillRect(grain.nextFloat()*full.getWidth(),grain.nextFloat()*full.getHeight(),1.0f,1.0f);
        }
    }
    g.drawImageAt(chassisCache,0,0);
    auto panel=[&](juce::Rectangle<float> r,const juce::String& title,juce::Colour accent) {
        g.setColour(juce::Colours::black.withAlpha(0.65f)); g.fillRoundedRectangle(r.translated(0,2),5);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff282c29),r.getX(),r.getY(),juce::Colour(0xff161a1b),r.getX(),r.getBottom(),false));
        g.fillRoundedRectangle(r,5); g.setColour(edge.brighter(0.12f)); g.drawRoundedRectangle(r.reduced(0.5f),5,1);
        if (title.isNotEmpty()) {
            g.setColour(accent); g.fillRect(juce::Rectangle<float>(r.getX()+8,r.getY()+7,3,12));
            g.setFont(juce::FontOptions(11).withStyle("Bold")); g.setColour(ink);
            g.drawText(title,(int)r.getX()+16,(int)r.getY()+3,(int)r.getWidth()-24,20,juce::Justification::centredLeft);
        }
    };
    panel({4,3,1112,40},"",gold);
    g.setColour(gold); g.setFont(titleFace!=nullptr ? juce::Font(juce::FontOptions(titleFace).withHeight(23)) : juce::Font(juce::FontOptions(20).withStyle("Bold")));
    g.drawText("RASTAMANCHIK",12,0,190,44,juce::Justification::centredLeft,true);
    panel({12,50,1096,180},"SYNTH ENGINE",gold);
    panel({20,76,206,144},"OSCILLATOR",gold);
    panel({234,76,206,144},"FILTER",red);
    panel({448,76,206,144},"TONE / DRIVE",red);
    panel({662,76,438,144},"RASTA STUDIO",green);
    panel({12,236,1096,200},"MACRO CONTROLS",gold);
    panel({20,262,532,164},"MACROS / A",gold); panel({560,262,540,164},"MACROS / B",green);
    panel({12,442,1096,184},"MODULATION / FX",green);
    if (activePage==0) panel({20,478,1080,138},"AMPLITUDE ENVELOPE",gold);
    else if (activePage==1) { panel({20,478,530,138},"LFO",gold); panel({558,478,542,138},"STEREO / VOICE",green); }
    else { panel({20,478,356,138},"REVERB / MASTER",gold); panel({384,478,356,138},"CHORUS",green); panel({748,478,352,138},"DUB DELAY",red); }
    panel({12,635,1096,81},"",gold);
    const float level=juce::jlimit(0.0f,1.0f,processor.getOutputLevel());
    for (int j=0;j<24;++j) {
        g.setColour((j<14 ? green : j<20 ? gold : red).withAlpha(level*24>static_cast<float>(j) ? 0.9f : 0.13f));
        g.fillRoundedRectangle(682.0f+static_cast<float>(j)*7.0f,202.0f,4.0f,9.0f,1.0f);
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
void RastamanchikAudioProcessorEditor::selectPage(int page)
{
    activePage=juce::jlimit(0,2,page);
    for (int i=0;i<3;++i) pageButtons[static_cast<size_t>(i)].setToggleState(i==activePage,juce::dontSendNotification);
    resized(); repaint();
}
void RastamanchikAudioProcessorEditor::resized()
{
    prev.setBounds(240,7,30,30); browserButton.setBounds(274,7,300,30); next.setBounds(578,7,30,30);
    favouriteButton.setBounds(612,7,34,30); diceButton.setBounds(650,7,34,30); settingsButton.setBounds(1070,7,34,30);
    poseButton.setBounds(1020,88,68,26); voiceButton.setBounds(20,684,64,28);
    waveBox.setBounds(28,103,190,25);
    placeCard(0,{27,130,188,84},{7,8});
    placeCard(1,{242,104,190,108},{4,5});
    placeCard(2,{456,104,190,108},{6});
    hud.setBounds(666,77,430,140);
    placeCard(3,{32,290,508,126},{15,16,17});
    placeCard(4,{572,290,516,126},{18,19,20});
    for (int i=0;i<3;++i) pageButtons[static_cast<size_t>(i)].setBounds(180+i*135,447,130,25);
    // Park inactive controls offscreen; attachments remain alive.
    for (size_t i=0;i<15 && i<knobs.size();++i) knobs[i]->setBounds(-200,-200,80,90);
    chorusOn.setVisible(activePage==2); delayOn.setVisible(activePage==2); reverbOn.setVisible(activePage==2);
    if (activePage==0) placeCard(5,{40,503,1040,105},{0,1,2,3});
    else if (activePage==1) { placeCard(6,{40,503,490,105},{13,14}); placeCard(7,{578,503,500,105},{8}); }
    else {
        placeCard(8,{32,503,328,78},{11,12}); placeCard(9,{396,503,328,78},{9}); placeCard(10,{760,503,328,78},{10});
        reverbOn.setBounds(132,584,90,24); chorusOn.setBounds(515,584,90,24); delayOn.setBounds(877,584,90,24);
    }
    keyboard.setBounds(92,639,1008,74);
}
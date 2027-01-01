#include "PluginEditor.h"
using AP=juce::AudioProcessorValueTreeState;
static void styleButton(juce::TextButton& b){
 b.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff292a34));
 b.setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff514461));
 b.setColour(juce::TextButton::textColourOffId,juce::Colour(0xffdedbe6));
 b.setColour(juce::TextButton::textColourOnId,juce::Colour(0xfff7f6fa));
}
static void panelBackground(juce::Graphics& g,juce::Rectangle<int> r){
 const auto bounds=r.toFloat();
 g.setColour(juce::Colour(0xff121319));g.fillRoundedRectangle(bounds,6);
 const auto face=bounds.reduced(1.0f).withTrimmedBottom(1.0f);
 g.setGradientFill(juce::ColourGradient(juce::Colour(0xff30313b),face.getX(),face.getY(),
                                      juce::Colour(0xff262730),face.getX(),face.getBottom(),false));
 g.fillRoundedRectangle(face,5);
 g.setColour(juce::Colour(0xff4b4c58));g.drawRoundedRectangle(face.reduced(0.5f),5,0.8f);
}
// The folded rails share the panel edges and overlap the panel faces.
// Their horizontal step is retained from the original chassis sketch.
static void drawChassis(juce::Graphics& g,int w,int coreHeight,int railHeight,
                        int margin,int screenTop){
 const float left=(float)margin,right=(float)(w-margin),centre=w*0.5f;
 const float top=4.0f,deep=(float)screenTop,shallow=deep-11.0f;
 juce::Path upper;
 upper.startNewSubPath(left,top);upper.lineTo(right,top);upper.lineTo(right,shallow);
 upper.lineTo(centre+55,shallow);upper.lineTo(centre+38,deep);upper.lineTo(left,deep);
 upper.closeSubPath();
 auto upperFace=upper.createPathWithRoundedCorners(2.5f);
 g.setGradientFill(juce::ColourGradient(juce::Colour(0xff30323c),0,top,
                                      juce::Colour(0xff20222b),0,deep,false));
 g.fillPath(upperFace);
 g.setColour(juce::Colour(0xff101117));g.strokePath(upperFace,juce::PathStrokeType(1.3f));
 juce::Path upperEdge;
 upperEdge.startNewSubPath(left,deep);upperEdge.lineTo(centre+38,deep);
 upperEdge.lineTo(centre+55,shallow);upperEdge.lineTo(right,shallow);
 g.setColour(juce::Colour(0xff575964));g.strokePath(upperEdge,juce::PathStrokeType(0.85f));

 const float y=(float)(coreHeight-railHeight),bottom=(float)(coreHeight-4);
 juce::Path lower;
 lower.startNewSubPath(left,y+9);lower.lineTo(centre+24,y+9);lower.lineTo(centre+41,y);
 lower.lineTo(right,y);lower.lineTo(right,bottom);lower.lineTo(left,bottom);lower.closeSubPath();
 auto lowerFace=lower.createPathWithRoundedCorners(2.5f);
 g.setGradientFill(juce::ColourGradient(juce::Colour(0xff32343f),0,y,
                                      juce::Colour(0xff20222a),0,bottom,false));
 g.fillPath(lowerFace);
 g.setColour(juce::Colour(0xff101117));g.strokePath(lowerFace,juce::PathStrokeType(1.3f));
 juce::Path lowerEdge;
 lowerEdge.startNewSubPath(left,y+9);lowerEdge.lineTo(centre+24,y+9);
 lowerEdge.lineTo(centre+41,y);lowerEdge.lineTo(right,y);
 g.setColour(juce::Colour(0xff585b67));g.strokePath(lowerEdge,juce::PathStrokeType(0.85f));
 // Restrained diagonal cuts on the lower rail.
 for(int i=0;i<3;++i){
  const float x=left+12.0f+17.0f*i;
  juce::Path stripe;
  stripe.startNewSubPath(x,y+15);stripe.lineTo(x+10,y+15);
  stripe.lineTo(x+20,bottom-3);stripe.lineTo(x+10,bottom-3);stripe.closeSubPath();
  g.setColour(juce::Colour(0xff777b87).withAlpha(0.42f-0.07f*i));g.fillPath(stripe);
 }
}

// An inexpensive tinted glass/backlit bezel. The actual graph, grid and
// spectrum retain their independent colours and exact plotting coordinates.
static void paintScreen(juce::Graphics& g,juce::Rectangle<int> screen,juce::Colour accent){
 const auto r=screen.toFloat();
 const auto dark=juce::Colour(0xff111319);
 // Soft halo, limited to a few pixels so it cannot wash out the adjacent meters.
 for(int i=3;i>=1;--i){
  g.setColour(accent.withAlpha(0.018f+(3-i)*0.018f));
  g.drawRoundedRectangle(r.expanded((float)i),3.0f+(float)i,1.0f);
 }
 juce::ColourGradient glass(dark.interpolatedWith(accent,0.085f),0,r.getY(),
                            dark.interpolatedWith(accent,0.023f),0,r.getBottom(),false);
 g.setGradientFill(glass);g.fillRoundedRectangle(r,3.0f);
 for(int i=3;i>=1;--i){
  g.setColour(accent.withAlpha(0.025f+(3-i)*0.022f));
  g.drawRoundedRectangle(r.reduced((float)i),2.5f,1.0f);
 }
}

void MSFilterAudioProcessorEditor::DrawerHandle::paintButton(juce::Graphics& g,bool highlighted,bool pressed){
 auto r=getLocalBounds().toFloat().reduced(1.0f);
 const bool open=getToggleState();
 auto tint=findColour(juce::TextButton::buttonOnColourId);
 auto fill=juce::Colour(0xff1e2028);
 if(open)fill=fill.interpolatedWith(tint,0.16f);
 if(highlighted)fill=fill.brighter(0.12f);
 if(pressed)fill=fill.darker(0.1f);
 g.setColour(fill);g.fillRoundedRectangle(r,4.0f);
 g.setColour(open?tint.withAlpha(0.75f):juce::Colour(0xff535561));
 g.drawRoundedRectangle(r.reduced(0.5f),4.0f,0.8f);
 g.setColour(juce::Colour(0xffe7e5ed));g.setFont(juce::FontOptions(12.0f,juce::Font::bold));
 g.drawFittedText(getButtonText(),getLocalBounds().withTrimmedRight(23).reduced(5,0),
                  juce::Justification::centred,1);
 const float cx=r.getRight()-15,cy=r.getCentreY(),dir=open?-1.0f:1.0f;
 juce::Path arrow;
 arrow.startNewSubPath(cx-4,cy-2*dir);arrow.lineTo(cx,cy+2*dir);arrow.lineTo(cx+4,cy-2*dir);
 g.setColour(open?tint:juce::Colour(0xffcac9d1));g.strokePath(arrow,juce::PathStrokeType(1.4f));
 if(hasKeyboardFocus(true)){
  g.setColour(tint);g.drawRoundedRectangle(r.reduced(2.0f),3.0f,0.8f);
 }
}

void MSFilterAudioProcessorEditor::setDrawerOpen(bool open){
 if(open==drawerOpen)return;
 // Preserve the current working area; only the drawer's extra height changes.
 const int coreHeight=juce::jlimit(minBaseHeight,maxBaseHeight,
                                  getHeight()-(drawerOpen?drawerHeight:0));
 const int width=juce::jlimit(minBaseWidth,maxBaseWidth,getWidth());
 drawerOpen=open;
 appearanceButton.setToggleState(open,juce::dontSendNotification);
 appearanceDrawer.setVisible(open);
 const int extra=open?drawerHeight:0;
 setResizeLimits(minBaseWidth,minBaseHeight+extra,maxBaseWidth,maxBaseHeight+extra);
 setSize(width,coreHeight+extra);
 resized();
 repaint();
}

// Clickable, latching overload indicator. Painting has no effect on audio.
void MSFilterAudioProcessorEditor::ClipLED::paintButton(juce::Graphics& g,bool highlighted,bool pressed){
 const auto r=getLocalBounds().toFloat().withTrimmedTop(4.0f).withHeight(6.0f).reduced(0.5f,0.0f);
 auto colour=getToggleState()?juce::Colour(0xffff5353):juce::Colour(0xff383943);
 if(highlighted)colour=colour.brighter(0.18f);
 if(pressed)colour=colour.darker(0.2f);
 g.setColour(juce::Colour(0xff101116));g.fillRoundedRectangle(r.expanded(0.5f),1.5f);
 g.setColour(colour);g.fillRoundedRectangle(r,1.2f);
 if(hasKeyboardFocus(true)){
  g.setColour(juce::Colours::white.withAlpha(0.8f));
  g.drawRoundedRectangle(r.expanded(0.5f),1.5f,0.8f);
 }
}

void MSFilterAudioProcessorEditor::PaletteButton::paintButton(juce::Graphics& g,bool highlighted,bool pressed){
 auto r=getLocalBounds().toFloat().reduced(1.0f);
 const bool selected=getToggleState();
 auto face=juce::Colour(0xff24252d);
 if(selected)face=face.interpolatedWith(swatch,0.20f);
 if(highlighted)face=face.brighter(0.12f);
 if(pressed)face=face.darker(0.12f);
 g.setColour(face);g.fillRoundedRectangle(r,4.0f);
 g.setColour(selected?swatch:juce::Colour(0xff51515e));
 g.drawRoundedRectangle(r.reduced(0.5f),4.0f,selected?1.5f:0.8f);
 if(hasKeyboardFocus(true)){
  g.setColour(juce::Colours::white);
  g.drawRoundedRectangle(r.reduced(2.0f),3.0f,0.8f);
 }
 auto chip=juce::Rectangle<float>(26.0f,17.0f).withCentre({r.getCentreX(),r.getY()+15.0f});
 g.setColour(swatch);g.fillRoundedRectangle(chip,3.0f);
 g.setColour(juce::Colour(0xffe8e6ee));g.setFont(juce::FontOptions(11.0f));
 g.drawFittedText(getButtonText(),getLocalBounds().withTrimmedTop(28).reduced(2,0),
                  juce::Justification::centred,1);
}

MSFilterAudioProcessorEditor::AppearanceDrawer::AppearanceDrawer(){
 for(int i=0;i<MSLookAndFeel::themeCount;++i){
  auto& b=colours[(size_t)i];
  b.setButtonText(MSLookAndFeel::themeName(i));
  b.swatch=MSLookAndFeel::themeColour(i);
  b.setTitle("Accent colour: "+b.getButtonText());
  b.setMouseCursor(juce::MouseCursor::PointingHandCursor);
  addAndMakeVisible(b);
 }
}

void MSFilterAudioProcessorEditor::AppearanceDrawer::paint(juce::Graphics& g){
 panelBackground(g,getLocalBounds());
 g.setColour(juce::Colour(0xffe2e0e8));g.setFont(juce::FontOptions(12.0f));
 g.drawText("Accent colour",14,12,140,20,juce::Justification::centredLeft);
 g.setColour(juce::Colour(0xffa6a5b1));g.setFont(juce::FontOptions(11.0f));
 g.drawText("This instance",14,32,140,18,juce::Justification::centredLeft);
}

void MSFilterAudioProcessorEditor::AppearanceDrawer::resized(){
 auto row=getLocalBounds().reduced(10,8);
 row.removeFromLeft(146);
 row=row.withSizeKeepingCentre(juce::jmin(row.getWidth(),MSLookAndFeel::themeCount*140),row.getHeight());
 for(int i=0;i<MSLookAndFeel::themeCount;++i)
  colours[(size_t)i].setBounds(row.removeFromLeft(row.getWidth()/(MSLookAndFeel::themeCount-i)).reduced(2,0));
}

void MSFilterAudioProcessorEditor::refreshAppearance(){
 static_assert(MSLookAndFeel::themeCount==MSFilterAudioProcessor::appearanceThemeCount);
 const int theme=processor.getAppearanceTheme();
 if(theme==appliedTheme)return;
 appliedTheme=theme;
 lookAndFeel.setAccent(MSLookAndFeel::themeColour(theme));
 lookAndFeel.setColour(juce::PopupMenu::backgroundColourId,juce::Colour(0xff24252e));
 lookAndFeel.setColour(juce::PopupMenu::textColourId,juce::Colour(0xffe1dfe8));
 lookAndFeel.setColour(juce::PopupMenu::highlightedBackgroundColourId,lookAndFeel.accent().interpolatedWith(juce::Colour(0xff252530),0.55f));
 lookAndFeel.setColour(juce::PopupMenu::highlightedTextColourId,juce::Colours::white);
 appearanceButton.setColour(juce::TextButton::buttonOnColourId,lookAndFeel.accent());
 for(int i=0;i<MSLookAndFeel::themeCount;++i)
  appearanceDrawer.colours[(size_t)i].setToggleState(i==theme,juce::dontSendNotification);
 // Refresh value-field highlights when the accent changes, not every frame.
 sendLookAndFeelChange();
 repaint();
}

MSFilterAudioProcessorEditor::Panel::Panel(AP& p,juce::String id){
 for(auto* c:std::initializer_list<juce::Component*>{&on,&freq,&q,&freqLabel,&qLabel}) addAndMakeVisible(c);
 on.setButtonText(id=="hp"?"HIGH PASS":"LOW PASS");on.setClickingTogglesState(true);styleButton(on);
 freqLabel.setText("Cutoff",juce::dontSendNotification);qLabel.setText("Resonance",juce::dontSendNotification);
 for(auto* label:{&freqLabel,&qLabel}){
  label->setJustificationType(juce::Justification::centred);
  label->setFont(juce::Font(juce::FontOptions(13.0f)));
 }
 for(auto* s:std::initializer_list<juce::Slider*>{&freq,&q}){s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);s->setTextBoxStyle(juce::Slider::TextBoxBelow,false,100,24);}
 q.setTextBoxStyle(juce::Slider::TextBoxBelow,false,88,24);
 freq.setTextValueSuffix(" Hz"); slope.addItemList({"12","24","48","96"},1); mode.addItemList({"Stereo","Mid","Side"},1);
 onA=std::make_unique<AP::ButtonAttachment>(p,id+"On",on); qA=std::make_unique<AP::SliderAttachment>(p,id+"Q",q); slopeA=std::make_unique<AP::ComboBoxAttachment>(p,id+"Slope",slope); modeA=std::make_unique<AP::ComboBoxAttachment>(p,id+"Mode",mode);
 for(int i=0;i<4;++i){auto& b=slopeButtons[i];b.setButtonText(slope.getItemText(i));addAndMakeVisible(b);styleButton(b);b.onClick=[this,i]{slope.setSelectedId(i+1,juce::sendNotificationSync);};}
 for(int i=0;i<3;++i){auto& b=modeButtons[i];b.setButtonText(mode.getItemText(i));addAndMakeVisible(b);styleButton(b);b.onClick=[this,i]{mode.setSelectedId(i+1,juce::sendNotificationSync);};}
 freq.setDoubleClickReturnValue(true,id=="hp"?80:18000);q.setDoubleClickReturnValue(true,0.7071);
 syncButtons();
 // Initialise from the attached parameter, including when a saved project opens.
 ringBrightness=on.getToggleState()?1.0f:0.0f;
 for(auto* slider:std::initializer_list<juce::Slider*>{&freq,&q}) slider->getProperties().set(MSLookAndFeel::ringLight(),ringBrightness);
}
void MSFilterAudioProcessorEditor::Panel::syncButtons(){
 for(int i=0;i<4;++i)slopeButtons[i].setToggleState(slope.getSelectedId()==i+1,juce::dontSendNotification);
 for(int i=0;i<3;++i)modeButtons[i].setToggleState(mode.getSelectedId()==i+1,juce::dontSendNotification);
}
void MSFilterAudioProcessorEditor::Panel::updateRingLight(float elapsedMs){
 const float target=on.getToggleState()?1.0f:0.0f;
 const float delta=elapsedMs/(target>ringBrightness?115.0f:185.0f);
 const float next=target>ringBrightness?std::min(target,ringBrightness+delta):std::max(target,ringBrightness-delta);
 if(next==ringBrightness)return;
 ringBrightness=next;
 for(auto* slider:std::initializer_list<juce::Slider*>{&freq,&q}){
  slider->getProperties().set(MSLookAndFeel::ringLight(),ringBrightness);
  slider->repaint();
 }
}
void MSFilterAudioProcessorEditor::Panel::paint(juce::Graphics& g){panelBackground(g,getLocalBounds());}
void MSFilterAudioProcessorEditor::Panel::resized(){
 // The filter switch and selectors form a narrow column. The knob pair
 // is free to use the full panel height instead of sharing a top row.
 auto a=getLocalBounds().reduced(8);
 const int optionWidth=juce::jlimit(116,150,juce::roundToInt(a.getWidth()*0.32f));
 auto options=a.removeFromRight(optionWidth);
 a.removeFromRight(10);
 auto cutoff=a.removeFromLeft(a.getWidth()/2);
 auto resonance=a;
 // Keep both knobs centred vertically and use consistent value-box baselines.
 const int knobBlockHeight=juce::jmin(a.getHeight(),juce::jmin(cutoff.getWidth(),resonance.getWidth())+48);
 cutoff=cutoff.withSizeKeepingCentre(cutoff.getWidth(),knobBlockHeight);
 resonance=resonance.withSizeKeepingCentre(resonance.getWidth(),knobBlockHeight);
 freqLabel.setBounds(cutoff.removeFromTop(18));qLabel.setBounds(resonance.removeFromTop(18));
 freq.setBounds(cutoff.reduced(2,0));q.setBounds(resonance.reduced(2,0));

 options=options.withSizeKeepingCentre(options.getWidth(),155);
 on.setBounds(options.removeFromTop(26));
 options.removeFromTop(9);
 for(int row=0;row<2;++row){
  auto r=options.removeFromTop(26);
  slopeButtons[row*2].setBounds(r.removeFromLeft(r.getWidth()/2).withTrimmedRight(2));
  slopeButtons[row*2+1].setBounds(r.withTrimmedLeft(2));
  if(row==0)options.removeFromTop(3);
 }
 options.removeFromTop(10);
 modeButtons[0].setBounds(options.removeFromTop(26));
 options.removeFromTop(3);
 auto r=options.removeFromTop(26);
 modeButtons[1].setBounds(r.removeFromLeft(r.getWidth()/2).withTrimmedRight(2));
 modeButtons[2].setBounds(r.withTrimmedLeft(2));
}
MSFilterAudioProcessorEditor::MSFilterAudioProcessorEditor(MSFilterAudioProcessor& p):AudioProcessorEditor(&p),processor(p),hp(p.parameters,"hp"),lp(p.parameters,"lp"){
 for(auto* c:std::initializer_list<juce::Component*>{&hp,&lp,&input,&mix,&output,&autoGain,&inputLabel,&mixLabel,&outputLabel})addAndMakeVisible(c);
 for(auto* s:{&input,&mix,&output}){s->setSliderStyle(juce::Slider::LinearHorizontal);s->setTextBoxStyle(juce::Slider::TextBoxRight,false,75,22);} input.setTextValueSuffix(" dB");inputLabel.setText("Input",juce::dontSendNotification);mix.setTextValueSuffix(" %");output.setTextValueSuffix(" dB");mixLabel.setText("MIX",juce::dontSendNotification);outputLabel.setText("Output",juce::dontSendNotification);
 mixA=std::make_unique<AP::SliderAttachment>(p.parameters,"mix",mix);outputA=std::make_unique<AP::SliderAttachment>(p.parameters,"output",output);autoA=std::make_unique<AP::ButtonAttachment>(p.parameters,"autoGain",autoGain);inputA=std::make_unique<AP::SliderAttachment>(p.parameters,"input",input);
 for(auto* s:{&input,&output})s->setTextBoxStyle(juce::Slider::TextBoxBelow,false,80,19);
 for(auto* label:{&inputLabel,&outputLabel}){
  label->setJustificationType(juce::Justification::centred);label->setFont(juce::Font(juce::FontOptions(12.0f)));
 }
 mixLabel.setFont(juce::Font(juce::FontOptions(12.0f)));
 mixLabel.setJustificationType(juce::Justification::centredLeft);
 mixLabel.setBorderSize(juce::BorderSize<int>(0));
 mixLabel.setColour(juce::Label::textColourId,juce::Colours::lightgrey);
 input.setDoubleClickReturnValue(true,0);output.setDoubleClickReturnValue(true,0);mix.setDoubleClickReturnValue(true,100);
 autoGain.setClickingTogglesState(true);styleButton(autoGain);
 saturation.addItemList({"CLEAN","TAPE","TUBE","TRANSISTOR"},1);
 satA=std::make_unique<AP::ComboBoxAttachment>(p.parameters,"saturation",saturation);
 for(int i=0;i<4;++i){auto& b=satButtons[i];b.setButtonText(saturation.getItemText(i));styleButton(b);addAndMakeVisible(b);b.onClick=[this,i]{saturation.setSelectedId(i+1,juce::sendNotificationSync);};}
 // Linked cutoff editing is independent of sound presets and automation playback.
 setupCutoffControl(0);setupCutoffControl(1);
 styleButton(cutoffLink);cutoffLink.setClickingTogglesState(true);
 cutoffLink.setToggleState(processor.getCutoffLinked(),juce::dontSendNotification);
 cutoffLink.setTooltip("Link both cutoff controls in octaves. Applies to manual edits, not incoming DAW automation.");
 cutoffLink.setTitle("Link high-pass and low-pass cutoff frequencies");
 cutoffLink.onClick=[this]{processor.setCutoffLinked(cutoffLink.getToggleState());};
 addAndMakeVisible(cutoffLink);
 // One independent, persistent display preference per plug-in instance.
 addAndMakeVisible(appearanceButton);
 appearanceButton.setClickingTogglesState(true);styleButton(appearanceButton);
 appearanceButton.setTitle("Open or close settings drawer");
 appearanceButton.setMouseCursor(juce::MouseCursor::PointingHandCursor);
 appearanceButton.onClick=[this]{setDrawerOpen(appearanceButton.getToggleState());};
 addChildComponent(appearanceDrawer);
 for(int i=0;i<MSLookAndFeel::themeCount;++i)
  appearanceDrawer.colours[(size_t)i].onClick=[this,i]{
   processor.setAppearanceTheme(i);
   refreshAppearance();
  };
 for(int c=0;c<4;++c){
  auto& led=clipLEDs[(size_t)c];
  const auto name=juce::String(c<2?"Input ":"Output ")+((c%2)==0?"L":"R");
  led.setButtonText("Clear "+name+" overload");
  led.setTitle(led.getButtonText());
  led.setTooltip(led.getButtonText());
  led.setMouseCursor(juce::MouseCursor::PointingHandCursor);
  led.setToggleState(processor.meterClip[c].load(std::memory_order_relaxed),juce::dontSendNotification);
  led.onClick=[this,c]{
   processor.meterClip[c].exchange(false,std::memory_order_relaxed);
   clipLEDs[(size_t)c].setToggleState(false,juce::dontSendNotification);
  };
  addAndMakeVisible(led);
 }
 for(auto* button:std::initializer_list<juce::TextButton*>{&presetPrev,&presetMenuButton,&presetNext}){
  styleButton(*button);addAndMakeVisible(*button);
 }
 presetPrev.setTooltip("Previous factory preset");
 presetNext.setTooltip("Next factory preset");
 presetMenuButton.setTooltip("Choose a factory preset, or load/save a sound preset");
 presetPrev.onClick=[this]{stepFactory(-1);};
 presetNext.onClick=[this]{stepFactory(1);};
 presetMenuButton.onClick=[this]{showPresetMenu();};
 for(size_t i=0;i<factorySnapshots.size();++i)
  factorySnapshots[i]=MSPresets::factoryValues(processor.parameters,i);
 setLookAndFeel(&lookAndFeel);
 refreshAppearance();
 refreshPresetDisplay();
 juce::MemoryOutputStream logoBytes;
 juce::Base64::convertFromBase64(logoBytes, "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");
 logo=juce::ImageFileFormat::loadFrom(logoBytes.getData(),logoBytes.getDataSize());
 setResizable(true,true);setResizeLimits(minBaseWidth,minBaseHeight,maxBaseWidth,maxBaseHeight);setSize(880,600);lastLightTime=juce::Time::getMillisecondCounterHiRes();startTimerHz(30);
}

MSFilterAudioProcessorEditor::~MSFilterAudioProcessorEditor(){
 stopTimer();
 presetChooser.reset();
 if(cutoffGesture>=0)endCutoffEdit(cutoffGesture);
 for(int i=0;i<2;++i){
  cutoffSlider(i).onUserEdit=nullptr;cutoffSlider(i).onDragStart=nullptr;cutoffSlider(i).onDragEnd=nullptr;
  cutoffAttachments[(size_t)i].reset();
 }
 setLookAndFeel(nullptr);
}

void MSFilterAudioProcessorEditor::updateSpectrum(){
 if(!processor.readSpectrum(frame)){
  for(auto& trace:spectrum) for(auto& v:trace) v*=0.85f;
  return;
 }
 for(int t=0;t<2;++t){
  std::array<float,N/2+1> power {};
  for(int c=0;c<2;++c){
   fftData.fill(0); std::copy(frame.samples[2*t+c].begin(),frame.samples[2*t+c].end(),fftData.begin());
   window.multiplyWithWindowingTable(fftData.data(),N);
   fft.performFrequencyOnlyForwardTransform(fftData.data(),true);
   for(int k=0;k<=N/2;++k){float a=fftData[k]*(4.0f/N);power[k]+=0.5f*a*a;}
  }
  for(int k=0;k<=N/2;++k) spectrum[t][k]=std::max(std::sqrt(power[k]),spectrum[t][k]*0.85f);
 }
}
void MSFilterAudioProcessorEditor::timerCallback(){
 const auto now=juce::Time::getMillisecondCounterHiRes();
 const auto elapsed=(float)juce::jmax(0.0,now-lastLightTime);
 lastLightTime=now;
 hp.updateRingLight(elapsed);lp.updateRingLight(elapsed);
 refreshAppearance();
 refreshPresetDisplay();
 cutoffLink.setToggleState(processor.getCutoffLinked(),juce::dontSendNotification);
 hp.syncButtons();lp.syncButtons();for(int i=0;i<4;++i)satButtons[i].setToggleState(saturation.getSelectedId()==i+1,juce::dontSendNotification);
 updateSpectrum();
 for(int c=0;c<4;++c){
  float peak=processor.meterPeak[c].exchange(0);
  levels[c]=std::max(peak,levels[c]*0.92f);
  if(peak>=holds[c]){holds[c]=peak;holdTicks[c]=30;} else if(holdTicks[c]>0)--holdTicks[c]; else holds[c]*=0.94f;
  // Keep the indicator latched in the processor, including with the editor closed.
  clipLEDs[(size_t)c].setToggleState(processor.meterClip[c].load(std::memory_order_relaxed),juce::dontSendNotification);
 }
 repaint();
}
void MSFilterAudioProcessorEditor::paint(juce::Graphics& g){
 g.fillAll(juce::Colour(0xff1d1e26));
 panelBackground(g,graphPanel);
 panelBackground(g,saturationPanel);
 panelBackground(g,mixPanel);
 // Rails are painted above the panel faces, so the panels continue under them.
 drawChassis(g,getWidth(),getHeight()-(drawerOpen?drawerHeight:0),railHeight,panelMargin,screen.getY());
 g.setColour(juce::Colours::lightgrey);g.setFont(juce::FontOptions(12.0f));
 g.drawText("SATURATION",saturationPanel.getX()+9,saturationPanel.getY()+5,150,15,juce::Justification::centredLeft);
 g.setColour(juce::Colours::white);g.setFont(juce::FontOptions(20.0f));g.drawText("MS FILTER / 1.0.0",16,10,getWidth()/2-45,33,juce::Justification::centredLeft);
 if(logo.isValid())g.drawImageWithin(logo,getWidth()/2-20,10,40,40,juce::RectanglePlacement::centred);
 auto x=[&](double f){return (float)(graph.getX()+graph.getWidth()*std::log10(f/20)/3);};
 auto y=[&](double db){return (float)(graph.getY()+graph.getHeight()*(12-juce::jlimit(-60.0,12.0,db))/72);};
 paintScreen(g,screen,lookAndFeel.accent());g.setFont(juce::FontOptions(11.0f));
 for(int f:{20,50,100,200,500,1000,2000,5000,10000,20000}){
  g.setColour(juce::Colour(0xff394047));
  g.drawVerticalLine((int)x(f),(float)graph.getY(),(float)graph.getBottom());
  g.setColour(juce::Colours::lightgrey);
  const int labelX=juce::jlimit(screen.getX()+2,screen.getRight()-42,(int)x(f)-20);
  g.drawText(f>=1000?juce::String(f/1000)+"k":juce::String(f),
             labelX,graph.getBottom()+2,40,14,juce::Justification::centred);
 }
 for(int db:{12,0,-12,-24,-36,-48,-60}){
  g.setColour(juce::Colour(db==0?0xff788087:0xff394047));
  g.drawHorizontalLine((int)y(db),(float)graph.getX(),(float)graph.getRight());
  g.setColour(juce::Colours::lightgrey);
  g.drawText(juce::String(db),screen.getX()+3,(int)y(db)-7,19,14,juce::Justification::centredRight);
 }
 // Spectrum uses the same dB grid, with levels in dBFS rather than filter gain.
 {juce::Graphics::ScopedSaveState save(g);g.reduceClipRegion(graph);
 for(int t=0;t<2;++t){
  juce::Path trace; const double sr=processor.graphRate.load();
  for(int i=0;i<=graph.getWidth();++i){
   double f=20*std::pow(1000.0,(double)i/graph.getWidth());
   double bin=f*N/sr;if(bin>=N/2)break;
   int k=(int)bin;float frac=(float)(bin-k);
   float a=spectrum[t][k]*(1-frac)+spectrum[t][k+1]*frac;
   float yy=y(juce::Decibels::gainToDecibels(a,-60.0f));
   if(i==0)trace.startNewSubPath(x(f),yy);else trace.lineTo(x(f),yy);
  }
  auto colour=juce::Colour(t==0?0xff858b91:0xff85c69a);
  g.setColour(colour.withAlpha(0.85f));g.strokePath(trace,juce::PathStrokeType(1.2f));
 }
 }
 const int legendX=(getWidth()-450)/2,legendY=screen.getBottom()+17;
 g.setColour(juce::Colour(0xff858b91));g.drawText("IN spectrum",legendX,legendY,85,18,juce::Justification::centred);
 g.setColour(juce::Colour(0xff85c69a));g.drawText("OUT spectrum",legendX+85,legendY,90,18,juce::Justification::centred);
 const juce::Colour colours[]={juce::Colour(0xffe46c60),juce::Colour(0xff65b9cb)};
 for(int c=0;c<2;++c){juce::Path path;for(int i=0;i<=graph.getWidth();++i){double f=20*std::pow(1000.0,(double)i/graph.getWidth());if(f>=processor.graphRate.load()*0.5)break;float yy=y(processor.response(f,c==1));if(i==0)path.startNewSubPath(x(f),yy);else path.lineTo(x(f),yy);}g.setColour(colours[c]);g.strokePath(path,juce::PathStrokeType(c==0?2.5f:1.4f));}
 for(int c=0;c<2;++c){
  const auto id=c==0?"hpFreq":"lpFreq";
  const float xx=x(processor.parameters.getRawParameterValue(id)->load());
  g.setColour(colours[c]);g.fillEllipse(xx-6,y(0)-6,12,12);
  const int labelX=juce::jlimit(graph.getX(),graph.getRight()-36,(int)xx-18);
  g.drawText(c==0?"HP":"LP",labelX,(int)y(0)-25,36,16,juce::Justification::centred);
 }
 g.setColour(colours[0]);g.drawText("MID",legendX+175,legendY,60,18,juce::Justification::centred);g.setColour(colours[1]);g.drawText("SIDE",legendX+235,legendY,60,18,juce::Justification::centred);g.setColour(juce::Colours::lightgrey);g.drawText("Linear response only",legendX+300,legendY,150,18,juce::Justification::centred);
 g.setColour(lookAndFeel.accent().withAlpha(0.42f));g.drawRoundedRectangle(screen.toFloat().reduced(0.5f),3.0f,1.0f);
 // Stereo peak meters: 1.5 dB LED cells, fixed dBFS scale, existing
 // green/yellow/orange/red zone boundaries, peak hold and clip thresholds.
 constexpr int barW=meterBarWidth,barGap=meterGap,pairW=meterPairWidth,cellCount=40;
 constexpr float cellDb=60.0f/cellCount;
 const auto py=[&](float db){
  return (float)graph.getY()+graph.getHeight()*(1.0f-juce::jlimit(0.0f,1.0f,(db+60.0f)/60.0f));
 };
 const auto zoneColour=[](float bottomDb){
  return juce::Colour(bottomDb>=-3.0f?0xffed5353:
                      bottomDb>=-9.0f?0xffef9a42:
                      bottomDb>=-18.0f?0xffd6ce49:0xff58b879);
 };
 for(int group=0;group<2;++group){
  // Scales face outward; stereo bars now have a one-pixel gap.
  const int left=meterLeft(group);
  const int scaleX=group==0?left-32:left+pairW+6;
  const auto scaleJustify=group==0?juce::Justification::centredRight:juce::Justification::centredLeft;
  g.setFont(juce::FontOptions(10.0f));
  for(int db:{0,-6,-12,-24,-36,-48,-60}){
   g.setColour(juce::Colours::lightgrey);
   g.drawText(juce::String(db),scaleX,(int)py((float)db)-7,26,14,scaleJustify);
  }
  for(int ch=0;ch<2;++ch){
   const int c=group*2+ch,xx=left+ch*(barW+barGap);
   const juce::Rectangle<float> track((float)xx,(float)graph.getY(),(float)barW,(float)graph.getHeight());
   g.setColour(juce::Colour(0xff101116));g.fillRoundedRectangle(track.expanded(0.25f,0.6f),1.3f);
   const float db=juce::Decibels::gainToDecibels(levels[c],-60.0f);
   for(int cell=0;cell<cellCount;++cell){
    const float lo=-60.0f+cell*cellDb,hi=lo+cellDb;
    const float top=py(hi),bottom=py(lo);
    const float gap=juce::jlimit(1.0f,2.0f,(bottom-top)*0.24f);
    const juce::Rectangle<float> segment((float)xx+0.7f,top+gap*0.5f,
                                        (float)barW-1.4f,bottom-top-gap);
    const auto colour=zoneColour(lo);
    const auto unlit=juce::Colour(0xff292b34).interpolatedWith(colour,0.12f);
    const float light=juce::jlimit(0.0f,1.0f,(db-lo)/cellDb);
    g.setColour(unlit.interpolatedWith(colour,light));
    g.fillRoundedRectangle(segment,0.7f);
   }
   const float holdDb=juce::Decibels::gainToDecibels(holds[c],-60.0f);
   if(holdDb>-60.0f){
    g.setColour(juce::Colours::white.withAlpha(0.88f));
    g.drawHorizontalLine(juce::jlimit(graph.getY(),graph.getBottom()-1,juce::roundToInt(py(holdDb))),
                         (float)xx,(float)(xx+barW));
   }
   g.setColour(juce::Colours::lightgrey);
   g.drawText(ch?"R":"L",xx,graph.getBottom()+1,barW,11,juce::Justification::centred);
  }
  g.drawText(group==0?"IN dBFS":"OUT dBFS",left+pairW/2-41,screen.getY()-23,82,12,juce::Justification::centred);
 }
}
void MSFilterAudioProcessorEditor::resized(){
 const int w=getWidth();
 const int h=getHeight()-(drawerOpen?drawerHeight:0);
 if(w<minBaseWidth||h<minBaseHeight)return;
 constexpr int margin=panelMargin,gap=6,footerControlsH=53;
 const int panelW=(w-margin*2-gap)/2;
 const int railY=h-railHeight;
 const int footerY=railY-footerControlsH;
 const int filterH=juce::jlimit(186,258,juce::roundToInt(h*0.33f));
 const int filterY=footerY-gap-filterH;
 hp.setBounds(margin,filterY,panelW,filterH);
 lp.setBounds(margin+panelW+gap,filterY,w-margin*2-gap-panelW,filterH);
 // The two footer panel faces extend behind the lower rail; their controls do not.
 saturationPanel={margin,footerY,panelW,h-5-footerY};
 mixPanel={margin+panelW+gap,footerY,w-margin*2-gap-panelW,h-5-footerY};
 graphPanel={margin,48,w-margin*2,filterY-gap-48};

 // One inset visualizer includes the plot's own dB and Hz labels.
 // Meter pairs are five pixels outside it, with independent outward scales.
 const int screenTop=70,screenBottom=graphPanel.getBottom()-61;
 screen={70,screenTop,w-140,screenBottom-screenTop};
 graph={screen.getX()+28,screen.getY()+7,screen.getWidth()-36,screen.getHeight()-26};

 const int gainY=screen.getBottom()+2;
 constexpr int gainW=120,gainX=10;
 inputLabel.setBounds(gainX,gainY,gainW,14);outputLabel.setBounds(w-gainX-gainW,gainY,gainW,14);
 input.setBounds(gainX,gainY+14,gainW,36);output.setBounds(w-gainX-gainW,gainY+14,gainW,36);
 cutoffLink.setBounds(w/2-60,graphPanel.getBottom()-24,120,20);

 juce::Rectangle<int> row{saturationPanel.getX()+7,footerY+23,saturationPanel.getWidth()-14,25};
 for(int i=0;i<4;++i)satButtons[i].setBounds(row.removeFromLeft(row.getWidth()/(4-i)).reduced(1,0));
 mixLabel.setBounds(mixPanel.getX()+9,footerY+5,60,15);
 mix.setBounds(mixPanel.getX()+8,footerY+23,mixPanel.getWidth()-16,25);
 autoGain.setBounds(w-146,14,132,28);
 const int presetX=w/2+29,presetRight=w-154;
 presetPrev.setBounds(presetX,14,23,28);
 presetNext.setBounds(presetRight-23,14,23,28);
 presetMenuButton.setBounds(presetX+27,14,presetRight-presetX-54,28);

 appearanceButton.setBounds(w-166,railY+3,142,22);
 appearanceDrawer.setBounds(margin,h+3,w-margin*2,drawerHeight-7);
 for(int c=0;c<4;++c)
  clipLEDs[(size_t)c].setBounds(meterLeft(c/2)+(c%2)*(meterBarWidth+meterGap),
                               graph.getY()-10,meterBarWidth+meterGap,15);
}
void MSFilterAudioProcessorEditor::setupCutoffControl(int index){
 auto& slider=cutoffSlider(index);
 auto& param=cutoffParameter(index);
 auto range=param.getNormalisableRange();
 // Preserve the original APVTS slider mapping, snap interval and text conversion.
 auto convertFrom=[range](double lo,double hi,double v) mutable {
  range.start=(float)lo;range.end=(float)hi;return (double)range.convertFrom0to1((float)v);
 };
 auto convertTo=[range](double lo,double hi,double v) mutable {
  range.start=(float)lo;range.end=(float)hi;return (double)range.convertTo0to1((float)v);
 };
 auto snap=[range](double lo,double hi,double v) mutable {
  range.start=(float)lo;range.end=(float)hi;return (double)range.snapToLegalValue((float)v);
 };
 juce::NormalisableRange<double> sliderRange((double)range.start,(double)range.end,convertFrom,convertTo,snap);
 sliderRange.interval=range.interval;sliderRange.skew=range.skew;sliderRange.symmetricSkew=range.symmetricSkew;
 slider.setNormalisableRange(sliderRange);
 slider.valueFromTextFunction=[&param](const juce::String& text){return (double)param.convertFrom0to1(param.getValueForText(text));};
 slider.textFromValueFunction=[&param](double value){return param.getText(param.convertTo0to1((float)value),0);};
 slider.setDoubleClickReturnValue(true,param.convertFrom0to1(param.getDefaultValue()));
 cutoffAttachments[(size_t)index]=std::make_unique<juce::ParameterAttachment>(param,[this,index](float value){
  cutoffSlider(index).setValue(value,juce::dontSendNotification);
 },nullptr);
 cutoffAttachments[(size_t)index]->sendInitialUpdate();
 slider.onDragStart=[this,index]{beginCutoffEdit(index);};
 slider.onDragEnd=[this,index]{endCutoffEdit(index);};
 slider.onUserEdit=[this,index](double value){editCutoff(index,value);};
}

void MSFilterAudioProcessorEditor::beginCutoffEdit(int index){
 if(cutoffGesture==index)return;
 if(cutoffGesture>=0)endCutoffEdit(cutoffGesture);
 cutoffGesture=index;
 gestureLinked=processor.getCutoffLinked();
 // Capture exact actual values at the start of each gesture. Preset recall,
 // automation, and independent edits are therefore never coupled accidentally.
 for(int i=0;i<2;++i)
  gestureAnchor[(size_t)i]=cutoffParameter(i).convertFrom0to1(cutoffParameter(i).getValue());
 cutoffAttachments[(size_t)index]->beginGesture();
 if(gestureLinked)cutoffAttachments[(size_t)(1-index)]->beginGesture();
}

void MSFilterAudioProcessorEditor::editCutoff(int index,double value){
 const bool singleEdit=cutoffGesture!=index;
 if(singleEdit)beginCutoffEdit(index);
 if(gestureLinked){
  const auto values=MSCutoffLink::sweep(gestureAnchor,index,value);
  for(int i=0;i<2;++i)
   cutoffAttachments[(size_t)i]->setValueAsPartOfGesture((float)values[(size_t)i]);
 }else{
  cutoffAttachments[(size_t)index]->setValueAsPartOfGesture((float)value);
 }
 // Even when the parameter didn't change at a limit, correct the edited
 // knob to its allowed linked value. No user callback or host feedback loop.
 for(int i=0;i<2;++i)
  cutoffSlider(i).setValue(cutoffParameter(i).convertFrom0to1(cutoffParameter(i).getValue()),juce::dontSendNotification);
 if(singleEdit)endCutoffEdit(index);
}

void MSFilterAudioProcessorEditor::endCutoffEdit(int index){
 if(cutoffGesture!=index)return;
 cutoffAttachments[(size_t)index]->endGesture();
 if(gestureLinked)cutoffAttachments[(size_t)(1-index)]->endGesture();
 cutoffGesture=-1;gestureLinked=false;
}

void MSFilterAudioProcessorEditor::mouseDown(const juce::MouseEvent& e){
 if(!graph.contains(e.getPosition()))return;
 auto px=[&](int i){return graph.getX()+graph.getWidth()*std::log10(cutoffParameter(i).convertFrom0to1(cutoffParameter(i).getValue())/20.0)/3;};
 graphDragIndex=std::abs(e.x-px(0))<=std::abs(e.x-px(1))?0:1;
 beginCutoffEdit(graphDragIndex);
 mouseDrag(e);
}
void MSFilterAudioProcessorEditor::mouseDrag(const juce::MouseEvent& e){
 if(graphDragIndex<0||graph.getWidth()<=0)return;
 const double f=20*std::pow(1000.0,juce::jlimit(0.0,1.0,(double)(e.x-graph.getX())/graph.getWidth()));
 editCutoff(graphDragIndex,f);
}
void MSFilterAudioProcessorEditor::mouseUp(const juce::MouseEvent&){
 if(graphDragIndex>=0)endCutoffEdit(graphDragIndex);
 graphDragIndex=-1;
}

void MSFilterAudioProcessorEditor::LinkButton::paintButton(juce::Graphics& g,bool highlighted,bool pressed){
 getLookAndFeel().drawButtonBackground(g,*this,findColour(juce::TextButton::buttonColourId),highlighted,pressed);
 g.setColour(findColour(getToggleState()?juce::TextButton::textColourOnId:juce::TextButton::textColourOffId));
 const float y=(float)getHeight()*0.5f;
 // A compact mechanical chain mark, next to the unambiguous control label.
 g.drawRoundedRectangle(10.0f,y-3.0f,9.0f,6.0f,3.0f,1.2f);
 g.drawRoundedRectangle(16.0f,y-3.0f,9.0f,6.0f,3.0f,1.2f);
 g.setFont(juce::Font(juce::FontOptions(10.5f,juce::Font::bold)));
 g.drawText("LINK CUTOFFS",29,0,getWidth()-34,getHeight(),juce::Justification::centred);
}

void MSFilterAudioProcessorEditor::PresetButton::paintButton(juce::Graphics& g,bool highlighted,bool pressed){
 getLookAndFeel().drawButtonBackground(g,*this,findColour(juce::TextButton::buttonColourId),highlighted,pressed);
 g.setColour(juce::Colour(0xffe1dfe8));
 g.setFont(juce::FontOptions(12.0f));
 g.drawFittedText(getButtonText(),getLocalBounds().withTrimmedLeft(5).withTrimmedRight(20),juce::Justification::centred,1,0.8f);
 juce::Path chevron;
 const float x=(float)getWidth()-13.0f,y=getHeight()*0.5f;
 chevron.startNewSubPath(x-3.5f,y-2.0f);chevron.lineTo(x,y+2.0f);chevron.lineTo(x+3.5f,y-2.0f);
 g.strokePath(chevron,juce::PathStrokeType(1.4f));
}

void MSFilterAudioProcessorEditor::refreshPresetDisplay(){
 const auto values=MSPresets::capture(processor.parameters);
 auto reference=processor.getPresetReference();
 activeFactoryIndex=-1;
 for(size_t i=0;i<factorySnapshots.size();++i){
  if(reference){
   if(reference->name==MSPresets::factory[i].name&&MSPresets::equal(reference->values,factorySnapshots[i])){
    activeFactoryIndex=(int)i;break;
   }
  }else if(MSPresets::equal(values,factorySnapshots[i])){
   activeFactoryIndex=(int)i;break;
  }
 }
 juce::String name="Custom";
 if(reference)name=reference->name+(MSPresets::equal(values,reference->values)?"":" *");
 else if(activeFactoryIndex>=0)name=MSPresets::factory[(size_t)activeFactoryIndex].name;
 if(presetMenuButton.getButtonText()!=name){
  presetMenuButton.setButtonText(name);
  presetMenuButton.setTooltip(name+" — choose a factory preset, or load/save a sound preset");
 }
}

void MSFilterAudioProcessorEditor::selectFactory(int index){
 if(index<0||index>=(int)factorySnapshots.size())return;
 if(MSPresets::apply(processor.parameters,factorySnapshots[(size_t)index])){
  processor.setPresetReference({MSPresets::factory[(size_t)index].name,MSPresets::capture(processor.parameters)});
  refreshPresetDisplay();
 }
}

void MSFilterAudioProcessorEditor::stepFactory(int direction){
 refreshPresetDisplay();
 const int n=(int)factorySnapshots.size();
 const int index=activeFactoryIndex<0?(direction>0?0:n-1):(activeFactoryIndex+direction+n)%n;
 selectFactory(index);
}

void MSFilterAudioProcessorEditor::showPresetMenu(){
 refreshPresetDisplay();
 juce::PopupMenu menu;
 menu.addSectionHeader("FACTORY PRESETS");
 const auto values=MSPresets::capture(processor.parameters);
 for(size_t i=0;i<factorySnapshots.size();++i){
  const juce::String category=MSPresets::factory[i].category;
  if(i>0&&category!=MSPresets::factory[i-1].category){
   menu.addSeparator();menu.addSectionHeader(category);
  }
  menu.addItem((int)i+1,MSPresets::factory[i].name,true,activeFactoryIndex==(int)i&&MSPresets::equal(values,factorySnapshots[i]));
 }
 menu.addSeparator();
 menu.addItem(100,"Save preset...");
 menu.addItem(101,"Load preset...");
 juce::Component::SafePointer<MSFilterAudioProcessorEditor> safe(this);
 menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&presetMenuButton).withMinimumWidth(300),
 [safe](int result){
  if(auto* self=safe.getComponent()){
   if(result>=1&&result<=(int)MSPresets::factory.size())self->selectFactory(result-1);
   else if(result==100||result==101)self->choosePresetFile(result==100);
  }
 });
}

void MSFilterAudioProcessorEditor::presetError(const juce::String& message){
 juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"MS Filter presets",message,"OK",this);
}

void MSFilterAudioProcessorEditor::choosePresetFile(bool save){
 if(chooserOpen)return;
 const auto values=MSPresets::capture(processor.parameters);
 const auto folder=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
 presetChooser=std::make_unique<juce::FileChooser>(save?"Save MS Filter preset":"Load MS Filter preset",
  save?folder.getChildFile("My Preset.msfilterpreset"):folder,"*.msfilterpreset",true,false,this);
 chooserOpen=true;
 juce::Component::SafePointer<MSFilterAudioProcessorEditor> safe(this);
 presetChooser->launchAsync(save?(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting)
                                :(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles),
 [safe,save,values](const juce::FileChooser& chooser){
  if(auto* self=safe.getComponent()){
   self->chooserOpen=false;
   auto file=chooser.getResult();
   if(file==juce::File{})return;
   if(save){
    if(!file.hasFileExtension("msfilterpreset")){
     file=file.withFileExtension(".msfilterpreset");
     if(file.exists()){self->presetError("That preset already exists. Please select its full filename to confirm replacement.");return;}
    }
    const auto name=file.getFileNameWithoutExtension().trim();
    if(!MSPresets::validName(name)||!MSPresets::valid(values)){self->presetError("Choose a preset name between 1 and 80 characters, and make sure all values are valid.");return;}
    MSPresets::Preset preset{name,values};
    if(!file.replaceWithText(MSPresets::toJson(preset))){self->presetError("Could not write the preset file.");return;}
    self->processor.setPresetReference(preset);
   }else{
    if(!file.existsAsFile()||file.getSize()>65536){self->presetError("This preset file is missing or too large.");return;}
    const auto preset=MSPresets::parse(file.loadFileAsString());
    if(!preset||!MSPresets::apply(self->processor.parameters,preset->values)){
     self->presetError("Invalid or unsupported preset. No settings were changed.");return;
    }
    self->processor.setPresetReference({preset->name,MSPresets::capture(self->processor.parameters)});
   }
   self->refreshPresetDisplay();
  }
 });
}

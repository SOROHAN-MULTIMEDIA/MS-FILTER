#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "MSLookAndFeel.h"
#include "MSCutoffLink.h"
class MSFilterAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
 explicit MSFilterAudioProcessorEditor(MSFilterAudioProcessor&);
 ~MSFilterAudioProcessorEditor() override;
 void paint(juce::Graphics&) override;
 void resized() override;
private:
 MSFilterAudioProcessor& processor;
 MSLookAndFeel lookAndFeel;
 void timerCallback() override;
 static constexpr int N=MSFilterAudioProcessor::fftSize;
 juce::dsp::FFT fft {MSFilterAudioProcessor::fftOrder};
 juce::dsp::WindowingFunction<float> window {N,juce::dsp::WindowingFunction<float>::hann,false};
 MSFilterAudioProcessor::SpectrumFrame frame {};
 std::array<float,2*N> fftData {};
 std::array<float,N/2+1> spectrum[2] {};
 void updateSpectrum();
 void mouseDown(const juce::MouseEvent&) override;
 void mouseDrag(const juce::MouseEvent&) override;
 void mouseUp(const juce::MouseEvent&) override;
 int graphDragIndex=-1;
 struct CutoffSlider : juce::Slider {
  std::function<void(double)> onUserEdit;
  // JUCE invokes this synchronously for a notified slider change.
  // Host feedback uses dontSendNotification and cannot retrigger coupling.
  void valueChanged() override { if(onUserEdit)onUserEdit(getValue()); }
 };
 struct LinkButton : juce::TextButton {
  LinkButton():juce::TextButton("LINK CUTOFFS"){}
  void paintButton(juce::Graphics&,bool,bool) override;
 };
 LinkButton cutoffLink;
 int cutoffGesture=-1;
 bool gestureLinked=false;
 MSCutoffLink::Pair gestureAnchor{};
 void setupCutoffControl(int);
 void beginCutoffEdit(int);
 void editCutoff(int,double);
 void endCutoffEdit(int);
 CutoffSlider& cutoffSlider(int index) noexcept { return index==0?hp.freq:lp.freq; }
 juce::RangedAudioParameter& cutoffParameter(int index) noexcept {
  return *processor.parameters.getParameter(index==0?"hpFreq":"lpFreq");
 }
 float levels[4]{}, holds[4]{};
 int holdTicks[4]{};
 static constexpr int meterBarWidth=12,meterGap=1,meterPairWidth=2*meterBarWidth+meterGap;
 int meterLeft(int group) const noexcept { return group==0?40:getWidth()-40-meterPairWidth; }

 struct ClipLED : juce::TextButton {
  void paintButton(juce::Graphics&,bool highlighted,bool pressed) override;
 };
 std::array<ClipLED,4> clipLEDs;

 struct PaletteButton : juce::TextButton {
  juce::Colour swatch;
  void paintButton(juce::Graphics&,bool highlighted,bool pressed) override;
 };
 struct AppearanceDrawer : juce::Component {
  std::array<PaletteButton,MSLookAndFeel::themeCount> colours;
  AppearanceDrawer();
  void paint(juce::Graphics&) override;
  void resized() override;
 };
 struct DrawerHandle : juce::TextButton {
  DrawerHandle():juce::TextButton("SETTINGS"){}
  void paintButton(juce::Graphics&,bool highlighted,bool pressed) override;
 };
 static constexpr int minBaseWidth=800,maxBaseWidth=1600;
 static constexpr int minBaseHeight=590,maxBaseHeight=1100;
 static constexpr int drawerHeight=78,railHeight=30,panelMargin=6;
 bool drawerOpen=false;
 void setDrawerOpen(bool open);
 DrawerHandle appearanceButton;
 AppearanceDrawer appearanceDrawer;
 int appliedTheme=-1;
 void refreshAppearance();
 struct PresetButton : juce::TextButton {
  void paintButton(juce::Graphics&,bool,bool) override;
 };
 PresetButton presetMenuButton;
 juce::TextButton presetPrev{"<"},presetNext{">"};
 std::array<MSPresets::Values,MSPresets::factory.size()> factorySnapshots{};
 int activeFactoryIndex=-1;
 std::unique_ptr<juce::FileChooser> presetChooser;
 bool chooserOpen=false;
 void refreshPresetDisplay();
 void selectFactory(int);
 void stepFactory(int);
 void showPresetMenu();
 void choosePresetFile(bool save);
 void presetError(const juce::String& message);
 juce::Rectangle<int> graph, screen, graphPanel, saturationPanel, mixPanel;
 struct Panel : juce::Component {
  juce::TextButton on; CutoffSlider freq; juce::Slider q; juce::ComboBox slope,mode;
  std::array<juce::TextButton,4> slopeButtons;
  std::array<juce::TextButton,3> modeButtons;
  void syncButtons();
  void updateRingLight(float elapsedMs);
  float ringBrightness=0.0f;
  juce::Label freqLabel, qLabel;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onA;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> qA;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> slopeA,modeA;
  Panel(juce::AudioProcessorValueTreeState&,juce::String);
  void resized() override;
  void paint(juce::Graphics&) override;
 };
 Panel hp,lp;
 std::array<std::unique_ptr<juce::ParameterAttachment>,2> cutoffAttachments;
 double lastLightTime=0.0;
 juce::Image logo;
 juce::Slider input,mix,output; juce::TextButton autoGain{"AUTO GAIN"}; juce::ComboBox saturation; std::array<juce::TextButton,4> satButtons; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> satA; juce::Label inputLabel,mixLabel,outputLabel;
 std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputA,mixA,outputA;
 std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoA;
};

#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class MSFilterAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
 explicit MSFilterAudioProcessorEditor(MSFilterAudioProcessor&);
 void paint(juce::Graphics&) override;
 void resized() override;
private:
 MSFilterAudioProcessor& processor;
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
 juce::RangedAudioParameter* dragging=nullptr;
 float levels[4]{}, holds[4]{};
 int holdTicks[4]{}, clipTicks[4]{};
 juce::Rectangle<int> graph {85,55,630,205};
 struct Panel : juce::Component {
  juce::TextButton on; juce::Slider freq,q; juce::ComboBox slope,mode;
  std::array<juce::TextButton,4> slopeButtons;
  std::array<juce::TextButton,3> modeButtons;
  void syncButtons();
  juce::Label freqLabel, qLabel, slopeLabel, modeLabel;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onA;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> freqA,qA;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> slopeA,modeA;
  Panel(juce::AudioProcessorValueTreeState&,juce::String);
  void resized() override;
  void paint(juce::Graphics&) override;
 };
 Panel hp,lp;
 juce::Image logo;
 juce::Slider input,mix,output; juce::TextButton autoGain{"AUTO GAIN"}; juce::ComboBox saturation; std::array<juce::TextButton,4> satButtons; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> satA; juce::Label inputLabel,mixLabel,outputLabel;
 std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputA,mixA,outputA;
 std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoA;
};

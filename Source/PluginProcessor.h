/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <complex>
#include <array>
#include "MSPresets.h"

//==============================================================================
/**
*/
class MSFilterAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    MSFilterAudioProcessor();
    ~MSFilterAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

public:
    juce::AudioProcessorValueTreeState parameters;

    // Non-automatable per-instance visual state, separate from sound parameters.
    // Stable IDs: lavender, ice, amber, jade, silver.
    static constexpr int appearanceThemeCount=5;
    int getAppearanceTheme() const noexcept { return appearanceTheme.load(std::memory_order_relaxed); }
    void setAppearanceTheme(int theme);
    bool getCutoffLinked() const noexcept { return cutoffLinked.load(std::memory_order_relaxed); }
    void setCutoffLinked(bool linked);
    std::optional<MSPresets::Preset> getPresetReference() const;
    void setPresetReference(const MSPresets::Preset& preset);
    std::atomic<float> meterPeak[4] {};
    std::atomic<bool> meterClip[4] {};
    std::atomic<double> graphRate {44100.0};
    double response(double hz, bool side) const;
    static constexpr int fftOrder=12, fftSize=1<<fftOrder;
    struct SpectrumFrame { std::array<float,fftSize> samples[4]; };
    bool readSpectrum(SpectrumFrame& frame) {
        if(!spectrumReady.load(std::memory_order_acquire)) return false;
        frame=spectrumFrame;
        spectrumReady.store(false,std::memory_order_release);
        return true;
    }
private:
    std::atomic<int> appearanceTheme {0};
    std::atomic<bool> cutoffLinked {false};
    mutable juce::CriticalSection presetReferenceLock;
    std::optional<MSPresets::Preset> presetReference;
    SpectrumFrame spectrumFrame {};
    std::atomic<bool> spectrumReady {false};
    int spectrumPos=0;
    void captureSpectrum(float a,float b,float c,float d) noexcept {
        if(spectrumReady.load(std::memory_order_acquire)) return;
        spectrumFrame.samples[0][spectrumPos]=a;
        spectrumFrame.samples[1][spectrumPos]=b;
        spectrumFrame.samples[2][spectrumPos]=c;
        spectrumFrame.samples[3][spectrumPos]=d;
        if(++spectrumPos==fftSize){spectrumPos=0;spectrumReady.store(true,std::memory_order_release);}
    }


private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
    struct Stage { double z1=0, z2=0; };
    struct Filter {
        Stage state[2][8] {};
        double frequency=100, q=0.707, blend=0;
        int slope=0, mode=0;
        void process(double& mid, double& side, bool stereo, bool high,
                     double hz, double resonance, int order, int target, bool enabled, double rate);
    };
    Filter hp, lp;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> driveBuffer, dryDelay, dryScratch;
    int delayPos=0, delaySamples=0, blockCapacity=0;
    double dcX[2]{}, dcY[2]{};
    double satBlend[4]{1,0,0,0};
    double rate=44100, dryPower=0, wetPower=0, compensation=1, mixSmooth=1, outputSmooth=1, inputSmooth=1, inputCompBlend=0;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MSFilterAudioProcessor)
};

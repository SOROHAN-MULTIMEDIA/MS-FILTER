/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MSFilterAudioProcessor::MSFilterAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "MSFilterState", makeLayout()) {}

MSFilterAudioProcessor::~MSFilterAudioProcessor()
{
}

//==============================================================================
const juce::String MSFilterAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool MSFilterAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool MSFilterAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool MSFilterAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double MSFilterAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int MSFilterAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int MSFilterAudioProcessor::getCurrentProgram()
{
    return 0;
}

void MSFilterAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String MSFilterAudioProcessor::getProgramName (int index)
{
    return {};
}

void MSFilterAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void MSFilterAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    rate = sampleRate;
    blockCapacity=juce::jmax(1,samplesPerBlock);
    oversampler=std::make_unique<juce::dsp::Oversampling<float>>(2,2,juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,true,true);
    oversampler->initProcessing((size_t)blockCapacity);
    oversampler->reset();
    delaySamples=juce::roundToInt(oversampler->getLatencyInSamples());
    setLatencySamples(delaySamples);
    driveBuffer.setSize(2,blockCapacity); dryScratch.setSize(2,blockCapacity); dryDelay.setSize(2,juce::jmax(1,delaySamples)); dryDelay.clear(); delayPos=0;
    for(int c=0;c<2;++c) dcX[c]=dcY[c]=0;
    for(int k=0;k<4;++k) satBlend[k]=k==(int)parameters.getRawParameterValue("saturation")->load()?1.0:0.0;
    graphRate.store(sampleRate);
    for(int c=0;c<4;++c){meterPeak[c].store(0);meterClip[c].store(false);}
    hp = Filter{}; lp = Filter{}; lp.frequency=18000;
    dryPower=wetPower=0; compensation=mixSmooth=outputSmooth=1;
    inputSmooth=juce::Decibels::decibelsToGain((double)parameters.getRawParameterValue("input")->load());
    inputCompBlend=parameters.getRawParameterValue("autoGain")->load()>0.5f?1.0:0.0;

}

void MSFilterAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool MSFilterAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void MSFilterAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals guard;
    auto v=[this](const char* id){return parameters.getRawParameterValue(id)->load();};
    const auto hf=v("hpFreq"), hq=v("hpQ"), lf=v("lpFreq"), lq=v("lpQ");
    const int hs=(int)v("hpSlope"), ls=(int)v("lpSlope"), hm=(int)v("hpMode"), lm=(int)v("lpMode");
    const bool he=v("hpOn")>0.5f, le=v("lpOn")>0.5f, ag=v("autoGain")>0.5f;
    const double mix=v("mix")/100.0, gain=juce::Decibels::decibelsToGain((double)v("output"));
    const double inputGain=juce::Decibels::decibelsToGain((double)v("input"));
    const double slow=1-std::exp(-1/(rate*0.5)), fast=1-std::exp(-1/(rate*0.015));
    const int channels=getTotalNumInputChannels();
    for(int c=channels;c<buffer.getNumChannels();++c) buffer.clear(c,0,buffer.getNumSamples());
    if(channels<1) return;
    auto* l=buffer.getWritePointer(0); auto* r=channels>1?buffer.getWritePointer(1):nullptr;
    float peaks[4] {};
    const int sat=juce::jlimit(0,3,(int)v("saturation"));
    const double dcPole=std::exp(-2*juce::MathConstants<double>::pi*10/(rate*4));
    const double satSmooth=1-std::exp(-1/(rate*4*0.015));
    for(int offset=0;offset<buffer.getNumSamples();offset+=blockCapacity){
    const int n=juce::jmin(blockCapacity,buffer.getNumSamples()-offset);
    for(int j=0;j<n;++j){
        const int i=offset+j;
        inputSmooth+=fast*(inputGain-inputSmooth);
        driveBuffer.setSample(0,j,(float)(l[i]*inputSmooth));
        driveBuffer.setSample(1,j,(float)((r?r[i]:l[i])*inputSmooth));
        // Preserve the per-sample gain for inverse compensation.
        l[i]=(float)inputSmooth;
    }
    auto block=juce::dsp::AudioBlock<float>(driveBuffer).getSubBlock(0,(size_t)n);
    auto up=oversampler->processSamplesUp(block);
    // Store latency-aligned dry signal in the host buffer (right channel if present)
    // using a separate scratch buffer below.
    for(int j=0;j<n;++j){
        for(int c=0;c<2;++c){
            float x=driveBuffer.getSample(c,j), d=x;
            if(delaySamples>0){d=dryDelay.getSample(c,delayPos);dryDelay.setSample(c,delayPos,x);}
            dryScratch.setSample(c,j,d);
        }
        if(delaySamples>0 && ++delayPos>=delaySamples) delayPos=0;
    }
    for(size_t j=0;j<up.getNumSamples();++j){
        for(int k=0;k<4;++k) satBlend[k]+=satSmooth*((k==sat?1.0:0.0)-satBlend[k]);
        for(int c=0;c<2;++c){
            double x=up.getSample(c,j);
            double tape=std::tanh(x);
            double tube=std::tanh(x+0.35)-std::tanh(0.35);
            double dc=tube-dcX[c]+dcPole*dcY[c];dcX[c]=tube;dcY[c]=dc;
            double transistor=juce::jlimit(-0.85,0.85,x);
            up.setSample(c,j,(float)(satBlend[0]*x+satBlend[1]*tape+satBlend[2]*dc+satBlend[3]*transistor));
        }
    }
    oversampler->processSamplesDown(block);
    for(int j=0;j<n;++j){
        const int i=offset+j;
        const double sampleGain=l[i];
        const double dl=dryScratch.getSample(0,j),dr=dryScratch.getSample(1,j);
        const double clean= sat==0 && satBlend[0]>0.99999 ? 1.0 : 0.0;
        const double sl=clean?dl:driveBuffer.getSample(0,j),sr=clean?dr:driveBuffer.getSample(1,j);
        peaks[0]=std::max(peaks[0],(float)std::abs(dl)); peaks[1]=std::max(peaks[1],(float)std::abs(dr));
        double m=(sl+sr)*0.5, side=(sl-sr)*0.5;
        hp.process(m,side,r!=nullptr,true,hf,hq,hs,hm,he,rate);
        lp.process(m,side,r!=nullptr,false,lf,lq,ls,lm,le,rate);
        double wl=m+side, wr=m-side;
        dryPower+=slow*((dl*dl+dr*dr)*0.5-dryPower);
        wetPower+=slow*((wl*wl+wr*wr)*0.5-wetPower);
        double desired=ag && wetPower>1e-8 && dryPower>1e-8 ? juce::jlimit(0.5,2.0,std::sqrt(dryPower/wetPower)):1.0;
        compensation+=slow*(desired-compensation);
        mixSmooth+=fast*(mix-mixSmooth); outputSmooth+=fast*(gain-outputSmooth);
        inputCompBlend+=fast*((ag?1.0:0.0)-inputCompBlend);
        const double finalGain=outputSmooth*(1.0+inputCompBlend*(1.0/sampleGain-1.0));
        l[i]=(float)(finalGain*(dl+mixSmooth*(wl*compensation-dl)));
        if(r) r[i]=(float)(finalGain*(dr+mixSmooth*(wr*compensation-dr)));
        captureSpectrum((float)dl,(float)dr,l[i],r?r[i]:l[i]);
        peaks[2]=std::max(peaks[2],std::abs(l[i])); peaks[3]=std::max(peaks[3],std::abs(r?r[i]:l[i]));
    }
    }
    for(int c=0;c<4;++c){
        auto old=meterPeak[c].load(std::memory_order_relaxed);
        while(old<peaks[c] && !meterPeak[c].compare_exchange_weak(old,peaks[c],std::memory_order_relaxed)) {}
        if(peaks[c]>=1.0f) meterClip[c].store(true,std::memory_order_relaxed);
    }
}

//==============================================================================
bool MSFilterAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* MSFilterAudioProcessor::createEditor()
{
    return new MSFilterAudioProcessorEditor (*this);
}

//==============================================================================
void MSFilterAudioProcessor::setAppearanceTheme(int theme)
{
    const int safe=juce::jlimit(0,appearanceThemeCount-1,theme);
    if(appearanceTheme.exchange(safe,std::memory_order_relaxed)!=safe)
        updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
}

void MSFilterAudioProcessor::setCutoffLinked(bool linked)
{
    if(cutoffLinked.exchange(linked,std::memory_order_relaxed)!=linked)
        updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
}

std::optional<MSPresets::Preset> MSFilterAudioProcessor::getPresetReference() const
{
    const juce::ScopedLock lock(presetReferenceLock);
    return presetReference;
}

void MSFilterAudioProcessor::setPresetReference(const MSPresets::Preset& preset)
{
    {
        const juce::ScopedLock lock(presetReferenceLock);
        presetReference=preset;
    }
    updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
}

void MSFilterAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if(auto xml=parameters.copyState().createXml())
    {
        // Full host state includes appearance; APVTS sound parameters do not.
        xml->setAttribute("msAppearanceTheme",getAppearanceTheme());
        xml->setAttribute("msCutoffLink",getCutoffLinked());
        if(auto reference=getPresetReference())
            xml->setAttribute("msPresetReference",MSPresets::toJson(*reference,true));
        copyXmlToBinary(*xml,destData);
    }
}

void MSFilterAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if(auto xml=getXmlFromBinary(data,sizeInBytes))
    {
        if(xml->hasTagName(parameters.state.getType()))
        {
            // Old states have no appearance field. New instances start in lavender;
            // loading an old state into an existing instance leaves its colour intact.
            if(xml->hasAttribute("msAppearanceTheme"))
                appearanceTheme.store(juce::jlimit(0,appearanceThemeCount-1,
                    xml->getIntAttribute("msAppearanceTheme",0)),std::memory_order_relaxed);
            xml->removeAttribute("msAppearanceTheme");
            cutoffLinked.store(xml->getBoolAttribute("msCutoffLink",false),std::memory_order_relaxed);
            xml->removeAttribute("msCutoffLink");
            {
                const juce::ScopedLock lock(presetReferenceLock);
                // Metadata never overrides the actual host-restored sound parameters.
                presetReference=MSPresets::parse(xml->getStringAttribute("msPresetReference"));
            }
            xml->removeAttribute("msPresetReference");
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
        }
    }
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MSFilterAudioProcessor();
}

void MSFilterAudioProcessor::Filter::process(double& mid,double& side,bool stereo,bool high,double hz,double resonance,int order,int target,bool enabled,double rate)
{
    const double smooth=1-std::exp(-1/(rate*0.015));
    frequency+=smooth*(hz-frequency); q+=smooth*(resonance-q);
    if(order!=slope || target!=mode){ for(auto& channel:state) for(auto& st:channel) st=Stage{}; slope=order; mode=target; blend=0; }
    blend+=smooth*((enabled?1.0:0.0)-blend);
    const int count=1<<juce::jlimit(0,3,order);
    const double w=2*juce::MathConstants<double>::pi*juce::jlimit(5.0,rate*0.45,frequency)/rate;
    const double cs=std::cos(w), sn=std::sin(w);
    double values[2]={mid,side};
    for(int k=0;k<count;++k){
        double stageQ=1/(2*std::cos(juce::MathConstants<double>::pi*(2*k+1)/(4*count)));
        if(k==count-1) stageQ*=q/0.7071067811865476;
        const double alpha=sn/(2*stageQ), inv=1/(1+alpha);
        const double b0=(high?(1+cs):(1-cs))*0.5*inv, b1=(high?-2:2)*b0;
        const double a1=-2*cs*inv, a2=(1-alpha)*inv;
        for(int c=0;c<2;++c){auto& st=state[c][k]; const double x=values[c], y=b0*x+st.z1; st.z1=b1*x-a1*y+st.z2; st.z2=b0*x-a2*y; values[c]=y;}
    }
    if(target!=2) mid+=blend*(values[0]-mid);
    if(stereo && target!=1) side+=blend*(values[1]-side);
}
juce::AudioProcessorValueTreeState::ParameterLayout MSFilterAudioProcessor::makeLayout(){
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto f=[&](const juce::String& id,const juce::String& name,float lo,float hi,float def,float skew=1){layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},name,juce::NormalisableRange<float>(lo,hi,0.01f,skew),def));};
    auto b=[&](const juce::String& id,const juce::String& name){layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id,1},name,false));};
    for(auto prefix:{juce::String("hp"),juce::String("lp")}){
        auto name=prefix=="hp"?juce::String("High pass "):juce::String("Low pass ");
        b(prefix+"On",name+"Enabled"); f(prefix+"Freq",name+"Cutoff Hz",20,20000,prefix=="hp"?80:18000,0.25f); f(prefix+"Q",name+"Resonance",0.5f,2.0f,0.7071f);
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{prefix+"Slope",1},name+"Slope dB/oct",juce::StringArray{"12","24","48","96"},0));
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{prefix+"Mode",1},name+"Mode",juce::StringArray{"Stereo","Mid","Side"},0));
    }
    f("mix","Mix %",0,100,100); f("output","Output dB",-18,18,0); b("autoGain","Auto Gain"); f("input","Input dB",-24,24,0); layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"saturation",1},"Saturation",juce::StringArray{"Clean","Tape","Tube","Transistor"},0)); return layout;
}

// Steady-state response of the existing DSP, excluding adaptive auto gain.
double MSFilterAudioProcessor::response(double hz,bool side) const {
    using C=std::complex<double>;
    const auto sr=graphRate.load();
    const auto pi=juce::MathConstants<double>::pi;
    const C z=std::polar(1.0,-2*pi*hz/sr);
    auto v=[this](const juce::String& id){return parameters.getRawParameterValue(id)->load();};
    C h(1,0);
    for(bool high:{true,false}){
        juce::String p=high?"hp":"lp";
        int mode=(int)v(p+"Mode");
        if(v(p+"On")<0.5f || (side?mode==1:mode==2)) continue;
        int count=1<<juce::jlimit(0,3,(int)v(p+"Slope"));
        double w=2*pi*juce::jlimit(5.0,sr*0.45,(double)v(p+"Freq"))/sr;
        double cs=std::cos(w),sn=std::sin(w);
        for(int k=0;k<count;++k){
            double q=1/(2*std::cos(pi*(2*k+1)/(4*count)));
            if(k==count-1) q*=v(p+"Q")/0.7071067811865476;
            double a=sn/(2*q), inv=1/(1+a), b0=(high?1+cs:1-cs)*0.5*inv;
            h*=(b0+(high?-2:2)*b0*z+b0*z*z)/(1.0-2*cs*inv*z+(1-a)*inv*z*z);
        }
    }
    double mix=v("mix")/100.0;
    return 20*std::log10(std::max(1e-12,std::abs((1.0-mix)+mix*h)))+v("output")+(v("autoGain")>0.5f?0.0:v("input"));
}

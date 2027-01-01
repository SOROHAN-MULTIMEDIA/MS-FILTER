#pragma once
#include <JuceHeader.h>
#include <array>
#include <cmath>
#include <optional>

// Preset files contain only the existing sound parameters, in their real units.
// Appearance, GUI size and host-specific information do not belong here.
namespace MSPresets {
using Tree = juce::AudioProcessorValueTreeState;
struct Spec { const char* id; float lo,hi; bool discrete; };
inline constexpr std::array<Spec,15> specs {{
 {"hpOn",0,1,true},{"hpFreq",20,20000,false},{"hpQ",0.5f,2,false},{"hpSlope",0,3,true},{"hpMode",0,2,true},
 {"lpOn",0,1,true},{"lpFreq",20,20000,false},{"lpQ",0.5f,2,false},{"lpSlope",0,3,true},{"lpMode",0,2,true},
 {"input",-24,24,false},{"saturation",0,3,true},{"mix",0,100,false},{"autoGain",0,1,true},{"output",-18,18,false}
}};
using Values = std::array<float,specs.size()>;
struct Preset { juce::String name; Values values; };
struct Filter { float on=0,freq=80,q=0.7071f,slope=0,mode=0; };
inline constexpr Filter hpOff {}, lpOff {0,18000,0.7071f,0,0};
constexpr Values sound(Filter hp, Filter lp, float input=0,float sat=0,float mix=100,float ag=0,float output=0){
 return {hp.on,hp.freq,hp.q,hp.slope,hp.mode,lp.on,lp.freq,lp.q,lp.slope,lp.mode,input,sat,mix,ag,output};
}
struct Factory { const char* name; Values values; const char* category; };
inline constexpr std::array<Factory,21> factory {{
 {"Init",sound(hpOff,lpOff),""},
 {"Subsonic Cleanup",sound({1,25,0.7071f,1,0},lpOff),"MIXING & MASTERING"},
 {"Tight Sub Cut",sound({1,30,0.7071f,3,0},lpOff),"MIXING & MASTERING"},
 {"Vocal Rumble Cut",sound({1,80,0.7071f,0,0},lpOff),"MIXING & MASTERING"},
 {"Brass Rumble Cut",sound({1,65,0.7071f,0,0},lpOff),"MIXING & MASTERING"},
 {"Smooth Brightness",sound(hpOff,{1,12000,0.7071f,0,0}),"MIXING & MASTERING"},
 {"Side Low-End Tidy",sound({1,100,0.7071f,0,2},lpOff),"MID-SIDE"},
 {"Subtle Mix Cleanup",Values{1,80,0.5f,1,2,0,18000,0.5f,0,0,0,0,100,1,0},"MID-SIDE"},
 {"Mid Rumble Cut",sound({1,55,0.7071f,1,1},lpOff),"MID-SIDE"},
 {"Darker Sides",sound(hpOff,{1,8000,0.7071f,0,2}),"MID-SIDE"},
 {"Tape Softening",sound(hpOff,{1,11500,0.7071f,0,0},4,1,75,1),"ANALOG COLOUR"},
 {"Tube Warmth",sound(hpOff,lpOff,3,2,70,1),"ANALOG COLOUR"},
 {"Transistor Edge",sound(hpOff,lpOff,4,3,55,1),"ANALOG COLOUR"},
 {"Worn-Out Tape",Values{0,80,0.71f,0,0,1,8500,0.5f,1,0,3,1,100,0,-3},"ANALOG COLOUR"},
 {"Radio Focus",sound({1,300,0.7071f,1,0},{1,3500,0.7071f,1,0}),"CREATIVE & LO-FI"},
 {"Old Radio",Values{1,500,0.5f,2,0,1,3000,0.5f,2,0,14,2,100,1,0},"CREATIVE & LO-FI"},
 {"Phone",Values{1,850,0.5f,2,0,1,2500,1.25f,2,0,14,3,100,1,0},"CREATIVE & LO-FI"},
 {"Sort of Wah (automate low pass cutoff)",Values{1,250,0.709999979f,2,0,1,950,1.60000002f,2,0,0,0,100,0,0},"CREATIVE & LO-FI"},
 {"The Corridor",Values{1,521.799988f,0.709999979f,2,1,1,1693.59998f,0.5f,2,1,0,0,100,0,0},"CREATIVE & LO-FI"},
 {"Underwater",Values{1,792.71f,0.5f,2,1,1,392.68f,0.5f,2,0,0,0,100,1,0},"CREATIVE & LO-FI"},
 {"Side Resonance",sound({1,120,1.35f,1,2},lpOff,0,0,100,0,-2),"CREATIVE & LO-FI"}
}};
inline bool validName(const juce::String& name){
 return name.isNotEmpty() && name==name.trim() && name.length()<=80 &&
        !name.containsAnyOf("\r\n\t");
}
inline bool valid(const Values& v){
 for(size_t i=0;i<v.size();++i){
  const auto& s=specs[i]; const float x=v[i];
  if(!std::isfinite(x)||x<s.lo||x>s.hi||(s.discrete&&std::floor(x)!=x))return false;
 }
 return true;
}
inline Values capture(Tree& tree){
 Values v{};
 for(size_t i=0;i<v.size();++i)
  if(auto* p=tree.getRawParameterValue(specs[i].id))v[i]=p->load();
 return v;
}
inline Values factoryValues(Tree& tree,size_t index){
 auto v=factory[index].values;
 for(size_t i=0;i<v.size();++i)
  if(auto* p=tree.getParameter(specs[i].id))
   v[i]=p->convertFrom0to1(index==0?p->getDefaultValue():p->convertTo0to1(v[i]));
 return v;
}
inline bool equal(const Values& a,const Values& b){
 for(size_t i=0;i<a.size();++i)
  if(!std::isfinite(a[i])||!std::isfinite(b[i])||
     std::abs(a[i]-b[i])>juce::jmax(0.006f,std::abs(a[i])*1.0e-7f))return false;
 return true;
}
inline bool apply(Tree& tree,const Values& v){
 if(!valid(v))return false;
 std::array<juce::RangedAudioParameter*,specs.size()> params{};
 Values normalised{};
 // Validate all fields before changing any parameter.
 for(size_t i=0;i<v.size();++i){
  auto* p=tree.getParameter(specs[i].id);
  if(p==nullptr)return false;
  const auto range=p->getNormalisableRange();
  if(v[i]<range.start||v[i]>range.end)return false;
  params[i]=p;normalised[i]=p->convertTo0to1(v[i]);
 }
 for(size_t i=0;i<v.size();++i){
  auto* p=params[i];
  if(p->getValue()!=normalised[i]){
   p->beginChangeGesture();
   p->setValueNotifyingHost(normalised[i]);
   p->endChangeGesture();
  }
 }
 return true;
}
inline juce::String toJson(const Preset& preset,bool compact=false){
 auto* root=new juce::DynamicObject;
 auto* fields=new juce::DynamicObject;
 for(size_t i=0;i<specs.size();++i)fields->setProperty(specs[i].id,(double)preset.values[i]);
 root->setProperty("format","MSFilterPreset");
 root->setProperty("version",1);
 root->setProperty("name",preset.name);
 root->setProperty("parameters",juce::var(fields));
 return juce::JSON::toString(juce::var(root),compact,15);
}
inline bool isNumber(const juce::var& v){return v.isInt()||v.isInt64()||v.isDouble();}
inline std::optional<Preset> parse(const juce::String& json){
 juce::var v;
 if(!juce::JSON::parse(json,v).wasOk()||!v.isObject())return {};
 auto* root=v.getDynamicObject();
 if(root->getProperty("format").toString()!="MSFilterPreset"||
    !isNumber(root->getProperty("version"))||
    (double)root->getProperty("version")!=1.0||!root->getProperty("name").isString())return {};
 Preset result {root->getProperty("name").toString(),{}};
 if(!validName(result.name))return {};
 auto fields=root->getProperty("parameters");
 if(!fields.isObject())return {};
 for(size_t i=0;i<specs.size();++i){
  const auto field=fields.getDynamicObject()->getProperty(specs[i].id);
  if(!isNumber(field))return {};
  const double x=(double)field;
  const auto& s=specs[i];
  if(!std::isfinite(x)||x<s.lo||x>s.hi||(s.discrete&&std::floor(x)!=x))return {};
  result.values[i]=(float)x;
 }
 if(!valid(result.values))return {};
 return result;
}
}

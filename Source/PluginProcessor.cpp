#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <limits>
const juce::StringArray DYNAQAudioProcessor::filterTypeNames{"Bell","Low Shelf","High Shelf","Low Pass","High Pass","Notch","Band Pass"};
namespace { juce::String key(int b,const juce::String& s){return "b"+juce::String(b+1)+s;} }
DYNAQAudioProcessor::DYNAQAudioProcessor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),parameters(*this,nullptr,"DYNAQ_STATE",createParameterLayout()){}
juce::AudioProcessorValueTreeState::ParameterLayout DYNAQAudioProcessor::createParameterLayout(){
 juce::AudioProcessorValueTreeState::ParameterLayout l;
 for(int i=0;i<bandCount;++i){auto n=i+1;
  l.add(std::make_unique<juce::AudioParameterBool>(key(i,"on"),"Band "+juce::String(n)+" Enabled",true));
  l.add(std::make_unique<juce::AudioParameterChoice>(key(i,"type"),"Band "+juce::String(n)+" Filter Type",filterTypeNames,0));
  l.add(std::make_unique<juce::AudioParameterFloat>(key(i,"freq"),"Band "+juce::String(n)+" Frequency",juce::NormalisableRange<float>(20,20000,0,0.25f),juce::jlimit(20.0f,20000.0f,45.0f*std::pow(2.0f,float(i)*1.25f))));
  l.add(std::make_unique<juce::AudioParameterFloat>(key(i,"gain"),"Band "+juce::String(n)+" Gain",juce::NormalisableRange<float>(-18,18,0.01f),0.0f));
  l.add(std::make_unique<juce::AudioParameterFloat>(key(i,"q"),"Band "+juce::String(n)+" Q",juce::NormalisableRange<float>(0.1f,12,0.001f,0.5f),0.707f));
 } return l;
}
bool DYNAQAudioProcessor::isBusesLayoutSupported(const BusesLayout& x) const{auto i=x.getMainInputChannelSet(),o=x.getMainOutputChannelSet();return i==o&&(i==juce::AudioChannelSet::mono()||i==juce::AudioChannelSet::stereo());}
void DYNAQAudioProcessor::prepareToPlay(double sr,int spb){
 currentSampleRate=sr; juce::dsp::ProcessSpec spec{sr,(juce::uint32)juce::jmax(1,spb),(juce::uint32)juce::jmax(1,getTotalNumOutputChannels())};
 lastFrequency.fill(-1);lastGain.fill(std::numeric_limits<float>::quiet_NaN());lastQ.fill(-1);lastType.fill(-1);
 for(auto& band:filters)for(auto& f:band){f.reset();f.prepare(spec);} updateFilters();
}
void DYNAQAudioProcessor::updateFilters(){
 for(int i=0;i<bandCount;++i){auto n=(size_t)i;float f=juce::jlimit(10.0f,float(currentSampleRate*0.49),getBandFrequency(i)),g=getBandGain(i),q=getBandQ(i);int t=getBandType(i);
  if(f==lastFrequency[n]&&g==lastGain[n]&&q==lastQ[n]&&t==lastType[n])continue;
  juce::dsp::IIR::Coefficients<float>::Ptr c;
  switch(t){
   case 1:c=juce::dsp::IIR::Coefficients<float>::makeLowShelf(currentSampleRate,f,q,juce::Decibels::decibelsToGain(g));break;
   case 2:c=juce::dsp::IIR::Coefficients<float>::makeHighShelf(currentSampleRate,f,q,juce::Decibels::decibelsToGain(g));break;
   case 3:c=juce::dsp::IIR::Coefficients<float>::makeLowPass(currentSampleRate,f,q);break;
   case 4:c=juce::dsp::IIR::Coefficients<float>::makeHighPass(currentSampleRate,f,q);break;
   case 5:c=juce::dsp::IIR::Coefficients<float>::makeNotchFilter(currentSampleRate,f,q);break;
   case 6:c=juce::dsp::IIR::Coefficients<float>::makeBandPass(currentSampleRate,f,q);break;
   default:c=juce::dsp::IIR::Coefficients<float>::makePeakFilter(currentSampleRate,f,q,juce::Decibels::decibelsToGain(g));break;
  }
  for(auto& filter:filters[n])filter.coefficients=c;
  lastFrequency[n]=f;lastGain[n]=g;lastQ[n]=q;lastType[n]=t;
 }
}
void DYNAQAudioProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&){
 juce::ScopedNoDenormals guard;updateFilters();const int channels=juce::jmin(b.getNumChannels(),getTotalNumOutputChannels());juce::dsp::AudioBlock<float> block(b);
 for(int band=0;band<bandCount;++band){if(!getBandEnabled(band))continue;for(int ch=0;ch<channels;++ch){auto cb=block.getSingleChannelBlock((size_t)ch);juce::dsp::ProcessContextReplacing<float> context(cb);filters[(size_t)band][(size_t)ch].process(context);}}
}
void DYNAQAudioProcessor::setBandFrequency(int b,float v){if(b>=0&&b<bandCount)parameters.getParameter(key(b,"freq"))->setValueNotifyingHost(parameters.getParameterRange(key(b,"freq")).convertTo0to1(v));}
void DYNAQAudioProcessor::setBandGain(int b,float v){if(b>=0&&b<bandCount)parameters.getParameter(key(b,"gain"))->setValueNotifyingHost(parameters.getParameterRange(key(b,"gain")).convertTo0to1(v));}
void DYNAQAudioProcessor::setBandQ(int b,float v){if(b>=0&&b<bandCount)parameters.getParameter(key(b,"q"))->setValueNotifyingHost(parameters.getParameterRange(key(b,"q")).convertTo0to1(v));}
void DYNAQAudioProcessor::setBandType(int b,int v){if(b>=0&&b<bandCount)parameters.getParameter(key(b,"type"))->setValueNotifyingHost(parameters.getParameterRange(key(b,"type")).convertTo0to1(float(juce::jlimit(0,filterTypeNames.size()-1,v))));}
float DYNAQAudioProcessor::getBandFrequency(int b)const{return b>=0&&b<bandCount?parameters.getRawParameterValue(key(b,"freq"))->load():1000.0f;}
float DYNAQAudioProcessor::getBandGain(int b)const{return b>=0&&b<bandCount?parameters.getRawParameterValue(key(b,"gain"))->load():0.0f;}
float DYNAQAudioProcessor::getBandQ(int b)const{return b>=0&&b<bandCount?parameters.getRawParameterValue(key(b,"q"))->load():0.707f;}
int DYNAQAudioProcessor::getBandType(int b)const{return b>=0&&b<bandCount?juce::roundToInt(parameters.getRawParameterValue(key(b,"type"))->load()):0;}
bool DYNAQAudioProcessor::getBandEnabled(int b)const{return b>=0&&b<bandCount&&parameters.getRawParameterValue(key(b,"on"))->load()>0.5f;}
void DYNAQAudioProcessor::setBandEnabled(int b,bool e){if(b>=0&&b<bandCount)parameters.getParameter(key(b,"on"))->setValueNotifyingHost(e?1.0f:0.0f);}
void DYNAQAudioProcessor::getStateInformation(juce::MemoryBlock& d){auto s=parameters.copyState();std::unique_ptr<juce::XmlElement> x(s.createXml());copyXmlToBinary(*x,d);}
void DYNAQAudioProcessor::setStateInformation(const void* d,int n){std::unique_ptr<juce::XmlElement>x(getXmlFromBinary(d,n));if(x&&x->hasTagName(parameters.state.getType()))parameters.replaceState(juce::ValueTree::fromXml(*x));}
juce::AudioProcessorEditor* DYNAQAudioProcessor::createEditor(){return new DYNAQAudioProcessorEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new DYNAQAudioProcessor();}

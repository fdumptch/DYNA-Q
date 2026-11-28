#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
class DYNAQAudioProcessor final : public juce::AudioProcessor {
public:
 static constexpr int bandCount=8;
 static const juce::StringArray filterTypeNames; static const juce::StringArray slopeNames;
 DYNAQAudioProcessor(); ~DYNAQAudioProcessor() override=default;
 void prepareToPlay(double,int) override; void releaseResources() override {}
 bool isBusesLayoutSupported(const BusesLayout&) const override;
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override{return true;}
 const juce::String getName() const override{return "DYNA-Q";}
 bool acceptsMidi() const override{return false;} bool producesMidi() const override{return false;}
 bool isMidiEffect() const override{return false;} double getTailLengthSeconds() const override{return 0.0;}
 int getNumPrograms() override{return 1;} int getCurrentProgram() override{return 0;}
 void setCurrentProgram(int) override{} const juce::String getProgramName(int) override{return {};}
 void changeProgramName(int,const juce::String&) override{}
 void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*,int) override;
 juce::AudioProcessorValueTreeState parameters;
 void setBandFrequency(int,float); void setBandGain(int,float); float getBandFrequency(int) const;
 float getBandGain(int) const; bool getBandEnabled(int) const; void setBandEnabled(int,bool);
 void setBandQ(int,float); float getBandQ(int) const; void setBandType(int,int); int getBandType(int) const; void setBandSlope(int,int); int getBandSlope(int) const;
private:
 using Filter=juce::dsp::IIR::Filter<float>;
 std::array<std::array<std::array<Filter,2>,2>,bandCount> filters;
 std::array<float,bandCount> lastFrequency{},lastGain{},lastQ{};
 std::array<int,bandCount> lastType{},lastSlope{};
 double currentSampleRate=44100.0;
 void updateFilters(); static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DYNAQAudioProcessor)
};
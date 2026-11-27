#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>

class DYNAQAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int bandCount = 8;
    DYNAQAudioProcessor();
    ~DYNAQAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DYNA-Q"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    void setBandFrequency(int band, float hz);
    void setBandGain(int band, float db);
    float getBandFrequency(int band) const;
    float getBandGain(int band) const;
    bool getBandEnabled(int band) const;
    void setBandEnabled(int band, bool enabled);
    void setBandQ(int band, float q);
    float getBandQ(int band) const;

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    std::array<std::array<Filter, 2>, bandCount> filters;
    std::array<float, bandCount> lastFrequency {};
    std::array<float, bandCount> lastGain {};
    std::array<float, bandCount> lastQ {};
    double currentSampleRate = 44100.0;
    void updateFilters();
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DYNAQAudioProcessor)
};

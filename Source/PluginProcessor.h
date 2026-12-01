#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

class DYNAQAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int bandCount = 8;
    static const juce::StringArray filterTypeNames;
    static const juce::StringArray slopeNames;

    DYNAQAudioProcessor();
    ~DYNAQAudioProcessor() override = default;
    void prepareToPlay(double, int) override;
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

    // Bank A retains the original parameter IDs for existing host automation.
    // Bank B has a separate set of host-visible parameters.
    juce::AudioProcessorValueTreeState parameters;
    void setBandFrequency(int, float);
    void setBandGain(int, float);
    float getBandFrequency(int) const;
    float getBandGain(int) const;
    bool getBandEnabled(int) const;
    void setBandEnabled(int, bool);
    float getBandDynamicValue(int, const juce::String& suffix) const;
    void setBandDynamicValue(int, const juce::String& suffix, float value);
    bool getBandDynamicEnabled(int) const;
    void setBandDynamicEnabled(int, bool);
    int getBandDynamicDirection(int) const;
    void setBandDynamicDirection(int, int);
    void setBandQ(int, float);
    float getBandQ(int) const;
    void setBandType(int, int);
    int getBandType(int) const;
    void setBandSlope(int, int);
    int getBandSlope(int) const;
    float getBandMagnitudeDb(int band, float frequencyHz) const;
    float getBandDynamicGainDb(int band) const;
    float getAnalyserDbForFrequency(float frequencyHz) const;
    void setOutputGain(float gainDb);
    float getOutputGain() const;
    void selectAB(int slot);
    void copyAB(int sourceSlot, int destinationSlot);
    void resetToFlat();
    bool serviceABSwitch() { return false; } // Retained for compatibility with the editor timer.
    int getActiveAB() const { return activeAB.load(std::memory_order_relaxed); }
    void setBypass(bool shouldBypass) { bypass.store(shouldBypass, std::memory_order_relaxed); }
    bool getBypass() const { return bypass.load(std::memory_order_relaxed); }
    float getInputPeak(int channel) const;
    float getOutputPeak(int channel) const;
    void setEditorSize(int width, int height);
    int getEditorWidth() const { return editorWidth.load(std::memory_order_relaxed); }
    int getEditorHeight() const { return editorHeight.load(std::memory_order_relaxed); }

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coefficients = juce::dsp::IIR::Coefficients<float>;

    struct BandParameterPointers
    {
        std::atomic<float>* enabled = nullptr;
        std::atomic<float>* type = nullptr;
        std::atomic<float>* slope = nullptr;
        std::atomic<float>* frequency = nullptr;
        std::atomic<float>* gain = nullptr;
        std::atomic<float>* q = nullptr;
        std::atomic<float>* dynamicEnabled = nullptr;
        std::atomic<float>* dynamicThreshold = nullptr;
        std::atomic<float>* dynamicRange = nullptr;
        std::atomic<float>* dynamicAttack = nullptr;
        std::atomic<float>* dynamicRelease = nullptr;
        std::atomic<float>* dynamicDirection = nullptr;
    };

    std::array<std::array<BandParameterPointers, bandCount>, 2> bandParameters {};
    std::array<std::atomic<float>*, 2> outputGainParameters {};
    // [bank][band][channel][stage]
    std::array<std::array<std::array<std::array<Filter, 2>, 2>, bandCount>, 2> filters;
    // Independent detector filters: [bank][band][channel].
    std::array<std::array<std::array<Filter, 2>, bandCount>, 2> detectorFilters;
    std::array<std::array<float, bandCount>, 2> detectorEnvelope {};
    std::array<std::array<std::atomic<float>, bandCount>, 2> dynamicGainDisplay {};
    std::array<std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, bandCount>, 2> dynamicGainSmoothed;
    std::array<std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, bandCount>, 2> frequencyLogSmoothed;
    std::array<std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, bandCount>, 2> gainSmoothed;
    std::array<std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, bandCount>, 2> qLogSmoothed;
    std::array<std::array<float, bandCount>, 2> lastDetectorFrequency {}, lastDetectorQ {};
    std::array<std::array<float, bandCount>, 2> lastFrequency {}, lastGain {}, lastQ {};
    std::array<std::array<int, bandCount>, 2> lastType {}, lastSlope {};
    std::array<juce::AudioBuffer<float>, 2> bankBuffers;
    double currentSampleRate = 44100.0;
    std::array<std::atomic<float>, 2> inputPeak;
    std::array<std::atomic<float>, 2> outputPeak;
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, 2> outputGainSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> abMix;
    juce::AudioBuffer<float> dryBuffer;
    std::atomic<int> activeAB { 0 };
    std::atomic<bool> bypass { false };
    std::atomic<int> editorWidth { 1000 };
    std::atomic<int> editorHeight { 760 };

    static constexpr int fftOrder = 14;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int fftBins = fftSize / 2;
    juce::dsp::FFT analyserFFT { fftOrder };
    std::array<float, fftSize> analyserFifo {};
    std::array<float, fftSize> analyserWindow {};
    std::array<float, fftSize * 2> analyserFftData {};
    std::array<std::atomic<float>, fftBins> analyserSpectrumDb;
    int analyserWritePosition = 0;
    int analyserSamplesSinceUpdate = 0;

    void pushAnalyserSamples(const juce::AudioBuffer<float>& buffer);
    void updateFilters();
    std::array<float, 6> makeBandCoefficientArray(int stage, float frequencyHz, float qValue,
                                                   int type, int slope, float gainDb) const;
    Coefficients::Ptr makeBandCoefficients(int bank, int band, int stage) const;
    float getOutputGainForBank(int bank) const;
    float getBandFrequencyForBank(int bank, int band) const;
    float getBandGainForBank(int bank, int band) const;
    float getBandQForBank(int bank, int band) const;
    int getBandTypeForBank(int bank, int band) const;
    int getBandSlopeForBank(int bank, int band) const;
    bool getBandEnabledForBank(int bank, int band) const;
    void setParameterValue(const juce::String& id, float normalisedValue);
    static juce::String parameterKey(int bank, int band, const juce::String& suffix);
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DYNAQAudioProcessor)
};

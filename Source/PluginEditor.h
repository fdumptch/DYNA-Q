#pragma once
#include "PluginProcessor.h"

class DYNAQAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit DYNAQAudioProcessorEditor(DYNAQAudioProcessor&);
    ~DYNAQAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    DYNAQAudioProcessor& audioProcessor;
    int selectedBand = 0;
    juce::Slider frequency, gain, q;
    juce::ToggleButton enabled;
    juce::Label freqLabel, gainLabel, qLabel, brandLabel, nameLabel;
    juce::Rectangle<int> graphArea;
    void timerCallback() override;
    float frequencyToX(float hz) const;
    float gainToY(float db) const;
    float xToFrequency(float x) const;
    float yToGain(float y) const;
    void selectBand(int band);
    void syncControls();
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DYNAQAudioProcessorEditor)
};

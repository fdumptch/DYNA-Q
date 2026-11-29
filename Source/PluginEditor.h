#pragma once
#include "PluginProcessor.h"

class DYNAQAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DYNAQAudioProcessorEditor(DYNAQAudioProcessor&);
    ~DYNAQAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    DYNAQAudioProcessor& audioProcessor;
    int selectedBand = 0;
    bool draggingNode = false;
    juce::Point<float> dragOrigin;
    float dragStartFrequency = 1000.0f, dragStartGain = 0.0f;
    juce::Slider frequency, gain, q, outputGain;
    juce::Slider dynThreshold, dynRange, dynAttack, dynRelease;
    juce::ComboBox filterType, slopeType, dynDirection;
    juce::ToggleButton enabled, dynEnabled, bypassButton;
    juce::TextButton aButton, bButton, copyAToBButton, copyBToAButton;
    juce::Label freqLabel, gainLabel, qLabel, outputGainLabel, typeLabel, slopeLabel;
    juce::Label dynSectionLabel, dynThresholdLabel, dynRangeLabel, dynAttackLabel, dynReleaseLabel;
    juce::Label brandLabel, nameLabel, headroomLabel;
    juce::Rectangle<int> graphArea, meterArea;
    std::array<float, 2> displayedInputPeak {{ 0.0f, 0.0f }};
    std::array<float, 2> displayedOutputPeak {{ 0.0f, 0.0f }};
    void timerCallback() override;
    float frequencyToX(float) const;
    float gainToY(float) const;
    float xToFrequency(float) const;
    float yToGain(float) const;
    float nodeGain(int band) const;
    bool bandHasGainControl(int band) const;
    void selectBand(int);
    void syncControls();
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DYNAQAudioProcessorEditor)
};

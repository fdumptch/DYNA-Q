#pragma once
#include "PluginProcessor.h"
class DYNAQAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
 explicit DYNAQAudioProcessorEditor(DYNAQAudioProcessor&);
 ~DYNAQAudioProcessorEditor() override=default;
 void paint(juce::Graphics&) override; void resized() override;
private:
 DYNAQAudioProcessor& audioProcessor; int selectedBand=0;
 juce::Slider frequency,gain,q; juce::ComboBox filterType,slopeType; juce::ToggleButton enabled;
 juce::Label freqLabel,gainLabel,qLabel,typeLabel,slopeLabel,brandLabel,nameLabel;
 juce::Rectangle<int> graphBounds,graphArea;
 void timerCallback() override; float frequencyToX(float) const; float gainToY(float) const;
 float xToFrequency(float) const; float yToGain(float) const;
 void selectBand(int); void syncControls();
 void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DYNAQAudioProcessorEditor)
};
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <limits>

namespace {
juce::String key(int band, const juce::String& suffix)
{
    return "b" + juce::String(band + 1) + suffix;
}
}

DYNAQAudioProcessor::DYNAQAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "DYNAQ_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout DYNAQAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < bandCount; ++i)
    {
        const auto n = i + 1;
        layout.add(std::make_unique<juce::AudioParameterBool>(
            key(i, "on"), "Band " + juce::String(n) + " Enabled", i < 4));
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            key(i, "freq"), "Band " + juce::String(n) + " Frequency",
            juce::NormalisableRange<float>(20.0f, 20000.0f, 0.0f, 0.25f),
            juce::jlimit(20.0f, 20000.0f, 45.0f * std::pow(2.0f, (float)i * 1.25f))));
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            key(i, "gain"), "Band " + juce::String(n) + " Gain",
            juce::NormalisableRange<float>(-18.0f, 18.0f, 0.01f), 0.0f));
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            key(i, "q"), "Band " + juce::String(n) + " Q",
            juce::NormalisableRange<float>(0.1f, 12.0f, 0.001f, 0.5f), 0.707f));
    }
    return layout;
}

bool DYNAQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void DYNAQAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate,
        (juce::uint32)juce::jmax(1, samplesPerBlock),
        (juce::uint32)getTotalNumOutputChannels() };

    lastFrequency.fill(-1.0f);
    lastGain.fill(std::numeric_limits<float>::quiet_NaN());
    lastQ.fill(-1.0f);

    for (auto& band : filters)
        for (auto& filter : band)
            filter.prepare(spec);

    updateFilters();
}

void DYNAQAudioProcessor::updateFilters()
{
    for (int i = 0; i < bandCount; ++i)
    {
        const auto index = (size_t)i;
        const auto freq = getBandFrequency(i);
        const auto gain = getBandGain(i);
        const auto q = getBandQ(i);

        if (freq == lastFrequency[index] && gain == lastGain[index] && q == lastQ[index])
            continue;

        auto coeff = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            currentSampleRate, freq, q, juce::Decibels::decibelsToGain(gain));
        for (auto& filter : filters[index])
            *filter.coefficients = *coeff;

        lastFrequency[index] = freq;
        lastGain[index] = gain;
        lastQ[index] = q;
    }
}

void DYNAQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    updateFilters();
    const int channels = juce::jmin(buffer.getNumChannels(), getTotalNumOutputChannels());
    juce::dsp::AudioBlock<float> audioBlock(buffer);

    for (int b = 0; b < bandCount; ++b)
    {
        if (!getBandEnabled(b))
            continue;

        for (int ch = 0; ch < channels; ++ch)
        {
            auto channelBlock = audioBlock.getSingleChannelBlock(static_cast<size_t>(ch));
            juce::dsp::ProcessContextReplacing<float> context(channelBlock);
            filters[static_cast<size_t>(b)][static_cast<size_t>(ch)].process(context);
        }
    }
}

void DYNAQAudioProcessor::setBandFrequency(int b, float v)
{
    if (b >= 0 && b < bandCount) parameters.getParameter(key(b, "freq"))->setValueNotifyingHost(
        parameters.getParameterRange(key(b, "freq")).convertTo0to1(v));
}
void DYNAQAudioProcessor::setBandGain(int b, float v)
{
    if (b >= 0 && b < bandCount) parameters.getParameter(key(b, "gain"))->setValueNotifyingHost(
        parameters.getParameterRange(key(b, "gain")).convertTo0to1(v));
}
void DYNAQAudioProcessor::setBandQ(int b, float v)
{
    if (b >= 0 && b < bandCount) parameters.getParameter(key(b, "q"))->setValueNotifyingHost(
        parameters.getParameterRange(key(b, "q")).convertTo0to1(v));
}
float DYNAQAudioProcessor::getBandFrequency(int b) const { return b >= 0 && b < bandCount ? parameters.getRawParameterValue(key(b, "freq"))->load() : 1000.0f; }
float DYNAQAudioProcessor::getBandGain(int b) const { return b >= 0 && b < bandCount ? parameters.getRawParameterValue(key(b, "gain"))->load() : 0.0f; }
float DYNAQAudioProcessor::getBandQ(int b) const { return b >= 0 && b < bandCount ? parameters.getRawParameterValue(key(b, "q"))->load() : 0.707f; }
bool DYNAQAudioProcessor::getBandEnabled(int b) const { return b >= 0 && b < bandCount && parameters.getRawParameterValue(key(b, "on"))->load() > 0.5f; }
void DYNAQAudioProcessor::setBandEnabled(int b, bool e)
{
    if (b >= 0 && b < bandCount) parameters.getParameter(key(b, "on"))->setValueNotifyingHost(e ? 1.0f : 0.0f);
}

void DYNAQAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}
void DYNAQAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* DYNAQAudioProcessor::createEditor()
{
    return new DYNAQAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DYNAQAudioProcessor();
}

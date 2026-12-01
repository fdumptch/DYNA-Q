#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <limits>
#include <algorithm>
#include <cmath>

const juce::StringArray DYNAQAudioProcessor::filterTypeNames { "Bell", "Low Shelf", "High Shelf", "Low Pass", "High Pass", "Notch", "Band Pass" };
const juce::StringArray DYNAQAudioProcessor::slopeNames { "6 dB/oct", "12 dB/oct", "24 dB/oct" };

juce::String DYNAQAudioProcessor::parameterKey(int bank, int band, const juce::String& suffix)
{
    const auto base = "b" + juce::String(band + 1) + suffix;
    return bank == 0 ? base : base + "B";
}

DYNAQAudioProcessor::DYNAQAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "DYNAQ_STATE", createParameterLayout())
{
    outputGainParameters[0] = parameters.getRawParameterValue("outputGain");
    outputGainParameters[1] = parameters.getRawParameterValue("outputGainB");

    for (int bank = 0; bank < 2; ++bank)
        for (int band = 0; band < bandCount; ++band)
        {
            auto& p = bandParameters[(size_t) bank][(size_t) band];
            p.enabled = parameters.getRawParameterValue(parameterKey(bank, band, "on"));
            p.type = parameters.getRawParameterValue(parameterKey(bank, band, "type"));
            p.slope = parameters.getRawParameterValue(parameterKey(bank, band, "slope"));
            p.frequency = parameters.getRawParameterValue(parameterKey(bank, band, "freq"));
            p.gain = parameters.getRawParameterValue(parameterKey(bank, band, "gain"));
            p.q = parameters.getRawParameterValue(parameterKey(bank, band, "q"));
            p.dynamicEnabled = parameters.getRawParameterValue(parameterKey(bank, band, "dynOn"));
            p.dynamicThreshold = parameters.getRawParameterValue(parameterKey(bank, band, "dynThreshold"));
            p.dynamicRange = parameters.getRawParameterValue(parameterKey(bank, band, "dynRange"));
            p.dynamicAttack = parameters.getRawParameterValue(parameterKey(bank, band, "dynAttack"));
            p.dynamicRelease = parameters.getRawParameterValue(parameterKey(bank, band, "dynRelease"));
            p.dynamicDirection = parameters.getRawParameterValue(parameterKey(bank, band, "dynDirection"));
        }

    for (auto& value : analyserSpectrumDb) value.store(-90.0f, std::memory_order_relaxed);
    for (int channel = 0; channel < 2; ++channel)
    {
        inputPeak[(size_t) channel].store(0.0f, std::memory_order_relaxed);
        outputPeak[(size_t) channel].store(0.0f, std::memory_order_relaxed);
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout DYNAQAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>("outputGain", "Output Gain (A)",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.01f), 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("outputGainB", "Output Gain (B)",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.01f), 0.0f));
    for (int bank = 0; bank < 2; ++bank)
        for (int i = 0; i < bandCount; ++i)
        {
            const int defaultType = (i == 0 ? 4 : (i == bandCount - 1 ? 3 : 0));
            const auto labelSuffix = bank == 0 ? juce::String() : juce::String(" (B)");
            layout.add(std::make_unique<juce::AudioParameterBool>(parameterKey(bank, i, "on"), "Band " + juce::String(i + 1) + " Enabled" + labelSuffix, true));
            layout.add(std::make_unique<juce::AudioParameterChoice>(parameterKey(bank, i, "type"), "Band " + juce::String(i + 1) + " Filter Type" + labelSuffix, filterTypeNames, defaultType));
            layout.add(std::make_unique<juce::AudioParameterChoice>(parameterKey(bank, i, "slope"), "Band " + juce::String(i + 1) + " Slope" + labelSuffix, slopeNames, 1));
            layout.add(std::make_unique<juce::AudioParameterFloat>(parameterKey(bank, i, "freq"), "Band " + juce::String(i + 1) + " Frequency" + labelSuffix,
                juce::NormalisableRange<float>(20.0f, 20000.0f, 0.0f, 0.25f), juce::jlimit(20.0f, 20000.0f, 45.0f * std::pow(2.0f, float(i) * 1.25f))));
            layout.add(std::make_unique<juce::AudioParameterFloat>(parameterKey(bank, i, "gain"), "Band " + juce::String(i + 1) + " Gain" + labelSuffix,
                juce::NormalisableRange<float>(-18.0f, 18.0f, 0.01f), 0.0f));
            layout.add(std::make_unique<juce::AudioParameterFloat>(parameterKey(bank, i, "q"), "Band " + juce::String(i + 1) + " Q" + labelSuffix,
                juce::NormalisableRange<float>(0.1f, 12.0f, 0.001f, 0.5f), 0.707f));
            layout.add(std::make_unique<juce::AudioParameterBool>(parameterKey(bank, i, "dynOn"), "Band " + juce::String(i + 1) + " Dynamic" + labelSuffix, false));
            layout.add(std::make_unique<juce::AudioParameterFloat>(parameterKey(bank, i, "dynThreshold"), "Band " + juce::String(i + 1) + " Dynamic Threshold" + labelSuffix, juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f), -24.0f));
            layout.add(std::make_unique<juce::AudioParameterFloat>(parameterKey(bank, i, "dynRange"), "Band " + juce::String(i + 1) + " Dynamic Range" + labelSuffix, juce::NormalisableRange<float>(0.0f, 18.0f, 0.1f), 3.0f));
            layout.add(std::make_unique<juce::AudioParameterFloat>(parameterKey(bank, i, "dynAttack"), "Band " + juce::String(i + 1) + " Dynamic Attack" + labelSuffix, juce::NormalisableRange<float>(0.1f, 100.0f, 0.1f, 0.5f), 10.0f));
            layout.add(std::make_unique<juce::AudioParameterFloat>(parameterKey(bank, i, "dynRelease"), "Band " + juce::String(i + 1) + " Dynamic Release" + labelSuffix, juce::NormalisableRange<float>(10.0f, 1000.0f, 0.1f, 0.5f), 100.0f));
            layout.add(std::make_unique<juce::AudioParameterChoice>(parameterKey(bank, i, "dynDirection"), "Band " + juce::String(i + 1) + " Dynamic Direction" + labelSuffix, juce::StringArray { "Downward", "Upward" }, 0));
        }
    return layout;
}

bool DYNAQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet(), output = layouts.getMainOutputChannelSet();
    return input == output && (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo());
}

void DYNAQAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    for (int bank = 0; bank < 2; ++bank)
    {
        outputGainSmoothed[(size_t) bank].reset(sampleRate, 0.02);
        outputGainSmoothed[(size_t) bank].setCurrentAndTargetValue(juce::Decibels::decibelsToGain(getOutputGainForBank(bank)));
    }
    wetMix.reset(sampleRate, 0.015);
    wetMix.setCurrentAndTargetValue(getBypass() ? 0.0f : 1.0f);
    abMix.reset(sampleRate, 0.02);
    abMix.setCurrentAndTargetValue((float) getActiveAB());

    const int channels = juce::jmax(1, getTotalNumOutputChannels());
    const int capacity = juce::jmax(65536, samplesPerBlock);
    dryBuffer.setSize(channels, capacity, false, true, true);
    for (auto& work : bankBuffers) work.setSize(channels, capacity, false, true, true);

    analyserFifo.fill(0.0f);
    analyserFftData.fill(0.0f);
    for (int i = 0; i < fftSize; ++i)
        analyserWindow[(size_t) i] = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * (float) i / (float) (fftSize - 1));
    analyserWritePosition = analyserSamplesSinceUpdate = 0;
    for (auto& value : analyserSpectrumDb) value.store(-90.0f, std::memory_order_relaxed);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax(1, samplesPerBlock), (juce::uint32) channels };
    for (int bank = 0; bank < 2; ++bank)
    {
        lastFrequency[(size_t) bank].fill(-1.0f);
        lastGain[(size_t) bank].fill(std::numeric_limits<float>::quiet_NaN());
        lastQ[(size_t) bank].fill(-1.0f);
        lastType[(size_t) bank].fill(-1);
        lastSlope[(size_t) bank].fill(-1);
        lastDetectorFrequency[(size_t) bank].fill(-1.0f);
        lastDetectorQ[(size_t) bank].fill(-1.0f);
        detectorEnvelope[(size_t) bank].fill(0.0f);
        for (auto& smoother : dynamicGainSmoothed[(size_t) bank])
        {
            smoother.reset(sampleRate, 0.01);
            smoother.setCurrentAndTargetValue(0.0f);
        }
        for (int band = 0; band < bandCount; ++band)
        {
            const auto b = (size_t) band;
            const float frequency = juce::jmax(10.0f, getBandFrequencyForBank(bank, band));
            const float gain = getBandGainForBank(bank, band);
            const float qValue = juce::jmax(0.1f, getBandQForBank(bank, band));

            frequencyLogSmoothed[(size_t) bank][b].reset(sampleRate, 0.02);
            frequencyLogSmoothed[(size_t) bank][b].setCurrentAndTargetValue(std::log2(frequency));

            gainSmoothed[(size_t) bank][b].reset(sampleRate, 0.02);
            gainSmoothed[(size_t) bank][b].setCurrentAndTargetValue(gain);

            qLogSmoothed[(size_t) bank][b].reset(sampleRate, 0.02);
            qLogSmoothed[(size_t) bank][b].setCurrentAndTargetValue(std::log2(qValue));
        }
        const std::array<float, 6> identity { 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f };
        for (auto& band : filters[(size_t) bank])
            for (auto& channel : band)
                for (auto& stage : channel)
                {
                    // Allocate each stage's coefficient object before audio processing.
                    // Every channel and stage owns a separate object.
                    stage.coefficients = *new Coefficients(identity);
                    stage.reset();
                    stage.prepare(spec);
                }

        for (auto& band : detectorFilters[(size_t) bank])
            for (auto& detector : band)
            {
                // Allocate detector coefficient storage before audio processing.
                detector.coefficients = *new Coefficients(identity);
                detector.reset();
                detector.prepare(spec);
            }
    }
    updateFilters();
}

float DYNAQAudioProcessor::getBandFrequencyForBank(int bank, int band) const { return bandParameters[(size_t) bank][(size_t) band].frequency->load(std::memory_order_relaxed); }
float DYNAQAudioProcessor::getBandGainForBank(int bank, int band) const { return bandParameters[(size_t) bank][(size_t) band].gain->load(std::memory_order_relaxed); }
float DYNAQAudioProcessor::getBandQForBank(int bank, int band) const { return bandParameters[(size_t) bank][(size_t) band].q->load(std::memory_order_relaxed); }
int DYNAQAudioProcessor::getBandTypeForBank(int bank, int band) const { return juce::roundToInt(bandParameters[(size_t) bank][(size_t) band].type->load(std::memory_order_relaxed)); }
int DYNAQAudioProcessor::getBandSlopeForBank(int bank, int band) const { return juce::roundToInt(bandParameters[(size_t) bank][(size_t) band].slope->load(std::memory_order_relaxed)); }
bool DYNAQAudioProcessor::getBandEnabledForBank(int bank, int band) const { return bandParameters[(size_t) bank][(size_t) band].enabled->load(std::memory_order_relaxed) > 0.5f; }

DYNAQAudioProcessor::Coefficients::Ptr DYNAQAudioProcessor::makeBandCoefficients(int bank, int band, int stage) const
{
    const float frequency = juce::jlimit(10.0f, float(currentSampleRate * 0.49), getBandFrequencyForBank(bank, band));
    const float gain = getBandGainForBank(bank, band), qValue = getBandQForBank(bank, band);
    const int type = getBandTypeForBank(bank, band), slope = getBandSlopeForBank(bank, band);
    if ((type == 3 || type == 4) && slope == 0)
        return type == 3 ? Coefficients::makeFirstOrderLowPass(currentSampleRate, frequency) : Coefficients::makeFirstOrderHighPass(currentSampleRate, frequency);
    if ((type == 3 || type == 4) && slope == 2)
    {
        const float stageQ = stage == 0 ? 0.5411961f : 1.306563f;
        return type == 3 ? Coefficients::makeLowPass(currentSampleRate, frequency, stageQ) : Coefficients::makeHighPass(currentSampleRate, frequency, stageQ);
    }
    switch (type)
    {
        case 1: return Coefficients::makeLowShelf(currentSampleRate, frequency, qValue, juce::Decibels::decibelsToGain(gain));
        case 2: return Coefficients::makeHighShelf(currentSampleRate, frequency, qValue, juce::Decibels::decibelsToGain(gain));
        case 3: return Coefficients::makeLowPass(currentSampleRate, frequency, qValue);
        case 4: return Coefficients::makeHighPass(currentSampleRate, frequency, qValue);
        case 5: return Coefficients::makeNotch(currentSampleRate, frequency, qValue);
        case 6: return Coefficients::makeBandPass(currentSampleRate, frequency, qValue);
        default: return Coefficients::makePeakFilter(currentSampleRate, frequency, qValue, juce::Decibels::decibelsToGain(gain));
    }
}


std::array<float, 6> DYNAQAudioProcessor::makeBandCoefficientArray(
    int stage, float frequencyHz, float qValue, int type, int slope, float gainDb) const
{
    using ArrayCoeffs = juce::dsp::IIR::ArrayCoefficients<float>;

    const float frequency = juce::jlimit(10.0f, float(currentSampleRate * 0.49), frequencyHz);
    const float gain = gainDb;

    // Keep every filter at order two. First-order responses are padded with
    // zero second-order terms, so changing slope never changes filter order.
    if ((type == 3 || type == 4) && slope == 0)
    {
        const auto firstOrder = type == 3
            ? ArrayCoeffs::makeFirstOrderLowPass(currentSampleRate, frequency)
            : ArrayCoeffs::makeFirstOrderHighPass(currentSampleRate, frequency);

        return { firstOrder[0], firstOrder[1], 0.0f,
                 firstOrder[2], firstOrder[3], 0.0f };
    }

    if ((type == 3 || type == 4) && slope == 2)
    {
        const float stageQ = stage == 0 ? 0.5411961f : 1.306563f;
        return type == 3
            ? ArrayCoeffs::makeLowPass(currentSampleRate, frequency, stageQ)
            : ArrayCoeffs::makeHighPass(currentSampleRate, frequency, stageQ);
    }

    switch (type)
    {
        case 1:
            return ArrayCoeffs::makeLowShelf(currentSampleRate, frequency, qValue,
                                              juce::Decibels::decibelsToGain(gain));
        case 2:
            return ArrayCoeffs::makeHighShelf(currentSampleRate, frequency, qValue,
                                               juce::Decibels::decibelsToGain(gain));
        case 3:
            return ArrayCoeffs::makeLowPass(currentSampleRate, frequency, qValue);
        case 4:
            return ArrayCoeffs::makeHighPass(currentSampleRate, frequency, qValue);
        case 5:
            return ArrayCoeffs::makeNotch(currentSampleRate, frequency, qValue);
        case 6:
            return ArrayCoeffs::makeBandPass(currentSampleRate, frequency, qValue);
        default:
            return ArrayCoeffs::makePeakFilter(currentSampleRate, frequency, qValue,
                                                juce::Decibels::decibelsToGain(gain));
    }
}

void DYNAQAudioProcessor::updateFilters()
{
    for (int bank = 0; bank < 2; ++bank)
        for (int band = 0; band < bandCount; ++band)
        {
            const auto b = (size_t) band, s = (size_t) bank;
            const float f = getBandFrequencyForBank(bank, band);
            const float g = getBandGainForBank(bank, band);
            const float qValue = getBandQForBank(bank, band);
            const int type = getBandTypeForBank(bank, band);
            const int slope = getBandSlopeForBank(bank, band);

            const bool eqChanged =
                f != lastFrequency[s][b] ||
                g != lastGain[s][b] ||
                qValue != lastQ[s][b] ||
                type != lastType[s][b] ||
                slope != lastSlope[s][b];

            if (eqChanged)
            {
                frequencyLogSmoothed[s][b].setTargetValue(std::log2(juce::jmax(10.0f, f)));
                gainSmoothed[s][b].setTargetValue(g);
                qLogSmoothed[s][b].setTargetValue(std::log2(juce::jmax(0.1f, qValue)));

                lastFrequency[s][b] = f;
                lastGain[s][b] = g;
                lastQ[s][b] = qValue;
                lastType[s][b] = type;
                lastSlope[s][b] = slope;
            }

            const bool detectorChanged =
                f != lastDetectorFrequency[s][b] ||
                qValue != lastDetectorQ[s][b];

            if (detectorChanged)
            {
                const auto detectorFrequency =
                    juce::jlimit(10.0, currentSampleRate * 0.45, (double) f);
                const auto detectorQ = juce::jmax(0.1, (double) qValue);
                const auto values =
                    juce::dsp::IIR::ArrayCoefficients<float>::makeBandPass(
                        currentSampleRate, detectorFrequency, detectorQ);

                for (auto& detector : detectorFilters[s][b])
                {
                    jassert(detector.coefficients != nullptr);
                    *detector.coefficients = values;
                }

                lastDetectorFrequency[s][b] = f;
                lastDetectorQ[s][b] = qValue;
            }
        }
}

void DYNAQAudioProcessor::pushAnalyserSamples(const juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples(), numChannels = buffer.getNumChannels();
    if (numChannels == 0 || numSamples == 0) return;
    const float* left = buffer.getReadPointer(0);
    const float* right = numChannels > 1 ? buffer.getReadPointer(1) : nullptr;
    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float mono = right != nullptr ? 0.5f * (left[sample] + right[sample]) : left[sample];
        analyserFifo[(size_t) analyserWritePosition] = mono;
        analyserWritePosition = (analyserWritePosition + 1) % fftSize;
        if (++analyserSamplesSinceUpdate >= 1024)
        {
            analyserSamplesSinceUpdate = 0;
            for (int i = 0; i < fftSize; ++i)
            {
                const int index = (analyserWritePosition + i) % fftSize;
                analyserFftData[(size_t) i] = analyserFifo[(size_t) index] * analyserWindow[(size_t) i];
            }
            std::fill(analyserFftData.begin() + fftSize, analyserFftData.end(), 0.0f);
            analyserFFT.performFrequencyOnlyForwardTransform(analyserFftData.data());
            for (int bin = 0; bin < fftBins; ++bin)
            {
                const float magnitude = analyserFftData[(size_t) bin] * (2.0f / (float) fftSize);
                const float db = juce::Decibels::gainToDecibels(magnitude, -90.0f);
                const float previous = analyserSpectrumDb[(size_t) bin].load(std::memory_order_relaxed);
                const float smoothed = db > previous ? (0.55f * previous + 0.45f * db) : (0.82f * previous + 0.18f * db);
                analyserSpectrumDb[(size_t) bin].store(juce::jmax(-90.0f, smoothed), std::memory_order_relaxed);
            }
        }
    }
}

float DYNAQAudioProcessor::getAnalyserDbForFrequency(float frequencyHz) const
{
    const double safeFrequency = juce::jlimit(0.0, currentSampleRate * 0.5, (double) frequencyHz);
    const double binPosition = safeFrequency * (double) fftSize / currentSampleRate;
    const int lowerBin = juce::jlimit(0, fftBins - 1, (int) std::floor(binPosition));
    const int upperBin = juce::jmin(lowerBin + 1, fftBins - 1);
    const float fraction = (float) juce::jlimit(0.0, 1.0, binPosition - (double) lowerBin);
    const float low = juce::Decibels::decibelsToGain(analyserSpectrumDb[(size_t) lowerBin].load(std::memory_order_relaxed));
    const float high = juce::Decibels::decibelsToGain(analyserSpectrumDb[(size_t) upperBin].load(std::memory_order_relaxed));
    return juce::Decibels::gainToDecibels(low + (high - low) * fraction, -90.0f);
}

void DYNAQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int meterChannels = juce::jmin(2, buffer.getNumChannels()), numSamples = buffer.getNumSamples();
    for (int channel = 0; channel < meterChannels; ++channel)
    {
        const float* samples = buffer.getReadPointer(channel);
        float peak = 0.0f;
        for (int sample = 0; sample < numSamples; ++sample)
            if (std::isfinite(samples[sample])) peak = juce::jmax(peak, std::abs(samples[sample]));
        inputPeak[(size_t) channel].store(peak, std::memory_order_relaxed);
    }
    if (meterChannels < 2) inputPeak[1].store(0.0f, std::memory_order_relaxed);
    pushAnalyserSamples(buffer);

    const int channels = juce::jmin(buffer.getNumChannels(), getTotalNumOutputChannels());
    if (numSamples <= dryBuffer.getNumSamples())
    {
        for (int channel = 0; channel < channels; ++channel) dryBuffer.copyFrom(channel, 0, buffer, channel, 0, numSamples);
        updateFilters();

        // Process each band in short sections so coefficient changes are smoothed.
        constexpr int coefficientUpdateSamples = 8;

        for (int bank = 0; bank < 2; ++bank)
        {
            auto& work = bankBuffers[(size_t) bank];

            for (int channel = 0; channel < channels; ++channel)
                work.copyFrom(channel, 0, dryBuffer, channel, 0, numSamples);

            juce::dsp::AudioBlock<float> fullBlock(work);

            for (int band = 0; band < bandCount; ++band)
            {
                const auto b = (size_t) band;
                const auto bankIndex = (size_t) bank;
                const auto& p = bandParameters[bankIndex][b];

                const int type = getBandTypeForBank(bank, band);
                const int slope = getBandSlopeForBank(bank, band);
                const bool bandEnabled = getBandEnabledForBank(bank, band);

                const bool dynamicOn =
                    type == 0 && p.dynamicEnabled->load(std::memory_order_relaxed) > 0.5f;

                float detectorEnvelopeValue = detectorEnvelope[bankIndex][b];
                float attackCoefficient = 1.0f;
                float releaseCoefficient = 1.0f;
                const int detectorChannels = juce::jmin(2, channels);

                const float thresholdDb =
                    p.dynamicThreshold->load(std::memory_order_relaxed);
                const float rangeDb =
                    p.dynamicRange->load(std::memory_order_relaxed);
                const int direction =
                    (int) p.dynamicDirection->load(std::memory_order_relaxed);

                if (dynamicOn)
                {
                    const float attackMs =
                        juce::jmax(0.1f, p.dynamicAttack->load(std::memory_order_relaxed));
                    const float releaseMs =
                        juce::jmax(10.0f, p.dynamicRelease->load(std::memory_order_relaxed));
                    const float sampleRate = (float) currentSampleRate;

                    attackCoefficient =
                        std::exp(-1.0f / (0.001f * attackMs * sampleRate));
                    releaseCoefficient =
                        std::exp(-1.0f / (0.001f * releaseMs * sampleRate));
                }
                else
                {
                    detectorEnvelopeValue = 0.0f;
                    detectorEnvelope[bankIndex][b] = 0.0f;
                    for (auto& detector : detectorFilters[bankIndex][b])
                        detector.reset();
                }

                auto& dynamicSmoother = dynamicGainSmoothed[bankIndex][b];
                auto& frequencySmoother = frequencyLogSmoothed[bankIndex][b];
                auto& staticGainSmoother = gainSmoothed[bankIndex][b];
                auto& qSmoother = qLogSmoothed[bankIndex][b];

                for (int offset = 0; offset < numSamples; offset += coefficientUpdateSamples)
                {
                    const int count = juce::jmin(coefficientUpdateSamples, numSamples - offset);

                    // Update the detector from the matching dry-input section.
                    // This keeps dynamic gain independent of the host block size.
                    if (dynamicOn)
                    {
                        for (int sample = offset; sample < offset + count; ++sample)
                        {
                            float linkedPower = 0.0f;

                            for (int channel = 0; channel < detectorChannels; ++channel)
                            {
                                const float input = dryBuffer.getSample(channel, sample);
                                const float safeInput = std::isfinite(input) ? input : 0.0f;
                                const float detected =
                                    detectorFilters[bankIndex][b][(size_t) channel]
                                        .processSample(safeInput);

                                if (std::isfinite(detected))
                                    linkedPower = juce::jmax(linkedPower, detected * detected);
                            }

                            const float coefficient =
                                linkedPower > detectorEnvelopeValue
                                    ? attackCoefficient : releaseCoefficient;

                            detectorEnvelopeValue =
                                coefficient * detectorEnvelopeValue
                                + (1.0f - coefficient) * linkedPower;
                        }

                        detectorEnvelope[bankIndex][b] =
                            std::isfinite(detectorEnvelopeValue)
                                ? detectorEnvelopeValue : 0.0f;

                        const float detectorRms =
                            std::sqrt(juce::jmax(0.0f, detectorEnvelopeValue));
                        const float detectorDb =
                            juce::Decibels::gainToDecibels(detectorRms, -100.0f);
                        const float amountDb =
                            juce::jlimit(0.0f, rangeDb, detectorDb - thresholdDb);
                        const float dynamicGainDb =
                            direction == 0 ? -amountDb : amountDb;

                        dynamicSmoother.setTargetValue(dynamicGainDb);
                    }
                    else
                    {
                        dynamicSmoother.setTargetValue(0.0f);
                    }

                    const float frequency = std::exp2(frequencySmoother.skip(count));
                    const float staticGainDb = staticGainSmoother.skip(count);
                    const float qValue = std::exp2(qSmoother.skip(count));
                    const float smoothedDynamicGainDb = dynamicSmoother.skip(count);

                    dynamicGainDisplay[bankIndex][b].store(
                        smoothedDynamicGainDb, std::memory_order_relaxed);

                    const float effectiveGainDb = staticGainDb + smoothedDynamicGainDb;

                    for (int stage = 0; stage < 2; ++stage)
                    {
                        const auto values = makeBandCoefficientArray(
                            stage, frequency, qValue, type, slope, effectiveGainDb);

                        for (auto& channelFilters : filters[bankIndex][b])
                        {
                            auto& coefficients = channelFilters[(size_t) stage].coefficients;
                            jassert(coefficients != nullptr);
                            *coefficients = values;
                        }
                    }

                    if (!bandEnabled)
                        continue;

                    auto chunkBlock = fullBlock.getSubBlock((size_t) offset, (size_t) count);

                    for (int channel = 0; channel < channels; ++channel)
                    {
                        auto oneChannel = chunkBlock.getSingleChannelBlock((size_t) channel);
                        juce::dsp::ProcessContextReplacing<float> context(oneChannel);

                        auto& firstStage = filters[bankIndex][b][(size_t) channel][0];
                        auto& secondStage = filters[bankIndex][b][(size_t) channel][1];

                        firstStage.process(context);

                        const bool usesSecondStage = (type == 3 || type == 4) && slope == 2;
                        if (usesSecondStage)
                            secondStage.process(context);

                        auto* processed = work.getWritePointer(channel);
                        const auto* dry = dryBuffer.getReadPointer(channel);
                        bool filterFault = false;

                        for (int sample = offset; sample < offset + count; ++sample)
                        {
                            const float value = processed[sample];
                            if (!std::isfinite(value) || std::abs(value) > 1.0e6f)
                            {
                                processed[sample] = dry[sample];
                                filterFault = true;
                            }
                        }

                        if (filterFault)
                        {
                            firstStage.reset();
                            secondStage.reset();
                        }
                    }
                }
            }
        }

        abMix.setTargetValue((float) getActiveAB());
        for (int bank = 0; bank < 2; ++bank)
            outputGainSmoothed[(size_t) bank].setTargetValue(juce::Decibels::decibelsToGain(getOutputGainForBank(bank)));
        wetMix.setTargetValue(getBypass() ? 0.0f : 1.0f);
        for (int sample = 0; sample < numSamples; ++sample)
        {
            const float angle = abMix.getNextValue() * juce::MathConstants<float>::halfPi;
            const float gainA = std::cos(angle), gainB = std::sin(angle);
            const float bankGainA = outputGainSmoothed[0].getNextValue();
            const float bankGainB = outputGainSmoothed[1].getNextValue();
            const float wet = wetMix.getNextValue(), dry = 1.0f - wet;
            for (int channel = 0; channel < channels; ++channel)
            {
                const float processedA = bankBuffers[0].getSample(channel, sample);
                const float processedB = bankBuffers[1].getSample(channel, sample);
                const float processed = processedA * gainA * bankGainA + processedB * gainB * bankGainB;
                const float output = processed * wet + dryBuffer.getSample(channel, sample) * dry;
                buffer.setSample(channel, sample, std::isfinite(output) ? output : dryBuffer.getSample(channel, sample));
            }
        }
    }
    // If a host sends an unexpectedly oversized block, leave it untouched rather than
    // allocating scratch memory on the real-time thread.

    for (int channel = 0; channel < meterChannels; ++channel)
    {
        const float* samples = buffer.getReadPointer(channel);
        float peak = 0.0f;
        for (int sample = 0; sample < numSamples; ++sample)
            if (std::isfinite(samples[sample])) peak = juce::jmax(peak, std::abs(samples[sample]));
        outputPeak[(size_t) channel].store(peak, std::memory_order_relaxed);
    }
    if (meterChannels < 2) outputPeak[1].store(0.0f, std::memory_order_relaxed);
}

float DYNAQAudioProcessor::getBandDynamicGainDb(int band) const
{
    if (band < 0 || band >= bandCount) return 0.0f;
    return dynamicGainDisplay[(size_t) getActiveAB()][(size_t) band].load(std::memory_order_relaxed);
}

float DYNAQAudioProcessor::getBandMagnitudeDb(int band, float frequencyHz) const
{
    if (band < 0 || band >= bandCount) return 0.0f;
    const int bank = getActiveAB();
    struct ResponseCache
    {
        std::array<std::array<std::array<Coefficients::Ptr, 2>, bandCount>, 2> coefficients;
        std::array<std::array<float, bandCount>, 2> frequency {}, gain {}, q {};
        std::array<std::array<int, bandCount>, 2> type {}, slope {};
        std::array<double, 2> sampleRate {};
        ResponseCache()
        {
            for (int bankIndex = 0; bankIndex < 2; ++bankIndex)
            {
                frequency[(size_t) bankIndex].fill(-1.0f); gain[(size_t) bankIndex].fill(std::numeric_limits<float>::quiet_NaN());
                q[(size_t) bankIndex].fill(-1.0f); type[(size_t) bankIndex].fill(-1); slope[(size_t) bankIndex].fill(-1);
            }
            sampleRate.fill(0.0);
        }
    };
    static thread_local ResponseCache cache;
    const auto s = (size_t) bank, b = (size_t) band;
    const float f = getBandFrequencyForBank(bank, band);
    const float dynamicGain = getBandTypeForBank(bank, band) == 0
        ? dynamicGainDisplay[s][b].load(std::memory_order_relaxed) : 0.0f;
    const float g = getBandGainForBank(bank, band) + dynamicGain;
    const float qValue = getBandQForBank(bank, band);
    const int filterType = getBandTypeForBank(bank, band), filterSlope = getBandSlopeForBank(bank, band);
    if (cache.sampleRate[s] != currentSampleRate || cache.frequency[s][b] != f || cache.gain[s][b] != g
        || cache.q[s][b] != qValue || cache.type[s][b] != filterType || cache.slope[s][b] != filterSlope)
    {
        for (int stage = 0; stage < 2; ++stage)
        {
            if (filterType == 0)
                cache.coefficients[s][b][(size_t) stage] = Coefficients::makePeakFilter(
                    currentSampleRate, f, qValue, juce::Decibels::decibelsToGain(g));
            else
                cache.coefficients[s][b][(size_t) stage] = makeBandCoefficients(bank, band, stage);
        }
        cache.frequency[s][b] = f; cache.gain[s][b] = g; cache.q[s][b] = qValue;
        cache.type[s][b] = filterType; cache.slope[s][b] = filterSlope; cache.sampleRate[s] = currentSampleRate;
    }
    const int stages = ((filterType == 3 || filterType == 4) && filterSlope == 2) ? 2 : 1;
    double magnitude = 1.0;
    const double safeFrequency = juce::jlimit(1.0, currentSampleRate * 0.499, (double) frequencyHz);
    for (int stage = 0; stage < stages; ++stage)
        magnitude *= cache.coefficients[s][b][(size_t) stage]->getMagnitudeForFrequency(safeFrequency, currentSampleRate);
    return (float) juce::Decibels::gainToDecibels(magnitude, -120.0);
}

void DYNAQAudioProcessor::setParameterValue(const juce::String& id, float normalisedValue)
{
    if (auto* parameter = parameters.getParameter(id)) parameter->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, normalisedValue));
}
float DYNAQAudioProcessor::getOutputGainForBank(int bank) const
{
    return outputGainParameters[(size_t) bank]->load(std::memory_order_relaxed);
}
void DYNAQAudioProcessor::setOutputGain(float gainDb)
{
    const auto id = getActiveAB() == 0 ? juce::String("outputGain") : juce::String("outputGainB");
    auto* parameter = parameters.getParameter(id);
    parameter->setValueNotifyingHost(parameters.getParameterRange(id).convertTo0to1(juce::jlimit(-24.0f, 24.0f, gainDb)));
}
float DYNAQAudioProcessor::getOutputGain() const { return getOutputGainForBank(getActiveAB()); }
float DYNAQAudioProcessor::getInputPeak(int channel) const { return channel >= 0 && channel < 2 ? inputPeak[(size_t) channel].load(std::memory_order_relaxed) : 0.0f; }
float DYNAQAudioProcessor::getOutputPeak(int channel) const { return channel >= 0 && channel < 2 ? outputPeak[(size_t) channel].load(std::memory_order_relaxed) : 0.0f; }

void DYNAQAudioProcessor::setBandFrequency(int band, float value)
{
    if (band >= 0 && band < bandCount) { const auto id = parameterKey(getActiveAB(), band, "freq"); setParameterValue(id, parameters.getParameterRange(id).convertTo0to1(value)); }
}
void DYNAQAudioProcessor::setBandGain(int band, float value)
{
    if (band >= 0 && band < bandCount) { const auto id = parameterKey(getActiveAB(), band, "gain"); setParameterValue(id, parameters.getParameterRange(id).convertTo0to1(value)); }
}
void DYNAQAudioProcessor::setBandQ(int band, float value)
{
    if (band >= 0 && band < bandCount) { const auto id = parameterKey(getActiveAB(), band, "q"); setParameterValue(id, parameters.getParameterRange(id).convertTo0to1(value)); }
}
void DYNAQAudioProcessor::setBandType(int band, int value)
{
    if (band >= 0 && band < bandCount) { const auto id = parameterKey(getActiveAB(), band, "type"); setParameterValue(id, parameters.getParameterRange(id).convertTo0to1((float) juce::jlimit(0, filterTypeNames.size() - 1, value))); }
}
void DYNAQAudioProcessor::setBandSlope(int band, int value)
{
    if (band >= 0 && band < bandCount) { const auto id = parameterKey(getActiveAB(), band, "slope"); setParameterValue(id, parameters.getParameterRange(id).convertTo0to1((float) juce::jlimit(0, 2, value))); }
}
float DYNAQAudioProcessor::getBandFrequency(int band) const { return band >= 0 && band < bandCount ? getBandFrequencyForBank(getActiveAB(), band) : 1000.0f; }
float DYNAQAudioProcessor::getBandGain(int band) const { return band >= 0 && band < bandCount ? getBandGainForBank(getActiveAB(), band) : 0.0f; }
float DYNAQAudioProcessor::getBandQ(int band) const { return band >= 0 && band < bandCount ? getBandQForBank(getActiveAB(), band) : 0.707f; }
int DYNAQAudioProcessor::getBandType(int band) const { return band >= 0 && band < bandCount ? getBandTypeForBank(getActiveAB(), band) : 0; }
int DYNAQAudioProcessor::getBandSlope(int band) const { return band >= 0 && band < bandCount ? getBandSlopeForBank(getActiveAB(), band) : 1; }
bool DYNAQAudioProcessor::getBandEnabled(int band) const { return band >= 0 && band < bandCount && getBandEnabledForBank(getActiveAB(), band); }
void DYNAQAudioProcessor::setBandEnabled(int band, bool enabled)
{
    if (band >= 0 && band < bandCount) setParameterValue(parameterKey(getActiveAB(), band, "on"), enabled ? 1.0f : 0.0f);
}

float DYNAQAudioProcessor::getBandDynamicValue(int band, const juce::String& suffix) const
{
    if (band < 0 || band >= bandCount) return 0.0f;
    return parameters.getRawParameterValue(parameterKey(getActiveAB(), band, suffix))->load();
}

void DYNAQAudioProcessor::setBandDynamicValue(int band, const juce::String& suffix, float value)
{
    if (band < 0 || band >= bandCount) return;
    const auto id = parameterKey(getActiveAB(), band, suffix);
    setParameterValue(id, parameters.getParameterRange(id).convertTo0to1(value));
}

bool DYNAQAudioProcessor::getBandDynamicEnabled(int band) const
{
    return band >= 0 && band < bandCount && getBandDynamicValue(band, "dynOn") > 0.5f;
}

void DYNAQAudioProcessor::setBandDynamicEnabled(int band, bool shouldEnable)
{
    if (band >= 0 && band < bandCount)
        setParameterValue(parameterKey(getActiveAB(), band, "dynOn"), shouldEnable ? 1.0f : 0.0f);
}

int DYNAQAudioProcessor::getBandDynamicDirection(int band) const
{
    return band >= 0 && band < bandCount
        ? juce::roundToInt(getBandDynamicValue(band, "dynDirection")) : 0;
}

void DYNAQAudioProcessor::setBandDynamicDirection(int band, int direction)
{
    if (band >= 0 && band < bandCount)
    {
        const auto id = parameterKey(getActiveAB(), band, "dynDirection");
        setParameterValue(id, parameters.getParameterRange(id).convertTo0to1((float) juce::jlimit(0, 1, direction)));
    }
}

void DYNAQAudioProcessor::selectAB(int slot) { activeAB.store(juce::jlimit(0, 1, slot), std::memory_order_release); }

void DYNAQAudioProcessor::copyAB(int sourceSlot, int destinationSlot)
{
    sourceSlot = juce::jlimit(0, 1, sourceSlot);
    destinationSlot = juce::jlimit(0, 1, destinationSlot);
    if (sourceSlot == destinationSlot) return;
    const auto sourceOutputId = sourceSlot == 0 ? juce::String("outputGain") : juce::String("outputGainB");
    const auto destinationOutputId = destinationSlot == 0 ? juce::String("outputGain") : juce::String("outputGainB");
    if (auto* sourceOutput = parameters.getParameter(sourceOutputId)) setParameterValue(destinationOutputId, sourceOutput->getValue());
    const juce::String suffixes[] = { "on", "type", "slope", "freq", "gain", "q", "dynOn", "dynThreshold", "dynRange", "dynAttack", "dynRelease", "dynDirection" };
    for (int band = 0; band < bandCount; ++band)
        for (const auto& suffix : suffixes)
        {
            const auto sourceId = parameterKey(sourceSlot, band, suffix);
            const auto destinationId = parameterKey(destinationSlot, band, suffix);
            if (auto* source = parameters.getParameter(sourceId)) setParameterValue(destinationId, source->getValue());
        }
}

void DYNAQAudioProcessor::resetToFlat()
{
    auto setPlainValue = [this](const juce::String& id, float value)
    {
        setParameterValue(id, parameters.getParameterRange(id).convertTo0to1(value));
    };

    for (int bank = 0; bank < 2; ++bank)
    {
        setPlainValue(bank == 0 ? "outputGain" : "outputGainB", 0.0f);

        for (int band = 0; band < bandCount; ++band)
        {
            const int defaultType = band == 0 ? 4 : (band == bandCount - 1 ? 3 : 0);
            const float defaultFrequency =
                juce::jlimit(20.0f, 20000.0f, 45.0f * std::pow(2.0f, float(band) * 1.25f));

            setParameterValue(parameterKey(bank, band, "on"), 1.0f);
            setPlainValue(parameterKey(bank, band, "type"), (float) defaultType);
            setPlainValue(parameterKey(bank, band, "slope"), 1.0f);
            setPlainValue(parameterKey(bank, band, "freq"), defaultFrequency);
            setPlainValue(parameterKey(bank, band, "gain"), 0.0f);
            setPlainValue(parameterKey(bank, band, "q"), 0.707f);

            setParameterValue(parameterKey(bank, band, "dynOn"), 0.0f);
            setPlainValue(parameterKey(bank, band, "dynThreshold"), -24.0f);
            setPlainValue(parameterKey(bank, band, "dynRange"), 3.0f);
            setPlainValue(parameterKey(bank, band, "dynAttack"), 10.0f);
            setPlainValue(parameterKey(bank, band, "dynRelease"), 100.0f);
            setPlainValue(parameterKey(bank, band, "dynDirection"), 0.0f);
        }
    }

    setBypass(false);
}

void DYNAQAudioProcessor::setEditorSize(int width, int height)
{
    editorWidth.store(juce::jlimit(800, 1800, width), std::memory_order_relaxed);
    editorHeight.store(juce::jlimit(680, 1400, height), std::memory_order_relaxed);
}

void DYNAQAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    juce::ValueTree root("DYNAQ_PLUGIN_STATE");
    root.addChild(parameters.copyState(), -1, nullptr);
    root.setProperty("activeAB", getActiveAB(), nullptr);
    root.setProperty("bypass", getBypass(), nullptr);
    root.setProperty("editorWidth", getEditorWidth(), nullptr);
    root.setProperty("editorHeight", getEditorHeight(), nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary(*xml, dest);
}

void DYNAQAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (!xml) return;
    const auto incoming = juce::ValueTree::fromXml(*xml);
    if (!incoming.isValid()) return;

    auto loadLegacySnapshot = [this](const juce::ValueTree& oldState, int bank)
    {
        if (!oldState.isValid()) return;
        for (int i = 0; i < oldState.getNumChildren(); ++i)
        {
            const auto node = oldState.getChild(i);
            if (!node.hasProperty("id") || !node.hasProperty("value")) continue;
            const juce::String oldId = node.getProperty("id").toString();
            if (oldId.endsWith("B")) continue;
            const auto newId = oldId == "outputGain" ? (bank == 0 ? juce::String("outputGain") : juce::String("outputGainB"))
                                                      : (bank == 0 ? oldId : oldId + "B");
            if (auto* parameter = parameters.getParameter(newId))
            {
                // APVTS ValueTree parameter values are stored in the parameter's
                // denormalised units. setValueNotifyingHost expects 0..1, so convert
                // using the destination parameter's range before applying the value.
                const float denormalisedValue = (float) node.getProperty("value");
                const float normalisedValue = parameters.getParameterRange(newId).convertTo0to1(denormalisedValue);
                parameter->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, normalisedValue));
            }
        }
    };

    if (incoming.getType() == parameters.state.getType())
    {
        parameters.replaceState(incoming.createCopy());
        copyAB(0, 1);
        activeAB.store(0, std::memory_order_relaxed);
        bypass.store(false, std::memory_order_relaxed);
        return;
    }
    if (incoming.getType() != juce::Identifier("DYNAQ_PLUGIN_STATE")) return;

    bool foundParameterState = false;
    bool containsBankBParameters = false;
    for (int i = 0; i < incoming.getNumChildren(); ++i)
    {
        const auto child = incoming.getChild(i);
        if (child.getType() == parameters.state.getType())
        {
            parameters.replaceState(child.createCopy());
            foundParameterState = true;
            for (int parameterIndex = 0; parameterIndex < child.getNumChildren(); ++parameterIndex)
            {
                const auto parameterNode = child.getChild(parameterIndex);
                if (parameterNode.hasProperty("id") && parameterNode.getProperty("id").toString().endsWith("B"))
                {
                    containsBankBParameters = true;
                    break;
                }
            }
            break;
        }
    }
    if (!foundParameterState) return;
   if (incoming.hasProperty("editorWidth") && incoming.hasProperty("editorHeight"))
       setEditorSize((int) incoming.getProperty("editorWidth"),
                     (int) incoming.getProperty("editorHeight"));

    bool foundSnapshot[2] = { false, false };
    for (int i = 0; i < incoming.getNumChildren(); ++i)
    {
        const auto child = incoming.getChild(i);
        if (child.getType() == juce::Identifier("AB_SLOT"))
        {
            const int slot = (int) child.getProperty("index", -1);
            if (slot >= 0 && slot < 2 && child.getNumChildren() > 0)
            {
                loadLegacySnapshot(child.getChild(0), slot);
                foundSnapshot[slot] = true;
            }
        }
    }
    if (!foundSnapshot[0] && !foundSnapshot[1] && !containsBankBParameters) copyAB(0, 1);
    else if (foundSnapshot[0] && !foundSnapshot[1]) loadLegacySnapshot(parameters.copyState(), 1);
    else if (!foundSnapshot[0] && foundSnapshot[1]) loadLegacySnapshot(parameters.copyState(), 0);

    activeAB.store(juce::jlimit(0, 1, (int) incoming.getProperty("activeAB", 0)), std::memory_order_relaxed);
    bypass.store((bool) incoming.getProperty("bypass", false), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* DYNAQAudioProcessor::createEditor() { return new DYNAQAudioProcessorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DYNAQAudioProcessor(); }

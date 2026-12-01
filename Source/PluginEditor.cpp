#include "PluginEditor.h"
#include <cmath>

namespace
{
const juce::Colour bg(0xff11151b), panel(0xff191f28), grid(0xff303946), accent(0xffe2a34b);
const juce::Colour text(0xffe9edf2), muted(0xff8994a3), selectedCurve(0xffffc36b);
constexpr float minHz = 20.0f, maxHz = 20000.0f, minDb = -18.0f, maxDb = 18.0f;
}

DYNAQAudioProcessorEditor::DYNAQAudioProcessorEditor(DYNAQAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(audioProcessor.getEditorWidth(), audioProcessor.getEditorHeight());
    setResizable(true, true);
    setResizeLimits(800, 680, 1800, 1400);

    auto setupSlider = [this](juce::Slider& slider, juce::Label& label, const juce::String& name, double low, double high, double step)
    {
        addAndMakeVisible(slider);
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 86, 21);
        slider.setRange(low, high, step);
        slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
        slider.setColour(juce::Slider::thumbColourId, text);
        slider.setColour(juce::Slider::textBoxTextColourId, text);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, panel);
        addAndMakeVisible(label);
        label.setText(name, juce::dontSendNotification);
        label.setColour(juce::Label::textColourId, muted);
        label.setJustificationType(juce::Justification::centred);
    };

    setupSlider(frequency, freqLabel, "FREQUENCY", minHz, maxHz, 0.01);
    setupSlider(gain, gainLabel, "GAIN", minDb, maxDb, 0.01);
    setupSlider(q, qLabel, "Q", 0.1, 12.0, 0.001);
    setupSlider(outputGain, outputGainLabel, "OUTPUT", -24.0, 24.0, 0.01);
    outputGain.setSkewFactorFromMidPoint(0.0);
    outputGain.setValue(audioProcessor.getOutputGain(), juce::dontSendNotification);
    frequency.setSkewFactorFromMidPoint(1000.0);

    setupSlider(dynThreshold, dynThresholdLabel, "THRESHOLD", -60.0, 0.0, 0.1);
    setupSlider(dynRange, dynRangeLabel, "RANGE", 0.0, 18.0, 0.1);
    setupSlider(dynAttack, dynAttackLabel, "ATTACK", 0.1, 100.0, 0.1);
    setupSlider(dynRelease, dynReleaseLabel, "RELEASE", 10.0, 1000.0, 0.1);
    for (auto* slider : { &dynThreshold, &dynRange, &dynAttack, &dynRelease })
    {
        slider->setSliderStyle(juce::Slider::LinearHorizontal);
        slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 19);
    }
    dynThreshold.setTextValueSuffix(" dB");
    dynRange.setTextValueSuffix(" dB");
    dynAttack.setTextValueSuffix(" ms");
    dynRelease.setTextValueSuffix(" ms");

    addAndMakeVisible(filterType);
    filterType.addItemList(DYNAQAudioProcessor::filterTypeNames, 1);
    filterType.setColour(juce::ComboBox::backgroundColourId, panel);
    filterType.setColour(juce::ComboBox::textColourId, text);
    filterType.setColour(juce::ComboBox::outlineColourId, grid);

    addAndMakeVisible(slopeType);
    slopeType.addItemList(DYNAQAudioProcessor::slopeNames, 1);
    slopeType.setColour(juce::ComboBox::backgroundColourId, panel);
    slopeType.setColour(juce::ComboBox::textColourId, text);
    slopeType.setColour(juce::ComboBox::outlineColourId, grid);

    addAndMakeVisible(dynDirection);
    dynDirection.addItem("Downward", 1);
    dynDirection.addItem("Upward", 2);
    dynDirection.setColour(juce::ComboBox::backgroundColourId, panel);
    dynDirection.setColour(juce::ComboBox::textColourId, text);
    dynDirection.setColour(juce::ComboBox::outlineColourId, grid);

    auto setupLabel = [this](juce::Label& label, const juce::String& caption)
    {
        addAndMakeVisible(label);
        label.setText(caption, juce::dontSendNotification);
        label.setColour(juce::Label::textColourId, muted);
        label.setJustificationType(juce::Justification::centred);
    };
    setupLabel(typeLabel, "FILTER TYPE");
    setupLabel(slopeLabel, "SLOPE");
    setupLabel(dynSectionLabel, "DYNAMIC EQ");

    addAndMakeVisible(enabled);
    enabled.setButtonText("BAND ACTIVE");
    enabled.setColour(juce::ToggleButton::textColourId, text);
    addAndMakeVisible(dynEnabled);
    dynEnabled.setButtonText("DYNAMIC ON");
    dynEnabled.setColour(juce::ToggleButton::textColourId, text);

    auto setupActionButton = [this](juce::Button& button, const juce::String& caption)
    {
        addAndMakeVisible(button);
        button.setButtonText(caption);
        button.setColour(juce::TextButton::buttonColourId, panel);
        button.setColour(juce::TextButton::buttonOnColourId, accent.withAlpha(0.35f));
        button.setColour(juce::TextButton::textColourOffId, text);
        button.setColour(juce::TextButton::textColourOnId, text);
    };
    setupActionButton(aButton, "A");
    setupActionButton(bButton, "B");
    setupActionButton(copyAToBButton, "COPY A TO B");
    setupActionButton(copyBToAButton, "COPY B TO A");
    setupActionButton(bypassButton, "BYPASS");
    setupActionButton(initButton, "INIT");
    setupLabel(headroomLabel, "HEADROOM: --");
    headroomLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    aButton.setClickingTogglesState(true);
    bButton.setClickingTogglesState(true);
    aButton.setRadioGroupId(7301);
    bButton.setRadioGroupId(7301);
    aButton.setToggleState(true, juce::dontSendNotification);

    frequency.onValueChange = [this] { audioProcessor.setBandFrequency(selectedBand, (float) frequency.getValue()); };
    gain.onValueChange = [this] { audioProcessor.setBandGain(selectedBand, (float) gain.getValue()); };
    q.onValueChange = [this] { audioProcessor.setBandQ(selectedBand, (float) q.getValue()); };
    outputGain.onValueChange = [this] { audioProcessor.setOutputGain((float) outputGain.getValue()); };

    // ALT-click restores each control to its parameter default.
    frequency.onAltClick = [this]
    {
        const float defaultFrequency = juce::jlimit(
            20.0f, 20000.0f,
            45.0f * std::pow(2.0f, float(selectedBand) * 1.25f));
        frequency.setValue(defaultFrequency, juce::sendNotificationSync);
    };
    gain.onAltClick = [this]
    {
        gain.setValue(0.0, juce::sendNotificationSync);
    };
    q.onAltClick = [this]
    {
        q.setValue(0.707, juce::sendNotificationSync);
    };
    outputGain.onAltClick = [this]
    {
        outputGain.setValue(0.0, juce::sendNotificationSync);
    };

    filterType.onChange = [this] { if (filterType.getSelectedId() > 0) audioProcessor.setBandType(selectedBand, filterType.getSelectedItemIndex()); syncControls(); };
    slopeType.onChange = [this] { if (slopeType.getSelectedId() > 0) audioProcessor.setBandSlope(selectedBand, slopeType.getSelectedItemIndex()); repaint(graphArea); };
    enabled.onClick = [this] { audioProcessor.setBandEnabled(selectedBand, enabled.getToggleState()); repaint(graphArea); };
    dynEnabled.onClick = [this] { audioProcessor.setBandDynamicEnabled(selectedBand, dynEnabled.getToggleState()); };
    dynThreshold.onValueChange = [this] { audioProcessor.setBandDynamicValue(selectedBand, "dynThreshold", (float) dynThreshold.getValue()); };
    dynRange.onValueChange = [this] { audioProcessor.setBandDynamicValue(selectedBand, "dynRange", (float) dynRange.getValue()); };
    dynAttack.onValueChange = [this] { audioProcessor.setBandDynamicValue(selectedBand, "dynAttack", (float) dynAttack.getValue()); };
    dynRelease.onValueChange = [this] { audioProcessor.setBandDynamicValue(selectedBand, "dynRelease", (float) dynRelease.getValue()); };
    dynDirection.onChange = [this] { if (dynDirection.getSelectedId() > 0) audioProcessor.setBandDynamicDirection(selectedBand, dynDirection.getSelectedItemIndex()); };
    aButton.onClick = [this] { audioProcessor.selectAB(0); syncControls(); repaint(graphArea); };
    bButton.onClick = [this] { audioProcessor.selectAB(1); syncControls(); repaint(graphArea); };
    copyAToBButton.onClick = [this] { audioProcessor.copyAB(0, 1); syncControls(); repaint(graphArea); };
    copyBToAButton.onClick = [this] { audioProcessor.copyAB(1, 0); syncControls(); repaint(graphArea); };
    bypassButton.setClickingTogglesState(true);
    bypassButton.onClick = [this] { audioProcessor.setBypass(bypassButton.getToggleState()); };
    initButton.onClick = [this]
    {
        audioProcessor.resetToFlat();
        syncControls();
        outputGain.setValue(0.0, juce::dontSendNotification);
        repaint(graphArea);
    };

    addAndMakeVisible(brandLabel);
    brandLabel.setText("FISHCOW AUDIOLAB", juce::dontSendNotification);
    brandLabel.setColour(juce::Label::textColourId, muted);
    brandLabel.setFont(juce::Font(11.0f, juce::Font::bold));
    addAndMakeVisible(nameLabel);
    nameLabel.setText("DYNA-Q", juce::dontSendNotification);
    nameLabel.setColour(juce::Label::textColourId, text);
    nameLabel.setFont(juce::Font(25.0f, juce::Font::bold));

    selectBand(0);
    startTimerHz(24);
}

void DYNAQAudioProcessorEditor::selectBand(int band)
{
    selectedBand = juce::jlimit(0, DYNAQAudioProcessor::bandCount - 1, band);
    syncControls();
    repaint(graphArea);
}

void DYNAQAudioProcessorEditor::syncControls()
{
    frequency.setValue(audioProcessor.getBandFrequency(selectedBand), juce::dontSendNotification);
    gain.setValue(audioProcessor.getBandGain(selectedBand), juce::dontSendNotification);
    q.setValue(audioProcessor.getBandQ(selectedBand), juce::dontSendNotification);
    filterType.setSelectedItemIndex(audioProcessor.getBandType(selectedBand), juce::dontSendNotification);
    slopeType.setSelectedItemIndex(audioProcessor.getBandSlope(selectedBand), juce::dontSendNotification);
    enabled.setToggleState(audioProcessor.getBandEnabled(selectedBand), juce::dontSendNotification);
    dynEnabled.setToggleState(audioProcessor.getBandDynamicEnabled(selectedBand), juce::dontSendNotification);
    dynThreshold.setValue(audioProcessor.getBandDynamicValue(selectedBand, "dynThreshold"), juce::dontSendNotification);
    dynRange.setValue(audioProcessor.getBandDynamicValue(selectedBand, "dynRange"), juce::dontSendNotification);
    dynAttack.setValue(audioProcessor.getBandDynamicValue(selectedBand, "dynAttack"), juce::dontSendNotification);
    dynRelease.setValue(audioProcessor.getBandDynamicValue(selectedBand, "dynRelease"), juce::dontSendNotification);
    dynDirection.setSelectedItemIndex(audioProcessor.getBandDynamicDirection(selectedBand), juce::dontSendNotification);
    const int selectedType = audioProcessor.getBandType(selectedBand);
    const bool isPass = selectedType == 3 || selectedType == 4;
    const bool supportsDynamic = selectedType == 0; // Dynamic processing currently supports Bell filters.
    slopeType.setEnabled(isPass);
    gain.setEnabled(bandHasGainControl(selectedBand));
    dynEnabled.setEnabled(supportsDynamic);
    dynThreshold.setEnabled(supportsDynamic);
    dynRange.setEnabled(supportsDynamic);
    dynAttack.setEnabled(supportsDynamic);
    dynRelease.setEnabled(supportsDynamic);
    dynDirection.setEnabled(supportsDynamic);

    // Make the entire section visibly inactive on non-Bell filters.
    const float dynamicAlpha = supportsDynamic ? 1.0f : 0.35f;
    dynEnabled.setAlpha(dynamicAlpha);
    dynThreshold.setAlpha(dynamicAlpha);
    dynRange.setAlpha(dynamicAlpha);
    dynAttack.setAlpha(dynamicAlpha);
    dynRelease.setAlpha(dynamicAlpha);
    dynDirection.setAlpha(dynamicAlpha);
    dynThresholdLabel.setAlpha(dynamicAlpha);
    dynRangeLabel.setAlpha(dynamicAlpha);
    dynAttackLabel.setAlpha(dynamicAlpha);
    dynReleaseLabel.setAlpha(dynamicAlpha);

    dynSectionLabel.setText(supportsDynamic ? "DYNAMIC EQ" : "DYNAMIC EQ — BELL FILTER ONLY",
                            juce::dontSendNotification);
    dynSectionLabel.setColour(juce::Label::textColourId,
                              supportsDynamic ? accent : muted);
    dynSectionLabel.setAlpha(supportsDynamic ? 1.0f : 0.55f);
    dynSectionLabel.setTooltip("Dynamic EQ is currently available on Bell filters only.");
}

bool DYNAQAudioProcessorEditor::bandHasGainControl(int band) const
{
    const int type = audioProcessor.getBandType(band);
    return type == 0 || type == 1 || type == 2;
}

float DYNAQAudioProcessorEditor::nodeGain(int band) const
{
    return bandHasGainControl(band) ? audioProcessor.getBandGain(band) : 0.0f;
}

float DYNAQAudioProcessorEditor::frequencyToX(float hz) const
{
    const float t = std::log(juce::jlimit(minHz, maxHz, hz) / minHz) / std::log(maxHz / minHz);
    return (float) graphArea.getX() + t * (float) graphArea.getWidth();
}

float DYNAQAudioProcessorEditor::gainToY(float db) const
{
    return (float) graphArea.getY() + (maxDb - juce::jlimit(minDb, maxDb, db)) / (maxDb - minDb) * (float) graphArea.getHeight();
}

float DYNAQAudioProcessorEditor::xToFrequency(float x) const
{
    const float t = juce::jlimit(0.0f, 1.0f, (x - (float) graphArea.getX()) / (float) graphArea.getWidth());
    return minHz * std::pow(maxHz / minHz, t);
}

float DYNAQAudioProcessorEditor::yToGain(float y) const
{
    const float t = juce::jlimit(0.0f, 1.0f, (y - (float) graphArea.getY()) / (float) graphArea.getHeight());
    return maxDb - t * (maxDb - minDb);
}

void DYNAQAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);

    // Professional stereo input/output meters with an extended floating-point
    // range. The 0 dBFS reference is marked explicitly; values above it remain
    // visible instead of being collapsed into a generic OVER label.
    if (!meterArea.isEmpty())
    {
        constexpr float meterDbMin = -36.0f;
        constexpr float meterDbMax = 6.0f;
        const juce::Colour meterGreen(0xff55b98a);
        const juce::Colour meterAmber(0xffd9a34c);
        const juce::Colour meterRed(0xffdf6262);
        const int groupGap = 24;
        const int groupWidth = (meterArea.getWidth() - groupGap) / 2;
        const int headingHeight = 16;
        const int rowHeight = juce::jmax(18, (meterArea.getHeight() - headingHeight) / 2);
        const int labelWidth = 15;
        const int valueWidth = 58;
        const float scaleDb[] = { -36.0f, -24.0f, -12.0f, 0.0f, 6.0f };

        for (int group = 0; group < 2; ++group)
        {
            const bool isOutput = (group == 1);
            const int groupX = meterArea.getX() + group * (groupWidth + groupGap);
            const int groupY = meterArea.getY();
            g.setColour(isOutput ? accent : text);
            g.setFont(juce::Font(11.5f, juce::Font::bold));
            g.drawText(isOutput ? "OUTPUT" : "INPUT", groupX, groupY, groupWidth, headingHeight, juce::Justification::centred);

            for (int channel = 0; channel < 2; ++channel)
            {
                const float peak = isOutput ? displayedOutputPeak[(size_t) channel] : displayedInputPeak[(size_t) channel];
                const float db = peak > 0.0f ? juce::Decibels::gainToDecibels(peak, -100.0f) : -100.0f;
                const float amount = juce::jlimit(0.0f, 1.0f, (db - meterDbMin) / (meterDbMax - meterDbMin));
                const int y = groupY + headingHeight + channel * rowHeight;
                g.setColour(muted);
                g.setFont(juce::Font(11.5f, juce::Font::bold));
                g.drawText(channel == 0 ? "L" : "R", groupX, y, labelWidth, rowHeight, juce::Justification::centredLeft);

                auto bar = juce::Rectangle<float>((float) groupX + labelWidth + 3.0f, (float) y + 4.0f,
                                                  (float) juce::jmax(1, groupWidth - labelWidth - valueWidth - 7),
                                                  (float) juce::jmax(8, rowHeight - 8));
                g.setColour(panel.brighter(0.55f));
                g.fillRoundedRectangle(bar, 2.5f);

                const juce::Colour levelColour = db >= 0.0f ? meterRed : (db >= -12.0f ? meterAmber : meterGreen);
                auto fill = bar.withWidth(bar.getWidth() * amount);
                g.setColour(levelColour);
                if (fill.getWidth() > 0.5f)
                    g.fillRoundedRectangle(fill, 2.5f);

                // Fixed scale markers; the 0 dBFS line is brighter and more prominent.
                for (float markerDb : scaleDb)
                {
                    const float markerX = bar.getX() + (markerDb - meterDbMin) / (meterDbMax - meterDbMin) * bar.getWidth();
                    const bool zeroMarker = markerDb == 0.0f;
                    g.setColour(zeroMarker ? text.withAlpha(0.95f) : muted.withAlpha(0.55f));
                    g.drawVerticalLine(juce::roundToInt(markerX), bar.getY() - 2.0f, bar.getBottom() + 2.0f);
                }

                g.setColour(db >= 0.0f ? meterRed : text);
                g.setFont(juce::Font(12.0f, juce::Font::bold));
                const juce::String reading = db <= -99.0f ? "-inf" : ((db > 0.0f ? "+" : "") + juce::String(db, 1));
                g.drawText(reading, groupX + groupWidth - valueWidth, y, valueWidth, rowHeight, juce::Justification::centredRight);
            }
        }

        g.setColour(grid);
        const int dividerX = meterArea.getX() + groupWidth + groupGap / 2;
        g.drawVerticalLine(dividerX, (float) meterArea.getY() + 2.0f, (float) meterArea.getBottom() - 2.0f);
    }

    g.setColour(panel);
    g.fillRoundedRectangle(graphArea.toFloat(), 9.0f);

    // Frequency divisions are placed using the same logarithmic mapping as the nodes.
    const float frequencies[] = { 20, 30, 40, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 };
    const juce::String frequencyLabels[] = { "20", "30", "40", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k" };
    for (int i = 0; i < 12; ++i)
    {
        const float x = frequencyToX(frequencies[i]);
        g.setColour((frequencies[i] == 100 || frequencies[i] == 1000 || frequencies[i] == 10000) ? muted.withAlpha(0.55f) : grid);
        g.drawVerticalLine(juce::roundToInt(x), (float) graphArea.getY(), (float) graphArea.getBottom());
        g.setColour(muted);
        g.setFont(10.5f);
        g.drawText(frequencyLabels[i], juce::roundToInt(x - 19.0f), graphArea.getBottom() + 5, 38, 15, juce::Justification::centred);
    }

    for (int db = -18; db <= 18; db += 3)
    {
        const float y = gainToY((float) db);
        g.setColour(db == 0 ? muted.withAlpha(0.85f) : grid.withAlpha(db % 6 == 0 ? 0.9f : 0.45f));
        g.drawHorizontalLine(juce::roundToInt(y), (float) graphArea.getX(), (float) graphArea.getRight());
        if (db % 6 == 0)
        {
            g.setColour(muted);
            g.setFont(10.5f);
            g.drawText((db > 0 ? "+" : "") + juce::String(db), 15, juce::roundToInt(y - 7), graphArea.getX() - 22, 14, juce::Justification::right);
        }
    }

    // Live input spectrum: filled background overlay behind the EQ response curves.
    juce::Path spectrum;
    juce::Path spectrumEdge;
    spectrum.startNewSubPath((float) graphArea.getX(), (float) graphArea.getBottom());
    for (int px = 0; px <= graphArea.getWidth(); ++px)
    {
        const float hz = xToFrequency((float) graphArea.getX() + (float) px);
        const float levelDb = audioProcessor.getAnalyserDbForFrequency(hz);
        const float normalised = juce::jlimit(0.0f, 1.0f, (levelDb + 90.0f) / 90.0f);
        const float x = (float) graphArea.getX() + (float) px;
        const float y = (float) graphArea.getBottom() - normalised * (float) graphArea.getHeight();
        spectrum.lineTo(x, y);
        if (px == 0) spectrumEdge.startNewSubPath(x, y);
        else spectrumEdge.lineTo(x, y);
    }
    spectrum.lineTo((float) graphArea.getRight(), (float) graphArea.getBottom());
    spectrum.closeSubPath();
    g.setColour(juce::Colour(0xff54a8c8).withAlpha(0.16f));
    g.fillPath(spectrum);
    g.setColour(juce::Colour(0xff69c4e4).withAlpha(0.62f));
    g.strokePath(spectrumEdge, juce::PathStrokeType(1.0f));

    const juce::Colour bandColours[] =
    {
        juce::Colour(0xff4e9bd5), // Band 1 - blue
        juce::Colour(0xffe47755), // Band 2 - orange
        juce::Colour(0xff62b66f), // Band 3 - green
        juce::Colour(0xffb17bd1), // Band 4 - purple
        juce::Colour(0xffe0bd4f), // Band 5 - yellow
        juce::Colour(0xff45b9b0), // Band 6 - teal
        juce::Colour(0xffd66b9b), // Band 7 - pink
        juce::Colour(0xffa58a68)  // Band 8 - brown
    };

    // Draw each enabled band response using the same IIR coefficient response as the DSP.
    for (int band = 0; band < DYNAQAudioProcessor::bandCount; ++band)
    {
        if (!audioProcessor.getBandEnabled(band)) continue;
        juce::Path bandPath;
        for (int px = 0; px <= graphArea.getWidth(); ++px)
        {
            const float hz = xToFrequency((float) graphArea.getX() + (float) px);
            const float db = audioProcessor.getBandMagnitudeDb(band, hz);
            const float y = gainToY(db);
            if (px == 0) bandPath.startNewSubPath((float) graphArea.getX(), y);
            else bandPath.lineTo((float) graphArea.getX() + (float) px, y);
        }
        g.setColour(bandColours[band].withAlpha(band == selectedBand ? 1.0f : 0.58f));
        g.strokePath(bandPath, juce::PathStrokeType(band == selectedBand ? 1.8f : 1.0f));
    }

    // Combined response is the sum of the enabled bands' dB responses.
    juce::Path combined;
    for (int px = 0; px <= graphArea.getWidth(); ++px)
    {
        const float hz = xToFrequency((float) graphArea.getX() + (float) px);
        float totalDb = audioProcessor.getOutputGain();
        for (int band = 0; band < DYNAQAudioProcessor::bandCount; ++band)
            if (audioProcessor.getBandEnabled(band)) totalDb += audioProcessor.getBandMagnitudeDb(band, hz);
        const float y = gainToY(juce::jlimit(minDb, maxDb, totalDb));
        if (px == 0) combined.startNewSubPath((float) graphArea.getX(), y);
        else combined.lineTo((float) graphArea.getX() + (float) px, y);
    }
    g.setColour(accent);
    g.strokePath(combined, juce::PathStrokeType(2.5f));

    if (graphHover)
    {
        for (int band = 0; band < DYNAQAudioProcessor::bandCount; ++band)
        {
            const float x = frequencyToX(audioProcessor.getBandFrequency(band));
            const float y = gainToY(nodeGain(band));
            const bool on = audioProcessor.getBandEnabled(band);
            const bool selected = band == selectedBand;
            const float radius = selected ? 10.0f : 8.0f;
            const auto nodeColour = bandColours[band]
                .brighter(selected ? 0.25f : 0.0f)
                .withAlpha(on ? 1.0f : 0.4f);

            g.setColour(nodeColour);
            g.drawEllipse(x - radius, y - radius, radius * 2.0f, radius * 2.0f,
                          selected ? 1.8f : 1.4f);
            g.fillEllipse(x - 2.0f, y - 2.0f, 4.0f, 4.0f);
        }
    }

    g.setColour(muted);
    g.setFont(10.5f);
    g.drawText("Selected: " + juce::String(audioProcessor.getBandFrequency(selectedBand), 1) + " Hz   "
               + juce::String(audioProcessor.getBandGain(selectedBand), 2) + " dB   Q "
               + juce::String(audioProcessor.getBandQ(selectedBand), 3),
               graphArea.getX() + 10, graphArea.getY() + 7, 360, 16, juce::Justification::left);
}

void DYNAQAudioProcessorEditor::resized()
{
    audioProcessor.setEditorSize(getWidth(), getHeight());
    auto area = getLocalBounds().reduced(24);
    auto header = area.removeFromTop(68);
    brandLabel.setBounds(header.removeFromRight(190));
    nameLabel.setBounds(header.removeFromLeft(180));
    meterArea = header.reduced(8, 3);

    area.removeFromTop(12);
    auto graphBounds = area.removeFromTop((int) (area.getHeight() * 0.58f));
    graphArea = graphBounds.withTrimmedLeft(54).withTrimmedRight(12).withTrimmedTop(8).withTrimmedBottom(23);
    area.removeFromTop(10);
    auto controls = area;

    auto abRow = controls.removeFromTop(28);
    const int abGap = 6;
    int x = abRow.getX();
    aButton.setBounds(x, abRow.getY(), 36, 26); x += 36 + abGap;
    bButton.setBounds(x, abRow.getY(), 36, 26); x += 36 + abGap;
    copyAToBButton.setBounds(x, abRow.getY(), 104, 26); x += 104 + abGap;
    copyBToAButton.setBounds(x, abRow.getY(), 104, 26); x += 104 + abGap;
    bypassButton.setBounds(x, abRow.getY(), 86, 26);
    initButton.setBounds(x + 94, abRow.getY(), 60, 26);
    headroomLabel.setBounds(x + 164, abRow.getY(), 190, 30);

    controls.removeFromTop(4);
    auto staticRow = controls.removeFromTop(92);
    const int columnWidth = staticRow.getWidth() / 7;
    auto placeSlider = [&](juce::Slider& slider, juce::Label& label, int column)
    {
        auto bounds = staticRow.withX(staticRow.getX() + column * columnWidth).withWidth(columnWidth);
        label.setBounds(bounds.removeFromTop(17));
        slider.setBounds(bounds.reduced(5, 0));
    };
    placeSlider(frequency, freqLabel, 0);
    placeSlider(gain, gainLabel, 1);
    placeSlider(q, qLabel, 2);

    auto typeBounds = staticRow.withX(staticRow.getX() + 3 * columnWidth).withWidth(columnWidth);
    typeLabel.setBounds(typeBounds.removeFromTop(17));
    filterType.setBounds(typeBounds.reduced(5, 18).withHeight(28));

    auto slopeBounds = staticRow.withX(staticRow.getX() + 4 * columnWidth).withWidth(columnWidth);
    slopeLabel.setBounds(slopeBounds.removeFromTop(17));
    slopeType.setBounds(slopeBounds.reduced(5, 18).withHeight(28));

    enabled.setBounds(staticRow.getX() + 5 * columnWidth + 4, staticRow.getY() + 25, columnWidth - 8, 30);
    placeSlider(outputGain, outputGainLabel, 6);

    controls.removeFromTop(2);
    auto dynamicHeading = controls.removeFromTop(18);
    dynSectionLabel.setBounds(dynamicHeading);

    auto dynamicRow = controls;
    const int dynamicColumnWidth = dynamicRow.getWidth() / 6;
    auto placeDynamicSlider = [&](juce::Slider& slider, juce::Label& label, int column)
    {
        auto bounds = dynamicRow.withX(dynamicRow.getX() + column * dynamicColumnWidth).withWidth(dynamicColumnWidth);
        label.setBounds(bounds.removeFromTop(17));
        slider.setBounds(bounds.reduced(5, 0));
    };

    dynEnabled.setBounds(dynamicRow.getX() + 3, dynamicRow.getY() + 25, dynamicColumnWidth - 6, 30);
    placeDynamicSlider(dynThreshold, dynThresholdLabel, 1);
    placeDynamicSlider(dynRange, dynRangeLabel, 2);
    placeDynamicSlider(dynAttack, dynAttackLabel, 3);
    placeDynamicSlider(dynRelease, dynReleaseLabel, 4);
    dynDirection.setBounds(dynamicRow.getX() + 5 * dynamicColumnWidth + 5,
                            dynamicRow.getY() + 30, dynamicColumnWidth - 10, 28);
}

void DYNAQAudioProcessorEditor::mouseMove(const juce::MouseEvent& event)
{
    const bool hovering = graphArea.contains(event.getPosition());
    if (graphHover != hovering)
    {
        graphHover = hovering;
        repaint(graphArea);
    }
}

void DYNAQAudioProcessorEditor::mouseExit(const juce::MouseEvent&)
{
    if (graphHover)
    {
        graphHover = false;
        repaint(graphArea);
    }
}

void DYNAQAudioProcessorEditor::mouseDown(const juce::MouseEvent& event)
{
    if (!graphArea.contains(event.getPosition())) return;
    int nearestBand = -1;
    float nearestDistanceSquared = 22.0f * 22.0f;
    for (int band = 0; band < DYNAQAudioProcessor::bandCount; ++band)
    {
        const float dx = frequencyToX(audioProcessor.getBandFrequency(band)) - (float) event.x;
        const float dy = gainToY(nodeGain(band)) - (float) event.y;
        const float distanceSquared = dx * dx + dy * dy;
        if (distanceSquared < nearestDistanceSquared) { nearestDistanceSquared = distanceSquared; nearestBand = band; }
    }
    if (nearestBand < 0) return; // Empty graph clicks do not jump to a distant band.
    selectBand(nearestBand);
    draggingNode = true;
    dragOrigin = event.position;
    dragStartFrequency = audioProcessor.getBandFrequency(selectedBand);
    dragStartGain = audioProcessor.getBandGain(selectedBand);
}

void DYNAQAudioProcessorEditor::mouseDrag(const juce::MouseEvent& event)
{
    if (!draggingNode) return;
    const float precision = event.mods.isShiftDown() ? 0.12f : 1.0f;
    const float dx = (event.position.x - dragOrigin.x) * precision;
    const float dy = (event.position.y - dragOrigin.y) * precision;
    const float frequencyRatio = std::pow(maxHz / minHz, dx / (float) graphArea.getWidth());
    audioProcessor.setBandFrequency(selectedBand, juce::jlimit(minHz, maxHz, dragStartFrequency * frequencyRatio));
    if (bandHasGainControl(selectedBand))
        audioProcessor.setBandGain(selectedBand, juce::jlimit(minDb, maxDb, dragStartGain - dy * (maxDb - minDb) / (float) graphArea.getHeight()));
    syncControls();
    repaint(graphArea);
}

void DYNAQAudioProcessorEditor::mouseUp(const juce::MouseEvent&) { draggingNode = false; }
void DYNAQAudioProcessorEditor::timerCallback()
{
    // Approx. 350 ms peak release at the 24 Hz UI refresh rate. Attack is
    // immediate (max of the new block peak and the decaying display value).
    constexpr float release = 0.888f;
    for (int channel = 0; channel < 2; ++channel)
    {
        displayedInputPeak[(size_t) channel] = juce::jmax(audioProcessor.getInputPeak(channel), displayedInputPeak[(size_t) channel] * release);
        displayedOutputPeak[(size_t) channel] = juce::jmax(audioProcessor.getOutputPeak(channel), displayedOutputPeak[(size_t) channel] * release);
    }
    if (audioProcessor.serviceABSwitch())
    {
        syncControls();
        repaint(graphArea);
    }
    aButton.setToggleState(audioProcessor.getActiveAB() == 0, juce::dontSendNotification);
    bButton.setToggleState(audioProcessor.getActiveAB() == 1, juce::dontSendNotification);
    bypassButton.setToggleState(audioProcessor.getBypass(), juce::dontSendNotification);
    const float outputPeak = juce::jmax(displayedOutputPeak[0], displayedOutputPeak[1]);
    if (outputPeak > 0.0f)
    {
        const float outputDb = juce::Decibels::gainToDecibels(outputPeak, -100.0f);
        if (outputDb >= 0.0f)
        {
            headroomLabel.setText("OVER: +" + juce::String(outputDb, 1) + " dB", juce::dontSendNotification);
            headroomLabel.setColour(juce::Label::textColourId, juce::Colour(0xffdf6262));
        }
        else
        {
            headroomLabel.setText("HEADROOM: " + juce::String(-outputDb, 1) + " dB", juce::dontSendNotification);
            headroomLabel.setColour(juce::Label::textColourId, juce::Colour(0xff55b98a));
        }
    }
    else
    {
        headroomLabel.setText("HEADROOM: --", juce::dontSendNotification);
        headroomLabel.setColour(juce::Label::textColourId, muted);
    }
    repaint(graphArea);
    repaint(meterArea);
}

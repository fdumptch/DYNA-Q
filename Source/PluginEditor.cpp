#include "PluginEditor.h"

namespace {
const juce::Colour bg(0xff11151b), panel(0xff191f28), grid(0xff303946);
const juce::Colour accent(0xffe2a34b), text(0xffe9edf2), muted(0xff8994a3);
}

DYNAQAudioProcessorEditor::DYNAQAudioProcessorEditor(DYNAQAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(900, 570);
    auto setupSlider = [this](juce::Slider& s, juce::Label& l, const juce::String& name,
                              double lo, double hi, double step)
    {
        addAndMakeVisible(s);
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 82, 22);
        s.setRange(lo, hi, step);
        s.setColour(juce::Slider::rotarySliderFillColourId, accent);
        s.setColour(juce::Slider::thumbColourId, text);
        s.setColour(juce::Slider::textBoxTextColourId, text);
        s.setColour(juce::Slider::textBoxBackgroundColourId, panel);
        addAndMakeVisible(l);
        l.setText(name, juce::dontSendNotification);
        l.setColour(juce::Label::textColourId, muted);
        l.setJustificationType(juce::Justification::centred);
    };
    setupSlider(frequency, freqLabel, "FREQUENCY", 20, 20000, 1);
    setupSlider(gain, gainLabel, "GAIN", -18, 18, 0.01);
    setupSlider(q, qLabel, "Q", 0.1, 12, 0.001);
    frequency.setSkewFactorFromMidPoint(1000.0);
    addAndMakeVisible(enabled);
    enabled.setButtonText("BAND ACTIVE");
    enabled.setColour(juce::ToggleButton::textColourId, text);
    frequency.onValueChange = [this] { audioProcessor.setBandFrequency(selectedBand, (float)frequency.getValue()); };
    gain.onValueChange = [this] { audioProcessor.setBandGain(selectedBand, (float)gain.getValue()); };
    q.onValueChange = [this] { audioProcessor.setBandQ(selectedBand, (float)q.getValue()); };
    enabled.onClick = [this] { audioProcessor.setBandEnabled(selectedBand, enabled.getToggleState()); };
    addAndMakeVisible(brandLabel);
    brandLabel.setText("FISHCOW AUDIOLAB", juce::dontSendNotification);
    brandLabel.setColour(juce::Label::textColourId, muted);
    brandLabel.setFont(juce::Font(11.0f, juce::Font::bold));
    addAndMakeVisible(nameLabel);
    nameLabel.setText("DYNA-Q", juce::dontSendNotification);
    nameLabel.setColour(juce::Label::textColourId, text);
    nameLabel.setFont(juce::Font(25.0f, juce::Font::bold));
    selectBand(0);
    startTimerHz(20);
}

void DYNAQAudioProcessorEditor::selectBand(int b)
{
    selectedBand = juce::jlimit(0, DYNAQAudioProcessor::bandCount - 1, b);
    syncControls();
}
void DYNAQAudioProcessorEditor::syncControls()
{
    frequency.setValue(audioProcessor.getBandFrequency(selectedBand), juce::dontSendNotification);
    gain.setValue(audioProcessor.getBandGain(selectedBand), juce::dontSendNotification);
    q.setValue(audioProcessor.getBandQ(selectedBand), juce::dontSendNotification);
    enabled.setToggleState(audioProcessor.getBandEnabled(selectedBand), juce::dontSendNotification);
}
float DYNAQAudioProcessorEditor::frequencyToX(float hz) const
{
    const float t = std::log(juce::jlimit(20.0f, 20000.0f, hz) / 20.0f) / std::log(1000.0f);
    return (float)graphArea.getX() + t * (float)graphArea.getWidth();
}
float DYNAQAudioProcessorEditor::gainToY(float db) const
{
    return (float)graphArea.getCentreY() - db / 36.0f * (float)graphArea.getHeight();
}
float DYNAQAudioProcessorEditor::xToFrequency(float x) const
{
    const float t = juce::jlimit(0.0f, 1.0f, (x - graphArea.getX()) / (float)graphArea.getWidth());
    return 20.0f * std::pow(1000.0f, t);
}
float DYNAQAudioProcessorEditor::yToGain(float y) const
{
    return juce::jlimit(-18.0f, 18.0f, (graphArea.getCentreY() - y) / (float)graphArea.getHeight() * 36.0f);
}

void DYNAQAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);
    g.setColour(panel);
    g.fillRoundedRectangle(graphArea.toFloat(), 10.0f);
    g.setColour(grid);
    for (int i = 0; i <= 8; ++i)
    {
        const float x = graphArea.getX() + graphArea.getWidth() * i / 8.0f;
        g.drawVerticalLine((int)x, (float)graphArea.getY(), (float)graphArea.getBottom());
    }
    for (int i = 0; i <= 6; ++i)
    {
        const float y = graphArea.getY() + graphArea.getHeight() * i / 6.0f;
        g.drawHorizontalLine((int)y, (float)graphArea.getX(), (float)graphArea.getRight());
    }
    g.setColour(muted);
    g.setFont(11.0f);
    const juce::String labels[] = { "20 Hz", "50", "100", "500", "1k", "5k", "10k", "20k" };
    for (int i = 0; i < 8; ++i)
        g.drawText(labels[i], (int)(graphArea.getX() + graphArea.getWidth() * i / 7.0f - 20),
                   graphArea.getBottom() + 7, 45, 16, juce::Justification::centred);
    g.setColour(juce::Colour(0xff596575));
    g.drawHorizontalLine(graphArea.getCentreY(), (float)graphArea.getX(), (float)graphArea.getRight());

    juce::Path curve;
    bool started = false;
    for (int x = 0; x <= graphArea.getWidth(); ++x)
    {
        const float hz = xToFrequency((float)(graphArea.getX() + x));
        float total = 0.0f;
        for (int b = 0; b < DYNAQAudioProcessor::bandCount; ++b)
        {
            if (!audioProcessor.getBandEnabled(b)) continue;
            const float f = audioProcessor.getBandFrequency(b);
            const float qv = audioProcessor.getBandQ(b);
            const float oct = std::log2(hz / f);
            total += audioProcessor.getBandGain(b) * std::exp(-0.5f * std::pow(oct * qv * 1.65f, 2.0f));
        }
        const float y = gainToY(juce::jlimit(-18.0f, 18.0f, total));
        if (!started) { curve.startNewSubPath((float)(graphArea.getX() + x), y); started = true; }
        else curve.lineTo((float)(graphArea.getX() + x), y);
    }
    g.setColour(accent.withAlpha(0.95f));
    g.strokePath(curve, juce::PathStrokeType(2.2f));
    for (int b = 0; b < DYNAQAudioProcessor::bandCount; ++b)
    {
        const auto x = frequencyToX(audioProcessor.getBandFrequency(b));
        const auto y = gainToY(audioProcessor.getBandGain(b));
        g.setColour(b == selectedBand ? accent : muted);
        g.fillEllipse(x - 6.0f, y - 6.0f, 12.0f, 12.0f);
        g.setColour(bg);
        g.drawEllipse(x - 6.0f, y - 6.0f, 12.0f, 12.0f, 1.5f);
        g.setColour(text);
        g.setFont(10.0f);
        g.drawText(juce::String(b + 1), (int)x - 5, (int)y - 23, 10, 13, juce::Justification::centred);
    }
}

void DYNAQAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(24);
    auto header = area.removeFromTop(52);
    brandLabel.setBounds(header.removeFromRight(190));
    nameLabel.setBounds(header.removeFromLeft(180));
    area.removeFromTop(12);
    graphArea = area.removeFromTop((int)(area.getHeight() * 0.66f)).reduced(4, 4);
    area.removeFromTop(24);
    auto controls = area;
    const int w = controls.getWidth() / 4;
    auto place = [&](juce::Slider& s, juce::Label& l, int i)
    {
        auto r = controls.withX(controls.getX() + i * w).withWidth(w);
        l.setBounds(r.removeFromTop(18));
        s.setBounds(r.reduced(8, 0));
    };
    place(frequency, freqLabel, 0);
    place(gain, gainLabel, 1);
    place(q, qLabel, 2);
    enabled.setBounds(controls.getX() + 3 * w + 8, controls.getY() + 30, w - 16, 30);
}

void DYNAQAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    if (!graphArea.contains(e.getPosition())) return;
    int closest = 0;
    float distance = 1.0e9f;
    for (int b = 0; b < DYNAQAudioProcessor::bandCount; ++b)
    {
        const float dx = frequencyToX(audioProcessor.getBandFrequency(b)) - e.x;
        const float dy = gainToY(audioProcessor.getBandGain(b)) - e.y;
        const float d = dx * dx + dy * dy;
        if (d < distance) { distance = d; closest = b; }
    }
    selectBand(closest);
    mouseDrag(e);
}
void DYNAQAudioProcessorEditor::mouseDrag(const juce::MouseEvent& e)
{
    if (!graphArea.contains(e.getPosition())) return;
    audioProcessor.setBandFrequency(selectedBand, xToFrequency((float)e.x));
    audioProcessor.setBandGain(selectedBand, yToGain((float)e.y));
    syncControls();
}
void DYNAQAudioProcessorEditor::timerCallback() { repaint(graphArea); }

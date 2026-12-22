#include "PluginEditor.h"

namespace
{
const juce::Colour kBgColor       { 0xff121316 };
const juce::Colour kPanelColor    { 0xff1b1c22 };
const juce::Colour kBorderColor   { 0xff2c2e38 };
const juce::Colour kAccentPlum    { 0xff7c3aed };
const juce::Colour kAccentLime    { 0xffa3e635 };
const juce::Colour kTextPrimary   { 0xfff4f4f5 };
const juce::Colour kTextSecondary { 0xffa1a1aa };
}

AfroBassLookAndFeel::AfroBassLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, kTextPrimary);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, kPanelColor);
    setColour (juce::ComboBox::outlineColourId, kBorderColor);
    setColour (juce::ComboBox::textColourId, kTextPrimary);
    setColour (juce::PopupMenu::backgroundColourId, kPanelColor);
    setColour (juce::PopupMenu::textColourId, kTextPrimary);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kAccentPlum);
}

void AfroBassLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider&)
{
    const float radius  = static_cast<float> (juce::jmin (width, height)) * 0.38f;
    const float centreX = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float centreY = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float rx      = centreX - radius;
    const float ry      = centreY - radius;
    const float rw      = radius * 2.0f;
    const float angle   = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Outer track
    juce::Path bgArc;
    bgArc.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (kBorderColor);
    g.strokePath (bgArc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active value arc
    juce::Path valueArc;
    valueArc.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (kAccentLime);
    g.strokePath (valueArc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Knob body
    const float innerR = radius * 0.72f;
    g.setColour (kPanelColor);
    g.fillEllipse (centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour (kBorderColor);
    g.drawEllipse (centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f, 1.5f);

    // Indicator needle
    juce::Path pointer;
    const float pointerLength = innerR * 0.72f;
    const float pointerThickness = 2.5f;
    pointer.addRoundedRectangle (-pointerThickness * 0.5f, -innerR + 4.0f, pointerThickness, pointerLength, 1.2f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));
    g.setColour (kTextPrimary);
    g.fillPath (pointer);

    juce::ignoreUnused (rx, ry, rw);
}

AfroBassAudioProcessorEditor::AfroBassAudioProcessorEditor (AfroBassAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&lookAndFeel);

    // Populate factory presets
    const int numPresets = audioProcessor.getNumPrograms();
    for (int i = 0; i < numPresets; ++i)
        presetSelector.addItem (audioProcessor.getProgramName (i), i + 1);

    presetSelector.setSelectedId (audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetSelector.onChange = [this]
    {
        const int idx = presetSelector.getSelectedId() - 1;
        if (idx >= 0)
            audioProcessor.setCurrentProgram (idx);
    };
    addAndMakeVisible (presetSelector);

    // 8 knobs matching Maschine MK1 8 physical encoders
    setupKnob (0, AfroBassAudioProcessor::PARAM_SUB,       "1. SUB");
    setupKnob (1, AfroBassAudioProcessor::PARAM_PUNCH,     "2. PUNCH");
    setupKnob (2, AfroBassAudioProcessor::PARAM_FM_GRIT,   "3. FM GRIT");
    setupKnob (3, AfroBassAudioProcessor::PARAM_CUTOFF,    "4. CUTOFF");
    setupKnob (4, AfroBassAudioProcessor::PARAM_RESONANCE, "5. RESO");
    setupKnob (5, AfroBassAudioProcessor::PARAM_DECAY,     "6. DECAY");
    setupKnob (6, AfroBassAudioProcessor::PARAM_DRIVE,     "7. DRIVE");
    setupKnob (7, AfroBassAudioProcessor::PARAM_GLIDE,     "8. GLIDE");

    setSize (680, 380);
}

AfroBassAudioProcessorEditor::~AfroBassAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void AfroBassAudioProcessorEditor::setupKnob (size_t index, const juce::String& paramId, const juce::String& title)
{
    auto& k = knobs[index];

    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 18);
    addAndMakeVisible (k.slider);

    k.titleLabel.setText (title, juce::dontSendNotification);
    k.titleLabel.setJustificationType (juce::Justification::centred);
    k.titleLabel.setColour (juce::Label::textColourId, kTextSecondary);
    k.titleLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (k.titleLabel);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, paramId, k.slider);
}

void AfroBassAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBgColor);

    // Header bar
    g.setColour (kPanelColor);
    g.fillRect (0, 0, getWidth(), 58);
    g.setColour (kBorderColor);
    g.drawLine (0.0f, 58.0f, static_cast<float> (getWidth()), 58.0f, 1.0f);

    // Brand badge
    g.setColour (kAccentPlum);
    g.fillRoundedRectangle (20.0f, 15.0f, 8.0f, 28.0f, 3.0f);

    g.setColour (kTextPrimary);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("AFROBASS", 36, 13, 160, 22, juce::Justification::centredLeft);

    g.setColour (kTextSecondary);
    g.setFont (juce::FontOptions (11.5f));
    g.drawText ("KUDURO / AFROHOUSE / LOG DRUM SYNTH", 36, 33, 280, 16, juce::Justification::centredLeft);

    // Grid panel frame
    g.setColour (kPanelColor.withAlpha (0.45f));
    g.fillRoundedRectangle (18.0f, 74.0f, static_cast<float> (getWidth() - 36), static_cast<float> (getHeight() - 92), 6.0f);
    g.setColour (kBorderColor);
    g.drawRoundedRectangle (18.0f, 74.0f, static_cast<float> (getWidth() - 36), static_cast<float> (getHeight() - 92), 6.0f, 1.0f);
}

void AfroBassAudioProcessorEditor::resized()
{
    presetSelector.setBounds (getWidth() - 250, 14, 230, 30);

    const int marginX = 32;
    const int topY = 86;
    const int cols = 4;
    const int rows = 2;
    const int cellW = (getWidth() - marginX * 2) / cols;
    const int cellH = (getHeight() - topY - 24) / rows;

    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < cols; ++c)
        {
            const size_t idx = static_cast<size_t> (r * cols + c);
            auto& k = knobs[idx];

            const int x = marginX + c * cellW;
            const int y = topY + r * cellH;

            k.titleLabel.setBounds (x, y + 4, cellW, 18);
            k.slider.setBounds (x + 12, y + 22, cellW - 24, cellH - 26);
        }
    }
}

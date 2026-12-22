#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

class AfroBassLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AfroBassLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;
};

class AfroBassAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit AfroBassAudioProcessorEditor (AfroBassAudioProcessor&);
    ~AfroBassAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    AfroBassAudioProcessor& audioProcessor;
    AfroBassLookAndFeel lookAndFeel;

    juce::ComboBox presetSelector;

    struct KnobControl
    {
        juce::Slider slider;
        juce::Label titleLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    std::array<KnobControl, 8> knobs;

    void setupKnob (size_t index, const juce::String& paramId, const juce::String& title);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AfroBassAudioProcessorEditor)
};

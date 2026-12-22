#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>

class AfroBassAudioProcessor : public juce::AudioProcessor
{
public:
    AfroBassAudioProcessor();
    ~AfroBassAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Parameter IDs (mapped 1-to-1 to Maschine MK1 8 encoders)
    static constexpr const char* PARAM_SUB       = "sub";
    static constexpr const char* PARAM_PUNCH     = "punch";
    static constexpr const char* PARAM_FM_GRIT   = "fmGrit";
    static constexpr const char* PARAM_CUTOFF    = "cutoff";
    static constexpr const char* PARAM_RESONANCE = "resonance";
    static constexpr const char* PARAM_DECAY     = "decay";
    static constexpr const char* PARAM_DRIVE     = "drive";
    static constexpr const char* PARAM_GLIDE     = "glide";

private:
    struct Preset
    {
        const char* name;
        float sub;
        float punch;
        float fmGrit;
        float cutoff;
        float resonance;
        float decay;
        float drive;
        float glide;
    };

    static const std::vector<Preset>& getPresets();
    int currentProgramIndex = 0;

    void handleNoteOn (int midiNote, float velocity);
    void handleNoteOff (int midiNote);

    double currentSampleRate = 44100.0;

    // Monophonic voice state
    std::vector<int> heldNotes;
    bool gateOpen = false;
    float currentFreq = 55.0f;
    float targetFreq = 55.0f;
    float noteVelocity = 1.0f;

    // Phase accumulators
    double carrierPhase = 0.0;
    double fmPhase = 0.0;

    // Envelopes
    float ampEnv = 0.0f;
    bool inAttack = false;
    float pitchEnv = 0.0f;
    float fmEnv = 0.0f;

    // 24dB/oct cascaded State-Variable Lowpass Filter
    juce::dsp::StateVariableTPTFilter<float> lpfStage1;
    juce::dsp::StateVariableTPTFilter<float> lpfStage2;

    // DC Blocker state
    float dcPrevIn = 0.0f;
    float dcPrevOut = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AfroBassAudioProcessor)
};

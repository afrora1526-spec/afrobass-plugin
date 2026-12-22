#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

namespace
{
constexpr float kTwoPi = 6.2831853071795864769f;

inline float midiNoteToHz (int note)
{
    return 440.0f * std::pow (2.0f, (static_cast<float> (note) - 69.0f) / 12.0f);
}
}

AfroBassAudioProcessor::AfroBassAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    setCurrentProgram (0);
}

juce::AudioProcessorValueTreeState::ParameterLayout AfroBassAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { PARAM_SUB, 1 }, "Sub",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 75.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { PARAM_PUNCH, 1 }, "Punch",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 65.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { PARAM_FM_GRIT, 1 }, "FM Grit",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 42.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { PARAM_CUTOFF, 1 }, "Cutoff",
        juce::NormalisableRange<float> (60.0f, 12000.0f, 1.0f, 0.35f), 1400.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { PARAM_RESONANCE, 1 }, "Resonance",
        juce::NormalisableRange<float> (0.0f, 90.0f, 0.1f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { PARAM_DECAY, 1 }, "Decay",
        juce::NormalisableRange<float> (60.0f, 2500.0f, 1.0f, 0.45f), 480.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { PARAM_DRIVE, 1 }, "Drive",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { PARAM_GLIDE, 1 }, "Glide",
        juce::NormalisableRange<float> (0.0f, 300.0f, 1.0f, 0.6f), 25.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    return { params.begin(), params.end() };
}

const std::vector<AfroBassAudioProcessor::Preset>& AfroBassAudioProcessor::getPresets()
{
    static const std::vector<Preset> presets = {
        { "Log Drum (Afro/Amapiano)", 75.0f, 70.0f, 52.0f,  950.0f, 24.0f,  420.0f, 32.0f, 18.0f },
        { "Kuduro 808 Punch",         90.0f, 82.0f, 28.0f, 1650.0f, 15.0f,  780.0f, 55.0f, 45.0f },
        { "Deep Afro Sub",            95.0f, 30.0f, 10.0f,  420.0f, 12.0f, 1100.0f, 18.0f, 65.0f },
        { "Acid FM Growl",            55.0f, 55.0f, 88.0f, 2800.0f, 58.0f,  340.0f, 68.0f, 12.0f }
    };
    return presets;
}

int AfroBassAudioProcessor::getNumPrograms()
{
    return static_cast<int> (getPresets().size());
}

int AfroBassAudioProcessor::getCurrentProgram()
{
    return currentProgramIndex;
}

void AfroBassAudioProcessor::setCurrentProgram (int index)
{
    const auto& presets = getPresets();
    if (index < 0 || index >= static_cast<int> (presets.size()))
        return;

    currentProgramIndex = index;
    const auto& p = presets[static_cast<size_t> (index)];

    auto setParam = [this] (const char* id, float val)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (val));
    };

    setParam (PARAM_SUB,       p.sub);
    setParam (PARAM_PUNCH,     p.punch);
    setParam (PARAM_FM_GRIT,   p.fmGrit);
    setParam (PARAM_CUTOFF,    p.cutoff);
    setParam (PARAM_RESONANCE, p.resonance);
    setParam (PARAM_DECAY,     p.decay);
    setParam (PARAM_DRIVE,     p.drive);
    setParam (PARAM_GLIDE,     p.glide);
}

const juce::String AfroBassAudioProcessor::getProgramName (int index)
{
    const auto& presets = getPresets();
    if (index >= 0 && index < static_cast<int> (presets.size()))
        return presets[static_cast<size_t> (index)].name;
    return {};
}

void AfroBassAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (std::max (1, samplesPerBlock));
    spec.numChannels = 1;

    lpfStage1.prepare (spec);
    lpfStage1.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    lpfStage1.reset();

    lpfStage2.prepare (spec);
    lpfStage2.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    lpfStage2.reset();

    heldNotes.clear();
    gateOpen = false;
    ampEnv = 0.0f;
    pitchEnv = 0.0f;
    fmEnv = 0.0f;
    dcPrevIn = 0.0f;
    dcPrevOut = 0.0f;
}

void AfroBassAudioProcessor::releaseResources()
{
    heldNotes.clear();
}

bool AfroBassAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    return mainOut == juce::AudioChannelSet::mono()
        || mainOut == juce::AudioChannelSet::stereo();
}

void AfroBassAudioProcessor::handleNoteOn (int midiNote, float velocity)
{
    const bool wasEmpty = heldNotes.empty();
    heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), midiNote), heldNotes.end());
    heldNotes.push_back (midiNote);

    targetFreq = midiNoteToHz (midiNote);
    if (wasEmpty && ampEnv < 0.001f)
        currentFreq = targetFreq;

    noteVelocity = std::clamp (velocity, 0.05f, 1.0f);
    gateOpen = true;
    inAttack = true;
    pitchEnv = 1.0f;
    fmEnv = 1.0f;
}

void AfroBassAudioProcessor::handleNoteOff (int midiNote)
{
    heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), midiNote), heldNotes.end());
    if (! heldNotes.empty())
    {
        targetFreq = midiNoteToHz (heldNotes.back());
    }
    else
    {
        gateOpen = false;
    }
}

void AfroBassAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples == 0 || numChannels == 0)
        return;

    const float subMix      = apvts.getRawParameterValue (PARAM_SUB)->load() * 0.01f;
    const float punchAmt    = apvts.getRawParameterValue (PARAM_PUNCH)->load() * 0.01f;
    const float fmAmt       = apvts.getRawParameterValue (PARAM_FM_GRIT)->load() * 0.01f;
    const float cutoffHz    = apvts.getRawParameterValue (PARAM_CUTOFF)->load();
    const float resoPct     = apvts.getRawParameterValue (PARAM_RESONANCE)->load() * 0.01f;
    const float decayMs     = apvts.getRawParameterValue (PARAM_DECAY)->load();
    const float drivePct    = apvts.getRawParameterValue (PARAM_DRIVE)->load() * 0.01f;
    const float glideMs     = apvts.getRawParameterValue (PARAM_GLIDE)->load();

    const float sr = static_cast<float> (currentSampleRate);
    const float attackStep   = 1.0f / std::max (1.0f, 0.002f * sr); // 2ms anti-click attack
    const float decayCoeff   = std::exp (-1.0f / std::max (1.0f, (decayMs * 0.001f) * sr));
    const float releaseCoeff = std::exp (-1.0f / std::max (1.0f, std::min (0.12f, decayMs * 0.0005f) * sr));
    const float pitchCoeff   = std::exp (-1.0f / std::max (1.0f, 0.042f * sr));
    const float fmCoeff      = std::exp (-1.0f / std::max (1.0f, (0.04f + 0.18f * decayMs * 0.001f) * sr));
    const float glideCoeff   = glideMs <= 0.5f ? 1.0f : (1.0f - std::exp (-1.0f / ((glideMs * 0.001f) * sr)));

    const float filterQ      = 0.707f + resoPct * 6.5f;
    const float driveGain    = 1.0f + drivePct * 5.5f;
    const float driveComp    = 1.0f / std::tanh (driveGain);

    lpfStage1.setResonance (filterQ);
    lpfStage2.setResonance (0.707f);

    auto midiIt = midiMessages.cbegin();
    const auto midiEnd = midiMessages.cend();

    float* left  = buffer.getWritePointer (0);
    float* right = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        while (midiIt != midiEnd && (*midiIt).samplePosition <= i)
        {
            const auto msg = (*midiIt).getMessage();
            if (msg.isNoteOn())
                handleNoteOn (msg.getNoteNumber(), msg.getFloatVelocity());
            else if (msg.isNoteOff())
                handleNoteOff (msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            {
                heldNotes.clear();
                gateOpen = false;
            }
            ++midiIt;
        }

        // Smooth glide
        currentFreq += glideCoeff * (targetFreq - currentFreq);

        // Amplitude envelope
        if (inAttack)
        {
            ampEnv += attackStep;
            if (ampEnv >= 1.0f)
            {
                ampEnv = 1.0f;
                inAttack = false;
            }
        }
        else if (gateOpen)
        {
            ampEnv *= decayCoeff;
        }
        else
        {
            ampEnv *= releaseCoeff;
        }

        pitchEnv *= pitchCoeff;
        fmEnv    *= fmCoeff;

        if (ampEnv < 0.00005f && ! gateOpen)
        {
            ampEnv = 0.0f;
            left[i] = 0.0f;
            if (right) right[i] = 0.0f;
            continue;
        }

        // Pitch drop for Log Drum / 808 punch (up to +32 semitones)
        const float semitoneBoost = punchAmt * 32.0f * pitchEnv;
        const float instFreq = currentFreq * std::pow (2.0f, semitoneBoost / 12.0f);

        const double carrierInc = static_cast<double> (instFreq) / currentSampleRate;
        const double fmInc      = (static_cast<double> (instFreq) * 2.0) / currentSampleRate;

        carrierPhase += carrierInc;
        if (carrierPhase >= 1.0) carrierPhase -= 1.0;

        fmPhase += fmInc;
        if (fmPhase >= 1.0) fmPhase -= 1.0;

        const float modIndex = fmAmt * (1.2f + 2.8f * fmEnv);
        const float modSignal = std::sin (static_cast<float> (fmPhase) * kTwoPi);

        // Woody/metallic FM tone + pure sub sine
        const float fmTone  = std::sin (static_cast<float> (carrierPhase) * kTwoPi + modIndex * modSignal);
        const float subTone = std::sin (static_cast<float> (carrierPhase) * kTwoPi);

        float sample = subMix * subTone + (1.0f - 0.55f * subMix) * fmTone;

        // 24dB/oct Lowpass Filter with subtle envelope opening
        const float envCutoff = std::clamp (cutoffHz * (1.0f + 1.8f * fmEnv * (0.3f + fmAmt)), 45.0f, 18000.0f);
        lpfStage1.setCutoffFrequency (envCutoff);
        lpfStage2.setCutoffFrequency (envCutoff);

        sample = lpfStage1.processSample (0, sample);
        sample = lpfStage2.processSample (0, sample);

        // Warm analog saturation
        if (drivePct > 0.001f)
            sample = std::tanh (sample * driveGain) * driveComp;

        // DC blocker
        const float dcOut = sample - dcPrevIn + 0.995f * dcPrevOut;
        dcPrevIn = sample;
        dcPrevOut = dcOut;

        const float outSample = dcOut * ampEnv * noteVelocity * 0.72f;
        left[i] = outSample;
        if (right) right[i] = outSample;
    }
}

juce::AudioProcessorEditor* AfroBassAudioProcessor::createEditor()
{
    return new AfroBassAudioProcessorEditor (*this);
}

void AfroBassAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AfroBassAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AfroBassAudioProcessor();
}

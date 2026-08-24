/*
  ==============================================================================

    ParameterRegistry.cpp
    Created: 29 Nov 2025 11:45:31am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ParameterRegistry.h"
#include "ParameterFormats.h"

//==============================================================================

namespace
{
    /**
        Builds one envelope time's range: `minMs` to the shared 16-second maximum, at the shared
        interval, skewed so half travel lands on the shared centre.

        The minimum is the only thing that varies between the four times -- hold reaches 0 where the
        others floor above it -- so everything else is shared by construction rather than by four
        copies of it staying in step.

        Lives here rather than in ParameterConfigs.h because that file states ranges as separate
        min/max/step numbers and deliberately vends no range objects; building one is the registry's
        job.
    */
    juce::NormalisableRange<float> makeEnvelopeTimeRange(float minMs)
    {
        juce::NormalisableRange<float> range(minMs, ParameterConfigs::ampEnvTimeMaxMs,
                                             ParameterConfigs::ampEnvTimeStepMs);
        range.setSkewForCentre(ParameterConfigs::ampEnvTimeCentreMs);
        return range;
    }

    /**
        Constructs a parameter and publishes its address into `selfRef` in the same step.

        Every parameter below goes through this rather than calling std::make_unique directly, so
        the publish cannot be forgotten. A cell left empty is a parser with no fallback to reach
        for, and nothing -- not the compiler, not a test of the parameter itself -- would catch it.

        @param selfRef the cell to publish this parameter's address into, filled in on return.
        @param args    forwarded verbatim to ParamType's constructor.
    */
    template <typename ParamType, typename... Args>
    std::unique_ptr<ParamType> makeParameter(const ParameterFormats::SelfRef& selfRef, Args&&... args)
    {
        auto parameter = std::make_unique<ParamType>(std::forward<Args>(args)...);
        selfRef->store(parameter.get());

        return parameter;
    }
}

ParameterRegistry::ParameterRegistry(juce::AudioProcessor& processor)
    : apvts(processor, nullptr, ParameterConfigs::parameterTreeID, createParameterLayout())
{
}

ParameterRegistry::ParameterRegistry(juce::AudioProcessor& processor, juce::UndoManager* undoManager)
    : apvts(processor, undoManager, ParameterConfigs::parameterTreeID, createParameterLayout())
{
}

juce::AudioProcessorValueTreeState& ParameterRegistry::getAudioProcessorValueTreeState() 
{
	return apvts;
}

float ParameterRegistry::getParameterValue(const juce::String& parameterName) const
{
    return apvts.getRawParameterValue(parameterName)->load();
}

std::atomic<float>* ParameterRegistry::getRawParameterPointer(const juce::String& parameterName) const
{
    return apvts.getRawParameterValue(parameterName);
}


juce::AudioProcessorValueTreeState::ParameterLayout ParameterRegistry::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;

    // Built once outside the loop rather than per harmonic: every volume shares one range and every
    // phase shares another, so this is 2 range objects instead of 1024. They stay separate even though
    // both are 0..1 today, matching the two independent sets of constants they read from.
	juce::NormalisableRange<float> volumeRange(ParameterConfigs::harmonicVolumeMin, ParameterConfigs::harmonicVolumeMax, ParameterConfigs::harmonicVolumeStep);
	juce::NormalisableRange<float> phaseRange(ParameterConfigs::harmonicPhaseMin, ParameterConfigs::harmonicPhaseMax, ParameterConfigs::harmonicPhaseStep);

    for (int i = 0; i < Constants::harmonicAmount; i++)
    {
        juce::String harmonicVolumeSliderName = ParameterConfigs::harmonicVolumeID(i);
		float volumeDefault = ParameterConfigs::harmonicVolumeDefault(i);
        auto harmonicVolumeSelfRef = ParameterFormats::makeSelfRef();
        parameters.push_back(makeParameter<juce::AudioParameterFloat>(harmonicVolumeSelfRef, juce::ParameterID(harmonicVolumeSliderName), harmonicVolumeSliderName, volumeRange, volumeDefault));
        juce::String harmonicPhaseSliderName = ParameterConfigs::harmonicPhaseID(i);
		float phaseDefault = ParameterConfigs::harmonicPhaseDefault(i);
        auto harmonicPhaseSelfRef = ParameterFormats::makeSelfRef();
        parameters.push_back(makeParameter<juce::AudioParameterFloat>(harmonicPhaseSelfRef, juce::ParameterID(harmonicPhaseSliderName), harmonicPhaseSliderName, phaseRange, phaseDefault));
    }

    //parameter ordering reflects function call ordering.
    juce::String octaveName = ParameterConfigs::octaveID;
    juce::String semitoneName = ParameterConfigs::semitoneID;
    juce::String centName = ParameterConfigs::centID;
    juce::String coarsePitchName = ParameterConfigs::coarsePitchID;
    juce::String frequencyOffsetName = ParameterConfigs::frequencyOffsetID;

    int octaveMin = ParameterConfigs::octaveMin;
    int semitoneMin = ParameterConfigs::semitoneMin;
    int centMin = ParameterConfigs::centMin;
    float coarsePitchMin = ParameterConfigs::coarsePitchMin;
    int frequencyOffsetMin = ParameterConfigs::frequencyOffsetMin;

    int octaveMax = ParameterConfigs::octaveMax;
    int semitoneMax = ParameterConfigs::semitoneMax;
    int centMax = ParameterConfigs::centMax;
    float coarsePitchMax = ParameterConfigs::coarsePitchMax;
    int frequencyOffsetMax = ParameterConfigs::frequencyOffsetMax;

    float coarsePitchStep = ParameterConfigs::coarsePitchStep;

    int octaveDefault = ParameterConfigs::octaveDefault;
    int semitoneDefault = ParameterConfigs::semitoneDefault;
    int centDefault = ParameterConfigs::centDefault;
    float coarsePitchDefault = ParameterConfigs::coarsePitchDefault;
    int frequencyOffsetDefault = ParameterConfigs::frequencyOffsetDefault;

    auto octaveSelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterInt>(octaveSelfRef, juce::ParameterID(octaveName), octaveName, octaveMin, octaveMax, octaveDefault));
    auto semitoneSelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterInt>(semitoneSelfRef, juce::ParameterID(semitoneName), semitoneName, semitoneMin, semitoneMax, semitoneDefault));
    auto centSelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterInt>(centSelfRef, juce::ParameterID(centName), centName, centMin, centMax, centDefault));

    // Built from an explicit NormalisableRange rather than the min/max/default AudioParameterFloat
    // constructor, which is the one that supplies an interval of 0.01 of its own accord. The value is
    // the same either way; stating it here is what stops it being a JUCE default nobody can see.
    juce::NormalisableRange<float> coarsePitchRange(coarsePitchMin, coarsePitchMax, coarsePitchStep);
    auto coarsePitchSelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterFloat>(coarsePitchSelfRef, juce::ParameterID(coarsePitchName), coarsePitchName, coarsePitchRange, coarsePitchDefault));
    auto frequencyOffsetSelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterInt>(frequencyOffsetSelfRef, juce::ParameterID(frequencyOffsetName), frequencyOffsetName, frequencyOffsetMin, frequencyOffsetMax, frequencyOffsetDefault));

    // The anchor amplitude envelope. Appended after the tuning group rather than slotted among it, so
    // the list keeps reflecting call order: pitch resolves what frequency a note plays at, then
    // amplitude shapes what comes out of it. Position is only what the host *lists* parameters in --
    // it is not what identifies them, because the VST3 wrapper derives each parameter's host-side ID
    // by hashing its string ID, so appending here cannot repoint existing automation.
    juce::String ampEnvAttackName = ParameterConfigs::ampEnvAttackID;
    juce::String ampEnvHoldName = ParameterConfigs::ampEnvHoldID;
    juce::String ampEnvDecayName = ParameterConfigs::ampEnvDecayID;
    juce::String ampEnvSustainName = ParameterConfigs::ampEnvSustainID;
    juce::String ampEnvReleaseName = ParameterConfigs::ampEnvReleaseID;

    auto ampEnvAttackSelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterFloat>(ampEnvAttackSelfRef, juce::ParameterID(ampEnvAttackName), ampEnvAttackName, makeEnvelopeTimeRange(ParameterConfigs::ampEnvAttackMinMs), ParameterConfigs::ampEnvAttackDefaultMs));
    auto ampEnvHoldSelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterFloat>(ampEnvHoldSelfRef, juce::ParameterID(ampEnvHoldName), ampEnvHoldName, makeEnvelopeTimeRange(ParameterConfigs::ampEnvHoldMinMs), ParameterConfigs::ampEnvHoldDefaultMs));
    auto ampEnvDecaySelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterFloat>(ampEnvDecaySelfRef, juce::ParameterID(ampEnvDecayName), ampEnvDecayName, makeEnvelopeTimeRange(ParameterConfigs::ampEnvDecayMinMs), ParameterConfigs::ampEnvDecayDefaultMs));

    // Sustain is a level, not a time, so it shares neither the range factory above nor the tension
    // range below: decibels over a skewed scale, where the floor means silence.
    juce::NormalisableRange<float> ampEnvSustainRange(ParameterConfigs::ampEnvSustainMinDb, ParameterConfigs::ampEnvSustainMaxDb, ParameterConfigs::ampEnvSustainStepDb);

    // Skewed even though the scale is already logarithmic: decibels fix a linear gain control
    // spending its travel where the ear hears nothing, but they leave every decibel equally wide,
    // and a decibel near 0 matters far more than one near the floor. Anchoring half the travel on
    // -6 dB -- half the perceived volume -- moves the resolution to where notes actually sit.
    ampEnvSustainRange.setSkewForCentre(ParameterConfigs::ampEnvSustainCentreDb);
    auto ampEnvSustainSelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterFloat>(ampEnvSustainSelfRef, juce::ParameterID(ampEnvSustainName), ampEnvSustainName, ampEnvSustainRange, ParameterConfigs::ampEnvSustainDefaultDb));

    auto ampEnvReleaseSelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterFloat>(ampEnvReleaseSelfRef, juce::ParameterID(ampEnvReleaseName), ampEnvReleaseName, makeEnvelopeTimeRange(ParameterConfigs::ampEnvReleaseMinMs), ParameterConfigs::ampEnvReleaseDefaultMs));

    // One range for all three tensions, built once for the same reason the harmonic ranges are: they
    // are the same quantity measured on the same scale, and only the stage they bend differs.
    juce::NormalisableRange<float> ampEnvTensionRange(ParameterConfigs::ampEnvTensionMin, ParameterConfigs::ampEnvTensionMax, ParameterConfigs::ampEnvTensionStep);
    juce::String ampEnvAttackTensionName = ParameterConfigs::ampEnvAttackTensionID;
    juce::String ampEnvDecayTensionName = ParameterConfigs::ampEnvDecayTensionID;
    juce::String ampEnvReleaseTensionName = ParameterConfigs::ampEnvReleaseTensionID;

    auto ampEnvAttackTensionSelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterFloat>(ampEnvAttackTensionSelfRef, juce::ParameterID(ampEnvAttackTensionName), ampEnvAttackTensionName, ampEnvTensionRange, ParameterConfigs::ampEnvTensionDefault));
    auto ampEnvDecayTensionSelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterFloat>(ampEnvDecayTensionSelfRef, juce::ParameterID(ampEnvDecayTensionName), ampEnvDecayTensionName, ampEnvTensionRange, ParameterConfigs::ampEnvTensionDefault));
    auto ampEnvReleaseTensionSelfRef = ParameterFormats::makeSelfRef();
    parameters.push_back(makeParameter<juce::AudioParameterFloat>(ampEnvReleaseTensionSelfRef, juce::ParameterID(ampEnvReleaseTensionName), ampEnvReleaseTensionName, ampEnvTensionRange, ParameterConfigs::ampEnvTensionDefault));

    return { parameters.begin(), parameters.end() };
}
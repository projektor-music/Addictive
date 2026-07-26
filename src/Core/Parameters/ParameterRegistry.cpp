/*
  ==============================================================================

    ParameterRegistry.cpp
    Created: 29 Nov 2025 11:45:31am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ParameterRegistry.h"

//==============================================================================

ParameterRegistry::ParameterRegistry(juce::AudioProcessor& processor)
    : apvts(processor, nullptr, ParameterConfigs::parameterTreeID, createParameterLayout())
{
}

ParameterRegistry::ParameterRegistry(juce::AudioProcessor& processor, juce::UndoManager* undoManager)
    : apvts(processor, undoManager, ParameterConfigs::parameterTreeID, createParameterLayout())
{
}

ParameterRegistry::~ParameterRegistry()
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
        parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(harmonicVolumeSliderName), harmonicVolumeSliderName, volumeRange, volumeDefault));
        juce::String harmonicPhaseSliderName = ParameterConfigs::harmonicPhaseID(i);
		float phaseDefault = ParameterConfigs::harmonicPhaseDefault(i);
        parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(harmonicPhaseSliderName), harmonicPhaseSliderName, phaseRange, phaseDefault));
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

    parameters.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(octaveName), octaveName, octaveMin, octaveMax, octaveDefault));
    parameters.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(semitoneName), semitoneName, semitoneMin, semitoneMax, semitoneDefault));
    parameters.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(centName), centName, centMin, centMax, centDefault));

    // Built from an explicit NormalisableRange rather than the min/max/default AudioParameterFloat
    // constructor, which is the one that supplies an interval of 0.01 of its own accord. The value is
    // the same either way; stating it here is what stops it being a JUCE default nobody can see.
    juce::NormalisableRange<float> coarsePitchRange(coarsePitchMin, coarsePitchMax, coarsePitchStep);
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(coarsePitchName), coarsePitchName, coarsePitchRange, coarsePitchDefault));
    parameters.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(frequencyOffsetName), frequencyOffsetName, frequencyOffsetMin, frequencyOffsetMax, frequencyOffsetDefault));

    return { parameters.begin(), parameters.end() };
}
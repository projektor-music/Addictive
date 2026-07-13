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
    : apvts(processor, nullptr, "PARAMETERS", createParameterLayout())
{
}

ParameterRegistry::ParameterRegistry(juce::AudioProcessor& processor, juce::UndoManager* undoManager)
    : apvts(processor, undoManager, "PARAMETERS", createParameterLayout())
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

	juce::NormalisableRange<float> range0to1(0.0f, 1.0f, 0.0000001f);

    for (int i = 0; i < Constants::harmonicAmount; i++)
    {
        juce::String harmonicVolumeSliderName = ParameterConfigs::harmonicVolumeID(i);
		float volumeDefault = ParameterConfigs::harmonicVolumeDefault(i);
        parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(harmonicVolumeSliderName), harmonicVolumeSliderName, range0to1, volumeDefault));
        juce::String harmonicPhaseSliderName = ParameterConfigs::harmonicPhaseID(i);
		float phaseDefault = ParameterConfigs::harmonicPhaseDefault(i);
        parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(harmonicPhaseSliderName), harmonicPhaseSliderName, range0to1, phaseDefault));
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

    int octaveDefault = ParameterConfigs::octaveDefault;
    int semitoneDefault = ParameterConfigs::semitoneDefault;
    int centDefault = ParameterConfigs::centDefault;
    float coarsePitchDefault = ParameterConfigs::coarsePitchDefault;
    int frequencyOffsetDefault = ParameterConfigs::frequencyOffsetDefault;

    parameters.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(octaveName), octaveName, octaveMin, octaveMax, octaveDefault));
    parameters.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(semitoneName), semitoneName, semitoneMin, semitoneMax, semitoneDefault));
    parameters.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(centName), centName, centMin, centMax, centDefault));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(coarsePitchName), coarsePitchName, coarsePitchMin, coarsePitchMax, coarsePitchDefault));
    parameters.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(frequencyOffsetName), frequencyOffsetName, frequencyOffsetMin, frequencyOffsetMax, frequencyOffsetDefault));

    return { parameters.begin(), parameters.end() };
}
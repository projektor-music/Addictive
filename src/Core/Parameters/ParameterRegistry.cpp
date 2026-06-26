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

float ParameterRegistry::getParameterValue(const juce::String parameterName) const
{
    return apvts.getRawParameterValue(parameterName)->load();
}


juce::AudioProcessorValueTreeState::ParameterLayout ParameterRegistry::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;

	juce::NormalisableRange<float> range0to1(0.0f, 1.0f, 0.0000001f);

    for (int i = 0; i < Constants::harmonicAmount; i++)
    {
        juce::String harmonicVolumeSliderName = ParameterConfigs::harmonicVolumeID(i);
		float defaultVolume = ParameterConfigs::harmonicVolumeDefault(i);
        parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(harmonicVolumeSliderName), harmonicVolumeSliderName, range0to1, defaultVolume));
        juce::String harmonicPhaseSliderName = ParameterConfigs::harmonicPhaseID(i);
		float defaultPhase = ParameterConfigs::harmonicPhaseDefault(i);
        parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(harmonicPhaseSliderName), harmonicPhaseSliderName, range0to1, defaultPhase));
    }

    return { parameters.begin(), parameters.end() };
}
/*
  ==============================================================================

    ParameterRegistry.h
    Created: 29 Nov 2025 11:45:31am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "ParameterConfigs.h"
#include "Core/Util/Constants.h"

//==============================================================================
/*
*/

class ParameterRegistry
{
public:
    ParameterRegistry(juce::AudioProcessor& processor);
    ParameterRegistry(juce::AudioProcessor &processor, juce::UndoManager *undoManager);
	~ParameterRegistry();

	float getParameterValue(const juce::String& parameterName) const;

    std::atomic<float>* getRawParameterPointer(const juce::String& parameterName) const;

    juce::AudioProcessorValueTreeState& getAudioProcessorValueTreeState();

private:
    juce::AudioProcessorValueTreeState apvts;

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParameterRegistry)
};

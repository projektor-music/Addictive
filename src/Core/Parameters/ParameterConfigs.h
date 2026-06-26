/*
  ==============================================================================

    ParameterConfigs.h
    Created: 3 May 2026 5:51:52pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/*
*/

namespace ParameterConfigs
{
    inline juce::String harmonicVolumeID(int index)
    {
        return "harmonic_" + juce::String(index) + "_volume";
    }
    inline float harmonicVolumeDefault(int index) 
    { 
        return 0.67f / (index + 1); 
    }
    inline int harmonicIndexFromVolumeID(const juce::String& paramID)
    {
        return paramID.fromFirstOccurrenceOf("harmonic_", false, false)
            .upToFirstOccurrenceOf("_volume", false, false)
            .getIntValue();
    }
    inline int harmonicIndexFromPhaseID(const juce::String& paramID)
    {
        return paramID.fromFirstOccurrenceOf("harmonic_", false, false)
            .upToFirstOccurrenceOf("_phase", false, false)
            .getIntValue();
    }
    inline juce::String harmonicPhaseID(int index)
    {
        return "harmonic_" + juce::String(index) + "_phase";
    }
    inline float harmonicPhaseDefault(int index) 
    { 
        return (index % 2 == 0) ? 0.5f : 0.0f; 
    }

    inline juce::String octaveID = "octave";
	inline int octaveDefault = 0;

    inline juce::String semitoneID = "semitone";
	inline int semitoneDefault = 0;

    inline juce::String centID = "cent";
	inline int centDefault = 0;

    inline juce::String coarsePitchID = "coarsePitch";
	inline float coarsePitchDefault = 0.0f;

	inline juce::String frequencyOffsetID = "frequencyOffset";
	inline float frequencyOffsetDefault = 0.0f;

}
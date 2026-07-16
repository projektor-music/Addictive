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
    inline int octaveMin = -4;
    inline int octaveMax = 4;
    inline int octaveDefault = 0;

    inline juce::String semitoneID = "semitone";
    inline int semitoneMin = -48;
    inline int semitoneMax = 48;
    inline int semitoneDefault = 0;

    inline juce::String centID = "cent";
    inline int centMin = -100;
    inline int centMax = 100;
    inline int centDefault = 0;

    inline juce::String coarsePitchID = "coarsePitch";
    inline float coarsePitchMin = -48.0f;
    inline float coarsePitchMax = 48.0f;
    inline float coarsePitchDefault = 0.0f;

	inline juce::String frequencyOffsetID = "frequencyOffset";
    inline int frequencyOffsetMin = -10000;
    inline int frequencyOffsetMax = 10000;
    inline int frequencyOffsetDefault = 0;

    enum class PitchUpdateStrategy { SampleAccurate, Periodic };

    inline PitchUpdateStrategy pitchUpdateStrategy = PitchUpdateStrategy::SampleAccurate;
    inline int pitchRetunePeriodSamples = 64; // Periodic only; independent of host buffer size

    inline bool frequencyOffsetAliasingEnabled = false; // true: let harmonics with non-positive frequency
                                                          // fold back and play at their positive mirror instead

}
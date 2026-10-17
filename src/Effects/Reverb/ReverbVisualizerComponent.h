/*
  ==============================================================================

    ReverbVisualizerComponent.h
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectVisualizerComponent.h"

//==============================================================================
/** The reflections as vertical lines over the first 200 ms, then the tail's level curve in dB to 1.5 x Decay; in Gated and Reverse, the tap gains across the length. */
class ReverbVisualizerComponent final : public EffectVisualizerComponent
{
public:
    using EffectVisualizerComponent::EffectVisualizerComponent;

protected:
    /** The left third holds the reflections behind the pre-delay, the rest the tail from 0 to -60 dB; Gated and Reverse draw their 48 tap gains instead. */
    void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) override;
};

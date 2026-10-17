/*
  ==============================================================================

    FilterVisualizerComponent.h
    Created: 17 Oct 2026 4:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectVisualizerComponent.h"

//==============================================================================
/** The Filter's response, 20 Hz .. 20 kHz on a log axis and -36 .. +24 dB, from its base values; two curves when Spread is not 0. */
class FilterVisualizerComponent final : public EffectVisualizerComponent
{
public:
    using EffectVisualizerComponent::EffectVisualizerComponent;

protected:
    /** The 0 dB line in the grid colour, then 128 points per curve. */
    void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) override;
};

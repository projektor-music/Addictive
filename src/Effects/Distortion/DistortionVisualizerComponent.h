/*
  ==============================================================================

    DistortionVisualizerComponent.h
    Created: 17 Oct 2026 1:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectVisualizerComponent.h"

//==============================================================================
/** The current mode's static curve of (input + Bias) x Drive over input -1..1, blended with the input by Mix, output -1.2..1.2, unity diagonal in grid colour. */
class DistortionVisualizerComponent final : public EffectVisualizerComponent
{
public:
    using EffectVisualizerComponent::EffectVisualizerComponent;

protected:
    /** The diagonal, then 128 points of the curve. */
    void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) override;
};

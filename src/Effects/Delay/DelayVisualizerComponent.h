/*
  ==============================================================================

    DelayVisualizerComponent.h
    Created: 17 Oct 2026 5:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectVisualizerComponent.h"

//==============================================================================
/** The repeats as a timeline on the Time knob's Milliseconds curve: left above the centre line, right below, each bar's height its level, up to eight repeats or 5 s, drawn as triangles whose tails grow with Diffusion in Diffuse. */
class DelayVisualizerComponent final : public EffectVisualizerComponent
{
public:
    using EffectVisualizerComponent::EffectVisualizerComponent;

protected:
    /** The centre line in the grid colour, then one bar or triangle per repeat from DelayCore::repeatLevels(), repeatTimes() and repeatSmearSeconds(). */
    void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) override;
};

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
/** The dry signal at the far left and the repeats spaced out from it on a linear axis as long as the time mode's longest Time: left above the centre line, right below, each bar Mix x its level tall, down to -60 dB or 512 repeats, as triangles in Diffuse, with the time in the top-right corner. */
class DelayVisualizerComponent final : public EffectVisualizerComponent
{
public:
    using EffectVisualizerComponent::EffectVisualizerComponent;

protected:
    /** The centre line, the dry line, one bar or triangle per repeat from DelayCore::repeatLevels(), repeatTimes() and repeatSmearSeconds(), then the time label. */
    void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) override;
};

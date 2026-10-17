/*
  ==============================================================================

    ChorusVisualizerComponent.h
    Created: 17 Oct 2026 3:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectVisualizerComponent.h"

//==============================================================================
/** Each voice's delay across one LFO cycle (x phase 0..1, y 0..the largest delay drawn), coloured by pan: left voices dimmer, right brighter. */
class ChorusVisualizerComponent final : public EffectVisualizerComponent
{
public:
    using EffectVisualizerComponent::EffectVisualizerComponent;

protected:
    /** 64 points per voice, from ChorusCore::voiceDelayMs(). */
    void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) override;
};

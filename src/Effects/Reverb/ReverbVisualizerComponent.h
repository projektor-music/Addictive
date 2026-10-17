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
/** One full-width impulse response from 0 to -60 dB on a 0 - 30 s axis skewed so 2 s sits at mid-width: the tail as dense grey ticks along its envelope, the early reflections as accent ticks over it. */
class ReverbVisualizerComponent final : public EffectVisualizerComponent
{
public:
    using EffectVisualizerComponent::EffectVisualizerComponent;

    /** Where `ms` after onset sits across `width`: 0 - 30 s, skewed so 2 s lands at mid-width like the Decay knob's centre. */
    [[nodiscard]] static float xForMs(float ms, float width) noexcept;

protected:
    /** The tail from ReverbCore::tailLevel() behind the pre-delay, then both channels' ReverbCore::erTap() reflections over it; Gated and Reverse draw through the same tail. */
    void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) override;
};

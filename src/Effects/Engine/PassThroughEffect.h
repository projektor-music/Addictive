/*
  ==============================================================================

    PassThroughEffect.h
    Created: 17 Oct 2026 1:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Engine/EffectProcessor.h"

//==============================================================================
/** Leaves its input untouched: Audio In, Audio Out, and every effect type with no processor of its own yet. */
class PassThroughEffect final : public EffectProcessor
{
public:
    using EffectProcessor::EffectProcessor;

protected:
    void prepareEffect(double, int) override {}
    void processEffect(juce::AudioBuffer<float>&) override {}
};

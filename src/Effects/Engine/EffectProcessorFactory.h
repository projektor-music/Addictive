/*
  ==============================================================================

    EffectProcessorFactory.h
    Created: 17 Oct 2026 1:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Engine/EffectContext.h"
#include "Effects/Engine/EffectProcessor.h"

#include <memory>

//==============================================================================
/** Builds `slot`'s processor for its type; PassThroughEffect for every type with no processor of its own yet. Message thread. */
class EffectProcessorFactory
{
public:
    /** Nothing to construct: this type is a named scope for one function, not an object. */
    EffectProcessorFactory() = delete;

    /** `slot`'s processor; `context` must outlive it. */
    [[nodiscard]] static std::unique_ptr<EffectProcessor> create(int slot, EffectContext& context);
};

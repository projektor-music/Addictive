/*
  ==============================================================================

    EffectContext.h
    Created: 17 Oct 2026 1:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Timing/TempoSource.h"
#include "Modulation/ModulationRouter.h"

#include <atomic>

//==============================================================================
/** What every effect processor reads besides its own parameters; every reference outlives the engine. */
struct EffectContext
{
    ModulationRouter& router;
    DomainStateRegistry& domainState;
    /** The delay's Synced time reads getBpmOrFallback(). */
    const TempoSource& tempo;
    /** The filter's key tracking reads it. */
    const std::atomic<int>& lastNote;
};

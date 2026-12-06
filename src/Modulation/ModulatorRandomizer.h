/*
  ==============================================================================

    ModulatorRandomizer.h
    Created: 6 Dec 2026 9:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================
/** The Randomization folder's Randomize and Vary on one modulator card. Message thread only. */
class ModulatorRandomizer final
{
public:
    /** Nothing to construct: this type is a named scope for shared functions, not an object. */
    ModulatorRandomizer() = delete;

    /** Draws an LFO's rate, division and curve, an envelope's eight parameters (the Amp Env's included), or a Mod Wheel's curve; trigger, timebase, grid, snap and the wheel's position stay. */
    static void randomize(ModulationSourceId source, ParameterRegistry& parameters, DomainStateRegistry& domainState, juce::Random& random);

    /** Moves what randomize() draws by up to `amount`, 0..1, of its travel, an LFO's division staying. */
    static void vary(ModulationSourceId source, float amount, ParameterRegistry& parameters, DomainStateRegistry& domainState,
                     juce::Random& random);

    /** Runs Randomize or a Vary leaf on `source`, returning false for any other id. */
    static bool perform(const juce::String& id, ModulationSourceId source, ParameterRegistry& parameters,
                        DomainStateRegistry& domainState, juce::Random& random);
};

/*
  ==============================================================================

    CurveRandomizer.h
    Created: 6 Dec 2026 8:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"

//==============================================================================
/** Draws and nudges the drawable curve held in a curve entry, for every Randomize and Vary that owns a curve. Message thread only. */
class CurveRandomizer final
{
public:
    /** Nothing to construct: this type is a named scope for shared functions, not an object. */
    CurveRandomizer() = delete;

    /** The fewest and most points a drawn curve holds, endpoints included, the most also capped by its entry. */
    static constexpr int fewestPoints = 2, mostPoints = 8;

    /** Replaces the curve in `handle` with fewestPoints..mostPoints points at random positions and values, each segment at a random bend. */
    static void randomize(DomainStateRegistry& domainState, DomainStateRegistry::Handle handle, juce::Random& random);

    /** Moves every point of the curve in `handle` and every bend by up to `amount`, 0..1, either way, clamped as DrawableCurve clamps. */
    static void vary(DomainStateRegistry& domainState, DomainStateRegistry::Handle handle, float amount, juce::Random& random);
};

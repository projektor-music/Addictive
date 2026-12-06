/*
  ==============================================================================

    OvertoneRandomizer.h
    Created: 6 Dec 2026 8:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterRegistry.h"

//==============================================================================
/** The Randomization folder's Randomize and Vary on one Overtone generator: its harmonics, its locked card and its occupied inserts. Message thread only. */
class OvertoneRandomizer final
{
public:
    /** Nothing to construct: this type is a named scope for shared functions, not an object. */
    OvertoneRandomizer() = delete;

    /** The shallowest and steepest spectral slope Randomize draws, as the power 1/n is raised to; 1 is a saw. */
    static constexpr float slopeMin = 0.5f, slopeMax = 2.0f;

    /** How far below its slope a drawn harmonic may land, as the lowest fraction of it. */
    static constexpr float jitterFloor = 0.25f;

    /** The highest per-roll chance of silencing each harmonic above the first. */
    static constexpr float gapChanceMax = 0.5f;

    /** Draws harmonic levels and phases, the locked card's Phase, Phase Randomization and Harmonic Count, and every occupied block's depths, parameters, options and Remap curve; pitch, scale, output, ratios and the chain's layout stay. */
    static void randomize(int generator, ParameterRegistry& parameters, DomainStateRegistry& domainState, juce::Random& random);

    /** Moves what randomize() draws by up to `amount`, 0..1: a level in proportion to itself, a phase wrapping, the options staying. */
    static void vary(int generator, float amount, ParameterRegistry& parameters, DomainStateRegistry& domainState, juce::Random& random);

    /** Runs Randomize or a Vary leaf on `generator`, returning false for any other id, Random Preset included. */
    static bool perform(const juce::String& id, int generator, ParameterRegistry& parameters, DomainStateRegistry& domainState,
                        juce::Random& random);
};

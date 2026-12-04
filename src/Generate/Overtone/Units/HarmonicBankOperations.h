/*
  ==============================================================================

    HarmonicBankOperations.h
    Created: 4 Dec 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>

#include "Core/Util/Constants.h"

//==============================================================================
/**
    The whole-bank edits the harmonic editor's right-click menu offers, as pure functions over one
    bank's 512 values.

    Pure so the editor stays a thin caller: it reads a bank out of domain state, hands it here, and
    writes the result back, so every operation means the same thing whichever surface asks for it.
*/
namespace HarmonicBankOperations
{
    /** Which of the editor's two banks the values belong to, since a saw or square series is a different set of numbers in each. */
    enum class Bank { Volume, Phase };

    /** Every operation either bank's menu can apply; HarmonicBankOperations::isOffered() says which bank offers which. */
    enum class Operation
    {
        ClearAll,
        ClearLower,
        ClearHigher,
        Saw,
        Square,
        RandomGaps,
        ProgressiveFade,
        RandomizeAll,
        RandomizeLower,
        RandomizeHigher,
        RandomizeSawAll,
        RandomizeSawLower,
        RandomizeSawHigher,
        RandomizeRandomBins,
        OctaveUp,
        OctaveDown,
        Repeat,
        ExcludeEven,
        ExcludeOdd
    };

    /** One bank's values, element 0 being the fundamental: volumes as 0..1 gains, phases as 0..1 fractions of a cycle. */
    using Values = std::array<float, Constants::harmonicAmount>;

    /** The volume of harmonic element `element` in a square wave whose peak matches the default saw's. */
    [[nodiscard]] float squareVolume(int element);

    /** Whether `bank`'s menu offers `operation`; apply() itself accepts every pairing. */
    [[nodiscard]] bool isOffered(Operation operation, Bank bank);

    /**
        Rewrites `values` in place by `operation`; a cleared bin holds 0 in either bank, silence for a volume and zero phase for a phase.

        `clicked` is the 0-based bin the menu was opened on: Lower means the bins below it, Higher the
        bins above it, and Repeat tiles bins 0 to `clicked` over every bin above. `soundingCount` is how
        many harmonics sound, which is the span the progressive fade runs over. Random operations draw
        from `random`, so a seeded generator gives a repeatable result. Every written value stays in 0..1.
    */
    void apply(Operation operation, Bank bank, Values& values, int clicked, int soundingCount, juce::Random& random);
}

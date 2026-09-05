/*
  ==============================================================================

    StubHarmonicInsert.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Generate/Overtone/Inserts/HarmonicInsert.h"

//==============================================================================
/**
    A test-only harmonic effect, so the chain walk can be exercised before any real effect exists.

    **It is never registered in the library and never ships.** The remap insert is the one effect
    that does, and it arrives later; this exists purely so the walk's ordering, skipping and
    composition rules can be tested against something rather than against nothing.

    Its operation is deliberately **non-commutative**: it multiplies then adds, so running two of
    these in the other order gives a different answer. That is the whole reason it is shaped this
    way -- a commuting stub would let a chain walk that processes blocks in block order instead of
    in chain order pass every ordering test.

    It is also deliberately depth-INDEPENDENT once it runs: the amount is whatever it was
    constructed with, regardless of what depth it is given. The chain walk owns the zero-depth skip,
    and a stub that faded itself out would hide a walk that had stopped skipping.

    Threading: apply() honours the base class's real-time contract -- no allocation, no locking --
    so a test may call it on any thread the engine would.
*/
class StubHarmonicInsert : public HarmonicInsert
{
public:
    /**
        @param scaleBy what every value is multiplied by.
        @param thenAdd what is added afterwards, which is what makes two of these non-commuting.
        @param targets which targets this stub claims to reach; all three by default.
    */
    StubHarmonicInsert(const float scaleBy, const float thenAdd,
                       const InsertTargets targets = { true, true, true })
        : scale(scaleBy), offset(thenAdd), reachable(targets)
    {
    }

    /** @see HarmonicInsert::supportedTargets */
    [[nodiscard]] InsertTargets supportedTargets() const override { return reachable; }

    /** @see HarmonicInsert::parameterNames */
    [[nodiscard]] juce::StringArray parameterNames() const override { return {}; }

    /**
        Multiplies then adds, on every target this stub claims, for every harmonic.

        @param arrays the three harmonic arrays, transformed in place.
        @param depths ignored deliberately; see this class's own description.
        @param params ignored deliberately; the stub has no controls of its own.
    */
    void apply(CookedArrays& arrays, const InsertDepths& depths,
               const InsertParams& params) const noexcept override
    {
        juce::ignoreUnused(depths, params);

        for (int h = 0; h < Constants::harmonicAmount; ++h)
        {
            if (reachable.volume)
                arrays.volumes[h] = arrays.volumes[h] * scale + offset;

            if (reachable.phase)
                arrays.phases[h] = arrays.phases[h] * scale + offset;

            if (reachable.ratio)
                arrays.ratios[h] = arrays.ratios[h] * scale + offset;
        }
    }

private:
    float scale;
    float offset;
    InsertTargets reachable;
};

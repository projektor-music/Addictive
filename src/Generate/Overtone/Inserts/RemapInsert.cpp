/*
  ==============================================================================

    RemapInsert.cpp
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "RemapInsert.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Util/Constants.h"

// Reached for exactly one thing: wrappedPhaseCycles(). An effect otherwise knows nothing about the
// engine, and this include sits in the .cpp so the interface still does not. Duplicating four lines
// of phase arithmetic was the alternative, and it is the worse one -- that rule decides whether a
// patch renders the samples it always did, and every recorded null baseline was made with THIS
// implementation of it. Two copies that merely ought to agree is the shape of bug this codebase
// keeps a single implementation of shared arithmetic to avoid.
#include "Generate/Overtone/OvertoneEngine.h"

#include <cmath>

//==============================================================================

namespace
{
    /**
        One over the log of the harmonic count, so the axis mapping is a multiply rather than a
        second logarithm.

        A namespace-scope constant rather than a function-local static, because a function-local one
        carries a thread-safe-initialisation guard that would be tested on every one of the 512 calls
        a cook makes. Initialised before main; nothing reads it during static initialisation.
    */
    const float curveAxisScale = 1.0f / std::log2((float) Constants::harmonicAmount);

    /**
        `from` moved `amount` of the way towards `to`.

        Written out rather than taken from juce::jmap so the exactness at both ends is visible: at
        amount 0 the second term is a literal zero, so the result is `from` bit for bit -- which is
        what several of this effect's contracts rest on.
    */
    float lerp(const float from, const float to, const float amount) noexcept
    {
        return from + (to - from) * amount;
    }

}

//==============================================================================

RemapInsert::RemapInsert(const DomainStateRegistry& domainState, const int block)
    : state(domainState), curveHandle(domainState.resolve(DomainStateConfigs::insertCurveID(block)))
{
    jassert(curveHandle.isValid());
}

juce::String RemapInsert::displayName()
{
    return "Remap";
}

InsertDescription RemapInsert::describe()
{
    InsertDescription description;

    description.name = displayName();
    description.targets = { true, true, true };
    description.hasExpandedEditor = true;

    // Left empty on purpose. The curve IS this effect's control, so none of the block's five generic
    // parameters is claimed -- and a name here would put a depth-shaped control on the compact face
    // that drives nothing.
    description.parameterNames = {};

    return description;
}

float RemapInsert::harmonicToCurvePosition(const int element) noexcept
{
    return std::log2(1.0f + (float) element) * curveAxisScale;
}

float RemapInsert::ratioMultiplier(const float curveValue) noexcept
{
    // exp2 rather than pow, because exp2(0) is exactly 1 and a curve drawn flat through the middle of
    // the editor has to leave the harmonic series bit-identical.
    return std::exp2(2.0f * juce::jlimit(0.0f, 1.0f, curveValue) - 1.0f);
}

float RemapInsert::remappedVolume(const float volume, const float curveValue,
                                  const float depth) noexcept
{
    return lerp(volume, volume * curveValue, depth);
}

float RemapInsert::remappedPhase(const float phase, const float curveValue,
                                 const float depth) noexcept
{
    return OvertoneEngine::wrappedPhaseCycles(lerp(phase, phase + curveValue, depth));
}

float RemapInsert::remappedRatio(const float ratio, const float curveValue,
                                 const float depth) noexcept
{
    return lerp(ratio, ratio * ratioMultiplier(curveValue), depth);
}

void RemapInsert::apply(CookedArrays& arrays, const InsertDepths& depths,
                        const InsertParams& params) const noexcept
{
    juce::ignoreUnused(params);

    // Read once per call rather than held as a member, because the curve is live state an editor and
    // a preset load both rewrite. It is 48 relaxed atomic loads and a repair pass -- no allocation,
    // and the cook runs at most once per block.
    RemapCurve curve;
    curve.readFrom(state, curveHandle);

    // Hoisted out of the loop, and not merely for speed: a target at exactly zero depth is SKIPPED
    // rather than lerped by zero, which is what makes its array come back bit-identical. The walk
    // only skips a block when all three are zero, so an effect driving one target still runs over the
    // other two arrays and must leave them untouched to the bit.
    const bool drivesVolume = depths.volume != 0.0f;
    const bool drivesPhase  = depths.phase != 0.0f;
    const bool drivesRatio  = depths.ratio != 0.0f;

    if (! (drivesVolume || drivesPhase || drivesRatio))
        return;

    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        const auto index = (size_t) h;

        // One curve read per harmonic, shared by all three targets. They read the same position by
        // definition -- it is one curve over one axis, not three.
        const float curveValue = curve.valueAt(harmonicToCurvePosition(h));

        if (drivesVolume)
            arrays.volumes[index] = remappedVolume(arrays.volumes[index], curveValue, depths.volume);

        if (drivesPhase)
            arrays.phases[index] = remappedPhase(arrays.phases[index], curveValue, depths.phase);

        if (drivesRatio)
            arrays.ratios[index] = remappedRatio(arrays.ratios[index], curveValue, depths.ratio);
    }
}

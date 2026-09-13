/*
  ==============================================================================

    ModulatedRead.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <atomic>

//==============================================================================
/**
    One consumer's cached route to a modulated value: where the base lives, where the resolved value
    lives, and whether anything is driving it.

    Cached once and held forever, exactly like the std::atomic<float>* pointers OvertoneEngine already
    keeps -- every address here is fixed for the router's lifetime, so nothing has to be re-resolved
    when an assignment is created or removed.

    **The branch is deliberate and is the cheap half of the design.** An unmodulated target costs one
    relaxed load and one predictable compare, which is what keeps the cost of the router proportional
    to what is actually assigned rather than to how many targets exist.

    Threading: audio-thread safe. Every field is either an atomic or a pointer into storage the router
    allocates once in prepare() and never resizes.
*/
struct ModulatedRead
{
    /** The unmodulated value, in the target's own plain units. Never null on a resolved read. */
    const std::atomic<float>* base = nullptr;

    /** This target's resolved row, maxVoices + 1 wide. Meaningful only while `assignments` is above zero. */
    const float* resolved = nullptr;

    /** How many live assignments drive this target. Zero means read `base`. */
    const std::atomic<int>* assignments = nullptr;

    /**
        The value `voice` should use this chunk, in the target's plain units.

        @param voice a voice index in 0..maxVoices-1, or ModulationRouter::voicelessIndex for a
                     consumer that has no voice -- which reads the last-triggered voice's value.
    */
    [[nodiscard]] float valueFor(int voice) const noexcept;
};

//==============================================================================

inline float ModulatedRead::valueFor(const int voice) const noexcept
{
    // A read that was never resolved -- a default-constructed one, or one for a target the router has
    // no binding for yet -- answers zero rather than faulting. The compare is on a pointer that is
    // fixed for the object's life, so it costs a perfectly predicted branch and nothing else.
    if (base == nullptr)
        return 0.0f;

    if (assignments->load(std::memory_order_relaxed) == 0)
        return base->load(std::memory_order_relaxed);

    return resolved[voice];
}

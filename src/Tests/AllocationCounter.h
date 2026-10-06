/*
  ==============================================================================

    AllocationCounter.h
    Created: 19 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <atomic>

//==============================================================================
/**
    Counts heap allocations inside a scope, so a test can assert that a real-time path performs
    none.

    The measurement is a count rather than a duration on purpose: the unit tests run in a Debug build,
    so any wall-clock figure it produced would describe unoptimised code and would not be
    comparable to anything a user hears. A count is build-independent, is exactly the claim being
    made, and keeps working as a permanent regression guard.

    How it works: the test target replaces the global operator new/delete (see
    AllocationCounter.cpp), and that replacement increments `count` whenever `enabled` is set.
    Replacement is image-wide at link time, so allocations inside JUCE and inside the plugin's own
    shared code are counted too, not just ones written in a test.

    Threading: `count` is process-wide, not per-thread. Any other thread allocating while a
    ScopedCounter is alive is counted as well. Nothing in the unit-test suite opens an audio
    device or starts a timer, so in practice the calling thread is the only one allocating -- but
    a stray count is possible, and it can only ever cause a false failure, never a false pass.

    Deliberately not handled: over-aligned allocation is counted only on MSVC. See
    AllocationCounter.cpp.
*/
namespace AllocationCounting
{
    /**
        Whether the replaced operator new is currently counting.

        Constant-initialised, so it is already false before any dynamic initialisation runs and
        operator new can read it safely from the very first allocation in the process. Set it
        through ScopedCounter rather than directly -- writing it by hand leaves counting switched
        on for the rest of the run.
    */
    inline std::atomic<bool> enabled { false };

    /** Allocations seen since the active ScopedCounter was constructed. Read via getCount(). */
    inline std::atomic<int> count { 0 };

    /**
        Switches counting on for the lifetime of the object, and off again on destruction.

        Construction zeroes the count, so each scope measures only itself. Counters do not nest
        meaningfully: an inner one resets the outer one's total and switches counting off when it
        leaves, so use exactly one at a time.

        Keep the scope as small as the thing being measured. Anything else inside it is counted
        too -- in particular juce::UnitTest's own expect/expectEquals build juce::Strings, so read
        getCount() into a local inside the scope and assert on that local outside it.
    */
    class ScopedCounter
    {
    public:
        /** Zeroes the count and starts counting on all threads. */
        ScopedCounter()
        {
            count.store(0, std::memory_order_relaxed);
            enabled.store(true, std::memory_order_relaxed);
        }

        /** Stops counting. The total is no longer readable once this object is gone. */
        ~ScopedCounter()
        {
            enabled.store(false, std::memory_order_relaxed);
        }

        /** Allocations counted so far in this scope. Reading it does not itself allocate. */
        int getCount() const { return count.load(std::memory_order_relaxed); }

        /** Not copyable: a copy's destructor would switch counting off while the original is live. */
        ScopedCounter(const ScopedCounter&) = delete;

        /** Not assignable, for the same reason the copy constructor is deleted. */
        ScopedCounter& operator= (const ScopedCounter&) = delete;
    };
}

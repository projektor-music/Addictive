/*
  ==============================================================================

    TempoSource.h
    Created: 24 Aug 2026 9:18:40pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <atomic>

//==============================================================================
/**
    Caches the host's tempo on the audio thread so any other thread can read it safely.

    This is the plugin's first audio-thread-to-message-thread data path, and it exists because
    JUCE permits AudioProcessor::getPlayHead() to be dereferenced only from processBlock().
    Note-value input ("1/8", "1/4T") is parsed on the message thread and needs a BPM, so the
    tempo has to be carried across that boundary rather than fetched where it is wanted.

    Threading: setFromPlayHead() is audio-thread only; getBpmOrFallback() is callable from any
    thread. Both are allocation-free and lock-free.

    Ownership & lifetime: a plain value-semantics holder with no owner of its own. Whatever
    holds one must outlive everything that captured a reference to it.

    Deliberately not handled: time signature, transport position, and playing/recording state.
    Note values are absolute durations rather than bar-relative ones, so a whole note is four
    beats in 3/4 as much as in 4/4, and nothing here needs to know the meter.
*/
class TempoSource
{
public:
    /** The tempo assumed when the host reports none -- standalone, or a host that does not provide it. */
    static constexpr double fallbackBpm = 120.0;

    /**
        Caches the host's current tempo.

        **Audio thread only** -- it dereferences the playhead, which JUCE permits only from
        processBlock(). Allocation-free and lock-free. A null playhead, a host reporting no
        position at all, or a position carrying no BPM all leave the previously cached value
        untouched rather than resetting it, so a host that stops reporting mid-session does not
        drop the tempo back to the fallback.

        @param playHead the processor's playhead, which may be null.
    */
    void setFromPlayHead(juce::AudioPlayHead* playHead) noexcept;

    /**
        The last cached tempo in BPM, or fallbackBpm if none has ever been seen.

        Callable from any thread. Never returns zero or a negative value, so a caller may divide
        by it without a guard.
    */
    [[nodiscard]] double getBpmOrFallback() const noexcept;

private:
    // Zero means "no valid tempo has ever arrived", which is why the getter has a fallback rather
    // than this field having a default of 120 -- a real 120 and a never-set 120 would be
    // indistinguishable, and a test could not tell them apart.
    std::atomic<double> bpm { 0.0 };
};

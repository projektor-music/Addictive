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
    Caches the host's tempo and transport on the audio thread so any other thread can read them safely.

    This is the plugin's first audio-thread-to-message-thread data path, and it exists because
    JUCE permits AudioProcessor::getPlayHead() to be dereferenced only from processBlock().
    Note-value input ("1/8", "1/4T") is parsed on the message thread and needs a BPM, so the
    tempo has to be carried across that boundary rather than fetched where it is wanted.

    Threading: setFromPlayHead() and setFixedTransport() are the only writers; every getter is
    callable from any thread. All of them are allocation-free and lock-free.

    Ownership & lifetime: a plain value-semantics holder with no owner of its own. Whatever
    holds one must outlive everything that captured a reference to it.

    Deliberately not handled: time signature, and recording state. Note values are absolute
    durations rather than bar-relative ones, so a whole note is four beats in 3/4 as much as in
    4/4, and nothing here needs to know the meter. Transport position and play state WERE on that
    list until a host-synced modulator needed a bar position to lock its phase to.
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

        Does nothing at all once setFixedTransport() has been called, so a harness driving the render
        itself cannot have its transport overwritten by a stray playhead.

        @param playHead the processor's playhead, which may be null.
    */
    void setFromPlayHead(juce::AudioPlayHead* playHead) noexcept;

    /**
        Overrides the cached transport, for a harness with no host.

        Exists because a transport-locked modulator cannot be null-tested otherwise: the render needs
        a bar position and an offline runner has no playhead to read one from. It latches -- once
        called, setFromPlayHead() is inert for the rest of this object's life, so the two cannot fight
        over the same three values.

        Message thread, before the render starts or between blocks. The latch makes repeated calls
        safe, and a harness rendering a transport-locked modulator needs the position to move.

        @param bpm         the tempo to report. A non-positive value leaves the tempo alone, which is
                           the rule the playhead path already follows.
        @param ppqPosition the position to report, in quarter notes.
        @param playing     what isTransportPlaying() should answer.
    */
    void setFixedTransport(double bpm, double ppqPosition, bool playing) noexcept;

    /**
        The last cached tempo in BPM, or fallbackBpm if none has ever been seen.

        Callable from any thread. Never returns zero or a negative value, so a caller may divide
        by it without a guard.
    */
    [[nodiscard]] double getBpmOrFallback() const noexcept;

    /**
        The last cached transport position, in quarter notes from the timeline's origin.

        Zero when no host has ever reported one, which is also a legitimate real position -- use
        isTransportPlaying() to tell a stopped transport from one sitting at the start.

        Callable from any thread.
    */
    [[nodiscard]] double getPpqPosition() const noexcept;

    /** Whether the host reported the transport running at the last cached position. Any thread. */
    [[nodiscard]] bool isTransportPlaying() const noexcept;

private:
    // Zero means "no valid tempo has ever arrived", which is why the getter has a fallback rather
    // than this field having a default of 120 -- a real 120 and a never-set 120 would be
    // indistinguishable, and a test could not tell them apart.
    std::atomic<double> bpm { 0.0 };

    // Zero is a real position here, unlike the tempo above -- a timeline starts at zero -- so there
    // is no sentinel and no fallback. A caller that needs to tell "at the start" from "never
    // reported" asks isTransportPlaying() instead.
    std::atomic<double> ppqPosition { 0.0 };

    std::atomic<bool> playing { false };

    // Latched rather than a mode the caller can leave, because the only thing that sets it is a
    // harness that owns the whole render: there is no situation in which control should go back to a
    // playhead part-way through one.
    std::atomic<bool> transportIsFixed { false };
};

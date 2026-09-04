/*
  ==============================================================================

    WaveformTrigger.h
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

//==============================================================================
/**
    Decides where in a buffer of recent audio a trace should start, so successive frames of the same
    steady signal are drawn at the same phase instead of sliding.

    Headless by design, and for the same reason `WaveformReconstruction` is: the design record says
    only the computed waveform view is screenshot-testable, so a measured view's correctness has to
    come from unit tests or from nowhere. A pure function over a buffer is testable; the same logic
    inside a timer-driven component is not.

    **The hysteresis is the whole design, not a refinement of it.** A naive rising-zero-crossing
    search is the textbook answer and is useless here: an additive patch with 512 partials crosses
    zero many times per cycle, so the search latches onto whichever high harmonic happened to cross
    last and the trace jitters exactly as badly as with no trigger at all. Requiring the signal to
    have fallen below a negative band before a crossing counts is what makes a high harmonic's wiggle
    fail to re-trigger.

    **The band is a fraction of the buffer's own peak, never an authored absolute.** A fixed
    threshold is correct at exactly one level: too high and a quiet patch never arms, too low and it
    stops rejecting harmonics. The fraction itself is authored on the calling view's config, since
    how much hysteresis a given signal wants is a tuning decision rather than a fact about the
    algorithm.

    **What it does NOT do is find a period.** The trace's length is chosen by the user, not derived
    from the signal, because the harmonic ratio array exists precisely to allow an inharmonic series
    and the planned remap insert is what will start writing arbitrary ratios into it -- a stretched
    patch has no period for cycle detection to find. Triggering survives that unchanged: a crossing
    exists in inharmonic content even when a period does not. The trace is simply less stable there,
    which is honest rather than broken.

    Threading: pure, stateless and allocation-free. Safe from any thread, though its intended caller
    is a message-thread timer.

    Deliberately not handled: interpolation to a sub-sample crossing (the trace would still be drawn
    on sample boundaries, so it would buy sub-pixel stability nobody can see), falling-edge or
    level triggering, and any notion of "no trigger found" reaching the caller -- see the fallback.
*/
class WaveformTrigger
{
public:
    /** Nothing to construct: this type is a named scope for shared analysis, not an object. */
    WaveformTrigger() = delete;

    /**
        The index in `samples` a trace of `windowLength` should start at.

        Returns the newest qualifying rising crossing that still leaves a full window ahead of it, so
        the trace shows the most recent audio that can be drawn stably.

        **A buffer with no qualifying crossing is not a failure.** Silence and a DC offset both have
        none, and the answer is the newest valid start -- an untriggered trace of the right audio,
        rather than a refusal to draw. There is deliberately no way for a caller to tell the two
        apart: a view that drew differently for "untriggered" would be showing the user an internal
        state they cannot act on.

        Returns **-1** only when the request cannot be served at all: a null buffer, a non-positive
        length, or a window longer than the buffer. That is a caller error rather than a signal
        condition, and it is distinct from the fallback above precisely so it cannot be mistaken for
        one. The result is otherwise always in `0 .. numSamples - windowLength`, so a caller may read
        `windowLength` samples from it without a further bounds check.

        Units: all indices are samples. Nothing here knows a sample rate.

        @param samples            The recent-history buffer to search, oldest sample first.
        @param numSamples         How many samples `samples` holds.
        @param windowLength       How many samples the trace will draw, starting at the result.
        @param hysteresisFraction How far below zero the signal must fall to re-arm, as a fraction of
                                  the buffer's peak magnitude. Clamped to 0..1. Zero disables the
                                  hysteresis and reduces this to the naive crossing search, which is
                                  useful for demonstrating why the band exists and for nothing else.
        @returns                  A start index, or -1 if the request cannot be served.
    */
    [[nodiscard]] static int findStart(const float* samples, int numSamples, int windowLength,
                                       float hysteresisFraction) noexcept;
};

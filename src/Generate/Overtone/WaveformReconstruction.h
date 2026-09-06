/*
  ==============================================================================

    WaveformReconstruction.h
    Created: 28 Aug 2026 11:33:21pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Util/Constants.h"

//==============================================================================
/**
    Turns a pair of harmonic arrays into one cycle of the waveform they describe.

    This is the numerical half of the waveform display, kept entirely free of graphics so that
    the drawn trace and the sound cannot be produced by two different pieces of arithmetic. The
    component that paints the trace samples nothing but `reconstruct()`, in the same way the
    envelope graph samples nothing but the envelope's own bend function.

    It is a display path, not an audio path. Nothing here is called from the audio thread, and
    nothing here is what the engine runs -- the engine synthesizes a harmonic per sample from a
    two-pole recurrence, while this produces a whole cycle at once by inverse transform. The two
    agree on the waveform because they agree on the same definition of a partial: harmonic h
    contributes `volume * sin(2*pi * (h * n/N + phase))`, with phase expressed as a fraction of a
    cycle rather than in radians.

    Units and ranges: volumes are amplitudes in 0..1, phases are cycle fractions in 0..1, and the
    result is in amplitude units with no normalization applied -- 512 partials at the default saw's
    levels peak well above 1, and deciding what to do about that belongs to whatever draws it.

    The axis is phase, not time. One `Cycle` is one period of the waveform however fast it is
    played, so there is no sample rate here, no fundamental frequency, and consequently no
    aliasing question and no Nyquist limit to enforce.

    Deliberately not handled: the harmonic **ratio** array. A partial goes into the transform at
    the bin its index names, and a bin is an integer position, so a partial sitting at a
    non-integer multiple of the fundamental has nowhere to go.

    **The remap insert's ratio target writes exactly such a ratio, so this picture is knowingly
    wrong whenever one is placed and driven -- and there is deliberately no indicator saying so.**
    That is a decision, not an oversight, and it is worth reading before "fixing" it: the
    alternative was offered and declined. Replacing the inverse transform with direct recurrence
    summation would be exact for any ratio and costs roughly 1.05 M multiply-adds per
    reconstruction, which is why it was not taken for a display path.

    What stays exact is the MEASURED waveform view, because it measures the engine's real output
    rather than recomputing what the arrays describe. A user who wants the truth under ratio
    remapping has it; this view is the cheap picture, and under an unremapped ratio array -- which
    is every patch that has not placed a remap -- it remains exact.
*/
class WaveformReconstruction
{
public:
    /** Nothing to construct: this type is a named scope for shared arithmetic, not an object. */
    WaveformReconstruction() = delete;

    /**
        How many samples one reconstructed cycle holds, and the size of the transform behind it.

        Order 11 (2048 points), not order 10, and the extra octave is load-bearing. A real-only
        inverse transform builds the negative half of its spectrum by conjugating the positive
        half, which means the bin at exactly half the transform size is conjugated with itself
        and can carry no imaginary part. With 512 harmonics a 1024-point transform would put the
        topmost partial on precisely that bin, and harmonic 512 would silently lose its phase. At
        2048 every bin from 1 to 512 sits well below the self-conjugate bin at 1024.
    */
    static constexpr int fftOrder = 11;
    static constexpr int cycleSamples = 1 << fftOrder;

    /** One complete cycle on a phase axis, evenly sampled from the start of the period. */
    using Cycle = std::array<float, cycleSamples>;

    /** A per-harmonic value for every harmonic the plugin has, element e being the (e+1)th. */
    using HarmonicArray = std::array<float, Constants::harmonicAmount>;

    /**
        One cycle of the waveform the given volume and phase arrays describe.

        Allocation-free and reentrant: it holds no state between calls and writes nothing but
        `out`, which is fully overwritten every time. It is not cheap enough to call from a
        `paint()` -- it runs a 2048-point transform -- so callers reconstruct when the arrays
        change and keep the result.

        @param volumes     Per-harmonic amplitude, 0..1. Element e is the (e+1)th partial.
        @param phases      Per-harmonic phase as a 0..1 fraction of a cycle -- not radians.
        @param activeCount How many leading elements to use; the rest are treated as silent.
                           Clamped into 0..Constants::harmonicAmount, so an out-of-range count is
                           a silent or a full spectrum rather than a read past the end.
        @param out         Filled with one complete cycle. Silence is all zeroes.
    */
    static void reconstruct(const HarmonicArray& volumes, const HarmonicArray& phases,
                            int activeCount, Cycle& out);

    /** The largest absolute sample in `cycle`, which is exactly 0 for a silent one. */
    [[nodiscard]] static float peakOf(const Cycle& cycle);
};

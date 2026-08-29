/*
  ==============================================================================

    SpectrumAnalyser.h
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <memory>
#include <vector>

//==============================================================================
/**
    Turns a block of recent audio into a smoothed magnitude spectrum in dB, one value per FFT bin.

    Headless by design, and for the same reason `WaveformTrigger` and `WaveformReconstruction` are:
    a measured view is hard to judge by eye and its correctness has to come from unit tests. A class
    that takes a buffer and hands back numbers is testable; the same arithmetic inside a
    timer-driven component is not.

    **It smooths asymmetrically -- fast attack, slow decay -- and that is what gives the view its
    character rather than being a polish step.** A raw FFT frame redrawn at 30 Hz jitters several dB
    per frame even on a perfectly steady tone, because each frame is a different window over a
    signal that is not periodic in it. Fast attack keeps a kick's spectrum legible; slow decay is
    what stops the flicker.

    *Rejected:* no smoothing, which is maximally honest and maximally twitchy. *Also rejected:*
    symmetric per-bin exponential smoothing -- one constant instead of two, and the standard answer
    -- because it must choose between smearing transients and staying twitchy, and a
    percussion-heavy use case is exactly where that choice hurts.

    **Both time constants are authored by the caller, in milliseconds, and converted here.** They
    are milliseconds rather than per-frame fractions so that changing the refresh rate cannot
    silently change the feel: a fraction that looks right at 30 Hz is twice as fast at 60. The
    conversion is a one-pole coefficient derived from the time constant and the frame interval, so
    a caller changing either gets the same perceived behaviour.

    **A separate peak-hold trace is deliberately not here.** It is the single most useful addition
    to an analyser and it is still not shipped first, because it is a second trace, a second colour
    role, a reset rule and a hold time -- none of which is needed to answer whether the tap works.

    **What it does NOT do is decide a frequency axis.** It reports the frequency of each bin and
    nothing about how those map to pixels; the log axis, its floor and its gridlines belong to the
    view. This class knows a sample rate and a transform size, and that is all.

    Threading: message thread only, driven by a view's timer. `prepare()` allocates; `process()`
    does not.

    Deliberately not handled: overlap between successive frames (each call analyses the block it is
    given, and a polled reader has no continuity to preserve), any window but Hann, phase (a
    magnitude spectrum discards it and nothing here wants it back), and a computed spectrum -- an
    Hz axis needs a fundamental, and the harmonic arrays only say "harmonic h sits at ratio x f0",
    so with no note sounding there is no horizontal position to draw a partial at. **That absence
    is a held constraint, not a gap to fill.**
*/
class SpectrumAnalyser
{
public:
    /**
        Transform size, as a power-of-two order.

        12 gives a 4096-point transform: ~11.7 Hz bins and ~85 ms of history at 48 kHz. Order 13
        would roughly halve the low-end bin spacing but smears 170 ms into one frame, which fights
        the fast-attack behaviour the smoothing exists for.
    */
    static constexpr int fftOrder = 12;

    /** Samples per transform. */
    static constexpr int fftSize = 1 << fftOrder;

    /**
        How many magnitudes a transform produces: DC through Nyquist inclusive.

        The `+ 1` is Nyquist's own bin, and keeping it is what makes getBinFrequency() map the last
        bin to exactly half the sample rate rather than one bin short of it.
    */
    static constexpr int binCount = fftSize / 2 + 1;

    SpectrumAnalyser();

    /**
        Builds the window and the transform, sizes the state, and converts both time constants into
        per-frame coefficients.

        Message thread only -- it allocates. Safe to call again to change the rate or the smoothing;
        the smoothed state is reset to the floor so a rate change cannot leave stale dB values from
        a differently-scaled spectrum.

        **Takes the smoothing here rather than in a separate setter**, and takes it in milliseconds
        rather than as per-frame fractions, so the conversion happens in one place and a caller
        cannot half-update it.

        @param sampleRate                 The rate the samples were captured at, for bin frequencies.
        @param frameIntervalMilliseconds  How often process() will be called, which is what the time
                                          constants are converted against. A view passes 1000 divided
                                          by its refresh rate.
        @param attackMilliseconds         Time constant used when a bin rises. Zero means instant.
        @param decayMilliseconds          Time constant used when a bin falls. Zero means instant.
        @param floorDb                    The dB value silence settles at, and the clamp applied to
                                          every output. Negative.
    */
    void prepare(double sampleRate, double frameIntervalMilliseconds,
                 double attackMilliseconds, double decayMilliseconds, float floorDb);

    /**
        Windows `samples`, transforms, converts to dB, and folds the result into the smoothed state.

        Message thread only, and allocation-free after prepare(). Does nothing before it.

        Expects exactly `fftSize` samples. A shorter block is zero-padded, which is a real
        measurement -- padding narrows nothing and simply analyses a quieter signal -- rather than
        an error; a longer one uses its **last** `fftSize` samples, since a spectrum of recent audio
        means the most recent.

        @param samples    The block to analyse.
        @param numSamples How many samples `samples` holds.
    */
    void process(const float* samples, int numSamples) noexcept;

    /**
        The smoothed magnitudes in dB, one per bin, clamped at the floor.

        **0 dB is a full-scale sine at a bin centre**, which is what makes the numbers mean
        something across window choices: the reference is derived from the window's own sum rather
        than authored, so changing the window cannot silently move the scale.

        Always `binCount` long, and floor-valued before the first process().
    */
    [[nodiscard]] const std::vector<float>& getMagnitudesDb() const noexcept { return smoothedDb; }

    /**
        The centre frequency of `bin`, in Hz.

        Bin 0 is DC and bin `binCount - 1` is exactly Nyquist. Returns 0 before prepare(), since
        there is no sample rate to answer with.

        @param bin The bin index, 0 to binCount - 1.
    */
    [[nodiscard]] double getBinFrequency(int bin) const noexcept;

    /** The rate passed to prepare(), or 0 before it. */
    [[nodiscard]] double getSampleRate() const noexcept { return sampleRate; }

private:
    // Held by pointer because juce::dsp::FFT has no default constructor and the order is fixed at
    // construction; prepare() may run more than once, and rebuilding is simpler than reasoning about
    // whether it needs to.
    std::unique_ptr<juce::dsp::FFT> transform;
    std::unique_ptr<juce::dsp::WindowingFunction<float>> window;

    // 2 * fftSize, as performFrequencyOnlyForwardTransform() requires -- the extra half is scratch
    // some FFT engines need, not data. Sized once in prepare() so process() allocates nothing.
    std::vector<float> scratch;

    std::vector<float> smoothedDb;

    /**
        What a magnitude is divided by before the dB conversion, so a full-scale sine reads 0 dB.

        Derived from the window's own sum rather than authored: half the sum, because a real sine's
        energy splits between its positive and negative frequency. Computing it means changing the
        window cannot silently move the whole scale by a few dB.
    */
    float magnitudeReference = 1.0f;

    double sampleRate = 0.0;
    float floor = -100.0f;

    // Per-frame one-pole coefficients in 0..1, converted from the millisecond time constants. 1 is
    // instant, which is what a zero time constant means.
    float attackCoefficient = 1.0f;
    float decayCoefficient = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectrumAnalyser)
};

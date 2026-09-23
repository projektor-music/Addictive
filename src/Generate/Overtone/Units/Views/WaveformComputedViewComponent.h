/*
  ==============================================================================

    WaveformComputedViewComponent.h
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"

#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"

#include "Generate/Overtone/WaveformReconstruction.h"

#include "WaveformViewComponent.h"
#include "WaveformComputedViewConfig.h"

//==============================================================================
/**
    One cycle of the waveform the harmonic arrays currently describe, drawn on a phase axis.

    **It is the plugin's first purely read-only view, and that is worth stating explicitly**, since
    every other component bound to state so far also edits it. It reads the harmonic volume and
    phase arrays, reconstructs, and draws. Its scale mode changes how the picture is SCALED and
    writes nothing back: there is no path from this component to the registry at all.

    **The axis is phase, not time.** One trace is one period of the waveform however fast it is
    played, so nothing here knows a sample rate, a fundamental frequency or a note. That is what
    makes it correct before a note has ever been played, and it is why this view -- alone of the
    three the display will eventually offer -- needs nothing from the audio thread.

    **What it draws is computed from the settings, not measured from the sound.** It is a preview of
    what the arrays describe, so it ignores anything applied downstream of them: the output module's
    level, mute and polarity, the amplitude envelope, and every modulator. A patch drawn at full
    height can be silent, and that is correct rather than a bug.

    **The harmonic ratio array is not honoured** -- the reconstruction places each partial at an
    integer bin. Nothing can write a non-integer ratio today, so the picture is currently exact. The
    phase rotation makes that same integer-bin assumption, so the two are exact or wrong together.

    **The picture is the COOKED spectrum rather than the drawn one.** The harmonic count silences
    every partial at or above it, the global phase rotates each surviving partial by its own ratio,
    and the randomization is drawn as the BAND the trace can move within rather than as a rotation of
    the trace itself -- a roll is drawn per note, so one line would be a lie about which one.

    **Two vertical scale modes, and the difference is what each one refuses to tell you.**
    Normalised divides by the current cycle's own peak, so shape is readable at any level but two
    patches at different levels draw identically. Absolute divides by a fixed reference chosen so
    the DEFAULT SAWTOOTH fills the view exactly, so level is comparable between patches -- halving
    harmonic 1 makes the trace visibly smaller, because it is. Absolute deliberately does not clamp:
    a patch louder than the reference is drawn overflowing, and clipping the trace to this view's
    own bounds is what stops that reaching the block's neighbours. Normalised is the default.

    **Absolute means something different here than it does in the measured view, and a reader
    comparing the two on screen has to know that.** This view's reference is the default sawtooth's
    peak because what it draws has passed through nothing -- no envelope, no output module, no
    modulator -- so full scale would be an arbitrary yardstick for it. WaveformMeasuredViewComponent
    draws audio that HAS passed through all of those, so its reference is full scale, where clipping
    becomes visible. Same name, same enum, two references, and neither is wrong for the other's job.

    **The reference is lower than the amplitudes alone suggest**, and a caller reasoning about what
    will overflow needs to know why. The default saw's 512 partials sum to a peak of roughly 1.24,
    not to the ~2.5 the 0.67/n series implies, because the alternating phase defaults exist
    specifically to keep its crest factor low. A handful of near-aligned partials can therefore
    exceed it easily -- overflow in absolute mode is a normal sight, not an edge case.

    A silent patch draws a flat centre line in either mode rather than dividing by zero.

    **It fills whatever bounds it is given, edge to edge.** The padding that keeps a full-amplitude
    peak off the frame belongs to the host, which hands this view the content box that padding
    leaves over -- so there is deliberately no inset applied here, and none to configure.

    Threading and refresh: message thread only. The arrays are domain state, which has no push
    notification, so this POLLS two version counters through DomainStateWatcher and reconstructs
    when either has moved. **Reconstruction happens on the watch tick, never in paint()** -- a
    resize must not pay for a transform, and paint() can be called for reasons that have nothing to
    do with the data. Nothing outside drives this view; it drives itself, which is why its base
    class declares no tick.

    `domainState` and `watcher` are both held by reference and must outlive this component.
*/
class WaveformComputedViewComponent  : public WaveformViewComponent
{
public:
    /**
        Resolves `key`'s config and both domain-state handles, seeds the first cycle and registers
        the two watches.

        Both handles are resolved here and kept, which is what the registry's contract asks for:
        resolve() is message-thread only and is the one function on it that hashes and compares a
        string, so resolving per poll would put that on a path running at interaction rate.

        It also computes the absolute mode's reference from the harmonic arrays' DECLARED DEFAULTS
        rather than from whatever they hold right now -- so the reference is the same number in
        every instance and for every patch.

        Throws if `key` was never registered. Asserts if either domain-state entry is missing, which
        is a build-time mistake rather than a runtime one.

        @param key                   Key for this view's own style config.
        @param registryReference     The tier the locked slot's three globals live in. Must outlive
                                     this component.
        @param domainStateReference  The registry the harmonic arrays are read from. Must outlive
                                     this component.
        @param watcherReference      The watcher the two version polls are registered on. Must
                                     outlive this component.
    */
    WaveformComputedViewComponent(ConfigKeys::WaveformComputedViewType key,
                                  ParameterRegistry& registryReference,
                                  DomainStateRegistry& domainStateReference,
                                  DomainStateWatcher& watcherReference);

    /** Unregisters both watches. Required: the watcher outlives this component. */
    ~WaveformComputedViewComponent() override;

    /** True: this view offers Normalised and Absolute. It has no time base -- its axis is phase. */
    [[nodiscard]] bool supportsScaleModes() const override { return true; }

    /** Which scale mode the trace is currently drawn in. */
    [[nodiscard]] ScaleMode getScaleMode() const override { return scaleMode; }

    /**
        Switches scale mode and repaints.

        Public so a test can pose a mode without driving the menu, which a headless harness cannot
        open -- a menu needs a parented anchor, and a component under construction has none. Silent
        when the mode is already the one asked for.

        @param mode The scale mode to draw the trace in from now on.
    */
    void setScaleMode(ScaleMode mode) override;

    /** "Computed" -- what the harmonic arrays describe, as opposed to what is heard. */
    [[nodiscard]] juce::String getDisplayName() const override { return "Computed"; }

    /** The reconstruction's own array type, so the two statics below read as one line each. */
    using HarmonicArray = WaveformReconstruction::HarmonicArray;

    /**
        `volumes` with every harmonic at or above `count` silenced, which is what the count control does.

        @param volumes the drawn volume array.
        @param count   how many harmonics survive, 1 .. Constants::harmonicAmount.
    */
    [[nodiscard]] static HarmonicArray silencedAbove(const HarmonicArray& volumes, int count);

    /**
        `phases` rotated by `rotationCycles`, each harmonic by its own integer ratio.

        Mirrors OvertoneEngine::rotatedPhaseCycles() at a ratio of (index + 1), which is exact for as
        long as nothing can write a non-integer ratio -- the same assumption the reconstruction makes.

        @param phases         the drawn phase array, in cycles.
        @param rotationCycles how far to rotate, in cycles. Zero returns `phases` unchanged.
    */
    [[nodiscard]] static HarmonicArray rotatedBy(const HarmonicArray& phases, float rotationCycles);

    void paint(juce::Graphics&) override;

private:
    /**
        Reads both arrays out of the registry, reconstructs the cycle into `cycle`, and repaints.

        The whole cost of a refresh lives here rather than in paint(), which is what keeps a resize
        or an overlapping-window repaint from running a transform. Called from the watcher, and only
        when an entry's version has actually moved -- plus once at construction, since a watch never
        fires on registration.
    */
    void refreshCycleFromState();

    /** Reconstructs only when one of the three globals has actually moved since the last read. */
    void refreshIfGlobalsMoved();

    /**
        Fills bandMin and bandMax with the extremes of every cycle the randomize depth allows.

        @param sounding    the volume array with the count already applied.
        @param phases      the DRAWN phase array, before the global rotation.
        @param phaseCycles the global phase offset, in cycles.
    */
    void rebuildRandomBand(const HarmonicArray& sounding, const HarmonicArray& phases,
                           float phaseCycles);

    const WaveformComputedViewConfig& config;

    /**
        The view's only two connections to the rest of the plugin, and both are reads.

        `domainState` is where the arrays come from and `watcher` is how this learns they moved.
        Neither is ever written through: this component has no write path by design.
    */
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    // Raw pointers rather than a held registry: the three are read on every tick, and a pointer is
    // what the registry hands out for exactly that. Null only if a parameter were deleted, which the
    // constructor asserts on.
    const std::atomic<float>* harmonicPhase = nullptr;
    const std::atomic<float>* harmonicRandomize = nullptr;
    const std::atomic<float>* harmonicCount = nullptr;

    // Seeded to a value no parameter can hold, so the first tick always reconstructs.
    float lastPhase = -1.0f;
    float lastRandomize = -1.0f;
    float lastCount = -1.0f;

    // Resolved once in the constructor and kept for this component's life. Handles cannot be
    // invalidated: the registry's entry set is fixed at its construction.
    DomainStateRegistry::Handle volumeHandle;
    DomainStateRegistry::Handle phaseHandle;

    // The reconstructed cycle and its own peak, both recomputed only on a watch tick. The peak is
    // stored beside the cycle rather than recomputed per paint for the same reason the cycle is:
    // it is a property of the data, and the data only changes when the watcher says so.
    WaveformReconstruction::Cycle cycle{};
    float cyclePeak = 0.0f;

    /**
        How many rolls the band is sampled at, across the whole randomization range.

        Odd, so the unrandomised cycle is one of them and the band is exactly symmetric about the
        trace. 33 rather than fewer because the band is an envelope of rotated waveforms and a coarse
        sample set shows as scallops along its edge; it is paid only when an input moves, never in
        paint().
    */
    static constexpr int randomBandSamples = 33;

    // The per-sample extremes of every cycle the current randomize depth could produce. Both equal
    // `cycle` at a depth of zero, which is what makes the band collapse rather than be branched on.
    WaveformReconstruction::Cycle bandMin {};
    WaveformReconstruction::Cycle bandMax {};

    /**
        The peak of the cycle the DECLARED harmonic defaults produce, computed once at construction.

        Absolute mode's divisor, and the whole of what "the default sawtooth fills the view exactly"
        means. Computed rather than authored: a magic number here would be a second copy of a fact
        the defaults already own, and would stop being true the day the default saw changes without
        anything detecting it.
    */
    float absoluteReference = 0.0f;

    ScaleMode scaleMode = ScaleMode::Normalised;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformComputedViewComponent)
};

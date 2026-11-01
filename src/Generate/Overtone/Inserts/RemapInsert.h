/*
  ==============================================================================

    RemapInsert.h
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Generate/Overtone/Inserts/HarmonicInsert.h"
#include "Generate/Overtone/Inserts/InsertLibrary.h"
#include "Core/Curve/DrawableCurve.h"

//==============================================================================
/**
    The harmonic effect the plugin ships: a drawn curve over the harmonic axis, shaping any of
    volume, phase and ratio at its own depth.

    **The curve is index-domain, not a transfer function**, and the distinction is worth stating at
    the top because the plugin will later have a remap MODULATOR whose curve does the other thing.
    Here X is a position on the harmonic axis and Y is what the harmonic at that position receives.
    There, X is a modulation value coming in and Y is the value going out. Same word, unrelated pairs
    of axes; a reader who assumes one while looking at the other will be wrong about everything.

    **The curve modifies, it never replaces.** Volume is multiplied, phase is offset, ratio is
    multiplied. Replacement was considered and rejected: at full depth on volume it discards the
    harmonic editor's spectrum outright, leaving two controls competing to decide one thing.

    **Each target's neutral value is different, and depth is what makes that harmless.** A flat curve
    at 1 leaves volume alone, one at 0 leaves phase alone, and one at 0.5 leaves ratio alone -- since
    the ratio map is exponential and centred so that the middle of the editor is unity. Every target
    is untouched at depth 0 regardless of the curve, so the disagreement only decides which target a
    freshly-drawn-on curve leaves alone, and the declared default sits at volume's neutral because
    volume is what a remap is reached for first.

    **This is the first thing in the plugin that can write a non-integer ratio**, which is not a
    detail: it ends the assumption OvertoneEngine's Nyquist count was written against, and it makes
    the COMPUTED waveform view knowingly wrong -- that view places every partial at an integer FFT
    bin. Both are handled where they live rather than here; the measured view remains exact, because
    it measures real output.

    Threading & real-time: paintPreview() is message thread only, and every other static here is
    pure. apply() runs on the AUDIO THREAD and allocates nothing. It reads its
    curve straight out of domain state on every call, which is a run of relaxed atomic loads and no
    more; the registry's reads are documented safe from any thread. The handle is resolved once at
    construction, on the message thread.

    Ownership & lifetime: holds the registry by reference and must not outlive it. The engine
    constructs one per block up front and keeps it for its own lifetime, so nothing about an
    instance's lifetime ever reaches the cook.
*/
class RemapInsert  : public HarmonicInsert
{
public:
    /**
        Resolves this block's curve entry and caches the handle.

        @param domainState the registry holding all five blocks' curve entries. Must outlive this.
        @param block       the 0-based insert block this instance belongs to. Each block has its own
                           curve entry, so two placed remaps do not share a shape.
    */
    RemapInsert(const DomainStateRegistry& domainState, int block, int generator = 0);

    /**
        Applies the curve to whichever of the three targets carries a non-zero depth.

        A target at exactly zero depth is skipped rather than lerped by zero, so its array comes back
        BIT-IDENTICAL. That matters because the chain walk only skips a block when all three depths
        are zero -- a remap driving phase alone still runs over the volume and ratio arrays, and
        anything but a bit-identical pass-through there would move every recorded null baseline.

        @param arrays the three harmonic arrays, transformed in place.
        @param depths how much of the effect reaches each target, each already 0..1.
        @param params ignored: the curve is this effect's control, and none of the block's five
                      generic parameters is used.
    */
    void apply(CookedArrays& arrays, const InsertDepths& depths,
               const InsertParams& params) const noexcept override;

    /** What this effect is called, on the picker and on an occupied slot's header. */
    [[nodiscard]] static juce::String displayName();

    /**
        This effect's type-level facts, which is what the slot face reads.

        Static, because the face has no instance to ask -- the engine owns every insert privately and
        runs it on the audio thread. All three targets are reachable, so no toggle is greyed, and
        there is an expanded editor because a curve cannot be drawn on a 182 px compact face.
    */
    [[nodiscard]] static InsertDescription describe();

    /**
        Draws the curve as a polyline across `area`, sampled at one point per pixel column.

        Non-interactive and deliberately not a shrunken copy of RemapEditorComponent: that component
        owns handles, hit testing and a grid, none of which mean anything at 176x75. What the two
        must agree on is the SHAPE, and they do because both read the same curve through
        DrawableCurve::valueAt().

        Sampled per pixel column rather than per control point, so a curve with two points and a
        curve with sixteen are drawn by the same code path and neither is a special case.

        Message thread only: it reads the shared config registries. Reads `state`, never writes it.

        @param g     the graphics context, already clipped to the slot.
        @param area  the band to paint into. An empty one paints nothing.
        @param state the registry holding this block's curve entry.
        @param block the 0-based insert block whose curve is being shown.
        @param generator the 0-based generator owning it.
    */
    static void paintPreview(juce::Graphics& g, juce::Rectangle<int> area,
                             const DomainStateRegistry& state, const InsertParams& params, int block, int generator);

    /**
        This effect's preview depends on its own curve entry and nothing else.

        @param block the 0-based insert block whose entries are wanted.
        @param generator the 0-based generator owning them.
    */
    [[nodiscard]] static juce::StringArray previewWatchIds(int block, int generator);

    /**
        Where the preview's polyline passes through pixel column `x`.

        Split out of the painter so the mapping is assertable without a Graphics, the same way every
        other rule with a right answer in this codebase is reachable on its own.

        The span runs from the band's FIRST pixel column to its LAST, not between its geometric
        edges, so the drawn curve's two ends sit inside the band rather than being half-clipped by
        their own stroke. Vertically it is flipped, because a curve value of 1 belongs at the top.

        @param area  the band being painted into.
        @param curve the curve to sample.
        @param x     a pixel column in the band's own coordinates; one outside the band is clamped
                     onto the nearer end of the curve.
    */
    [[nodiscard]] static juce::Point<float> previewPointFor(juce::Rectangle<int> area,
                                                            const DrawableCurve& curve, int x) noexcept;

    /**
        Where harmonic `element` reads the curve, as a 0..1 position.

        **Logarithmic**: an octave of harmonics is a constant slice of the width, so harmonics 1..22
        get half the editor and the low partials that carry the timbre have room to draw in. A linear
        axis would give the fundamental the same 0.2 % of the width as harmonic 512, and a drawn
        low-pass shape would collapse into the leftmost pixel.

        Exact at both ends: element 0 maps to exactly 0 and the topmost element to exactly 1, because
        the harmonic count is a power of two and its log is therefore a whole number.

        **This mapping is baked into every saved curve** -- a stored point at x = 0.5 means "harmonic
        22" and nothing else. Changing it silently reinterprets every preset.

        @param element the harmonic's 0-based index; element 0 is the fundamental.
    */
    [[nodiscard]] static float harmonicToCurvePosition(int element) noexcept;

    /**
        The multiplier a curve value of `curveValue` applies to a ratio: an octave either way.

        Exponential rather than linear, and exactly 1 at the curve's midpoint. Straight-through was
        never an option -- a curve value of 0 would multiply every partial onto DC -- and centring the
        map is what lets a flat line drawn through the middle of the editor leave the harmonic series
        precisely where it was.

        @param curveValue a curve value in 0..1. 0 is an octave down, 0.5 is unity, 1 is an octave up.
    */
    [[nodiscard]] static float ratioMultiplier(float curveValue) noexcept;

    /**
        A volume multiplied by `curveValue` and faded in by `depth`.

        Exact at depth 0 and at a curve value of 1, both by construction rather than by rounding.

        @param volume     the harmonic's volume as the effects before this one left it.
        @param curveValue what the curve reads at this harmonic's position.
        @param depth      0..1.
    */
    [[nodiscard]] static float remappedVolume(float volume, float curveValue, float depth) noexcept;

    /**
        A phase offset by `curveValue` cycles, faded in by `depth` and wrapped back into 0..1.

        The offset is in cycle fractions, matching every other phase in the engine -- so a curve value
        of 1 is a whole cycle and therefore inaudible, and 0.5 is a polarity flip.

        @param phase      the harmonic's phase as a 0..1 cycle fraction.
        @param curveValue what the curve reads at this harmonic's position.
        @param depth      0..1.
    */
    [[nodiscard]] static float remappedPhase(float phase, float curveValue, float depth) noexcept;

    /** A Phase Cycles harmonic's start phase: `phase` moved back by `curveValue * depth` cycles, wrapped to 0..1. */
    [[nodiscard]] static float delayedPhase(float phase, float curveValue, float depth) noexcept;

    /**
        A ratio scaled by ratioMultiplier(`curveValue`) and faded in by `depth`.

        Exact at depth 0 and at a curve value of 0.5.

        @param ratio      the harmonic's frequency ratio as the effects before this one left it.
        @param curveValue what the curve reads at this harmonic's position.
        @param depth      0..1.
    */
    [[nodiscard]] static float remappedRatio(float ratio, float curveValue, float depth) noexcept;

private:
    // Held by reference rather than copied out of, because the curve is live state an editor and a
    // preset load both rewrite underneath this object. Caching it here would apply whatever shape was
    // stored when the engine was constructed.
    const DomainStateRegistry& state;

    // Resolved once at construction. Handles stay valid for the registry's whole lifetime by design,
    // so there is nothing to re-resolve and no failure path on the audio side.
    DomainStateRegistry::Handle curveHandle;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RemapInsert)
};

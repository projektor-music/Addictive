/*
  ==============================================================================

    DrawableCurve.h
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Modulation/EnvelopeCurve.h"

#include <array>

//==============================================================================
/**
    A drawable curve over a normalised axis: a handful of points, a bend between each pair, and the
    one function that turns a position on that axis into a value.

    Kept entirely free of graphics, for the same reason WaveformReconstruction and EnvelopeCurve are:
    the line the editor paints and the values the remap insert applies both come from valueAt(), so
    the picture and the sound cannot be produced by two different pieces of arithmetic. A second
    implementation on either side would be a defect even if it were correct on the day it was
    written.

    **It is a segmented curve rather than a 512-point freehand array**, and that is what makes the
    axis normalised: a curve of points at fractions of the way across needs no resampling when the
    number of harmonics under it changes, and it serializes as a handful of numbers rather than as
    512. The expressive thing it gives up -- per-harmonic detail like a comb -- was never this
    effect's job.

    **This is not a transfer function.** It maps a position to a value, and the remap insert decides
    what a position and a value mean. That distinction matters because the plugin will later have a
    remap MODULATOR whose curve reshapes an incoming modulation value, which is the same word over an
    entirely different pair of axes.

    Units and ranges: x, y and shape are all 0..1 -- x is a fraction of the way along the axis, y is
    whatever the caller reads a value as, and shape is an EnvelopeCurve bend where 0.5 is straight.
    One range covers all three because the entry backing them declares one, which is also why shape
    is stored inside 0..1 rather than inside EnvelopeCurve's own slightly narrower bounds; apply()
    clamps it on the way in.

    Invariants, which valueAt() is written to assume and every mutator here is written to preserve:

    - There are always at least two points, and never more than this curve's capacity.
    - Points are sorted by x, and the first and last are pinned to x = 0 and x = 1 -- so valueAt() is
      total on 0..1 with no special case at either end.
    - A dragged point clamps against its neighbours rather than passing them.

    Threading: valueAt() and readFrom() are pure reads, allocate nothing and are safe on the audio
    thread, which is where the cook calls them. writeTo() writes domain state and is message thread
    only. The object itself is a plain value with fixed-capacity storage -- copying one costs
    maxPoints * 3 floats and no allocation.
*/
class DrawableCurve
{
public:
    /** How many points a curve may hold at once. */
    static constexpr int maxPoints = DomainStateConfigs::curveMaxPoints;

    /** The fewest a curve can be reduced to: the two pinned endpoints. */
    static constexpr int minPoints = 2;

    // The default shape has to be authored in the parameter tier, which cannot include this file's
    // Modulation dependency. This is what stops the two copies drifting: a change to either without
    // the other fails the build here rather than quietly bending every fresh curve.
    static_assert(DomainStateConfigs::insertCurveDefaultShape == EnvelopeCurve::linear,
                  "the declared default curve shape has drifted from EnvelopeCurve's straight line");

    /**
        One control point: where it sits, what it reads, and the bend of the segment LEAVING it.

        The shape belongs to the point rather than to a segment of its own because a segment is
        identified by the point it starts at. The last point's shape is therefore stored and never
        read.
    */
    struct Point
    {
        float x = 0.0f;
        float y = 0.0f;
        float shape = EnvelopeCurve::linear;
    };

    /** A fresh curve: two pinned endpoints, flat at the declared neutral value. */
    DrawableCurve();

    /** How many points are live, always between minPoints and maxPoints. */
    [[nodiscard]] int getPointCount() const noexcept { return pointCount; }

    /**
        The most points THIS curve may hold, which is its entry's element count rather than the type's
        storage.

        Separate from maxPoints because one type now backs entries of different lengths: the insert
        declares sixteen points and the LFO thirty-two, while both carry the same fixed storage.
        addPoint() refuses at this number, so a curve read out of a short entry can never grow past
        what that entry can store it back into.
    */
    [[nodiscard]] int getCapacity() const noexcept { return capacity; }

    /**
        Sets the per-entry cap, clamped into minPoints..maxPoints.

        Called by readFrom() from the entry's own element count, so a caller that binds an entry never
        states the cap twice. A curve that was never read from an entry keeps maxPoints.

        @param newCapacity the entry's element count.
    */
    void setCapacity(int newCapacity) noexcept;

    /**
        One point by index.

        An out-of-range index returns a default-constructed point rather than asserting -- an editor
        holding a stale index across a preset load should draw nothing meaningful, not fault.

        @param index the point's 0-based index.
    */
    [[nodiscard]] Point getPoint(int index) const noexcept;

    /**
        What the curve reads at `position`.

        Total: `position` is clamped to 0..1 and the result is always finite and inside 0..1, for
        every curve this class can produce. Pure and allocation-free, so the cook calls it per
        harmonic on the audio thread.

        @param position a fraction of the way along the axis.
    */
    [[nodiscard]] float valueAt(float position) const noexcept;

    /**
        Adds a point at (`x`, `y`), keeping the array sorted.

        The new point inherits the bend of the segment it splits, so adding a point to a curve does
        not change its shape -- which is what a user double-clicking a line expects, since they are
        adding a handle rather than editing.

        @param x the position, clamped strictly inside the two endpoints.
        @param y the value, clamped to 0..1.
        @returns the new point's index, or -1 if the curve is already at its capacity.
    */
    int addPoint(float x, float y);

    /**
        Removes the point at `index`.

        @param index the point's 0-based index. The two endpoints refuse, because a curve without
                     them would have nothing pinned to x = 0 and x = 1.
        @returns whether anything was removed.
    */
    bool removePoint(int index);

    /**
        Moves the point at `index` to (`x`, `y`), clamping rather than reordering.

        An interior point clamps into the gap between its neighbours; an endpoint ignores `x`
        entirely and moves vertically only. Either way the value follows the drag even where the
        position cannot, which is what makes a drag into a corner feel like a clamp rather than a
        refusal.

        @param index the point's 0-based index. Out of range does nothing.
        @param x     the requested position.
        @param y     the requested value, clamped to 0..1.
    */
    void movePoint(int index, float x, float y);

    /**
        Sets the bend of the segment leaving point `segment`.

        @param segment the 0-based segment index, which is the index of the point it starts at.
                       There is one fewer segment than there are points.
        @param shape   an EnvelopeCurve shape; stored clamped to 0..1 to match the entry's range.
    */
    void setSegmentShape(int segment, float shape);

    /**
        Reads a whole curve out of one domain-state entry, repairing anything that would break the
        invariants.

        A preset from another build, or one a user hand-edited, can name more points than exist, put
        them out of order, or leave the endpoints anywhere at all. Every one of those loads as a
        usable curve rather than as a rejection -- the endpoints are repinned and the axis is clamped
        non-decreasing -- because valueAt() has no branch for a malformed curve and must not need one.

        Allocation-free and safe on the audio thread; the handle must already be resolved.

        @param registry the registry holding the entry.
        @param handle   a handle to one insert block's curve entry. An invalid one leaves this curve
                        at whatever it already held.
    */
    void readFrom(const DomainStateRegistry& registry, DomainStateRegistry::Handle handle) noexcept;

    /**
        Writes this curve into one domain-state entry, active count included.

        Writes every point INCLUDING the inactive ones past the count, so an entry never carries
        stale values from a longer curve that could be resurrected by a foreign active count.

        Message thread only: it is a run of registry writes, none of which are real-time safe.

        @param registry the registry holding the entry.
        @param handle   a handle to one insert block's curve entry. An invalid one writes nothing.
    */
    void writeTo(DomainStateRegistry& registry, DomainStateRegistry::Handle handle) const;

private:
    /**
        Repins the endpoints and clamps the axis non-decreasing.

        The one place the invariants are enforced on data this class did not produce itself, which is
        why it is called from readFrom() and from nowhere else -- every mutator preserves them by
        construction, and calling this after one would hide a mutator that had stopped doing so.
    */
    void enforceInvariants() noexcept;

    // Fixed capacity rather than a vector, because valueAt() runs on the audio thread and a curve is
    // copied by value out of domain state on every cook. There is nothing here to allocate.
    std::array<Point, maxPoints> points {};
    int pointCount = minPoints;
    int capacity = maxPoints;
};

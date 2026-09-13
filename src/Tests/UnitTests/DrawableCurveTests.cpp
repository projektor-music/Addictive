/*
  ==============================================================================

    DrawableCurveTests.cpp
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Curve/DrawableCurve.h"
#include "Modulation/EnvelopeCurve.h"

//==============================================================================

/**
    Covers the four invariants valueAt() is allowed to assume, and the round trip that would
    otherwise break them silently.

    The invariants are the whole subject. valueAt() runs on the audio thread with no branch for a
    malformed curve -- no unsorted case, no empty case, no zero-width segment case -- and it can only
    be written that way because every path that produces a curve is required to leave it sorted, at
    least two points long and pinned to x = 0 and x = 1. Three of those paths are editing gestures
    and the fourth is a preset load, so each is tested for the invariant rather than only for its own
    result.

    The load path matters most and is the least obvious: a curve arriving from another build can name
    a point count this one does not have, or hold values a user hand-edited into an XML file, and the
    honest answer to both is a curve that is still total rather than a rejection.

    Deliberately not covered: what the curve MEANS. Whether a value of one leaves a volume alone or a
    ratio alone is the insert's arithmetic, not the curve's, and it has its own suite.
*/
class DrawableCurveTests : public juce::UnitTest
{
public:
    DrawableCurveTests() : juce::UnitTest("DrawableCurve", "Core") {}

    void runTest() override
    {
        beginTest("a fresh curve is two pinned points, flat at the neutral value");
        {
            const DrawableCurve curve;

            expectEquals(curve.getPointCount(), DomainStateConfigs::insertCurveDefaultPoints);
            expectEquals(curve.getPoint(0).x, 0.0f);
            expectEquals(curve.getPoint(1).x, 1.0f);

            // Exact, not close: a flat curve has to be a pure copy of its own level, or a remap that
            // has never been drawn on would not be the no-op its depth default relies on.
            for (int step = 0; step <= 32; ++step)
                expectEquals(curve.valueAt((float) step / 32.0f),
                             DomainStateConfigs::insertCurveDefaultValue);
        }

        beginTest("a two-point linear segment interpolates linearly, and its endpoints are exact");
        {
            DrawableCurve curve;
            curve.movePoint(0, 0.0f, 0.0f);
            curve.movePoint(1, 1.0f, 1.0f);
            curve.setSegmentShape(0, EnvelopeCurve::linear);

            // The two ends are structural rather than approximate, exactly as EnvelopeCurve's own
            // endpoints are: a curve that drifted off its own first point would drift off whatever
            // the user drew.
            expectEquals(curve.valueAt(0.0f), 0.0f);
            expectEquals(curve.valueAt(1.0f), 1.0f);

            for (int step = 1; step < 16; ++step)
            {
                const float t = (float) step / 16.0f;
                expectWithinAbsoluteError(curve.valueAt(t), t, 1.0e-5f);
            }
        }

        beginTest("valueAt is total and finite over the whole axis, at every shape in range");
        {
            for (int shapeStep = 0; shapeStep <= 40; ++shapeStep)
            {
                const float shape = EnvelopeCurve::minShape
                                        + (EnvelopeCurve::maxShape - EnvelopeCurve::minShape)
                                              * (float) shapeStep / 40.0f;

                DrawableCurve curve;
                curve.movePoint(0, 0.0f, 0.25f);
                curve.movePoint(1, 1.0f, 0.75f);

                // Three interior points as well, so the segment search runs over more than the
                // degenerate single-segment case.
                curve.addPoint(0.25f, 0.9f);
                curve.addPoint(0.5f, 0.1f);
                curve.addPoint(0.75f, 0.5f);

                for (int segment = 0; segment + 1 < curve.getPointCount(); ++segment)
                    curve.setSegmentShape(segment, shape);

                for (int step = 0; step <= 64; ++step)
                {
                    const float value = curve.valueAt((float) step / 64.0f);

                    expect(std::isfinite(value), "a curve value must never be NaN or infinite");
                    expect(value >= 0.0f && value <= 1.0f, "a curve value must stay inside 0..1");
                }
            }
        }

        beginTest("a point dragged past a neighbour clamps rather than reordering");
        {
            DrawableCurve curve;
            const int middle = curve.addPoint(0.5f, 0.5f);
            const int right  = curve.addPoint(0.75f, 0.2f);

            expectEquals(middle, 1);
            expectEquals(right, 2);

            // Dragged well past the point to its right. It stops there; it does not swap with it,
            // which is what would leave the array unsorted and valueAt() reading a negative width.
            curve.movePoint(middle, 0.95f, 0.4f);

            expectEquals(curve.getPoint(middle).x, curve.getPoint(right).x);
            expectEquals(curve.getPoint(middle).y, 0.4f,
                         "the value follows the drag even where x cannot");

            // And the same in the other direction, against the pinned left endpoint.
            curve.movePoint(middle, -2.0f, 0.4f);
            expectEquals(curve.getPoint(middle).x, 0.0f);

            expectSorted(curve);
        }

        beginTest("an endpoint moves vertically only, and cannot be removed");
        {
            DrawableCurve curve;

            curve.movePoint(0, 0.8f, 0.3f);
            expectEquals(curve.getPoint(0).x, 0.0f, "the first point stays pinned to x = 0");
            expectEquals(curve.getPoint(0).y, 0.3f);

            curve.movePoint(1, 0.2f, 0.7f);
            expectEquals(curve.getPoint(1).x, 1.0f, "the last point stays pinned to x = 1");
            expectEquals(curve.getPoint(1).y, 0.7f);

            expect(! curve.removePoint(0), "removing the first point must be refused");
            expect(! curve.removePoint(1), "removing the last point must be refused");
            expectEquals(curve.getPointCount(), 2);
        }

        beginTest("inserting and deleting preserves sorted order and the pinned endpoints");
        {
            DrawableCurve curve;

            // Added out of order on purpose: a caller double-clicking the editor gives whatever x it
            // clicked, and the sort is this class's job rather than the caller's.
            curve.addPoint(0.8f, 0.1f);
            curve.addPoint(0.2f, 0.9f);
            curve.addPoint(0.5f, 0.5f);

            expectEquals(curve.getPointCount(), 5);
            expectSorted(curve);
            expectEquals(curve.getPoint(2).x, 0.5f, "the middle add must land between the other two");

            expect(curve.removePoint(2));
            expectEquals(curve.getPointCount(), 4);
            expectEquals(curve.getPoint(1).x, 0.2f);
            expectEquals(curve.getPoint(2).x, 0.8f);
            expectSorted(curve);
        }

        beginTest("a full curve refuses another point rather than dropping one");
        {
            DrawableCurve curve;

            for (int i = 0; i + DomainStateConfigs::insertCurveDefaultPoints < DrawableCurve::maxPoints; ++i)
                expect(curve.addPoint(0.1f + 0.05f * (float) i, 0.5f) > 0);

            expectEquals(curve.getPointCount(), DrawableCurve::maxPoints);
            expectEquals(curve.addPoint(0.5f, 0.5f), -1, "a full curve reports refusal, not an index");
            expectEquals(curve.getPointCount(), DrawableCurve::maxPoints);
            expectSorted(curve);
        }

        beginTest("a curve round-trips through domain state, active count included");
        {
            DomainStateRegistry source;
            const auto handle = source.resolve(DomainStateConfigs::insertCurveID(2));

            expect(handle.isValid());
            expectEquals(source.getActiveCount(handle), DomainStateConfigs::insertCurveDefaultPoints,
                         "a fresh entry holds its declared point count, not its capacity");

            DrawableCurve written;
            written.movePoint(0, 0.0f, 0.2f);
            written.movePoint(1, 1.0f, 0.8f);
            written.addPoint(0.4f, 0.6f);
            written.setSegmentShape(0, 0.75f);
            written.writeTo(source, handle);

            expectEquals(source.getActiveCount(handle), 3);

            juce::ValueTree state("STATE");
            source.writeInto(state);

            DomainStateRegistry loaded;
            const auto loadResult = loaded.readFrom(state);

            expect(loadResult.ok());

            DrawableCurve read;
            read.readFrom(loaded, loaded.resolve(DomainStateConfigs::insertCurveID(2)));

            expectEquals(read.getPointCount(), 3);
            expectEquals(read.getPoint(1).x, 0.4f);
            expectEquals(read.getPoint(1).y, 0.6f);
            expectEquals(read.getPoint(0).shape, 0.75f);

            for (int step = 0; step <= 16; ++step)
            {
                const float t = (float) step / 16.0f;
                expectEquals(read.valueAt(t), written.valueAt(t));
            }
        }

        beginTest("a curve read back from a malformed entry is still total");
        {
            DomainStateRegistry registry;
            const auto handle = registry.resolve(DomainStateConfigs::insertCurveID(0));

            // What a hand-edited preset, or one from a build with a different maximum, can produce:
            // an unsorted axis, endpoints nowhere near 0 and 1, and a count claiming every element.
            registry.setActiveCount(handle, DomainStateConfigs::insertCurveMaxPoints);

            for (int point = 0; point < DomainStateConfigs::insertCurveMaxPoints; ++point)
            {
                registry.set(handle, point, point % 2 == 0 ? 0.9f : 0.1f,
                             DomainStateConfigs::insertCurveXLane);
                registry.set(handle, point, 0.3f, DomainStateConfigs::insertCurveYLane);
                registry.set(handle, point, 0.0f, DomainStateConfigs::insertCurveShapeLane);
            }

            DrawableCurve curve;
            curve.readFrom(registry, handle);

            expectEquals(curve.getPoint(0).x, 0.0f, "the load repins the first point");
            expectEquals(curve.getPoint(curve.getPointCount() - 1).x, 1.0f,
                         "the load repins the last point");
            expectSorted(curve);

            for (int step = 0; step <= 32; ++step)
                expect(std::isfinite(curve.valueAt((float) step / 32.0f)));
        }

        beginTest("a curve read from a sixteen-element entry refuses a seventeenth point");
        {
            DomainStateRegistry registry;
            const auto handle = registry.resolve(DomainStateConfigs::insertCurveID(1));

            DrawableCurve curve;
            curve.readFrom(registry, handle);

            expectEquals(curve.getCapacity(), DomainStateConfigs::insertCurveMaxPoints,
                         "the cap comes from the entry, not from the type's storage");

            for (int i = 0; i + DomainStateConfigs::insertCurveDefaultPoints
                            < DomainStateConfigs::insertCurveMaxPoints; ++i)
                expect(curve.addPoint(0.1f + 0.05f * (float) i, 0.5f) > 0);

            expectEquals(curve.getPointCount(), DomainStateConfigs::insertCurveMaxPoints);
            expectEquals(curve.addPoint(0.5f, 0.5f), -1,
                         "the seventeenth point would not fit back into the entry it came from");
            expectSorted(curve);
        }

        beginTest("setCapacity clamps below minPoints");
        {
            DrawableCurve curve;

            curve.setCapacity(0);
            expectEquals(curve.getCapacity(), 2, "a curve can never be capped below its two endpoints");

            curve.setCapacity(DrawableCurve::maxPoints * 4);
            expectEquals(curve.getCapacity(), DrawableCurve::maxPoints,
                         "nor above the storage the type actually carries");
        }

        beginTest("an entry claiming fewer than two points still reads as a usable curve");
        {
            DomainStateRegistry registry;
            const auto handle = registry.resolve(DomainStateConfigs::insertCurveID(4));

            registry.setActiveCount(handle, 0);

            DrawableCurve curve;
            curve.readFrom(registry, handle);

            expectEquals(curve.getPointCount(), 2, "two is the fewest a curve can be");
            expectSorted(curve);
            expect(std::isfinite(curve.valueAt(0.5f)));
        }
    }

private:
    /** Asserts the one invariant valueAt() is written against: x never decreases, and is pinned. */
    void expectSorted(const DrawableCurve& curve)
    {
        expect(curve.getPointCount() >= 2);
        expectEquals(curve.getPoint(0).x, 0.0f);
        expectEquals(curve.getPoint(curve.getPointCount() - 1).x, 1.0f);

        for (int point = 1; point < curve.getPointCount(); ++point)
            expect(curve.getPoint(point).x >= curve.getPoint(point - 1).x,
                   "point " + juce::String(point) + " sits left of the one before it");
    }
};

static DrawableCurveTests drawableCurveTests;

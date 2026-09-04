/*
  ==============================================================================

    AhdsrTensionDragTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Util/Constants.h"
#include "Modulation/Ahdsr/AhdsrGraphComponent.h"

//==============================================================================
/**
    The response curve the three tension handles map a drag through, its inverse, and the anchored
    map that sits between the cursor and it.

    All three are static and pure for the same reason the axis-layout functions are: everything else
    about a drag needs a live mouse, and the screenshot harness captures idle state only. So what is
    pinned here is the shape of the mapping -- that the middle is finer than the ends, that nothing
    becomes unreachable, and that the two directions stay symmetric.

    The anchored-map cases were added 2026-09-04 and are a different claim from the ones above them.
    The response curve was symmetric all along; what was not was the pair of anchors the drag
    measured from, which live in two different spaces. So a case here can only see the bug by
    reconstructing the anchor pair the component would take for a given handle height -- which is
    what `mapFrom()` exists for. Asking the response curve alone would pass either way.

    **Not covered, and not coverable: whether the drag feels right.** The exponent is a starting
    point tuned by hand, so every case below is written to hold for any exponent above 1 rather than
    against the current value -- a case that failed when the developer retuned it would be measuring
    the number rather than the property.
*/
class AhdsrTensionDragTests : public juce::UnitTest
{
public:
    AhdsrTensionDragTests() : juce::UnitTest("AhdsrTensionDrag", "Modulation") {}

    void runTest() override
    {
        using Graph = AhdsrGraphComponent;

        beginTest("the midpoint is fixed");
        {
            // A linear envelope sits at the stage's midpoint, so the one value the reshaping must
            // not move is the one a user is most likely to want exactly.
            expectEquals(Graph::shapeDragResponse(0.5f), 0.5f);
            expectEquals(Graph::shapeDragProgression(0.5f), 0.5f);
        }

        beginTest("the endpoints are reachable");
        {
            // The reshaping compresses the extremes into less of the stage's height; it must not
            // put them out of reach, or a shape would become undialable by dragging.
            expectEquals(Graph::shapeDragResponse(0.0f), 0.0f);
            expectEquals(Graph::shapeDragResponse(1.0f), 1.0f);
        }

        beginTest("it clamps rather than extrapolating");
        {
            // A drag can leave the stage's own height -- the cursor is not fenced in -- so out-of
            // -range input is ordinary rather than a caller error.
            expectEquals(Graph::shapeDragResponse(-2.0f), 0.0f);
            expectEquals(Graph::shapeDragResponse(3.0f), 1.0f);
        }

        beginTest("it is monotonic");
        {
            // Without this the handle could move against the cursor somewhere in the range, which
            // no amount of mid-range precision would make acceptable.
            float previous = Graph::shapeDragResponse(0.0f);

            for (int step = 1; step <= 1000; ++step)
            {
                const float value = Graph::shapeDragResponse((float) step / 1000.0f);

                if (value < previous)
                {
                    expect(false, "the response decreased at step " + juce::String(step));
                    break;
                }

                previous = value;
            }

            expect(true);
        }

        beginTest("the middle is finer than the ends");
        {
            // The finding, stated as a test: the same pixel of travel has to buy less parameter
            // change near the middle than near an extreme. Under the linear mapping this replaced,
            // the two spans below were equal.
            const float middleSpan = Graph::shapeDragResponse(0.55f) - Graph::shapeDragResponse(0.50f);
            const float endSpan = Graph::shapeDragResponse(1.00f) - Graph::shapeDragResponse(0.95f);

            expect(middleSpan < endSpan,
                   "middle span " + juce::String(middleSpan) + " is not finer than end span "
                   + juce::String(endSpan));

            // And the same at the bottom end, so the bias is not one-sided.
            const float lowerSpan = Graph::shapeDragResponse(0.05f) - Graph::shapeDragResponse(0.00f);
            expect(middleSpan < lowerSpan, "the bias does not apply below the midpoint");
        }

        beginTest("it is symmetric about the midpoint");
        {
            // Neither direction is favoured, so bending a stage up by some travel and bending it
            // down by the same travel move the shape equally far.
            for (const float distance : { 0.05f, 0.2f, 0.4f, 0.5f })
            {
                const float above = Graph::shapeDragResponse(0.5f + distance) - 0.5f;
                const float below = 0.5f - Graph::shapeDragResponse(0.5f - distance);

                expectWithinAbsoluteError(above, below, 1.0e-6f);
            }
        }

        beginTest("the inverse round-trips");
        {
            // The inverse is what lets a drag start from where the handle already is instead of
            // snapping it to the cursor, so a wrong one would show up as a jump on every grab.
            for (int step = 0; step <= 100; ++step)
            {
                const float progression = (float) step / 100.0f;
                const float roundTripped =
                    Graph::shapeDragProgression(Graph::shapeDragResponse(progression));

                expectWithinAbsoluteError(roundTripped, progression, 1.0e-4f);
            }
        }

        beginTest("the exponent actually bends the response");
        {
            // Guards the one way this could silently become a no-op: an exponent of 1 makes every
            // case above pass except the finer-middle one, and that one only by a hair.
            expect(Constants::tensionDragExponent > 1.0f,
                   "an exponent of 1 or less is the identity mapping this exists to replace");
        }

        //======================================================================
        // The anchored map the drag measures through, added 2026-09-04.

        beginTest("both extremes are reachable from any grab point");
        {
            // The developer's second finding, stated as a test. The cursor sits at the handle's
            // RENDERED height while the progression sits at that height's pre-bend value, so a
            // single shared gain leaves one side short of its limit from every grab point but the
            // centre. Under the shared gain this replaced, a handle at 0.4 stopped at progression
            // 0.917 on the way up, and its mirror at 0.6 stopped at 0.083 on the way down.
            for (int step = 1; step < 100; ++step)
            {
                const float height = (float) step / 100.0f;

                // Not exact equality: the gain is travel/room and the delta is room, so the two
                // cancel to within a rounding step rather than to the bit.
                expectWithinAbsoluteError(mapFrom(height, 1.0f), 1.0f, 1.0e-5f);
                expectWithinAbsoluteError(mapFrom(height, 0.0f), 0.0f, 1.0e-5f);
            }
        }

        beginTest("the map is continuous at the anchor");
        {
            // What makes grabbing a handle move nothing. Exact rather than approximate: the delta
            // is zero, so whatever the gain is it is multiplied away.
            for (int step = 0; step <= 100; ++step)
            {
                const float height = (float) step / 100.0f;
                expectEquals(mapFrom(height, height), anchorValueFor(height));
            }
        }

        beginTest("it is monotonic across the anchor");
        {
            // The seam where the gain changes is a new place for the handle to move against the
            // cursor, and it is exactly the place the two-sided rescale introduces.
            for (const float height : { 0.1f, 0.25f, 0.5f, 0.75f, 0.9f })
            {
                float previous = mapFrom(height, 0.0f);

                for (int step = 1; step <= 1000; ++step)
                {
                    const float value = mapFrom(height, (float) step / 1000.0f);

                    if (value < previous)
                    {
                        expect(false, "the map decreased at step " + juce::String(step)
                                          + " from anchor height " + juce::String(height));
                        break;
                    }

                    previous = value;
                }
            }

            expect(true);
        }

        beginTest("a centred handle is mapped exactly as before");
        {
            // The promise that the feel at the default is untouched, not merely close. With the
            // anchor at 0.5/0.5 both gains are exactly 1, so the map is the shipped one.
            for (int step = 0; step <= 100; ++step)
            {
                const float cursor = (float) step / 100.0f;
                expectWithinAbsoluteError(Graph::tensionDragProgression(cursor, 0.5f, 0.5f),
                                          cursor, 1.0e-6f);
            }
        }

        beginTest("an anchor on an edge stays finite");
        {
            // An anchor against an edge has no room on that side, so the gain there is a division
            // by zero waiting to happen -- and a handle dragged fully to an extreme is an ordinary
            // way to reach that state, not a contrived one.
            for (const float height : { 0.0f, 1.0f })
            {
                for (int step = 0; step <= 100; ++step)
                {
                    const float value = mapFrom(height, (float) step / 100.0f);

                    expect(std::isfinite(value),
                           "a non-finite result from anchor height " + juce::String(height));
                    expect(value >= 0.0f && value <= 1.0f,
                           "an out-of-range result from anchor height " + juce::String(height));
                }
            }
        }

        beginTest("the two sides mirror");
        {
            // The symmetry claim the finding is about, said in gains: a handle at height h and one
            // at 1 - h get the same pair, swapped. Anything else means one direction can be driven
            // further than the other, which is the bug however the numbers come out.
            for (const float height : { 0.05f, 0.2f, 0.35f, 0.45f })
            {
                expectWithinAbsoluteError(gainAbove(height), gainBelow(1.0f - height), 1.0e-4f);
                expectWithinAbsoluteError(gainBelow(height), gainAbove(1.0f - height), 1.0e-4f);
            }
        }
    }

private:
    // How far either side of the anchor the gains are sampled. Small enough to stay well inside the
    // side being measured at every height tested, and large enough not to be lost to rounding.
    static constexpr float gainProbe = 0.01f;

    /**
        The drag progression the component would anchor at for a handle rendered at `height`.

        The stored shape is `1 - height`, so `1 - parameterValue` is `height` again -- which is the
        whole reason the anchor's two halves live in different spaces, and why this is worth naming
        rather than inlining.
    */
    static float anchorValueFor(const float height)
    {
        return AhdsrGraphComponent::shapeDragProgression(height);
    }

    /** Maps `cursor` through the anchor pair a handle rendered at `height` would produce. */
    static float mapFrom(const float height, const float cursor)
    {
        return AhdsrGraphComponent::tensionDragProgression(cursor, height, anchorValueFor(height));
    }

    /** The map's slope just above the anchor, which is its upward gain. */
    static float gainAbove(const float height)
    {
        return (mapFrom(height, height + gainProbe) - anchorValueFor(height)) / gainProbe;
    }

    /** The map's slope just below the anchor, which is its downward gain. */
    static float gainBelow(const float height)
    {
        return (anchorValueFor(height) - mapFrom(height, height - gainProbe)) / gainProbe;
    }
};

static AhdsrTensionDragTests ahdsrTensionDragTests;

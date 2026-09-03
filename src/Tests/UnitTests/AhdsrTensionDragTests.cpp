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
    The response curve the three tension handles map a drag through, and its inverse.

    Both are static and pure for the same reason the axis-layout functions are: everything else
    about a drag needs a live mouse, and the screenshot harness captures idle state only. So what is
    pinned here is the shape of the mapping -- that the middle is finer than the ends, that nothing
    becomes unreachable, and that the two directions stay symmetric.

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
    }
};

static AhdsrTensionDragTests ahdsrTensionDragTests;

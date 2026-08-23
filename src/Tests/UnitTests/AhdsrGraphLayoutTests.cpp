/*
  ==============================================================================

    AhdsrGraphLayoutTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Modulation/Ahdsr/AhdsrGraphComponent.h"

//==============================================================================

/**
    Covers the two axis-layout functions, which are the part of the graph that can be checked
    without a mouse.

    They are static and pure precisely so this suite can exist: everything else about the component
    -- hit-testing, dragging, the parameter writes -- needs a live pointer, and the screenshot
    harness captures idle state only. So the guarantees pinned here are the ones a silent
    regression would otherwise reach production with: that absolute mode keeps durations
    proportional, and that fit mode simultaneously floors every stage and fills its space exactly.

    Not covered, and manually verified instead: handle hit-testing, the drag-to-parameter writes,
    and the wheel zoom.
*/
class AhdsrGraphLayoutTests : public juce::UnitTest
{
public:
    AhdsrGraphLayoutTests() : juce::UnitTest("AhdsrGraphLayout", "Modulation") {}

    void runTest() override
    {
        using Widths = AhdsrGraphComponent::SegmentWidths;
        using Times = AhdsrGraphComponent::StageTimes;

        beginTest("absolute mode keeps durations proportional, at one shared scale");
        {
            Times times;
            times.attackMs = 2.0f;
            times.holdMs = 0.0f;
            times.decayMs = 500.0f;
            times.releaseMs = 50.0f;

            const Widths widths = AhdsrGraphComponent::absoluteWidths(times, 2.0f, 40.0f);

            expectWithinAbsoluteError(widths.attack, 1.0f, 1.0e-4f);
            expectWithinAbsoluteError(widths.hold, 0.0f, 1.0e-4f);
            expectWithinAbsoluteError(widths.decay, 250.0f, 1.0e-4f);
            expectWithinAbsoluteError(widths.release, 25.0f, 1.0e-4f);

            // The whole point of the mode: a 250x longer stage really is drawn 250x wider, rather
            // than being flattened toward the others for legibility.
            expectWithinAbsoluteError(widths.decay / widths.attack, 250.0f, 1.0e-2f);

            // The plateau passes through untouched, because it is not a duration.
            expectWithinAbsoluteError(widths.plateau, 40.0f, 1.0e-4f);
        }

        beginTest("absolute mode's zero-length stage is drawn at zero width");
        {
            Times times;
            times.holdMs = 0.0f;
            times.attackMs = times.decayMs = times.releaseMs = 100.0f;

            const Widths widths = AhdsrGraphComponent::absoluteWidths(times, 1.0f, 40.0f);
            expectWithinAbsoluteError(widths.hold, 0.0f, 1.0e-4f);
        }

        beginTest("fit mode floors every stage and still fills its space exactly");
        {
            Times times;
            times.attackMs = 0.0f;
            times.holdMs = 0.0f;
            times.decayMs = 1000.0f;
            times.releaseMs = 10.0f;

            const float available = 400.0f;
            const float plateau = 40.0f;
            const float floorPx = 12.0f;
            const Widths widths = AhdsrGraphComponent::fitWidths(times, available, plateau, floorPx);

            // Both guarantees at once, which is what makes the floor-then-share order the right one.
            expect(widths.attack >= floorPx);
            expect(widths.hold >= floorPx);
            expect(widths.decay >= floorPx);
            expect(widths.release >= floorPx);
            expectWithinAbsoluteError(widths.timeWidth(), available - plateau, 1.0e-3f);

            // A zero-length stage is reachable here and only here -- that is the mode's reason to
            // exist, and absolute mode drawing it at zero width is the cost it exists to offset.
            expectWithinAbsoluteError(widths.attack, floorPx, 1.0e-4f);
            expect(widths.decay > widths.release);
        }

        beginTest("fit mode with every duration at zero still fills its space, evenly");
        {
            const Widths widths = AhdsrGraphComponent::fitWidths(Times{}, 400.0f, 40.0f, 12.0f);

            // Times{} leaves all four at zero, so there is no proportion to share by. Not a case the
            // parameter ranges can currently produce -- three of the four have a non-zero minimum --
            // but the function is public and must not divide by that zero.
            expectWithinAbsoluteError(widths.timeWidth(), 360.0f, 1.0e-3f);
            expectWithinAbsoluteError(widths.attack, widths.release, 1.0e-4f);
        }

        beginTest("fit mode abandons the floor rather than overflowing a graph too small for it");
        {
            Times times;
            times.attackMs = times.holdMs = times.decayMs = times.releaseMs = 100.0f;

            // 60px of space for four 12px floors plus a 40px plateau: the floors do not fit.
            const Widths widths = AhdsrGraphComponent::fitWidths(times, 60.0f, 40.0f, 12.0f);

            expect(widths.attack < 12.0f);

            // Overflowing would push the release stage outside the component. Staying inside the
            // area is the guarantee that survives when the floor cannot.
            expectWithinAbsoluteError(widths.timeWidth(), 20.0f, 1.0e-3f);
        }

        beginTest("the plateau is never taken out of the time stages twice");
        {
            Times times;
            times.attackMs = times.holdMs = times.decayMs = times.releaseMs = 250.0f;

            const Widths fit = AhdsrGraphComponent::fitWidths(times, 340.0f, 40.0f, 12.0f);

            // 340 available, 40 of it plateau, so the four stages share exactly 300 -- and the
            // plateau is reported alongside rather than deducted from them a second time.
            expectWithinAbsoluteError(fit.timeWidth(), 300.0f, 1.0e-3f);
            expectWithinAbsoluteError(fit.plateau, 40.0f, 1.0e-4f);
            expectWithinAbsoluteError(fit.timeWidth() + fit.plateau, 340.0f, 1.0e-3f);
        }
    }
};

static AhdsrGraphLayoutTests ahdsrGraphLayoutTests;

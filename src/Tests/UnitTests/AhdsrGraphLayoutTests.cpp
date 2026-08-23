/*
  ==============================================================================

    AhdsrGraphLayoutTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigFactory.h"
#include "Modulation/Ahdsr/AhdsrGraphComponent.h"

//==============================================================================

/**
    Covers the three axis-layout functions, which are the part of the graph that can be checked
    without a mouse.

    They are static and pure precisely so this suite can exist: everything else about the component
    -- hit-testing, dragging, the parameter writes -- needs a live pointer, and the screenshot
    harness captures idle state only. So the guarantees pinned here are the ones a silent
    regression would otherwise reach production with: that the axis keeps durations proportional at
    one authored scale, that a very short envelope really is drawn short at the authored default,
    and that the fit action spans exactly the envelope.

    The short-envelope case is the one that exists because of a real bug rather than in principle.
    While the axis auto-fitted, four sub-millisecond stages were magnified until they filled the
    graph, so the mode meant to make short stages look short did the exact opposite by default.

    Not covered, and manually verified instead: handle hit-testing, the drag-to-parameter writes,
    and the wheel zoom.
*/
class AhdsrGraphLayoutTests : public juce::UnitTest
{
public:
    AhdsrGraphLayoutTests() : juce::UnitTest("AhdsrGraphLayout", "Modulation") {}

    void runTest() override
    {
        using Graph = AhdsrGraphComponent;
        using Widths = AhdsrGraphComponent::SegmentWidths;
        using Times = AhdsrGraphComponent::StageTimes;

        beginTest("the axis keeps durations proportional, at one shared scale");
        {
            Times times;
            times.attackMs = 2.0f;
            times.holdMs = 0.0f;
            times.decayMs = 500.0f;
            times.releaseMs = 50.0f;

            const Widths widths = Graph::absoluteWidths(times, 2.0f, 40.0f);

            expectWithinAbsoluteError(widths.attack, 1.0f, 1.0e-4f);
            expectWithinAbsoluteError(widths.hold, 0.0f, 1.0e-4f);
            expectWithinAbsoluteError(widths.decay, 250.0f, 1.0e-4f);
            expectWithinAbsoluteError(widths.release, 25.0f, 1.0e-4f);

            // The whole point of the axis: a 250x longer stage really is drawn 250x wider, rather
            // than being flattened toward the others for legibility.
            expectWithinAbsoluteError(widths.decay / widths.attack, 250.0f, 1.0e-2f);

            // The plateau passes through untouched, because it is not a duration.
            expectWithinAbsoluteError(widths.plateau, 40.0f, 1.0e-4f);
        }

        beginTest("a zero-length stage is drawn at zero width");
        {
            Times times;
            times.holdMs = 0.0f;
            times.attackMs = times.decayMs = times.releaseMs = 100.0f;

            const Widths widths = Graph::absoluteWidths(times, 1.0f, 40.0f);
            expectWithinAbsoluteError(widths.hold, 0.0f, 1.0e-4f);
        }

        beginTest("a visible span is a width-independent scale");
        {
            // Halving the axis width at a fixed span doubles the milliseconds each pixel carries.
            // That is the property a stored ms-per-pixel would not have: it would keep its number
            // and quietly change what the graph shows.
            expectWithinAbsoluteError(Graph::msPerPixelFor(2000.0f, 320.0f), 6.25f, 1.0e-4f);
            expectWithinAbsoluteError(Graph::msPerPixelFor(2000.0f, 160.0f), 12.5f, 1.0e-4f);

            // Neither argument may produce a division by zero or a scale of zero, however a caller
            // arrives at one -- a graph laid out narrower than its own plateau does exactly that.
            expect(Graph::msPerPixelFor(0.0f, 320.0f) > 0.0f);
            expect(Graph::msPerPixelFor(2000.0f, 0.0f) > 0.0f);
            expect(Graph::msPerPixelFor(2000.0f, -80.0f) > 0.0f);
        }

        beginTest("at the authored default zoom, a sub-millisecond envelope is narrower than the plateau");
        {
            // The bug this whole axis model exists to fix. Four 0.1 ms stages used to be magnified
            // until they filled the graph, so the plateau looked like the shortest thing on screen
            // when it was in truth the only thing with any width at all.
            Times times;
            times.attackMs = times.holdMs = times.decayMs = times.releaseMs = 0.1f;

            // Read from the authored entry rather than hardcoded, so this fails if a future edit
            // sets a default zoom short enough to reintroduce the magnification.
            const auto& config = ConfigFactory::getInstance().getAhdsrGraphConfig(ConfigKeys::AhdsrGraph);
            const float plateau = (float) config.getSustainPlateauWidth();
            const float timeWidth = 400.0f - plateau;

            const Widths widths = Graph::absoluteWidths(
                times, Graph::msPerPixelFor(config.getDefaultVisibleMs(), timeWidth), plateau);

            expect(widths.timeWidth() < plateau);
            expect(widths.timeWidth() < 1.0f);
        }

        beginTest("the fit action spans exactly the envelope, and fills the time axis with it");
        {
            Times times;
            times.attackMs = 5.0f;
            times.holdMs = 0.0f;
            times.decayMs = 1000.0f;
            times.releaseMs = 45.0f;

            expectWithinAbsoluteError(Graph::fitVisibleMs(times), 1050.0f, 1.0e-3f);

            // What the action is for: at the span it sets, the four stages together cover the time
            // axis exactly -- and the plateau sits alongside them rather than being deducted from
            // them a second time.
            const float plateau = 80.0f;
            const float timeWidth = 400.0f - plateau;
            const Widths widths = Graph::absoluteWidths(
                times, Graph::msPerPixelFor(Graph::fitVisibleMs(times), timeWidth), plateau);

            expectWithinAbsoluteError(widths.timeWidth(), timeWidth, 1.0e-3f);
            expectWithinAbsoluteError(widths.timeWidth() + widths.plateau, 400.0f, 1.0e-3f);
            expectWithinAbsoluteError(widths.plateau, plateau, 1.0e-4f);
        }

        beginTest("fitting a zero-length envelope still yields a usable scale");
        {
            // Times{} leaves all four at zero. Not a case the parameter ranges can currently
            // produce -- three of the four have a non-zero minimum -- but the function is public
            // and a span of zero would divide the whole axis by nothing.
            expect(Graph::fitVisibleMs(Times{}) > 0.0f);
            expect(Graph::msPerPixelFor(Graph::fitVisibleMs(Times{}), 320.0f) > 0.0f);
        }
    }
};

static AhdsrGraphLayoutTests ahdsrGraphLayoutTests;

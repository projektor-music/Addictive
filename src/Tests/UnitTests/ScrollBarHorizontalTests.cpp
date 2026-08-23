/*
  ==============================================================================

    ScrollBarHorizontalTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/Interactive/ScrollBarHorizontalComponent.h"

//==============================================================================

/**
    Covers the thumb geometry, which is the whole of what a scrollbar gets wrong.

    `thumbFor()` is static and pure precisely so this suite can exist: everything else about the
    component -- the press, the drag, the hover state -- needs a live pointer, and the screenshot
    harness captures idle state only.

    The case worth naming is the last one. A thumb's left edge can only travel `track width - thumb
    width`, so scaling its position by the track's full width overshoots the right edge by exactly
    one thumb width. It is the classic error in a hand-rolled scrollbar, it looks almost right at
    small thumb widths, and a screenshot baseline of a *partly* scrolled bar would not necessarily
    show it. Scrolling fully to the end is what makes it obvious, so that is asserted directly.
*/
class ScrollBarHorizontalTests : public juce::UnitTest
{
public:
    ScrollBarHorizontalTests() : juce::UnitTest("ScrollBarHorizontal", "Graphics") {}

    void runTest() override
    {
        using Bar = ScrollBarHorizontalComponent;
        const juce::Rectangle<float> track(0.0f, 0.0f, 200.0f, 4.0f);

        beginTest("the thumb's width is the window's share of the extent");
        {
            const auto thumb = Bar::thumbFor(track, 0.0f, 500.0f, 2000.0f, 12.0f);
            expectWithinAbsoluteError(thumb.getWidth(), 50.0f, 1.0e-3f);
            expectWithinAbsoluteError(thumb.getX(), 0.0f, 1.0e-3f);
        }

        beginTest("a window covering the whole extent fills the track and cannot move");
        {
            const auto thumb = Bar::thumbFor(track, 0.0f, 2000.0f, 2000.0f, 12.0f);
            expectWithinAbsoluteError(thumb.getWidth(), track.getWidth(), 1.0e-3f);
            expectWithinAbsoluteError(thumb.getX(), track.getX(), 1.0e-3f);
        }

        beginTest("scrolled fully to the end, the thumb's RIGHT edge lands on the track's");
        {
            // The off-by-a-thumb case. Position is measured against the thumb's travel, so a start
            // of extent - visible must put the thumb's right edge exactly on the track's right
            // edge -- not one thumb width past it.
            const auto thumb = Bar::thumbFor(track, 1500.0f, 500.0f, 2000.0f, 12.0f);
            expectWithinAbsoluteError(thumb.getRight(), track.getRight(), 1.0e-3f);
            expectWithinAbsoluteError(thumb.getX(), 150.0f, 1.0e-3f);
        }

        beginTest("the thumb never leaves the track, however far out of range the start is");
        {
            for (const float start : { -1000.0f, 0.0f, 1000.0f, 2000.0f, 99999.0f })
            {
                const auto thumb = Bar::thumbFor(track, start, 500.0f, 2000.0f, 12.0f);
                expect(thumb.getX() >= track.getX() - 1.0e-3f, "thumb left of the track at start " + juce::String(start));
                expect(thumb.getRight() <= track.getRight() + 1.0e-3f, "thumb right of the track at start " + juce::String(start));
            }
        }

        beginTest("the minimum width holds at deep zoom, and never exceeds the track");
        {
            // A window one ten-thousandth of the extent is 0.02px of a 200px track -- invisible and
            // unhittable without the floor.
            const auto deep = Bar::thumbFor(track, 0.0f, 0.2f, 2000.0f, 12.0f);
            expectWithinAbsoluteError(deep.getWidth(), 12.0f, 1.0e-3f);

            // The floor must not win against a track narrower than it, or the thumb would hang off
            // the end of its own groove.
            const juce::Rectangle<float> narrow(0.0f, 0.0f, 6.0f, 4.0f);
            const auto clamped = Bar::thumbFor(narrow, 0.0f, 0.2f, 2000.0f, 12.0f);
            expectWithinAbsoluteError(clamped.getWidth(), narrow.getWidth(), 1.0e-3f);
        }

        beginTest("a degenerate range yields a full-width thumb rather than dividing by zero");
        {
            // Not reachable through setView(), which floors both -- but the function is public and
            // must not produce a NaN for a caller that has not.
            const auto zeroed = Bar::thumbFor(track, 0.0f, 0.0f, 0.0f, 12.0f);
            expect(zeroed.getWidth() > 0.0f);
            expect(! std::isnan(zeroed.getX()));
            expectWithinAbsoluteError(zeroed.getWidth(), track.getWidth(), 1.0e-3f);
        }

        beginTest("the thumb is offset by the track's own x");
        {
            // The bar's content box need not start at zero once it carries a margin or padding, so
            // the returned rectangle has to be in the same space the track was given in.
            const juce::Rectangle<float> offset(40.0f, 2.0f, 200.0f, 4.0f);
            const auto thumb = Bar::thumbFor(offset, 1500.0f, 500.0f, 2000.0f, 12.0f);
            expectWithinAbsoluteError(thumb.getRight(), offset.getRight(), 1.0e-3f);
            expectWithinAbsoluteError(thumb.getY(), offset.getY(), 1.0e-3f);
        }
    }
};

static ScrollBarHorizontalTests scrollBarHorizontalTests;

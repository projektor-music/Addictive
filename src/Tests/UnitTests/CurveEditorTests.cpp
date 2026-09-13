/*
  ==============================================================================

    CurveEditorTests.cpp
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Util/Constants.h"

#include "Core/Curve/DrawableCurve.h"
#include "Graphics/Components/CurveEditorComponent.h"

#include "Modulation/Ahdsr/AhdsrGraphComponent.h"
#include "Modulation/EnvelopeCurve.h"

//==============================================================================

/**
    Covers the four gestures the curve editor offers, plus the one property that makes it an editor
    of shared state rather than of its own.

    **Every gesture is asserted against DOMAIN STATE, not against the component.** An editor that
    moved a handle and repainted convincingly while writing nothing would pass any test that only
    read it back through its own accessor, and the failure would present as a curve that reverts on
    the next preset load. So each case drives a mouse and then reads the registry.

    The reverse direction gets its own case, because it is the half no gesture exercises: a curve
    rewritten underneath the editor -- a preset load, or a modulator -- has to redraw it. That is a
    polled watch rather than a push, so the case ticks the watcher rather than waiting on a timer.

    **The bend gesture is asserted to be AhdsrGraphComponent's, value for value.** Two different
    feels for one shared piece of arithmetic would be a defect even if each were reasonable alone,
    and the two components sit in one plugin under one modifier ruleset.

    Deliberately not covered: how any of it LOOKS. Whether a handle is easy to grab, whether the grid
    reads, whether the fill is too strong -- none of that is reachable from a headless render, and
    the screenshot baselines only pin that it has not changed rather than that it is right.
*/
class CurveEditorTests : public juce::UnitTest
{
public:
    CurveEditorTests() : juce::UnitTest("CurveEditor", "Graphics") {}

    void runTest() override
    {
        beginTest("the bend gesture is the envelope graph's, value for value");
        {
            // Reproduces the graph's own sequence from its own public statics, which is what makes
            // this an assertion about sharing rather than about two implementations agreeing today.
            for (const float anchorCursor : { 0.0f, 0.25f, 0.5f, 0.9f, 1.0f })
            {
                for (const float anchorValue : { 0.0f, 0.3f, 0.5f, 0.8f, 1.0f })
                {
                    for (const float cursor : { 0.0f, 0.2f, 0.5f, 0.75f, 1.0f })
                    {
                        const float coarse = EnvelopeCurve::shapeForMidpointHeight(
                            AhdsrGraphComponent::shapeDragResponse(
                                AhdsrGraphComponent::tensionDragProgression(cursor, anchorCursor,
                                                                            anchorValue)));

                        expectEquals(CurveEditorComponent::shapeForBendDrag(cursor, anchorCursor,
                                                                            anchorValue, false),
                                     coarse);

                        const float fineProgression =
                            juce::jlimit(0.0f, 1.0f,
                                         anchorValue + (cursor - anchorCursor)
                                             / (float) Constants::ctrlFineDragRatio);

                        const float fine = EnvelopeCurve::shapeForMidpointHeight(
                            AhdsrGraphComponent::shapeDragResponse(fineProgression));

                        expectEquals(CurveEditorComponent::shapeForBendDrag(cursor, anchorCursor,
                                                                            anchorValue, true),
                                     fine);
                    }
                }
            }
        }

        beginTest("an anchor round-trips a stored shape, so grabbing a bend handle does not snap it");
        {
            // The property the anchor exists for: taking it and immediately releasing at the same
            // cursor has to give the shape back, or the curve would jump the instant it was touched.
            for (const float shape : { 0.1f, 0.3f, EnvelopeCurve::linear, 0.7f, 0.9f })
            {
                const float anchor = CurveEditorComponent::bendAnchorFor(shape);
                const float returned = CurveEditorComponent::shapeForBendDrag(0.5f, 0.5f, anchor, false);

                expectWithinAbsoluteError(returned, shape, 1.0e-4f);
            }
        }

        beginTest("the two axis mappings are the identity and its flip, and nothing else");
        {
            // Stated as a case rather than left implicit, because a reader looking at the paint code
            // has to know which axis flips. Y does, because a value of 1 is drawn at the TOP and
            // screen y grows downward.
            expectEquals(CurveEditorComponent::positionToFraction(0.0f), 0.0f);
            expectEquals(CurveEditorComponent::positionToFraction(1.0f), 1.0f);
            expectEquals(CurveEditorComponent::valueToFraction(0.0f), 1.0f);
            expectEquals(CurveEditorComponent::valueToFraction(1.0f), 0.0f);
        }

        beginTest("snapToDivisions rounds to the nearest step, and no grid leaves a value alone");
        {
            // Zero is the count that means "no grid", and it is the only one that does: it has no
            // step to land on, so it answers every value unchanged.
            for (const float value : { 0.0f, 0.3f, 0.5f, 0.77f, 1.0f })
                expectEquals(CurveEditorComponent::snapToDivisions(value, 0), value,
                             "a division count of zero snapped");

            // One step spans the whole axis, so it is a real grid of two lines rather than none:
            // everything below the middle lands on 0 and everything above it on 1.
            expectEquals(CurveEditorComponent::snapToDivisions(0.3f, 1), 0.0f);
            expectEquals(CurveEditorComponent::snapToDivisions(0.77f, 1), 1.0f);

            expectEquals(CurveEditorComponent::snapToDivisions(0.0f, 16), 0.0f);
            expectEquals(CurveEditorComponent::snapToDivisions(1.0f, 16), 1.0f);

            // A sixteenth is 0.0625, so these are the two sides of the midpoint between the third
            // and fourth steps -- the pair a rounding that went one way only would fail on.
            expectWithinAbsoluteError(CurveEditorComponent::snapToDivisions(0.20f, 16), 0.1875f, 1.0e-6f);
            expectWithinAbsoluteError(CurveEditorComponent::snapToDivisions(0.22f, 16), 0.25f, 1.0e-6f);

            // Total over the whole axis: every result is a multiple of the step and inside 0..1.
            for (int step = 0; step <= 100; ++step)
            {
                const float snappedValue = CurveEditorComponent::snapToDivisions((float) step / 100.0f, 16);

                expect(snappedValue >= 0.0f && snappedValue <= 1.0f, "a snap left the axis");
                expectWithinAbsoluteError(snappedValue * 16.0f, std::round(snappedValue * 16.0f), 1.0e-4f,
                                          "a snap landed between two steps");
            }
        }

        beginTest("dragging a point writes the move into domain state");
        {
            Fixture fixture;

            // The right endpoint, dragged to the bottom of the box. It is pinned in x, so this also
            // pins that the pin survives a drag rather than only a direct call.
            fixture.press(fixture.positionOf(1.0f, 1.0f));
            fixture.drag(fixture.positionOf(1.0f, 0.0f));
            fixture.release();

            expectEquals(fixture.storedValue(1), 0.0f, "the drag did not reach domain state");
            expectEquals(fixture.storedPosition(1), 1.0f, "the endpoint left x = 1");

            // And the editor is reading back what it wrote, rather than holding a private copy that
            // happens to agree.
            expectEquals(fixture.editor.getCurve().getPoint(1).y, 0.0f);
        }

        beginTest("a double-click adds a point where it was clicked");
        {
            Fixture fixture;

            fixture.doubleClick(fixture.positionOf(0.5f, 0.25f));

            expectEquals(fixture.activeCount(), 3, "no point was added");
            expectWithinAbsoluteError(fixture.storedPosition(1), 0.5f, 0.02f);
            expectWithinAbsoluteError(fixture.storedValue(1), 0.25f, 0.02f);
        }

        beginTest("a double-click on an existing point adds nothing");
        {
            Fixture fixture;

            fixture.doubleClick(fixture.positionOf(0.0f, 1.0f));

            expectEquals(fixture.activeCount(), 2,
                         "double-clicking a handle stacked a second point on it");
        }

        beginTest("a right-click removes a point, and refuses the two endpoints");
        {
            Fixture fixture;

            fixture.doubleClick(fixture.positionOf(0.5f, 0.25f));
            expectEquals(fixture.activeCount(), 3);

            fixture.rightClick(fixture.positionOf(0.0f, 1.0f));
            expectEquals(fixture.activeCount(), 3, "the first point was removed");

            fixture.rightClick(fixture.positionOf(1.0f, 1.0f));
            expectEquals(fixture.activeCount(), 3, "the last point was removed");

            fixture.rightClick(fixture.positionOf(0.5f, 0.25f));
            expectEquals(fixture.activeCount(), 2, "the interior point was not removed");
        }

        beginTest("a curve rewritten underneath the editor redraws it");
        {
            Fixture fixture;

            // What a preset load does: write the entry directly, with the editor holding no idea
            // that anything happened.
            DrawableCurve loaded;
            loaded.movePoint(0, 0.0f, 0.1f);
            loaded.movePoint(1, 1.0f, 0.9f);
            loaded.addPoint(0.3f, 0.6f);
            loaded.writeTo(fixture.registry, fixture.handle);

            expectEquals(fixture.editor.getCurve().getPointCount(), 2,
                         "the editor cannot have noticed before the watcher ticked");

            fixture.tickWatcher();

            expectEquals(fixture.editor.getCurve().getPointCount(), 3, "the watch did not fire");
            expectEquals(fixture.editor.getCurve().getPoint(1).x, 0.3f);
            expectEquals(fixture.editor.getCurve().getPoint(0).y, 0.1f);
        }

        beginTest("a drag on empty space moves nothing");
        {
            Fixture fixture;

            const float before = fixture.storedValue(0);

            // Nowhere near a handle or a bend: the flat default curve's only bend handle sits at
            // mid-height, and this is a quarter of the way up at a third across.
            fixture.press(fixture.positionOf(0.33f, 0.25f));
            fixture.drag(fixture.positionOf(0.33f, 0.75f));
            fixture.release();

            expectEquals(fixture.storedValue(0), before);
            expectEquals(fixture.activeCount(), 2);
        }
    }

private:
    /**
        An editor over block 0's curve entry, sized so a curve position maps onto a real pixel.

        The size is not arbitrary: the component is laid out at its own padding, so a plotting area
        has to be large enough that the grab radius does not swallow the whole box -- a nine-pixel
        radius on a fifty-pixel plot would make every press land on every handle at once.
    */
    struct Fixture
    {
        Fixture()
            : watcher(registry),
              handle(registry.resolve(DomainStateConfigs::insertCurveID(0))),
              editor(ConfigKeys::RemapCurveEditor, registry, watcher, handle)
        {
            editor.setBounds(0, 0, 600, 400);
        }

        /** Where curve position `x` and value `y` fall, in the editor's own coordinates. */
        [[nodiscard]] juce::Point<float> positionOf(const float x, const float y) const
        {
            const auto plot = editor.getContentBounds().toFloat();

            return { plot.getX() + CurveEditorComponent::positionToFraction(x) * plot.getWidth(),
                     plot.getY() + CurveEditorComponent::valueToFraction(y) * plot.getHeight() };
        }

        void press(const juce::Point<float> position) { editor.mouseDown(eventAt(position, {}, 1)); }
        void drag(const juce::Point<float> position)  { editor.mouseDrag(eventAt(position, {}, 1)); }
        void release()                                { editor.mouseUp(eventAt({ 0.0f, 0.0f }, {}, 1)); }

        /** A double-click, driven the way JUCE delivers one: a press first, then the callback. */
        void doubleClick(const juce::Point<float> position)
        {
            editor.mouseDown(eventAt(position, {}, 2));
            editor.mouseDoubleClick(eventAt(position, {}, 2));
            editor.mouseUp(eventAt(position, {}, 2));
        }

        void rightClick(const juce::Point<float> position)
        {
            editor.mouseDown(eventAt(position, juce::ModifierKeys::rightButtonModifier, 1));
        }

        /** Ticks the watcher enough times to clear its rate divisor, whatever that divisor is. */
        void tickWatcher()
        {
            for (int tick = 0; tick < 8; ++tick)
                watcher.timerCallback();
        }

        [[nodiscard]] int activeCount() const { return registry.getActiveCount(handle); }

        [[nodiscard]] float storedPosition(const int point) const
        {
            return registry.get(handle, point, DomainStateConfigs::insertCurveXLane);
        }

        [[nodiscard]] float storedValue(const int point) const
        {
            return registry.get(handle, point, DomainStateConfigs::insertCurveYLane);
        }

        DomainStateRegistry registry;
        DomainStateWatcher watcher;

        // Before the editor, which is constructed from it -- member initialisation runs in
        // declaration order, so the other way round would hand the editor an unresolved handle.
        DomainStateRegistry::Handle handle;
        CurveEditorComponent editor;

    private:
        /** A synthetic event at `position`, since a headless test has no real mouse to move. */
        [[nodiscard]] juce::MouseEvent eventAt(const juce::Point<float> position,
                                               const juce::ModifierKeys mods,
                                               const int clicks)
        {
            return { juce::Desktop::getInstance().getMainMouseSource(),
                     position, mods, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                     &editor, &editor, juce::Time::getCurrentTime(),
                     position, juce::Time::getCurrentTime(), clicks, false };
        }
    };
};

static CurveEditorTests curveEditorTests;

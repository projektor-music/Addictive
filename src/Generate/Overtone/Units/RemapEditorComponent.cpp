/*
  ==============================================================================

    RemapEditorComponent.cpp
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "RemapEditorComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Util/Constants.h"

#include "Generate/Overtone/Inserts/RemapInsert.h"

#include "Graphics/Configs/ConfigFactory.h"

// Reached for its three drag statics and nothing else. The bend gesture is already implemented and
// already tested there; a second copy of it here would be two different feels for one piece of
// shared arithmetic, sitting a tab apart in one plugin under one modifier ruleset.
#include "Modulation/Ahdsr/AhdsrGraphComponent.h"
#include "Modulation/EnvelopeCurve.h"

//==============================================================================

namespace
{
    /**
        How often the curve entry's version is checked, as a divisor of the watcher's tick.

        The same divisor the insert slot uses for its own entries. A curve moves under this component
        only on a preset load or an edit from somewhere else -- never at audio rate -- so a slower
        poll costs nothing anyone can see.
    */
    constexpr int watchRateDivisor = 4;

    /**
        The three curve values worth marking, because each is neutral for one of the three targets.

        Drawn as lines rather than as an axis label, because one curve feeds all three and there is
        no single unit to label the axis with. A user driving ratio needs to see where 0.5 is; a user
        driving volume needs to see where 1 is.
    */
    constexpr std::array<float, 3> neutralLevels { 0.0f, 0.5f, 1.0f };
}

//==============================================================================

RemapEditorComponent::RemapEditorComponent(const ConfigKeys::CurveEditorType key,
                                           DomainStateRegistry& domainStateReference,
                                           DomainStateWatcher& watcherReference,
                                           const int block)
    : config(ConfigFactory::getInstance().getCurveEditorConfig(key)),
      domainState(domainStateReference),
      watcher(watcherReference)
{
    curveHandle = domainState.resolve(DomainStateConfigs::insertCurveID(block));

    jassert(curveHandle.isValid());

    reloadFromState();

    // Polled rather than pushed to, so a preset load and a modulator writing the same entry both
    // redraw this without either of them knowing it exists.
    watcher.watch(this, curveHandle, watchRateDivisor, [this] { reloadFromState(); });
}

RemapEditorComponent::~RemapEditorComponent()
{
    watcher.unwatchAll(this);
}

//==============================================================================

float RemapEditorComponent::shapeForBendDrag(const float cursor, const float anchorCursor,
                                             const float anchorValue, const bool fine)
{
    // The coarse drag rescales each side of the anchor separately so both extremes stay reachable
    // from any grab point. The fine drag deliberately does not: it exists to move the handle LESS
    // than the pointer, so reaching the ends is not what it is for. The two agree exactly at
    // cursor == anchorCursor, which is what keeps the Ctrl transition jump-free.
    const float progression =
        fine ? juce::jlimit(0.0f, 1.0f,
                            anchorValue + (cursor - anchorCursor) / (float) Constants::ctrlFineDragRatio)
             : AhdsrGraphComponent::tensionDragProgression(cursor, anchorCursor, anchorValue);

    return EnvelopeCurve::shapeForMidpointHeight(AhdsrGraphComponent::shapeDragResponse(progression));
}

float RemapEditorComponent::bendAnchorFor(const float shape)
{
    // The 1 - shape is shapeForMidpointHeight()'s own inversion undone: that function's result is
    // one minus the height it was handed, which is what makes the mid-handle drag exact.
    return AhdsrGraphComponent::shapeDragProgression(1.0f - shape);
}

//==============================================================================

juce::Colour RemapEditorComponent::colour(const ConfigKeys::StateColorType key)
{
    const auto& role = ConfigFactory::getInstance().getStateColorConfig(key);

    return ColorManager::getInstance().get(role.getBase());
}

void RemapEditorComponent::reloadFromState()
{
    curve.readFrom(domainState, curveHandle);

    repaint();
}

void RemapEditorComponent::pushToState()
{
    curve.writeTo(domainState, curveHandle);

    // Repainted here rather than waiting for the watch to notice: the watcher polls on a divisor of
    // its own timer, so a drag that only redrew when the poll came round would visibly lag the
    // pointer.
    repaint();
}

//==============================================================================

juce::Point<float> RemapEditorComponent::pointCentre(const int index) const
{
    const auto plot = getContentBounds().toFloat();
    const auto point = curve.getPoint(index);

    return { plot.getX() + positionToFraction(point.x) * plot.getWidth(),
             plot.getY() + valueToFraction(point.y) * plot.getHeight() };
}

juce::Point<float> RemapEditorComponent::bendCentre(const int index) const
{
    const auto plot = getContentBounds().toFloat();

    const auto start = curve.getPoint(index);
    const auto end   = curve.getPoint(index + 1);

    // Horizontally the segment's midpoint; vertically wherever the CURVE is at that midpoint, not
    // the midpoint of the two levels. A handle that sat between the levels would drift off its own
    // line as soon as the segment was bent, which is exactly when it is being looked at.
    const float middle = 0.5f * (start.x + end.x);

    return { plot.getX() + positionToFraction(middle) * plot.getWidth(),
             plot.getY() + valueToFraction(curve.valueAt(middle)) * plot.getHeight() };
}

int RemapEditorComponent::pointAt(const juce::Point<float> position) const
{
    const float radius = config.getGrabRadius();

    for (int index = 0; index < curve.getPointCount(); ++index)
        if (pointCentre(index).getDistanceFrom(position) <= radius)
            return index;

    return -1;
}

int RemapEditorComponent::bendAt(const juce::Point<float> position) const
{
    const float radius = config.getGrabRadius();

    for (int segment = 0; segment + 1 < curve.getPointCount(); ++segment)
        if (bendCentre(segment).getDistanceFrom(position) <= radius)
            return segment;

    return -1;
}

juce::Point<float> RemapEditorComponent::toCurveSpace(const juce::Point<float> position) const
{
    const auto plot = getContentBounds().toFloat();

    // A zero-width or zero-height plot is what a component gets before it is ever resized, and a
    // headless test can drive a mouse at one. Answering the origin keeps every caller total.
    if (plot.getWidth() <= 0.0f || plot.getHeight() <= 0.0f)
        return { 0.0f, 0.0f };

    const float x = juce::jlimit(0.0f, 1.0f, (position.x - plot.getX()) / plot.getWidth());
    const float y = juce::jlimit(0.0f, 1.0f, (position.y - plot.getY()) / plot.getHeight());

    return { x, 1.0f - y };
}

//==============================================================================

void RemapEditorComponent::paint(juce::Graphics& g)
{
    const auto plot = getContentBounds().toFloat();

    if (plot.getWidth() <= 0.0f || plot.getHeight() <= 0.0f)
        return;

    g.setColour(colour(config.getBackgroundKey()));
    g.fillRect(plot);

    // The border goes down FIRST, under everything else, and that is not a stylistic choice. Both
    // endpoints are pinned to x = 0 and x = 1, and a flat default curve sits at y = 1 -- so the
    // curve and two of its handles land exactly on this rectangle. Stroking it last painted over
    // all three, and a freshly opened editor read as an empty box with no curve in it at all.
    g.setColour(colour(config.getOutlineKey()));
    g.drawRect(plot, config.getOutlineWidth());

    // One gridline per octave of harmonics, which is what makes a logarithmic axis readable at all:
    // these fall on harmonics 2, 4, 8 ... 256, so a user can see that the left half is the first
    // four and a half octaves rather than the first half of the spectrum.
    //
    // Their positions come from RemapInsert's own mapping rather than from an even division, even
    // though the two agree today. The mapping is the thing that decides where a harmonic reads the
    // curve; a grid drawn from a second copy of it would be a picture of an axis the sound does not
    // use the moment either changed.
    g.setColour(colour(config.getGridKey()));

    for (int harmonic = 2; harmonic < Constants::harmonicAmount; harmonic *= 2)
    {
        const float x = plot.getX()
                            + plot.getWidth() * positionToFraction(
                                  RemapInsert::harmonicToCurvePosition(harmonic - 1));

        g.drawLine(x, plot.getY(), x, plot.getBottom(), config.getGridWidth());
    }

    for (const float level : neutralLevels)
    {
        const float y = plot.getY() + valueToFraction(level) * plot.getHeight();

        g.drawLine(plot.getX(), y, plot.getRight(), y, config.getGridWidth());
    }

    // Sampled from valueAt() and nothing else, at a fixed count rather than per pixel: a paint then
    // costs the same however wide the window is dragged.
    const int steps = juce::jmax(2, config.getCurveResolution());

    juce::Path line;

    for (int step = 0; step <= steps; ++step)
    {
        const float position = (float) step / (float) steps;
        const float x = plot.getX() + positionToFraction(position) * plot.getWidth();
        const float y = plot.getY() + valueToFraction(curve.valueAt(position)) * plot.getHeight();

        if (step == 0)
            line.startNewSubPath(x, y);
        else
            line.lineTo(x, y);
    }

    // Closed downward and filled before the line is stroked, so the fill reads as "how much of the
    // range this curve is asking for" without ever covering the line itself.
    juce::Path fill(line);
    fill.lineTo(plot.getRight(), plot.getBottom());
    fill.lineTo(plot.getX(), plot.getBottom());
    fill.closeSubPath();

    const auto curveColour = colour(config.getCurveKey());

    g.setColour(curveColour.withAlpha(config.getCurveFillOpacity()));
    g.fillPath(fill);

    g.setColour(curveColour);
    g.strokePath(line, juce::PathStrokeType(config.getCurveThickness()));

    // Bend handles first, so a control point drawn on top of one reads as the primary control --
    // the same order they are hit-tested in.
    g.setColour(colour(config.getBendHandleKey()));

    for (int segment = 0; segment + 1 < curve.getPointCount(); ++segment)
    {
        const auto centre = bendCentre(segment);
        const float radius = config.getBendHandleRadius();

        g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    }

    g.setColour(colour(config.getHandleKey()));

    for (int index = 0; index < curve.getPointCount(); ++index)
    {
        const auto centre = pointCentre(index);
        const float radius = config.getHandleRadius();

        g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    }
}

//==============================================================================

void RemapEditorComponent::mouseDown(const juce::MouseEvent& e)
{
    const auto position = e.position;

    // Control points before bend handles: a bend handle sits on the line between two points and can
    // overlap one on a short segment, and the point is the primary control.
    const int point = pointAt(position);

    if (e.mods.isPopupMenu())
    {
        // A right-click removes, and only a point. The two endpoints refuse, because they are what
        // pin the axis to 0 and 1 -- so a curve without them would leave valueAt() with an axis that
        // no longer spans its own domain.
        if (point >= 0 && curve.removePoint(point))
            pushToState();

        return;
    }

    if (point >= 0)
    {
        grabbed = Grab::Point;
        grabbedIndex = point;

        return;
    }

    if (const int segment = bendAt(position); segment >= 0)
    {
        grabbed = Grab::Bend;
        grabbedIndex = segment;
        bendAnchored = false;

        return;
    }

    grabbed = Grab::None;
    grabbedIndex = -1;
}

void RemapEditorComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (grabbed == Grab::None)
        return;

    if (grabbed == Grab::Point)
    {
        const auto target = toCurveSpace(e.position);

        // Positional, unlike the bend: the point goes where the pointer is, and the curve clamps it
        // against its neighbours rather than this deciding what is legal.
        curve.movePoint(grabbedIndex, target.x, target.y);
        pushToState();

        return;
    }

    dragBend(e.position);
}

void RemapEditorComponent::dragBend(const juce::Point<float> position)
{
    const auto start = curve.getPoint(grabbedIndex);
    const auto end   = curve.getPoint(grabbedIndex + 1);

    const float span = end.y - start.y;

    // A segment between two equal levels is a flat line with no bend to see, so there is nothing a
    // drag there could mean. Leaving the shape alone is the honest answer; the alternative divides
    // by a vanishing denominator and flings the curve to an extreme.
    if (std::abs(span) < 1.0e-4f)
        return;

    // Undoing the segment's own mapping recovers the curve's 0..1 progression, which is what a shape
    // is defined against. Without it, bending a falling segment upward would bend it the wrong way.
    const float cursor = juce::jlimit(0.0f, 1.0f, (toCurveSpace(position).y - start.y) / span);

    // Read live rather than from the event, matching every other draggable control in the plugin, so
    // Ctrl engages and disengages mid-drag.
    const bool fine = juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();

    // Re-anchored on the Ctrl transition as well as at the start of the gesture. Without the
    // transition case the handle would jump the instant the modifier moved, in both directions.
    if (! bendAnchored || fine != bendFine)
    {
        bendAnchorCursor = cursor;
        bendAnchorValue = bendAnchorFor(start.shape);
        bendAnchored = true;
        bendFine = fine;
    }

    curve.setSegmentShape(grabbedIndex, shapeForBendDrag(cursor, bendAnchorCursor, bendAnchorValue, fine));
    pushToState();
}

void RemapEditorComponent::mouseUp(const juce::MouseEvent& e)
{
    juce::ignoreUnused(e);

    grabbed = Grab::None;
    grabbedIndex = -1;
    bendAnchored = false;
}

void RemapEditorComponent::mouseDoubleClick(const juce::MouseEvent& e)
{
    // Only in empty space. Double-clicking a handle is how a user grabs one twice in quick
    // succession, and answering that with a second point stacked on the first would be a surprise.
    if (pointAt(e.position) >= 0)
        return;

    const auto target = toCurveSpace(e.position);

    if (curve.addPoint(target.x, target.y) < 0)
        return;

    pushToState();
}

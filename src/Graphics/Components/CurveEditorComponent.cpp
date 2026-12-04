/*
  ==============================================================================

    CurveEditorComponent.cpp
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "CurveEditorComponent.h"

#include <cmath>

#include "Core/Managers/ColorManager.h"
#include "Core/Util/Constants.h"
#include "Graphics/Navigation/NavigationStep.h"

#include "Graphics/Configs/ConfigFactory.h"

// Reached for its three drag statics and nothing else. The bend gesture is already implemented and
// already tested there; a second copy of it here would be two different feels for one piece of
// shared arithmetic, sitting a tab apart in one plugin under one modifier ruleset.
#include "Modulation/Ahdsr/AhdsrGraphComponent.h"
#include "Modulation/EnvelopeCurve.h"
#include "Manual/ManualAnchor.h"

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
        How wide one grid control is drawn, as a multiple of the strip's own height.

        Tied to the strip rather than to the editor's width, so the three controls stay the size of
        the row they sit in however wide the window is dragged.
    */
    constexpr int gridControlWidthInStripHeights = 4;

    /** The gap between two grid controls, in pixels. */
    constexpr int gridControlGap = 4;

    /** How many decimals a division count reads with: none, since it is a count of steps. */
    constexpr int gridDivisionDecimals = 0;
}

//==============================================================================

CurveEditorComponent::CurveEditorComponent(const ConfigKeys::CurveEditorType key,
                                           DomainStateRegistry& domainStateReference,
                                           DomainStateWatcher& watcherReference,
                                           const DomainStateRegistry::Handle curveEntry,
                                           std::optional<GridBinding> gridBinding)
    : config(ConfigFactory::getInstance().getCurveEditorConfig(key)),
      domainState(domainStateReference),
      watcher(watcherReference),
      curveHandle(curveEntry),
      grid(gridBinding)
{
    // A navigation level: a bordered section the keyboard steps into.
    setNavigationRole(Role::Level);

    // The curve entry's ID by default; an owner with a manual section of its own overrides it.
    ManualAnchor::set(*this, domainState.getId(curveHandle));

    reloadFromState();

    // Polled rather than pushed to, so a preset load and a modulator writing the same entry both
    // redraw this without either of them knowing it exists.
    watcher.watch(this, curveHandle, watchRateDivisor, [this] { reloadFromState(); });

    if (! grid.has_value())
        return;

    divisionsXEditable = std::make_unique<DomainStateEditableParameter>(
                             domainState, watcher, grid->divisionsX, 0, "Grid X",
                             ParameterFormats::Unit::Normalised, gridDivisionDecimals);
    divisionsYEditable = std::make_unique<DomainStateEditableParameter>(
                             domainState, watcher, grid->divisionsY, 0, "Grid Y",
                             ParameterFormats::Unit::Normalised, gridDivisionDecimals);

    divisionsXField = std::make_unique<TextLabelDraggableComponent>(config.getDivisionFieldKey(),
                                                                   *divisionsXEditable);
    divisionsYField = std::make_unique<TextLabelDraggableComponent>(config.getDivisionFieldKey(),
                                                                   *divisionsYEditable);

    snapToggle = std::make_unique<ButtonTextComponent>(config.getSnapToggleKey(), "Off");
    ManualAnchor::set(*snapToggle, domainState.getId(grid->snapEnabled));
    snapToggle->onToggle = [this](const bool on)
    {
        domainState.set(grid->snapEnabled, 0, on ? 1.0f : 0.0f);

        // Here as well as on the watch, so the text follows a click rather than the next poll.
        refreshSnapToggle();
    };

    divisionsXLabel = std::make_unique<TextLabelStaticComponent>(config.getLabelKey(), "Grid X");
    divisionsYLabel = std::make_unique<TextLabelStaticComponent>(config.getLabelKey(), "Grid Y");
    snapLabel = std::make_unique<TextLabelStaticComponent>(config.getLabelKey(), "Grid Snap");

    refreshSnapToggle();

    addAndMakeVisible(divisionsXField.get());
    addAndMakeVisible(divisionsYField.get());
    addAndMakeVisible(snapToggle.get());

    addAndMakeVisible(divisionsXLabel.get());
    addAndMakeVisible(divisionsYLabel.get());
    addAndMakeVisible(snapLabel.get());

    // All three watched, not only the curve: a division changed from anywhere -- a preset load, the
    // field beside it -- moves both the drawn grid and where the next drag lands.
    watcher.watch(this, grid->divisionsX, watchRateDivisor, [this] { repaint(); });
    watcher.watch(this, grid->divisionsY, watchRateDivisor, [this] { repaint(); });
    watcher.watch(this, grid->snapEnabled, watchRateDivisor, [this] { refreshSnapToggle(); });
}

CurveEditorComponent::~CurveEditorComponent()
{
    watcher.unwatchAll(this);
}

//==============================================================================

float CurveEditorComponent::shapeForBendDrag(const float cursor, const float anchorCursor,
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

float CurveEditorComponent::bendAnchorFor(const float shape)
{
    // The 1 - shape is shapeForMidpointHeight()'s own inversion undone: that function's result is
    // one minus the height it was handed, which is what makes the mid-handle drag exact.
    return AhdsrGraphComponent::shapeDragProgression(1.0f - shape);
}

//==============================================================================

float CurveEditorComponent::snapToDivisions(const float value, const int divisions)
{
    // Below one is "no grid" rather than an error: there is no step to land on, so the value is
    // answered unchanged and no call site needs a branch of its own. One step is a real grid --
    // the two ends -- which is why the guard is below one rather than below two.
    if (divisions < 1)
        return value;

    return juce::jlimit(0.0f, 1.0f,
                        std::round(value * (float) divisions) / (float) divisions);
}

juce::Colour CurveEditorComponent::colour(const ConfigKeys::StateColorType key)
{
    const auto& role = ConfigFactory::getInstance().getStateColorConfig(key);

    return ColorManager::getInstance().get(role.getBase());
}

void CurveEditorComponent::reloadFromState()
{
    curve.readFrom(domainState, curveHandle);

    repaint();
}

void CurveEditorComponent::pushToState()
{
    curve.writeTo(domainState, curveHandle);

    // Repainted here rather than waiting for the watch to notice: the watcher polls on a divisor of
    // its own timer, so a drag that only redrew when the poll came round would visibly lag the
    // pointer.
    repaint();
}

//==============================================================================

juce::Rectangle<int> CurveEditorComponent::getPlotBounds() const
{
    auto content = getContentBounds();

    // setTop clamped at the content box's own bottom, so an editor squeezed shorter than its strip
    // loses the plot entirely rather than handing back a negative rectangle.
    content.setTop(juce::jlimit(content.getY(), content.getBottom(),
                                getGridStripBounds().getBottom() + topPaddingOf()));

    return content;
}

juce::Rectangle<int> CurveEditorComponent::getGridStripBounds() const
{
    const auto content = getContentBounds();
    const int height = juce::jmax(0, grid.has_value() ? config.getGridStripHeight() : 0);

    // The padding exists to stop a handle pinned to the plot's edge being drawn half outside, which
    // is a fact about the PLOT. Taking the strip from inside it spent that band twice and left these
    // labels sitting a full padding's depth below the card's header.
    return { content.getX(), getBorderBounds().getY(), content.getWidth(), height };
}

std::array<juce::Rectangle<int>, 3> CurveEditorComponent::getGridColumns() const
{
    if (! grid.has_value())
        return {};

    auto strip = getGridStripBounds();

    // A multiple of the control row's height, which is the strip less its label band.
    const int rowHeight = juce::jmax(0, strip.getHeight() - config.getLabelHeight());
    const int width = juce::jmin(strip.getWidth(), rowHeight * gridControlWidthInStripHeights);

    std::array<juce::Rectangle<int>, 3> columns;
    columns[0] = strip.removeFromLeft(width);
    strip.removeFromLeft(gridControlGap);
    columns[1] = strip.removeFromLeft(width);
    strip.removeFromLeft(gridControlGap);

    // The remainder rather than a third: "Grid Snap" is the longest of the three labels, and the two
    // division fields are the two that have to stay the same width as each other.
    columns[2] = strip;

    return columns;
}

int CurveEditorComponent::topPaddingOf() const
{
    return getContentBounds().getY() - getBorderBounds().getY();
}

int CurveEditorComponent::divisionsFor(const DomainStateRegistry::Handle axis) const
{
    return (int) std::lround(domainState.get(axis, 0));
}

bool CurveEditorComponent::isSnapping() const
{
    if (! grid.has_value())
        return false;

    // Read live rather than from the event, matching every other modifier in the plugin, so Alt
    // engages and disengages mid-drag. It INVERTS rather than forces, so it is the one gesture that
    // reaches both behaviours from whichever state the toggle is in.
    return (domainState.get(grid->snapEnabled, 0) > 0.5f)
           != juce::ModifierKeys::getCurrentModifiersRealtime().isAltDown();
}

void CurveEditorComponent::refreshSnapToggle()
{
    if (snapToggle == nullptr || ! grid.has_value())
        return;

    const bool on = domainState.get(grid->snapEnabled, 0) > 0.5f;

    // The button says what it IS and the label above it says what it controls, which is what a
    // toggle reading "Snap" in both states could not do.
    snapToggle->setLabel(on ? "On" : "Off");

    // dontSendNotification, or the write this is reporting would be written straight back.
    snapToggle->setToggleState(on, juce::dontSendNotification);
}

void CurveEditorComponent::resized()
{
    if (! grid.has_value())
        return;

    auto columns = getGridColumns();

    // The label band first, so a column is a label above a control -- the same arrangement the LFO
    // card's bottom row uses, and the reason the strip's authored height carries the band on top of
    // a full control row rather than sharing one.
    // Through layoutRow() rather than setBounds(), so each control's margin applies exactly as it does to the card's bottom row.
    layoutRow({ divisionsXLabel.get() }, columns[0].removeFromTop(config.getLabelHeight()));
    layoutRow({ divisionsYLabel.get() }, columns[1].removeFromTop(config.getLabelHeight()));
    layoutRow({ snapLabel.get() }, columns[2].removeFromTop(config.getLabelHeight()));

    layoutRow({ divisionsXField.get() }, columns[0]);
    layoutRow({ divisionsYField.get() }, columns[1]);
    layoutRow({ snapToggle.get() }, columns[2]);
}

void CurveEditorComponent::appendReferencePositions(std::vector<float>&) const
{
}

void CurveEditorComponent::appendReferenceValues(std::vector<float>&) const
{
}

juce::Point<float> CurveEditorComponent::pointCentre(const int index) const
{
    const auto plot = getPlotBounds().toFloat();
    const auto point = curve.getPoint(index);

    return { plot.getX() + positionToFraction(point.x) * plot.getWidth(),
             plot.getY() + valueToFraction(point.y) * plot.getHeight() };
}

juce::Point<float> CurveEditorComponent::bendCentre(const int index) const
{
    const auto plot = getPlotBounds().toFloat();

    const auto start = curve.getPoint(index);
    const auto end   = curve.getPoint(index + 1);

    // Horizontally the segment's midpoint; vertically wherever the CURVE is at that midpoint, not
    // the midpoint of the two levels. A handle that sat between the levels would drift off its own
    // line as soon as the segment was bent, which is exactly when it is being looked at.
    const float middle = 0.5f * (start.x + end.x);

    return { plot.getX() + positionToFraction(middle) * plot.getWidth(),
             plot.getY() + valueToFraction(curve.valueAt(middle)) * plot.getHeight() };
}

int CurveEditorComponent::pointAt(const juce::Point<float> position) const
{
    const float radius = config.getGrabRadius();

    for (int index = 0; index < curve.getPointCount(); ++index)
        if (pointCentre(index).getDistanceFrom(position) <= radius)
            return index;

    return -1;
}

int CurveEditorComponent::bendAt(const juce::Point<float> position) const
{
    const float radius = config.getGrabRadius();

    for (int segment = 0; segment + 1 < curve.getPointCount(); ++segment)
        if (bendCentre(segment).getDistanceFrom(position) <= radius)
            return segment;

    return -1;
}

juce::Rectangle<int> CurveEditorComponent::getNavigationSubItemBounds(const int index) const
{
    const float side = 2.0f * config.getGrabRadius();
    return juce::Rectangle<float>(side, side).withCentre(pointCentre(index)).toNearestInt();
}

bool CurveEditorComponent::adjustNavigationSubItem(const int index, const int dx, const int dy, const bool fine)
{
    if (dx == 0 && dy == 0)
        return false;

    const auto plot = getPlotBounds().toFloat();
    const bool snapping = isSnapping();

    const float stepX = snapping ? 1.0f / (float) juce::jmax(1, divisionsFor(grid->divisionsX))
                                 : NavigationStep::pixels(fine) / juce::jmax(1.0f, plot.getWidth());
    const float stepY = snapping ? 1.0f / (float) juce::jmax(1, divisionsFor(grid->divisionsY))
                                 : NavigationStep::pixels(fine) / juce::jmax(1.0f, plot.getHeight());

    const auto point = curve.getPoint(index);
    const auto target = snapped({ point.x + (float) dx * stepX, point.y + (float) dy * stepY });

    curve.movePoint(index, juce::jlimit(0.0f, 1.0f, target.x), juce::jlimit(0.0f, 1.0f, target.y));
    pushToState();
    repaint();
    return true;
}

juce::Point<float> CurveEditorComponent::snapped(const juce::Point<float> curvePoint) const
{
    if (! isSnapping())
        return curvePoint;

    // The two axes snap independently, because their division counts are independent: a grid of 4
    // across and 3 up is a legal grid, and rounding both against one count would be a different one.
    return { snapToDivisions(curvePoint.x, divisionsFor(grid->divisionsX)),
             snapToDivisions(curvePoint.y, divisionsFor(grid->divisionsY)) };
}

juce::Point<float> CurveEditorComponent::toCurveSpace(const juce::Point<float> position) const
{
    const auto plot = getPlotBounds().toFloat();

    // A zero-width or zero-height plot is what a component gets before it is ever resized, and a
    // headless test can drive a mouse at one. Answering the origin keeps every caller total.
    if (plot.getWidth() <= 0.0f || plot.getHeight() <= 0.0f)
        return { 0.0f, 0.0f };

    const float x = juce::jlimit(0.0f, 1.0f, (position.x - plot.getX()) / plot.getWidth());
    const float y = juce::jlimit(0.0f, 1.0f, (position.y - plot.getY()) / plot.getHeight());

    return { x, 1.0f - y };
}

//==============================================================================

void CurveEditorComponent::setPlayhead(const float position)
{
    const float next = position < 0.0f ? -1.0f : position;

    if (next == playhead)
        return;

    playhead = next;
    repaint();
}

void CurveEditorComponent::paint(juce::Graphics& g)
{
    const auto plot = getPlotBounds().toFloat();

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

    // The snap grid goes down before the reference lines, so where a drag LANDS reads as the
    // background a consumer's own marks are drawn on top of. Skipped entirely without a grid, rather
    // than drawn at zero divisions, so an editor with no grid pays nothing for having the option.
    if (grid.has_value())
    {
        g.setColour(colour(config.getSnapGridKey()).withAlpha(config.getSnapGridOpacity()));

        const int divisionsX = divisionsFor(grid->divisionsX);
        const int divisionsY = divisionsFor(grid->divisionsY);

        // From 1 to divisions - 1: the two ends are the plotting area's own border, and drawing a
        // grid line over it would double its weight at exactly the edge the curve is pinned to.
        for (int step = 1; step < divisionsX; ++step)
        {
            const float x = plot.getX() + plot.getWidth() * ((float) step / (float) divisionsX);

            g.drawLine(x, plot.getY(), x, plot.getBottom(), config.getSnapGridWidth());
        }

        for (int step = 1; step < divisionsY; ++step)
        {
            const float y = plot.getY() + plot.getHeight() * ((float) step / (float) divisionsY);

            g.drawLine(plot.getX(), y, plot.getRight(), y, config.getSnapGridWidth());
        }
    }

    // Whatever the consumer says is worth marking on ITS axis, which is the only thing this class
    // does not decide for itself -- see appendReferencePositions(). Cleared rather than rebuilt, so
    // a paint after the first allocates nothing.
    referencePositions.clear();
    referenceValues.clear();

    appendReferencePositions(referencePositions);
    appendReferenceValues(referenceValues);

    g.setColour(colour(config.getGridKey()));

    for (const float position : referencePositions)
    {
        const float x = plot.getX() + plot.getWidth() * positionToFraction(position);

        g.drawLine(x, plot.getY(), x, plot.getBottom(), config.getGridWidth());
    }

    for (const float level : referenceValues)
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

    // Under the handles, so a point sitting on the playhead stays grabbable to the eye.
    if (playhead >= 0.0f)
    {
        g.setColour(colour(config.getHandleKey()));
        g.drawVerticalLine(juce::roundToInt(plot.getX() + positionToFraction(juce::jlimit(0.0f, 1.0f, playhead)) * plot.getWidth()),
                           plot.getY(), plot.getBottom());
    }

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

void CurveEditorComponent::mouseDown(const juce::MouseEvent& e)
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
        lastGrabbedPoint = point;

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

void CurveEditorComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (grabbed == Grab::None)
        return;

    if (grabbed == Grab::Point)
    {
        const auto target = snapped(toCurveSpace(e.position));

        // Positional, unlike the bend: the point goes where the pointer is, and the curve clamps it
        // against its neighbours rather than this deciding what is legal.
        curve.movePoint(grabbedIndex, target.x, target.y);
        pushToState();

        return;
    }

    dragBend(e.position);
}

void CurveEditorComponent::dragBend(const juce::Point<float> position)
{
    const auto start = curve.getPoint(grabbedIndex);
    const auto end   = curve.getPoint(grabbedIndex + 1);

    const float span = end.y - start.y;

    // A segment between two equal levels is a flat line with no bend to see, so there is nothing a
    // drag there could mean. Leaving the shape alone is the honest answer; the alternative divides
    // by a vanishing denominator and flings the curve to an extreme.
    if (std::abs(span) < 1.0e-4f)
        return;

    // Unsnapped, alone among the gestures: a bend is a shape rather than a position, and the grid
    // divides the axes the shape is drawn ON rather than the bend itself.
    //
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

void CurveEditorComponent::mouseUp(const juce::MouseEvent& e)
{
    juce::ignoreUnused(e);

    grabbed = Grab::None;
    grabbedIndex = -1;
    bendAnchored = false;
}

void CurveEditorComponent::mouseDoubleClick(const juce::MouseEvent& e)
{
    // Only in empty space. Double-clicking a handle is how a user grabs one twice in quick
    // succession, and answering that with a second point stacked on the first would be a surprise.
    if (pointAt(e.position) >= 0)
        return;

    const auto target = snapped(toCurveSpace(e.position));

    if (curve.addPoint(target.x, target.y) < 0)
        return;

    pushToState();
}

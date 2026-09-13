/*
  ==============================================================================

    DrawableCurve.cpp
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "DrawableCurve.h"

//==============================================================================

DrawableCurve::DrawableCurve()
{
    // Built from the same generator the entry declares its defaults with, rather than from two
    // literals that would merely happen to agree with it. A default-constructed curve and a freshly
    // reset entry are the same curve, and this is what keeps them that way.
    for (int point = 0; point < maxPoints; ++point)
    {
        points[(size_t) point].x = DomainStateConfigs::insertCurveDefault(point,
                                                                          DomainStateConfigs::insertCurveXLane);
        points[(size_t) point].y = DomainStateConfigs::insertCurveDefault(point,
                                                                          DomainStateConfigs::insertCurveYLane);
        points[(size_t) point].shape = DomainStateConfigs::insertCurveDefault(point,
                                                                              DomainStateConfigs::insertCurveShapeLane);
    }

    pointCount = juce::jlimit(minPoints, maxPoints, DomainStateConfigs::insertCurveDefaultPoints);
}

DrawableCurve::Point DrawableCurve::getPoint(const int index) const noexcept
{
    if (! juce::isPositiveAndBelow(index, pointCount))
        return {};

    return points[(size_t) index];
}

void DrawableCurve::setCapacity(const int newCapacity) noexcept
{
    capacity = juce::jlimit(minPoints, maxPoints, newCapacity);
}

float DrawableCurve::valueAt(const float position) const noexcept
{
    const float t = juce::jlimit(0.0f, 1.0f, position);

    // The search runs forward and takes the FIRST segment whose right end is at or past t, which is
    // what makes a run of coincident points -- several dragged into the same place -- resolve to one
    // answer rather than to whichever the loop happened to stop on.
    int segment = pointCount - 2;

    for (int candidate = 0; candidate + 1 < pointCount; ++candidate)
    {
        if (t <= points[(size_t) (candidate + 1)].x)
        {
            segment = candidate;
            break;
        }
    }

    const auto& start = points[(size_t) segment];
    const auto& end   = points[(size_t) (segment + 1)];

    const float width = end.x - start.x;

    // Two coincident points have no interior to interpolate across, and the value on their right is
    // the one a curve drawn through them reads: the segment is a vertical step, and t has already
    // reached its far end. Guarding here rather than forbidding coincident points is what lets a
    // drag clamp flush against its neighbour instead of stopping a hair short of it.
    if (width <= 0.0f)
        return end.y;

    const float height = EnvelopeCurve::apply((t - start.x) / width, start.shape);

    // EnvelopeCurve always rises 0 -> 1, so a falling segment is this mapping rather than a second
    // bend function -- exactly how an envelope stage maps the same progression onto its own levels.
    return start.y + (end.y - start.y) * height;
}

int DrawableCurve::addPoint(const float x, const float y)
{
    if (pointCount >= capacity)
        return -1;

    const float clampedX = juce::jlimit(points[0].x, points[(size_t) (pointCount - 1)].x, x);
    const float clampedY = juce::jlimit(0.0f, 1.0f, y);

    // The first point whose position is past the new one; the new point takes that index and pushes
    // it right. Never 0, because the left endpoint sits at x = 0 and clampedX cannot be below it.
    int insertAt = pointCount - 1;

    for (int point = 1; point < pointCount; ++point)
    {
        if (points[(size_t) point].x >= clampedX)
        {
            insertAt = point;
            break;
        }
    }

    for (int point = pointCount; point > insertAt; --point)
        points[(size_t) point] = points[(size_t) (point - 1)];

    // Inherits the split segment's bend rather than resetting it to straight. Adding a handle to a
    // line is a gesture about future edits, not an edit in itself, and a curve that flattened where
    // it was clicked would be a surprise every time.
    const float inheritedShape = points[(size_t) (insertAt - 1)].shape;

    points[(size_t) insertAt] = { clampedX, clampedY, inheritedShape };
    ++pointCount;

    return insertAt;
}

bool DrawableCurve::removePoint(const int index)
{
    // The endpoints are what pin the axis to 0 and 1, so removing either would leave valueAt() with
    // an axis that no longer spans its own domain. Refused rather than replaced.
    if (index <= 0 || index >= pointCount - 1)
        return false;

    for (int point = index; point + 1 < pointCount; ++point)
        points[(size_t) point] = points[(size_t) (point + 1)];

    --pointCount;

    return true;
}

void DrawableCurve::movePoint(const int index, const float x, const float y)
{
    if (! juce::isPositiveAndBelow(index, pointCount))
        return;

    const bool isEndpoint = index == 0 || index == pointCount - 1;

    // The value moves in every case, including the ones where the position cannot. A drag into a
    // neighbour that stopped answering vertically as well would feel like the point had been
    // dropped.
    points[(size_t) index].y = juce::jlimit(0.0f, 1.0f, y);

    if (isEndpoint)
        return;

    points[(size_t) index].x = juce::jlimit(points[(size_t) (index - 1)].x,
                                            points[(size_t) (index + 1)].x, x);
}

void DrawableCurve::setSegmentShape(const int segment, const float shape)
{
    if (! juce::isPositiveAndBelow(segment, pointCount - 1))
        return;

    // Clamped to the ENTRY's range rather than to EnvelopeCurve's narrower bounds, so a stored shape
    // always survives a round trip through domain state unchanged. apply() clamps the last stretch
    // itself, so nothing downstream can see a degenerate value.
    points[(size_t) segment].shape = juce::jlimit(0.0f, 1.0f, shape);
}

void DrawableCurve::readFrom(const DomainStateRegistry& registry,
                          const DomainStateRegistry::Handle handle) noexcept
{
    if (! handle.isValid())
        return;

    // The cap comes from the entry rather than from the caller, so a curve can never grow past what
    // the entry it was read out of is able to store back.
    setCapacity(registry.getElementCount(handle));

    // Clamped both ways: a count from a build with more points than this entry has would read past
    // its elements, and one below two would leave valueAt() with no segment at all.
    const int count = juce::jlimit(minPoints, capacity, registry.getActiveCount(handle));

    for (int point = 0; point < count; ++point)
    {
        points[(size_t) point].x = registry.get(handle, point, DomainStateConfigs::insertCurveXLane);
        points[(size_t) point].y = registry.get(handle, point, DomainStateConfigs::insertCurveYLane);
        points[(size_t) point].shape = registry.get(handle, point,
                                                    DomainStateConfigs::insertCurveShapeLane);
    }

    pointCount = count;

    enforceInvariants();
}

void DrawableCurve::writeTo(DomainStateRegistry& registry,
                         const DomainStateRegistry::Handle handle) const
{
    if (! handle.isValid())
        return;

    // Every element of the ENTRY, not only the live ones and not the type's wider storage. An entry
    // that kept a longer curve's tail could have it resurrected wholesale by an active count
    // arriving from a preset, which would present as points the user never drew.
    for (int point = 0; point < capacity; ++point)
    {
        registry.set(handle, point, points[(size_t) point].x, DomainStateConfigs::insertCurveXLane);
        registry.set(handle, point, points[(size_t) point].y, DomainStateConfigs::insertCurveYLane);
        registry.set(handle, point, points[(size_t) point].shape,
                     DomainStateConfigs::insertCurveShapeLane);
    }

    registry.setActiveCount(handle, pointCount);
}

void DrawableCurve::enforceInvariants() noexcept
{
    pointCount = juce::jlimit(minPoints, capacity, pointCount);

    points[0].x = 0.0f;
    points[(size_t) (pointCount - 1)].x = 1.0f;

    // A single forward pass rather than a sort: the axis is almost always already ordered, and
    // dragging an out-of-order point up to its predecessor is the same repair a sort would make
    // while costing nothing on the common path -- and, unlike a sort, it allocates nothing and
    // cannot reorder the VALUES away from the positions a hand-edited preset paired them with.
    for (int point = 1; point < pointCount - 1; ++point)
        points[(size_t) point].x = juce::jlimit(points[(size_t) (point - 1)].x, 1.0f,
                                                points[(size_t) point].x);

    for (int point = 0; point < pointCount; ++point)
    {
        points[(size_t) point].y = juce::jlimit(0.0f, 1.0f, points[(size_t) point].y);
        points[(size_t) point].shape = juce::jlimit(0.0f, 1.0f, points[(size_t) point].shape);
    }
}

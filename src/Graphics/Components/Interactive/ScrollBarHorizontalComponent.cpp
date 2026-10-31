/*
  ==============================================================================

    ScrollBarHorizontalComponent.cpp
    Created: 23 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ScrollBarHorizontalComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Util/Constants.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    // Guards every division by a range. Small enough never to distort a real value.
    constexpr float tinyPositive = 1.0e-6f;

    // The smallest span a zoom handle reaches, as a share of the extent.
    constexpr float minVisibleFraction = 1.0e-5f;

    // The most one drag event can shrink the span, so a jump past the thumb's far edge stays positive.
    constexpr float minZoomStepRatio = 0.1f;
}

ScrollBarHorizontalComponent::ScrollBarHorizontalComponent(ConfigKeys::ScrollBarHorizontalType key)
    : config(ConfigFactory::getInstance().getScrollBarHorizontalConfig(key))
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);

    applyFixedSizeFromConfig();
}

void ScrollBarHorizontalComponent::setView(float start, float visible, float extent)
{
    viewVisible = juce::jmax(visible, tinyPositive);
    viewExtent = juce::jmax(extent, viewVisible);
    viewStart = juce::jlimit(0.0f, scrollableRange(), start);

    repaint();
}

float ScrollBarHorizontalComponent::scrollableRange() const
{
    return juce::jmax(0.0f, viewExtent - viewVisible);
}

juce::Rectangle<float> ScrollBarHorizontalComponent::trackBounds() const
{
    const auto content = getContentBounds().toFloat();

    // Top-aligned rather than centred: the bar belongs to whatever sits directly above it, and
    // every pixel below it is grab area with nothing drawn in it to be confused with. Zoom handles
    // are the exception: they fill the height, and a bar at their top edge would read as a flag.
    const auto bar = content.withHeight(juce::jmin(config.getBarThickness(), content.getHeight()));

    return config.getZoomHandleWidth() > 0.0f ? bar.withCentre(content.getCentre()) : bar;
}

ScrollBarHorizontalComponent::View ScrollBarHorizontalComponent::zoomedView(const bool leftEdge, const View view,
                                                                            const float extent,
                                                                            const float thumbWidthPx,
                                                                            const float deltaPx)
{
    // Outward is positive on both edges, so one expression sizes the span for either.
    const float outwardPx = leftEdge ? -deltaPx : deltaPx;
    const float ratio = juce::jmax(minZoomStepRatio, 1.0f + outwardPx / juce::jmax(thumbWidthPx, tinyPositive));

    const float minVisible = juce::jmax(extent * minVisibleFraction, tinyPositive);
    const float end = view.start + view.visible;
    const float maxVisible = juce::jmax(minVisible, leftEdge ? end : extent - view.start);
    const float visible = juce::jlimit(minVisible, maxVisible, view.visible * ratio);

    return { leftEdge ? juce::jmax(0.0f, end - visible) : view.start, visible };
}

ScrollBarHorizontalComponent::ZoomEdge ScrollBarHorizontalComponent::zoomEdgeAt(const float x) const
{
    const float handle = config.getZoomHandleWidth();

    if (handle <= 0.0f)
        return ZoomEdge::None;

    const auto thumb = thumbBounds();

    if (x >= thumb.getX() && x <= thumb.getX() + handle)
        return ZoomEdge::Left;

    if (x >= thumb.getRight() - handle && x <= thumb.getRight())
        return ZoomEdge::Right;

    return ZoomEdge::None;
}

void ScrollBarHorizontalComponent::dragZoomEdge(const juce::MouseEvent& e)
{
    // Read live rather than from e.mods, so Ctrl engages and disengages mid-drag.
    const bool fine = juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();
    const float deltaPx = (e.position.x - lastZoomDragX) / (fine ? (float) Constants::ctrlFineDragRatio : 1.0f);

    lastZoomDragX = e.position.x;

    const auto view = zoomedView(heldEdge == ZoomEdge::Left, { viewStart, viewVisible }, viewExtent,
                                 thumbBounds().getWidth(), deltaPx);

    viewStart = view.start;
    viewVisible = view.visible;

    if (onViewRangeChanged != nullptr)
        onViewRangeChanged(view.start, view.visible);

    repaint();
}

juce::Rectangle<float> ScrollBarHorizontalComponent::thumbFor(juce::Rectangle<float> track, float start,
                                                              float visible, float extent, float minWidth)
{
    const float window = juce::jmax(visible, tinyPositive);
    const float total = juce::jmax(extent, window);

    // The thumb's share of the track is the window's share of the extent -- floored, because a
    // thumb narrower than a pointer can land on is a control that vanishes exactly when zooming in
    // makes it most useful.
    const float proportion = juce::jlimit(0.0f, 1.0f, window / total);
    const float width = juce::jlimit(juce::jmin(minWidth, track.getWidth()),
                                     track.getWidth(), track.getWidth() * proportion);

    const float scrollable = juce::jmax(0.0f, total - window);
    const float travel = juce::jmax(0.0f, track.getWidth() - width);
    const float position = (scrollable > 0.0f) ? juce::jlimit(0.0f, 1.0f, start / scrollable) : 0.0f;

    return track.withWidth(width).withX(track.getX() + travel * position);
}

juce::Rectangle<float> ScrollBarHorizontalComponent::thumbBounds() const
{
    return thumbFor(trackBounds(), viewStart, viewVisible, viewExtent, config.getMinThumbWidth());
}

void ScrollBarHorizontalComponent::paint (juce::Graphics& g)
{
    const auto track = trackBounds();
    const auto thumb = thumbBounds();

    const auto& trackRole = ConfigFactory::getInstance().getStateColorConfig(config.getTrackKey());
    g.setColour(ColorManager::getInstance().get(trackRole.getBase()));
    g.fillRoundedRectangle(track, config.getCornerRadius());

    // The thumb reads its own role's hover state while the pointer is anywhere in the grab band and
    // its select state while a drag is live. That is the only feedback a bar this thin can give
    // that it is interactive at all, since it is far too small to change shape.
    const auto& thumbRole = ConfigFactory::getInstance().getStateColorConfig(config.getThumbKey());
    const bool dragging = dragGrabOffsetPx.has_value() || heldEdge != ZoomEdge::None;
    const auto state = dragging ? StateColorConfig::State::Select
                     : hovering ? StateColorConfig::State::Hover
                                : std::optional<StateColorConfig::State>();

    g.setColour(thumbRole.getColor(state));
    g.fillRoundedRectangle(thumb, config.getCornerRadius());

    const float handle = config.getZoomHandleWidth();

    if (handle > 0.0f)
    {
        // One step brighter than the thumb, and taller, so the handles read as grips on it.
        g.setColour(thumbRole.getColor(dragging ? StateColorConfig::State::Select : StateColorConfig::State::Hover));

        const auto content = getContentBounds().toFloat();
        const auto grip = content.withWidth(handle);

        g.fillRoundedRectangle(grip.withX(thumb.getX()), config.getCornerRadius());
        g.fillRoundedRectangle(grip.withX(thumb.getRight() - handle), config.getCornerRadius());
    }
}

void ScrollBarHorizontalComponent::mouseDown(const juce::MouseEvent& e)
{
    heldEdge = zoomEdgeAt(e.position.x);

    if (heldEdge != ZoomEdge::None)
    {
        lastZoomDragX = e.position.x;
        repaint();
        return;
    }

    const auto thumb = thumbBounds();

    // Only the thumb's horizontal span is tested. The press is allowed to land anywhere in the
    // component's height, which is the entire reason the component is taller than the bar it draws.
    if (e.position.x >= thumb.getX() && e.position.x <= thumb.getRight())
    {
        dragGrabOffsetPx = e.position.x - thumb.getX();
        repaint();
        return;
    }

    // A press on the track jumps the window so the thumb centres on the pointer, then grabs it --
    // so a click-and-drag starting off the thumb behaves as one gesture rather than needing a
    // second press.
    dragGrabOffsetPx = thumb.getWidth() * 0.5f;
    mouseDrag(e);
}

void ScrollBarHorizontalComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (heldEdge != ZoomEdge::None)
    {
        dragZoomEdge(e);
        return;
    }

    if (! dragGrabOffsetPx.has_value())
        return;

    const auto track = trackBounds();
    const float travel = juce::jmax(0.0f, track.getWidth() - thumbBounds().getWidth());

    if (travel <= 0.0f)
        return;

    // Converting through the thumb's travel rather than the track's width is the same correction
    // thumbBounds() makes in the other direction, and the two have to agree or a drag would not
    // land where it was released.
    const float thumbX = e.position.x - *dragGrabOffsetPx - track.getX();
    const float position = juce::jlimit(0.0f, 1.0f, thumbX / travel);
    const float newStart = position * scrollableRange();

    if (! juce::approximatelyEqual(newStart, viewStart))
    {
        viewStart = newStart;

        if (onViewStartChanged != nullptr)
            onViewStartChanged(viewStart);
    }

    repaint();
}

void ScrollBarHorizontalComponent::mouseUp(const juce::MouseEvent&)
{
    dragGrabOffsetPx.reset();
    heldEdge = ZoomEdge::None;
    repaint();
}

void ScrollBarHorizontalComponent::mouseMove(const juce::MouseEvent& e)
{
    setMouseCursor(zoomEdgeAt(e.position.x) != ZoomEdge::None ? juce::MouseCursor::LeftRightResizeCursor
                                                              : juce::MouseCursor::PointingHandCursor);
}

void ScrollBarHorizontalComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (onWheelMoved != nullptr)
        onWheelMoved(e, wheel);
    else
        BaseComponent::mouseWheelMove(e, wheel);
}

void ScrollBarHorizontalComponent::mouseEnter(const juce::MouseEvent&)
{
    hovering = true;
    repaint();
}

void ScrollBarHorizontalComponent::mouseExit(const juce::MouseEvent&)
{
    hovering = false;
    repaint();
}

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
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    // Guards every division by a range. Small enough never to distort a real value.
    constexpr float tinyPositive = 1.0e-6f;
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
    // every pixel below it is grab area with nothing drawn in it to be confused with.
    return content.withHeight(juce::jmin(config.getBarThickness(), content.getHeight()));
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
    const auto state = dragGrabOffsetPx.has_value() ? StateColorConfig::State::Select
                     : hovering                     ? StateColorConfig::State::Hover
                                                    : std::optional<StateColorConfig::State>();

    g.setColour(thumbRole.getColor(state));
    g.fillRoundedRectangle(thumb, config.getCornerRadius());
}

void ScrollBarHorizontalComponent::mouseDown(const juce::MouseEvent& e)
{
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
    repaint();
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

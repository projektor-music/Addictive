/*
  ==============================================================================

    ScrollBarHorizontalComponent.h
    Created: 23 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>
#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/ScrollBarHorizontalConfig.h"
#include "Graphics/Components/BaseComponent.h"

//==============================================================================
/**
    A horizontal scrollbar over a **virtual** range -- one whose content is drawn rather than being
    a real child component.

    juce::Viewport's own scrollbars cannot serve this. They exist to move a child component inside a
    clipping window, and a zoomable graph has no such child: its "content" is a span of milliseconds
    that only exists as numbers until something paints it. So this takes the three quantities
    directly (where the window starts, how wide it is, how much there is in total) and reports back
    a new start.

    **It owns no state about what it scrolls.** setView() is told the numbers and paints them; a
    drag reports a new start through onViewStartChanged and changes nothing locally. The owner
    remains the single source of truth, which is what stops the bar and the thing it scrolls from
    drifting apart -- the failure that a bar caching its own copy of the range invites.

    **Drawn thinner than it is tall, deliberately.** The component occupies whatever height its
    owner gives it and treats all of it as a hit target, while drawing only `barThickness` pixels at
    the top. See ScrollBarHorizontalConfig for why the two differ.

    Threading: message thread only, as all component code here is.
*/
class ScrollBarHorizontalComponent  : public BaseComponent
{
public:
    /**
        Resolves `key`'s config. Held by reference, so a later style edit is tracked rather than
        snapshotted. Throws if `key` was never registered.
    */
    explicit ScrollBarHorizontalComponent(ConfigKeys::ScrollBarHorizontalType key);

    /**
        Sets what the bar draws: the visible window's start and length, within a total extent.

        All three are in the owner's own units -- milliseconds, samples, pixels, anything -- since
        nothing here divides by anything but itself. `visible` and `extent` are floored at a tiny
        positive value, so a degenerate range paints a full-width thumb rather than dividing by
        zero.

        Does **not** fire onViewStartChanged: this is the owner telling the bar what is true, and a
        callback here would loop straight back into the owner that just called it.
    */
    void setView(float start, float visible, float extent);

    /**
        Fired while the thumb is dragged, with the new start in the same units setView() was given.

        Already clamped to 0..(extent - visible), so a handler can write it through without
        re-clamping. Optional; an empty std::function is checked before invoking. Owned by whoever
        assigns it, and the lambda must not outlive what it captures.
    */
    std::function<void(float)> onViewStartChanged;

    /** Fired while a zoom handle is dragged, with the new start and visible span; never with a config that has no handles. */
    std::function<void(float, float)> onViewRangeChanged;

    /** Replaces passing the wheel to the parent, for a bar laid out outside the area it scrolls. */
    std::function<void(const juce::MouseEvent&, const juce::MouseWheelDetails&)> onWheelMoved;

    /** A view's start and visible span, in the owner's units. */
    struct View
    {
        float start = 0.0f;
        float visible = 0.0f;
    };

    /**
        The view after one thumb edge moves `deltaPx`, the opposite edge staying put.

        The span changes in proportion to the thumb's drawn width, so the edge follows the pointer
        exactly until the thumb reaches its floor and zooming continues as a ratio from there.
    */
    [[nodiscard]] static View zoomedView(bool leftEdge, View view, float extent, float thumbWidthPx, float deltaPx);

    /**
        Where the thumb sits inside `track`, for a given view.

        Pure and static so it can be tested without a component or a mouse -- the same reason
        AhdsrGraphComponent's layout functions are. The position is measured against the thumb's own
        **travel** (`track width - thumb width`), not the track's width: the thumb's left edge can
        only reach the former, so scaling by the latter overshoots the right edge by exactly one
        thumb width. That is the classic error in a hand-rolled scrollbar and the reason this is
        worth extracting at all.

        `visible` and `extent` are floored positive, so a degenerate range yields a full-width thumb
        rather than a division by zero.
    */
    [[nodiscard]] static juce::Rectangle<float> thumbFor(juce::Rectangle<float> track, float start,
                                                        float visible, float extent, float minWidth);

    void paint(juce::Graphics&) override;

    /** Grabs a zoom handle or the thumb, remembering where along the thumb the press landed so it does not jump. */
    void mouseDown(const juce::MouseEvent& e) override;

    /** Moves the view if the thumb or a zoom handle was grabbed; Ctrl refines a handle. */
    void mouseDrag(const juce::MouseEvent& e) override;

    void mouseUp(const juce::MouseEvent& e) override;
    void mouseEnter(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;

    /** Shows the resize cursor over a zoom handle. */
    void mouseMove(const juce::MouseEvent& e) override;

    /** Hands the wheel to onWheelMoved, or to the parent when nothing is assigned. */
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    /** Forwards the config's fixed size, margin and padding. */
    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    /** Which zoom handle a point is on or a drag holds. */
    enum class ZoomEdge { None, Left, Right };

    /** The strip the track is drawn in: full content width, barThickness tall, at the top, or centred when handles hang over it. */
    [[nodiscard]] juce::Rectangle<float> trackBounds() const;

    /** thumbFor() applied to this bar's own track and view. */
    [[nodiscard]] juce::Rectangle<float> thumbBounds() const;

    /** The zoom handle under `x`, or None for a bar without handles. */
    [[nodiscard]] ZoomEdge zoomEdgeAt(float x) const;

    /** Applies a drag of the held zoom handle by the pointer's move since the last event. */
    void dragZoomEdge(const juce::MouseEvent& e);

    /** How much of `extent` lies outside the window -- the distance the start can travel. */
    [[nodiscard]] float scrollableRange() const;

    const ScrollBarHorizontalConfig& config;

    float viewStart = 0.0f;
    float viewVisible = 1.0f;
    float viewExtent = 1.0f;

    bool hovering = false;

    // Where along the thumb the press landed, in pixels from its left edge. Kept so a drag moves
    // the thumb by the pointer's displacement rather than centring it on the pointer, which would
    // make grabbing a thumb anywhere but its middle jump before it moved.
    std::optional<float> dragGrabOffsetPx;

    ZoomEdge heldEdge = ZoomEdge::None;

    // Where the last zoom drag event was, since a handle stops following the pointer at the thumb's floor.
    float lastZoomDragX = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScrollBarHorizontalComponent)
};

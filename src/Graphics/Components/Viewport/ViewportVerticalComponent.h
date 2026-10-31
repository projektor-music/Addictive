/*
  ==============================================================================

    ViewportVerticalComponent.h
    Created: 10 Sep 2026 8:06:18pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/ViewportVerticalConfig.h"

#include "Graphics/Components/BaseViewportComponent.h"

//==============================================================================
/**
    A scrolling container that scrolls vertically, participating in the box model.

    Thinner than ViewportHorizontalComponent on purpose. That class exists to REMAP a vertical wheel
    gesture into horizontal travel, because a user reaching for the wheel over a horizontal strip
    expects to travel along it. Nothing needs remapping here -- juce::Viewport already scrolls
    vertically from a vertical wheel -- so this class only decides whether it takes the wheel at all.

    Then why does it exist, rather than a bare juce::Viewport? The box model. BaseViewportComponent
    derives LayoutParticipant, which is what gives a viewport a config-driven fixed size, margin and
    padding, and what lets layoutRow() place it beside anything else. A bare juce::Viewport has none
    of that.

    Its scrollbar is its own juce::ScrollBar drawn over the content's right edge, because JUCE's built-in
    bar takes width from the content and made the generator jump when it appeared. ScrollBarHorizontalComponent is NOT a model for a
    vertical sibling and must not be read as one: it is a standalone bar for the AHDSR graph's
    zoomable time axis, which has no child component to scroll, which is why it takes start, visible
    and extent as numbers and owns no state about what it scrolls.

    It carries no styling of its own -- whatever it views paints itself. Does not set a viewed
    component; the owner does that.
*/
class ViewportVerticalComponent  : public BaseViewportComponent
{
public:
    /**
        Resolves `key`'s config, shows only the vertical scrollbar, and applies the config's scroll
        amount as this viewport's wheel travel.

        Holds the config by reference for this object's lifetime. Throws if `key` was never
        registered.

        The scroll amount is authored rather than inherited because juce::Viewport's default
        single-step of 16 is not this plugin's number; one authored value across both viewport
        classes is what makes a wheel gesture feel the same wherever it lands.

        The horizontal bar is switched OFF rather than left to juce::Viewport's default of both:
        content narrower than the viewport would otherwise reserve a horizontal bar's height for a
        bar it never needs, and content wider than it should be clipped rather than scrolled
        sideways -- a tab area that could drift horizontally would hide the controls at its edges.
    */
    explicit ViewportVerticalComponent(ConfigKeys::ViewportVerticalType key);

    ~ViewportVerticalComponent() override;

    /**
        Sets the viewed component's width to this viewport's full width, and its height to the larger
        of the visible height and `minimumContentHeight`.

        The one behaviour this class adds, and the reason it is not a bare juce::Viewport with a
        setViewedComponent() call. It expresses "fill the space, but never render below the floor --
        scroll instead", which juce::Viewport has no notion of.

        Call it from the owner's resized(), after this viewport has been given its own bounds. No-op
        when nothing is being viewed.

        @param minimumContentHeight the shortest the viewed component may be laid out at. Below this,
                                    the viewport scrolls rather than compressing its content.
    */
    void layOutContent(int minimumContentHeight);

    /** Lays the viewport out, then places the overlay bar along the right edge. */
    void resized() override;

    /** Called whenever the view scrolls or its content resizes. */
    std::function<void()> onVisibleAreaChanged;

    /** Keeps the overlay bar's range and position in step with the view. */
    void visibleAreaChanged(const juce::Rectangle<int>& newVisibleArea) override;

    /** Scrolls while the content is taller than the view, keeping the wheel even at either end; otherwise passes it to the parent. */
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    /** Whether the overlay scrollbar is currently shown. */
    [[nodiscard]] bool isOverlayBarShown() const noexcept { return overlayBar.isVisible(); }

    /**
        The height the viewed component would be given for a viewport of `viewportHeight`.

        Pure and static so the rule can be asserted across a sweep of heights without a component or
        a viewed child -- the same split EffectsStripComponent::slotBoundsIn() makes, and for the
        same reason: a rule sampled at whatever height a test happened to pick is a rule half tested.

        @param viewportHeight       this viewport's own height.
        @param minimumContentHeight the floor below which the content does not compress.
    */
    [[nodiscard]] static int contentHeightFor(int viewportHeight, int minimumContentHeight) noexcept;

    /**
        This widget's fixed size per axis, forwarded straight from its config.

        The config's two per-axis optionals are the single source of truth; there is deliberately no
        isResizable() field of its own for them to disagree with. LayoutParticipant derives
        isResizable() from these two, so nothing can answer it inconsistently.
    */
    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /**
        This viewport's margin and padding keys, forwarded straight from its config.

        Same pure-forwarding shape as the fixed-size getters above. LayoutParticipant resolves them
        into the box model; this class only says which EdgeConfig entries to use.
    */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    /** Forwards the overlay bar's moves; a member because juce::Viewport already inherits ScrollBar::Listener privately. */
    class OverlayBarListener  : public juce::ScrollBar::Listener
    {
    public:
        /** Stores `owner` by reference; it is a member of the owner, so it cannot outlive it. */
        explicit OverlayBarListener(ViewportVerticalComponent& owner) : owner(owner) {}

        /** Scrolls the owner's view to where the overlay bar was dragged. */
        void scrollBarMoved(juce::ScrollBar* bar, double newRangeStart) override;

    private:
        ViewportVerticalComponent& owner;
    };

    /** Sizes, ranges and shows or hides the overlay bar, and keeps it above the content. */
    void syncOverlayBar();

    const ViewportVerticalConfig& config;

    // Drawn over the content's right edge rather than beside it, so the content never loses width
    // when the bar appears.
    juce::ScrollBar overlayBar { true };
    OverlayBarListener overlayBarListener { *this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ViewportVerticalComponent)
};

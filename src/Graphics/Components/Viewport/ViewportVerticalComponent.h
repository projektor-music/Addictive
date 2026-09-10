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
    vertically from a vertical wheel -- so this class overrides no mouse handling at all.

    Then why does it exist, rather than a bare juce::Viewport? The box model. BaseViewportComponent
    derives LayoutParticipant, which is what gives a viewport a config-driven fixed size, margin and
    padding, and what lets layoutRow() place it beside anything else. A bare juce::Viewport has none
    of that.

    It uses juce::Viewport's own scrollbar. ScrollBarHorizontalComponent is NOT a model for a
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

    /**
        Sets the viewed component's width to this viewport's own visible width, and its height to the
        larger of the visible height and `minimumContentHeight`.

        The one behaviour this class adds, and the reason it is not a bare juce::Viewport with a
        setViewedComponent() call. It expresses "fill the space, but never render below the floor --
        scroll instead", which juce::Viewport has no notion of.

        Call it from the owner's resized(), after this viewport has been given its own bounds. No-op
        when nothing is being viewed.

        @param minimumContentHeight the shortest the viewed component may be laid out at. Below this,
                                    the viewport scrolls rather than compressing its content.
    */
    void layOutContent(int minimumContentHeight);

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
    const ViewportVerticalConfig& config;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ViewportVerticalComponent)
};

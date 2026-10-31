/*
  ==============================================================================

    ViewportHorizontalComponent.h
    Created: 8 Nov 2025 1:58:15pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>
#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/ViewportHorizontalConfig.h"

#include "Graphics/Components/BaseViewportComponent.h"

//==============================================================================
/**
    A scrolling container that scrolls horizontally from a *vertical* wheel gesture.

    That remapping is the class's whole reason to exist: it wraps content wider than its own
    bounds, and a user reaching for the wheel over a horizontal strip expects to travel along it
    rather than nowhere. It carries no styling of its own -- whatever it views paints itself.
*/
class ViewportHorizontalComponent  : public BaseViewportComponent
{
public:
    /**
        Resolves `key`'s config, which today carries only the per-axis fixed size.

        Holds it by reference for this object's lifetime. Throws if `key` was never registered.
        Does not set a viewed component -- the owner does that.
    */
    explicit ViewportHorizontalComponent(ConfigKeys::ViewportHorizontalType key);

    /**
        This widget's fixed size per axis, forwarded straight from its config.

        The config's two per-axis optionals are the single source of truth; there is deliberately
        no isResizable() field of its own for them to disagree with. LayoutParticipant derives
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

    /**
        Translates a vertical wheel movement into horizontal travel.

        Overrides juce::Viewport's own handling entirely rather than adding to it, so a genuinely
        horizontal wheel gesture is ignored and the vertical axis never scrolls. No-op when nothing
        is being viewed.
    */
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    /** Fired after the view moves, for a scrollbar outside the viewport; optional. */
    std::function<void()> onVisibleAreaChanged;

    /** Invokes onVisibleAreaChanged. */
    void visibleAreaChanged(const juce::Rectangle<int>& newVisibleArea) override;

private:
    const ViewportHorizontalConfig& config;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ViewportHorizontalComponent)
};

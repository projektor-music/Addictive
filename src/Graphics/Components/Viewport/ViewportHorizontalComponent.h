/*
  ==============================================================================

    ViewportHorizontalComponent.h
    Created: 8 Nov 2025 1:58:15pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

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

    ~ViewportHorizontalComponent() override;

    /**
        True only when both axes flex.

        The expression is duplicated from BaseComponent rather than forwarded, because this class
        derives juce::Viewport and so cannot inherit it. Keep the two identical: the config's two
        per-axis optionals are the single source of truth, and the config deliberately carries no
        isResizable() field of its own for them to disagree with.
    */
    [[nodiscard]] bool isResizable() const override
    { return !config.getFixedWidth().has_value() && !config.getFixedHeight().has_value(); }

    /**
        Translates a vertical wheel movement into horizontal travel.

        Overrides juce::Viewport's own handling entirely rather than adding to it, so a genuinely
        horizontal wheel gesture is ignored and the vertical axis never scrolls. No-op when nothing
        is being viewed.
    */
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    const ViewportHorizontalConfig& config;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ViewportHorizontalComponent)
};

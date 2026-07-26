/*
  ==============================================================================

    BaseInteractiveSliderComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================
/*
    Sibling of BaseInteractiveComponent for the same "interactive" component family, for
    components that need real juce::Slider API (onValueChange, onDragStart/onDragEnd,
    getValue/setValue, setDoubleClickReturnValue) rather than plain juce::Component. C++ cannot
    cleanly multiple-inherit both a Component-rooted base and juce::Slider -- JUCE does not
    declare Component as a virtual base in Slider, so combining them would produce two ambiguous
    Component subobjects (verified directly against the pinned lib/JUCE source, 2026-07-05; the
    same diamond applies to juce::Viewport). This class therefore duplicates a few lines of hover/press tracking
    rather than inheriting BaseInteractiveComponent's, but shares the real color-resolution logic
    with it via StateColorConfig::getColor() -- a value-object method, not tied to either
    branch's inheritance.

    mouseDown/mouseUp are deliberately not `final`: concrete descendants (the box sliders) still
    override both to add their own drag-start-capture/value-update logic, chaining to this
    class's implementation first -- mirroring how they already chain to juce::Slider::mouseDown()
    today, just with one more link in the chain. mouseEnter/mouseExit need no such override
    anywhere today, so they stay `final`.
*/

class BaseInteractiveSliderComponent  : public juce::Slider
{
public:
    BaseInteractiveSliderComponent() = default;
    ~BaseInteractiveSliderComponent() override;

    // Same contract as BaseComponent::isResizable() -- forwards to the concrete component's own
    // config field. Declared here too since this class stands outside the BaseComponent hierarchy
    // entirely (see the class comment above).
    [[nodiscard]] virtual bool isResizable() const = 0;

    void mouseDown  (const juce::MouseEvent&) override;
    void mouseUp    (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override final;
    void mouseExit  (const juce::MouseEvent&) override final;

protected:
    [[nodiscard]] std::optional<StateColorConfig::State> currentState() const;
    [[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const;

private:
    bool hovering = false;
    bool pressed = false;

    JUCE_DECLARE_NON_COPYABLE (BaseInteractiveSliderComponent)
};

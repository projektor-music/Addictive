/*
  ==============================================================================

    BaseInteractiveComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================
/*
    Shared root for the "interactive" component family: everything whose color depends on
    hover/press interaction state, driven entirely through juce::Component's own mouse events
    (buttons, menu items/dropdown, drag-value labels). Owns hovering/pressed tracking, onClick,
    and the StateColorConfig-lookup logic once, so none of its concrete descendants need their own
    copy -- confirmed byte-for-byte identical across ButtonTextComponent, ButtonIconComponent,
    MenuItemComponent, and MenuDropdownComponent before this class existed.

    mouseDown/mouseUp/mouseEnter/mouseExit are `final`: every current descendant's behavior is
    fully covered by this shared implementation (MenuDropdownComponent wires its toggle() through
    onClick instead of overriding mouseUp). A descendant needing its own drag gesture on top of
    this (TextLabelDraggableComponent) tracks its own dragging state separately rather than
    overriding these.

    BaseInteractiveSliderComponent is this family's sibling for components that need real
    juce::Slider API instead. The two cannot share one inheritance branch: JUCE does not declare
    Component as a virtual base in Slider, so a class inheriting both this branch and juce::Slider
    would carry two ambiguous Component subobjects. They therefore duplicate a little hover/press
    bookkeeping, but share the real color-resolution logic via StateColorConfig::getColor() -- a
    value-object method, so the split costs nothing that actually matters.
*/

class BaseInteractiveComponent  : public BaseComponent
{
public:
    BaseInteractiveComponent() = default;
    ~BaseInteractiveComponent() override;

    std::function<void()> onClick;

    void mouseDown  (const juce::MouseEvent&) override final;
    void mouseUp    (const juce::MouseEvent&) override final;
    void mouseEnter (const juce::MouseEvent&) override final;
    void mouseExit  (const juce::MouseEvent&) override final;

protected:
    [[nodiscard]] std::optional<StateColorConfig::State> currentState() const;
    [[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const;

private:
    bool hovering = false;
    bool pressed = false;

    JUCE_DECLARE_NON_COPYABLE (BaseInteractiveComponent)
};

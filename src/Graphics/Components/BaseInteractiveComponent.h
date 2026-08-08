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
/**
    Shared root for the interactive component family: everything whose colour depends on
    hover/press state and is driven entirely by juce::Component's own mouse events -- buttons,
    menu items and dropdowns, drag-value labels.

    It owns the hover/press tracking, onClick, and the colour-role lookup once, so no descendant
    carries its own copy. Before this class existed, that code was byte-for-byte identical across
    four components.

    The four mouse handlers are final. Every current descendant's behaviour is fully covered by
    this shared implementation, and a descendant that needs its own gesture on top -- a drag, say
    -- tracks that separately rather than overriding these. Wire extra click behaviour through
    onClick instead of reaching for an override.

    The slider base is this family's sibling, for components needing real juce::Slider API.
    The two cannot share one inheritance branch: JUCE declares Component as a plain base in
    Slider rather than a virtual one, so inheriting both would carry two ambiguous Component
    subobjects. They duplicate a little hover/press bookkeeping and share the colour resolution
    that matters through StateColorConfig::getColor(), a value-object method tied to neither
    branch.
*/
class BaseInteractiveComponent  : public BaseComponent
{
public:
    BaseInteractiveComponent() = default;
    ~BaseInteractiveComponent() override;

    /**
        Called on mouse-up, whether or not the release lands inside the component.

        Optional -- an empty std::function is the normal state for a non-clickable descendant, and
        is checked before invoking. Owned by whoever assigns it; the lambda must not outlive what
        it captures.
    */
    std::function<void()> onClick;

    /**
        Fired when the pointer enters this component, after `hovering` is already true.

        Exists for the same reason as onClick: the four mouse handlers are final, so a descendant that
        needs to act on hover wires this rather than reaching for an override. Fires on entry only,
        never repeatedly while inside.
    */
    std::function<void()> onHoverEnter;

    void mouseDown  (const juce::MouseEvent&) override final;
    void mouseUp    (const juce::MouseEvent&) override final;
    void mouseEnter (const juce::MouseEvent&) override final;
    void mouseExit  (const juce::MouseEvent&) override final;

protected:
    /**
        The interaction state to paint with: Select while pressed, Hover while hovered, and
        std::nullopt at rest.

        Pressed is tested first, so it wins. That matters in one case rather than being arbitrary:
        pressing and then dragging the mouse *out* clears hovering but not pressed, so the
        component keeps painting its Select colour until release -- which is the behaviour a user
        dragging off a control expects.
    */
    [[nodiscard]] std::optional<StateColorConfig::State> currentState() const;

    /**
        Resolves `key` to the colour for the component's current interaction state.

        The one call a paint() should make for a colour -- it folds together the colour-role lookup
        and the state resolution, so no descendant needs its own state switch or fallback. Throws
        if `key` was never registered.
    */
    [[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const;

private:
    bool hovering = false;
    bool pressed = false;

    JUCE_DECLARE_NON_COPYABLE (BaseInteractiveComponent)
};

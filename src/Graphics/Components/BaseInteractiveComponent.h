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
    onClick, onHoverEnter or onMouseDown instead of reaching for an override.

    Three protected virtuals are the exception to that, and they are for a descendant's OWN state
    rather than for a listener's behaviour: pressBegan() and clicked() let a descendant react to its
    own press and its own click before the owner's callbacks run, and currentState() lets one add a
    resting state of its own to the hover/press pair. A latched button needs both -- it has to flip itself and it has to paint
    differently at rest -- and neither is expressible as a callback, because both are things the
    component is rather than things it reports.

    onMouseDown is the newest of the three and the only one taking the event, which is a deliberate
    asymmetry rather than an inconsistency: it exists for behaviour that has to know *which button*
    was pressed, and there is no way to answer that from a callback with no MouseEvent in it.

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

        **A handler may destroy the component it was invoked from**, and may reassign or clear this
        very callback while it runs. Both are supported rather than merely survivable: a menu row
        whose handler rebuilds its own menu does both at once. mouseUp() copies the callback to the
        stack and holds a SafePointer across it, so nothing after the handler touches a dead object.
        The handler still must not destroy the component's *parent* chain out from under the event
        dispatch, which is JUCE's business rather than this class's.
    */
    std::function<void()> onClick;

    /**
        Fired when the pointer enters this component, after `hovering` is already true.

        Exists for the same reason as onClick: the four mouse handlers are final, so a descendant that
        needs to act on hover wires this rather than reaching for an override. Fires on entry only,
        never repeatedly while inside.
    */
    std::function<void()> onHoverEnter;

    /**
        Fired on mouse-down, before the press state is set, with the event that caused it.

        Exists for behaviour that has to inspect the event -- distinguishing a right-click from a
        left one, which onClick cannot do because it carries no MouseEvent. Optional; an empty
        std::function is the normal state.

        It does not veto: the press bookkeeping runs either way, so a right-click still shows the
        Select colour for as long as the button is held. That is a deliberate simplification rather
        than an oversight -- a brief flash costs less than a base class that has to reason about
        which of its own handlers a descendant wanted skipped.
    */
    std::function<void(const juce::MouseEvent&)> onMouseDown;

    /** Runs exactly what a completed mouse click runs: clicked(), then onClick, surviving a handler that destroys this. */
    void performClick();

    void mouseDown  (const juce::MouseEvent&) override final;
    void mouseUp    (const juce::MouseEvent&) override final;
    void mouseEnter (const juce::MouseEvent&) override final;
    void mouseExit  (const juce::MouseEvent&) override final;

protected:
    /**
        Called on mouse-down, before the press bookkeeping and before onMouseDown.

        The mirror of clicked(), and it exists for the same reason: onMouseDown is the OWNER's
        callback, so a descendant that needs the press event for its own behaviour cannot take it
        without the owner losing it. A no-op here.

        It does not veto, exactly as onMouseDown does not: a descendant that wants to suppress what
        follows tracks that itself and acts on it in its own handlers.

        @param e the event that caused the press.
    */
    virtual void pressBegan(const juce::MouseEvent& e);

    /**
        Called on mouse-up, before onClick, so a descendant can update its own state first.

        A no-op here. It exists because a self-modifying descendant -- a latched button flipping
        itself -- cannot use onClick for that: onClick is the OWNER's, and consuming it would mean
        the owner could not have one. An overrider is called before onClick, so the owner's handler
        already sees the new state.
    */
    virtual void clicked();

    /**
        The interaction state to paint with: Select while pressed, Hover while hovered, and
        std::nullopt at rest.

        Pressed is tested first, so it wins. That matters in one case rather than being arbitrary:
        pressing and then dragging the mouse *out* clears hovering but not pressed, so the
        component keeps painting its Select colour until release -- which is the behaviour a user
        dragging off a control expects.

        Virtual so a descendant can add a resting state of its own -- a latched button paints Select
        at rest. An overrider is expected to consult this implementation FIRST and only substitute
        for the std::nullopt it returns, so that hover and press keep behaving identically on every
        component in the family.

        **ButtonTextComponent is the one documented exception (2026-09-03)**, and it is an exception
        rather than a loophole: a hover colour REPLACES a latched button's Select colour, hiding
        whether the button is on for as long as the pointer is over it. That component reports press
        and latch only, and applies hover as a dim over whatever colour it resolved. A descendant
        that wants to do the same needs a reason of that kind -- a resting state a hover colour would
        contradict -- not merely a preference.
    */
    [[nodiscard]] virtual std::optional<StateColorConfig::State> currentState() const;

    /**
        Resolves `key` to the colour for the component's current interaction state.

        The one call a paint() should make for a colour -- it folds together the colour-role lookup
        and the state resolution, so no descendant needs its own state switch or fallback. Throws
        if `key` was never registered.
    */
    [[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const;

    /**
        Whether the pointer is currently inside this component.

        For a descendant that renders hover as something other than a colour state -- a dim over the
        resolved colour, say. Reading this and NOT reporting Hover from currentState() is the
        supported way to do that; see currentState()'s own note.
    */
    [[nodiscard]] bool isHovering() const noexcept { return hovering; }

    /** Whether a mouse button is currently held down on this component. */
    [[nodiscard]] bool isPressed() const noexcept { return pressed; }

private:
    bool hovering = false;
    bool pressed = false;

    JUCE_DECLARE_NON_COPYABLE (BaseInteractiveComponent)
};

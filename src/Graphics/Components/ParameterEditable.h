/*
  ==============================================================================

    ParameterEditable.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <memory>

#include "Core/Parameters/EditableParameter.h"
#include "Graphics/Configs/ConfigKeys.h"

class ParameterPopupComponent;
class TempoSource;

//==============================================================================
/**
    The contract a widget implements to say "I edit a parameter, and it can be typed into".

    **Not a juce::Component.** It is mixed into families deriving from different JUCE classes --
    KnobComponent from juce::Slider, TextLabelDraggableComponent from juce::Component, and the
    harmonic bars from juce::Slider again -- which cannot share one Component branch. That is the
    same constraint LayoutParticipant is shaped around, and this is the second such contract in the
    codebase. It reaches its component through asEditableComponent().

    Two rejected alternatives, both of which would have worked and both of which cost more later.
    **A per-widget callback the owner answers** keeps a widget parameter-free, which matters for the
    harmonic bars -- but KnobComponent and TextLabelDraggableComponent already own their parameter
    and would be routing through their owner for no reason, and the gesture logic gets restated per
    widget. **Each widget wiring the popup itself** is the smallest diff, and grows by one more copy
    the duplication those two already carry between them.

    The two raise helpers are concrete rather than pure virtual, for the same reason
    LayoutParticipant is an abstract base rather than a pure interface: helpers built on the getters
    belong in one place, or each family reimplements them and they drift.

    Threading: message thread only.

    Ownership & lifetime: the popup is created on demand, parented to the navigation host, else to
    the top-level component, and destroyed on dismissal -- nothing is held between raises. An implementer that is destroyed while
    its popup is open takes the popup with it, since it owns the pointer.
*/
class ParameterEditable
{
public:
    /**
        Out-of-line rather than defaulted in the header, and so is the destructor.

        The popup member is a unique_ptr to a forward-declared type, so both of these need the
        deleter -- the destructor to run it, the constructor for the path where an exception unwinds
        a partly-built object. Defaulting either one in the header instantiates that deleter in every
        translation unit that derives this class, where the type is still incomplete.
    */
    ParameterEditable();

    /** @see the constructor above for why this is not defaulted in the header. */
    virtual ~ParameterEditable();

    /** This widget as a component, so the popup can be positioned over it. Every implementer returns `this`. */
    [[nodiscard]] virtual juce::Component* asEditableComponent() = 0;

    /**
        The value this widget edits, or nullptr if it currently edits none.

        Nullable rather than a reference because a widget can be built before its value is known --
        the harmonic bars are wired from outside after construction.

        An EditableParameter rather than a juce::RangedAudioParameter, so a widget bound to bulk
        state answers this the same way one bound to a host parameter does.

        **The returned object must outlive this widget's popup**, which in practice means outliving
        the widget: a popup is destroyed with the ParameterEditable that raised it, so an implementer
        that owns its editable as a member must take the popup down before that member goes -- see
        the destructors of KnobComponent and TextLabelDraggableComponent, which do exactly that.
    */
    [[nodiscard]] virtual EditableParameter* getEditableParameter() = 0;

    /**
        The tempo a typed note value resolves against.

        Reached through the widget rather than through a global, so this contract stays free of any
        plugin-specific dependency. An implementer with no route to one returns nullptr, and note
        values then resolve against TempoSource::fallbackBpm.
    */
    [[nodiscard]] virtual const TempoSource* getEditableTempo() const = 0;

    /**
        Opens the parameter popup over this widget, and returns whether one was opened.

        Message thread only. Returns false and does nothing when getEditableParameter() is null, or
        when the widget has neither a navigation host nor a top-level component to parent the popup
        to -- which is the case in a harness that renders a component in isolation.

        Raising while a popup is already open replaces it, so the two can never both exist.
    */
    bool raiseParameterPopup();

    /** Takes away the open popup, if there is one. Safe to call when there is not. */
    void dismissParameterPopup();

protected:
    /**
        Call first from a mouse-down handler to deal with the right-click raise.

        Returns true when the event was a popup raise and the caller should not process it further
        -- which is what keeps a right-click from also starting a drag gesture. A right-click while
        this control's popup is open closes it instead of raising another.

        @param e The mouse event being handled.
    */
    bool handleParameterPopupClick(const juce::MouseEvent& e);

private:
    // Owned rather than borrowed: the popup exists only between a raise and its dismissal, and this
    // is the only thing holding it. A raiser destroyed mid-interaction takes it down with it.
    std::unique_ptr<ParameterPopupComponent> popup;
};

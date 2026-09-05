/*
  ==============================================================================

    ButtonTextComponent.h
    Created: 26 Oct 2025 5:55:09pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/ButtonTextConfig.h"

#include "Graphics/Components/BaseInteractiveComponent.h"

//==============================================================================
/**
    A clickable button with a text label, optionally latching.

    Style is shared and comes from the config key; the label is per-instance content and is passed
    in, so one config styles every button of a kind. Click handling and hover/press colouring come
    from the interactive base -- assign its onClick.

    A LATCHED button paints its Select colour at rest. **Latching is opt-in per config**
    (`ButtonTextConfig::isLatching()`), and only two kinds opt in today: the output module's
    mute/invert pair and the musical-scale unit's two switches.

    It was not opt-in when the latch was first added, on the reasoning that a button nobody toggles
    would be unaffected because Select falls back to base on any role that does not define one. That
    reasoning was wrong about this codebase: **all four button colour configs declare Select**, so
    the navigation tabs and the header's close/minimize buttons all began latching visibly -- a tab
    stayed highlighted after a second click that had not changed tabs. The default is therefore
    non-latching, so a button can never acquire the behaviour by omission again.

    The gate is on the CLICK only. setToggleState() still works on a non-latching button, because
    that is an owner calling deliberately rather than something a user can trigger.

    **This component never resolves State::Hover**, alone in the interactive family. Its Hover entry
    in the skin is dead and skin work should not add one. Hover is instead a dim applied over
    whatever colour the button's own state resolved to, so pointing at a latched button darkens it
    while it goes on reading as latched. Swapping to a Hover colour used to replace the latch's
    colour outright, which meant a button stopped showing that it was on for exactly as long as the
    pointer was on it.

    The state ordering that remains is pressed, then latched, then rest.
*/
class ButtonTextComponent  : public BaseInteractiveComponent
{
public:
    /**
        Resolves `key`'s style config and takes `label` as this instance's text.

        Holds the config by reference for this object's lifetime. Throws if `key` was never
        registered.
    */
    ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label);

    /**
        Fired whenever the latched state changes, with the new state.

        Both by a click and by setToggleState() with a notifying NotificationType -- a listener
        cannot tell the two apart, and is not meant to: the callback reports what the button now is,
        not what caused it. Optional; an empty std::function is the normal state for a button that
        does not latch.

        Owned by whoever assigns it; the lambda must not outlive what it captures.
    */
    std::function<void(bool)> onToggle;

    /**
        Sets the latched state and repaints if it changed.

        A call that does not change the state does nothing at all -- no repaint and no callback --
        so a caller refreshing this from somewhere else on a timer can do so unconditionally.

        @param shouldBeOn  the new latched state.
        @param notification dontSendNotification sets it silently; anything else invokes onToggle
                            synchronously, before this returns. sendNotificationAsync is NOT
                            honoured as asynchronous -- there is no message-queue hop here, and
                            adding one would need a SafePointer for a callback that has no
                            asynchronous caller today.
    */
    void setToggleState(bool shouldBeOn, juce::NotificationType notification);

    /**
        This button's text, as it was constructed with.

        Fixed for the button's lifetime -- a button's label is content passed in at construction, not
        state. Exists so an owner holding several buttons built from ONE shared config can address
        them by what they say rather than by child order, which a layout change would silently
        repoint.
    */
    [[nodiscard]] juce::String getLabel() const { return { label }; }

    /** Whether this button is currently latched. False for a button that has never been set. */
    [[nodiscard]] bool getToggleState() const noexcept;

    void paint (juce::Graphics&) override;

    /** The band outside the button's border, which it is given but does not draw in. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const override { return config.getMarginKey(); }
    void resized() override;

protected:
    /**
        Flips the latched state and fires onToggle, but only if the config declares this button kind
        latching. On a momentary button it does nothing at all, and the owner's onClick is what runs.
    */
    void clicked() override;

    /**
        Select while pressed or latched, and rest otherwise. **Never Hover** -- see the class note.

        The one documented departure from the base's "consult this implementation first" rule, which
        the base's own currentState() names.
    */
    [[nodiscard]] std::optional<StateColorConfig::State> currentState() const override;

private:
    /**
        The colour `key` resolves to, dimmed while the pointer is over this button.

        What this button uses in place of a hover colour, so hover reads on top of the on/off state
        rather than replacing it. Applied to background, outline and text alike, so the whole button
        darkens as one object rather than one part of it changing.

        @param key The colour role to resolve, exactly as resolveColor() would.
    */
    [[nodiscard]] juce::Colour hoverAdjusted(ConfigKeys::StateColorType key) const;

    const ButtonTextConfig& config;
    std::string label;

    // Deliberately not in the config: the config is shared by every button of a kind, and this is
    // per-instance state that changes at runtime.
    bool toggledOn = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonTextComponent)
};

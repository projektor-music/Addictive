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

    A LATCHED button paints its Select colour at rest, and flips itself on every click. Nothing has
    to opt in: a button whose toggle state is never set behaves exactly as it always did, because
    Select resolves to base on any colour role that does not define it, which is every existing
    button's config. So this is an addition to the widget, not a new mode of it.

    The state ordering is pressed, then hover, then latched. So hovering a latched button paints
    Hover and the latch indication disappears for as long as the pointer is on it. That is the
    accepted cost of hover feedback behaving the same on every button in the plugin -- a caller
    that needs the latch visible under the pointer needs a fourth colour role, not a different
    button.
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

    /** Whether this button is currently latched. False for a button that has never been set. */
    [[nodiscard]] bool getToggleState() const noexcept;

    void paint (juce::Graphics&) override;
    void resized() override;

protected:
    /** Flips the latched state and fires onToggle. Every click latches; there is no opt-in. */
    void clicked() override;

    /** The base's answer, or Select at rest when latched -- so pressed and hover both still win. */
    [[nodiscard]] std::optional<StateColorConfig::State> currentState() const override;

private:
    const ButtonTextConfig& config;
    std::string label;

    // Deliberately not in the config: the config is shared by every button of a kind, and this is
    // per-instance state that changes at runtime.
    bool toggledOn = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonTextComponent)
};

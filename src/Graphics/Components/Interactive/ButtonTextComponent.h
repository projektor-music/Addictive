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
#include "Graphics/Components/TextBearing.h"

#include "Modulation/Modulatable.h"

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
class ButtonTextComponent  : public BaseInteractiveComponent,
                             public Modulatable,
                             public TextBearing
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
        This button's current text.

        Fixed unless setLabel() is called -- a button's label is normally content passed in at
        construction, not state. Exists so an owner holding several buttons built from ONE shared config can address
        them by what they say rather than by child order, which a layout change would silently
        repoint.
    */
    [[nodiscard]] juce::String getLabel() const { return { label }; }

    /**
        Replaces this button's text and repaints. Styling is unaffected.

        For a button whose text is STATE -- a toggle naming what it is showing rather than what it
        controls. A button whose text is content passes it once at construction and never calls this.

        @param newLabel The text to draw from now on.
    */
    void setLabel(const juce::String& newLabel);

    /** Whether this button is currently latched. False for a button that has never been set. */
    [[nodiscard]] bool getToggleState() const noexcept;

    /** Presses the button exactly as a click does. */
    bool activate() override { performClick(); return true; }

    /** A button, or a toggle button reporting its state when the config latches. */
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    /** This widget, so the modulation overlay can be measured over it. @see Modulatable */
    [[nodiscard]] juce::Component* asModulatableComponent() override { return this; }

    /**
        Applies a modulation drag, and nothing else.

        The one mouse handler this class overrides. A button has no value drag of its own, so there
        is nothing here for a modulation gesture to have to take priority over -- an unwired button
        ignores the drag exactly as juce::Component does.
    */
    void mouseDrag(const juce::MouseEvent& e) override;

    /** The text this widget draws. @see TextBearing */
    [[nodiscard]] juce::String getDrawnText() const override;
    /** The font it draws with, at its resolved height. @see TextBearing */
    [[nodiscard]] juce::Font getDrawnFont() const override;
    /** The box its text is laid into. @see TextBearing */
    [[nodiscard]] juce::Rectangle<int> getTextBox() const override;
    /** The box its outline is drawn on, or empty for none. @see TextBearing */
    [[nodiscard]] juce::Rectangle<int> getOutlineBox() const override;
    /** Its config's outline width, or 0 for none. @see TextBearing */
    [[nodiscard]] float getOutlineThickness() const override;
    /** How its text sits in the text box. @see TextBearing */
    [[nodiscard]] juce::Justification getTextJustification() const override;

    void paint (juce::Graphics&) override;

    /** The band outside the button's border, which it is given but does not draw in. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const override { return config.getMarginKey(); }
    void resized() override;

protected:
    /** Claims the press for a modulation gesture. @param e the event that caused the press. */
    void pressBegan(const juce::MouseEvent& e) override;

    /**
        Flips the latched state and fires onToggle, but only if the config declares this button kind
        latching. On a momentary button it does nothing at all, and the owner's onClick is what runs.

        **A release that ends a modulation gesture toggles nothing.** Assigning a modulator to a
        toggle would otherwise flip it as a side effect of the assignment, which is the one thing the
        gesture must not do -- it edits the modulation, not the value.
    */
    void clicked() override;

    /**
        An outline in white while the modulated value is above the boundary, and in the accent at bandOpacity below it.

        A boolean target has no excursion to draw as a band: the router quantises it, so all there is
        to show is which side of 0.5 the modulation currently puts it on. The base and reach are
        therefore unused here, and that is the honest shape rather than a gap.
    */
    void paintModulationOverlay(juce::Graphics& g, juce::Colour accent, juce::Colour marker,
                                float fromNorm, float toNorm, float liveNorm) override;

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
    // Whether the press that is still down claimed the gesture, so the release that ends it does not
    // also toggle. Cleared in clicked(), which is the only hook a release reaches on this family.
    bool modulationGestureActive = false;

    bool toggledOn = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonTextComponent)
};

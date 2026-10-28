/*
  ==============================================================================

    ButtonIconComponent.h
    Created: 1 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>

#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/ButtonIconConfig.h"

#include "Graphics/Components/BaseInteractiveComponent.h"
#include "Graphics/Components/TextBearing.h"

//==============================================================================
/**
    A clickable button whose face is a single icon glyph.

    Icons are text, not images: they are glyphs in an icon typeface, so they inherit the same colour
    roles and sizing machinery as any label and need no separate asset pipeline. That is the whole
    reason this is a sibling of the text button rather than a different kind of thing.

    Click handling and hover/press colouring come from the interactive base -- assign its onClick. A
    config that latches makes a click flip the button's toggle state, shown as Select.
*/
class ButtonIconComponent  : public BaseInteractiveComponent,
                             public TextBearing
{
public:
    /**
        Resolves `key`'s style config and takes `icon` as this instance's glyph.

        `icon` is a single glyph from the icon typeface's private-use-area codepoints -- built with
        juce::String::charToString on a codepoint, not typed as literal text. It is a juce::String
        rather than a narrow std::string precisely because those codepoints are outside ASCII.

        Holds the config by reference for this object's lifetime. Throws if `key` was never
        registered.
    */
    ButtonIconComponent(ConfigKeys::ButtonIconType key, const juce::String& icon);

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
    void resized() override;

    /** Forwards the config's margin key, so the button paints inside it rather than edge-to-edge. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const override { return config.getMarginKey(); }

    /** Fired with the new state whenever the latched state changes through a click or a notifying setToggleState(). */
    std::function<void(bool)> onToggle;

    /**
        Sets the latched state; works on a non-latching button too, since this is an owner's call.

        @param notification dontSendNotification sets it silently; anything else invokes onToggle.
    */
    void setToggleState(bool shouldBeOn, juce::NotificationType notification);

    /** Whether the button is latched on. */
    [[nodiscard]] bool getToggleState() const noexcept { return toggledOn; }

    /** Presses the button exactly as a click does. */
    bool activate() override { performClick(); return true; }

    /** A button, or a toggle button reporting its state when the config latches. */
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

private:
    /** Flips the latched state and fires onToggle, only when the config latches. */
    void clicked() override;

    /** Select while pressed or latched on, else the base's answer. */
    [[nodiscard]] std::optional<StateColorConfig::State> currentState() const override;

    const ButtonIconConfig& config;
    juce::String icon;
    bool toggledOn = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonIconComponent)
};

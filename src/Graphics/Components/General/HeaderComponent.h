/*
  ==============================================================================

    HeaderComponent.h
    Created: 27 Jun 2026 9:40:44am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/HeaderConfig.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Units/PresetBrowserComponent.h"

#include <vector>

//==============================================================================
/**
    A panel's title strip: its name, its decorative bars, whichever of the close button, minimize
    button, preset browser and pop-out button its config asks for, and whatever accessories its
    owner hands it.

    Every one of those four is optional and built only if the config names it. That is what lets a
    panel wire both callbacks unconditionally without knowing which buttons exist -- a callback for
    an absent button simply never fires.

    An accessory is the other half of that: a component the header positions but does not build and
    does not own, which is what lets an insert slot put three target toggles in the strip without
    this class ever learning what an insert target is.

    Owned by and laid out by its panel, which is also the source of truth for the floating state.
    This class only mirrors that state for painting.
*/
class HeaderComponent  : public BaseComponent
{
public:
    /**
        Resolves `key`'s config and builds only the optional children that config declares.

        Holds the config by reference for this object's lifetime. Throws if `key` was never
        registered.
    */
    explicit HeaderComponent(ConfigKeys::HeaderType key);

    /** Fired when the close button is clicked. Never fired if the config declares no close button. */
    std::function<void()> onClose;

    /** Fired when the pop-out button is clicked. Never fired if the config declares none. */
    std::function<void()> onPopOut;

    /**
        Fired when the header strip itself is right-clicked, with the click's position in the
        header's own coordinates.

        The strip rather than the panel, deliberately: right-click on a PARAMETER control is already
        spent on the per-parameter popup, and a header is the one part of a panel with nothing else
        to do. Unwired on every header that does not want it, which is all of them but an insert
        slot's.
    */
    std::function<void(juce::Point<int>)> onContextClick;

    /**
        Overrides the name the config gives this header, or restores it when passed an empty string.

        Exists because a header's name is a config value and an insert slot's name is its occupant's
        -- which changes at runtime, where a config key cannot. Repaints.

        @param title what to draw instead of the config's name, or "" to go back to it.
    */
    void setTitle(juce::String title);

    /**
        Shows or hides the pop-out button on this instance, without touching the config.

        A header either has the button in its config or does not; this decides whether an instance
        that HAS one currently shows it. Hiding also releases the width the button reserved, so the
        title and the decorative bars run through the space it would have taken -- which is what
        makes an absent button absent rather than an invisible gap.

        Does nothing on a header whose config declares no pop-out button.

        @param shouldBeVisible whether the button is shown.
    */
    void setPopOutButtonVisible(bool shouldBeVisible);

    /** The pop-out button, or nullptr when the config declares none; an owner may re-anchor it. */
    [[nodiscard]] ButtonTextComponent* getPopOutButton() const noexcept { return popOutButton.get(); }

    /** Fired when the minimize button is clicked. Never fired if the config declares none. */
    std::function<void()> onMinimize;

    /** The preset browser this header's config declares, or nullptr. */
    [[nodiscard]] PresetBrowserComponent* getPresetBrowser() const noexcept { return presetBrowser.get(); }

    /** Offers a "Manual" entry in this header's preset menu and wires the preset browser's manual button, both calling `handler`; an empty function removes the entry. Does nothing without a preset browser. */
    void setOpenManualHandler(std::function<void()> handler);

    /**
        Components the OWNER wants laid out inside this strip, left of the header's own buttons.

        The header does NOT own them and does not create them: it only reserves their space and
        places them. That split is what keeps this class from having to know what an insert target
        is -- it builds exactly what its config declares, and an accessory is the owner's business.

        Each is given `width` x headerHeight and they read LEFT TO RIGHT in the order given, so a
        caller passing { volume, phase, ratio } sees them in that order on screen. Passing an empty
        list clears any previously set accessories and releases their reserved width.

        The pointers must outlive this header, or be cleared before they die. Calling this again
        replaces the list wholesale. Null entries are ignored.

        @param components the accessories, leftmost first.
        @param width      pixels each accessory occupies. Not the strip height, because an accessory
                          may need a word where a button needs a glyph.
    */
    void setAccessories(const std::vector<juce::Component*>& components, int width);

    /**
        Places `component` immediately left of the accessories set by setAccessories(), `width` wide.

        The header positions it but does not own it; pass nullptr to remove it before it dies.
    */
    void setLeadingAccessory(juce::Component* component, int width);

    /**
        Total width reserved along the right edge for the optional children and the accessories,
        which resized() fills sequentially right-to-left.

        Its purpose is to keep the decorative bars and the title from drawing behind them. Returns 0
        when there are none, which the callers treat differently from a real width.
    */
    [[nodiscard]] int rightReservedWidth() const;

    /**
        The strip's configured height in pixels.

        A fixed authored value, not measured from the text -- so it is the same before and after any
        layout pass, which is what lets the owning panel ask for it while positioning.
    */
    int getHeaderHeight() const;

    /** The width from the left edge through the divider after the title, at the title's current text and font. */
    [[nodiscard]] int getTitleBlockWidth() const;

    /** The title block's width for `text`, whatever the header currently shows. */
    [[nodiscard]] int getTitleBlockWidthFor(const juce::String& text) const;

    /**
        Mirrors the owning panel's floating state so the decorative bars restyle, and repaints.

        Set, not configured: the panel owns this and the header only reflects it. The header's top
        edge is an unconditional visual rather than pushed state.
    */
    void setFloating(bool shouldFloat);

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Fires onContextClick for a right-click on the strip itself, and ignores every other press. */
    void mouseDown(const juce::MouseEvent& event) override;

private:
    /** The title font paint() draws with, from the config's italic flag and height ratio. */
    [[nodiscard]] juce::Font titleFont() const;

    /** The title paint() draws: the override, else the config's name. */
    [[nodiscard]] juce::String titleText() const;

    const HeaderConfig& config;

    bool floating = false;

    /** Whether the pop-out button is currently shown. Meaningless without one in the config. */
    [[nodiscard]] bool popOutButtonShowing() const { return config.hasPopOutButton() && popOutVisible; }

    std::unique_ptr<ButtonTextComponent> popOutButton;

    // Instance state, not config: an insert slot's header has the button in its config and shows it
    // only while its occupant declares an expanded editor.
    bool popOutVisible = true;

    // Empty means "use the config's name", which is what every header but an insert slot's does.
    juce::String titleOverride;

    std::unique_ptr<ButtonTextComponent> closeButton;
    std::unique_ptr<ButtonTextComponent> minimizeButton;
    std::unique_ptr<PresetBrowserComponent> presetBrowser;

    // Raw pointers on purpose: these belong to the owner. A unique_ptr here would delete a slot's
    // toggles out from under it, which is the mistake addAndMakeVisible() below invites.
    std::vector<juce::Component*> accessories;
    int accessoryWidth = 0;

    // Owned by the content a window hosts, like the accessories above.
    juce::Component* leadingAccessory = nullptr;
    int leadingAccessoryWidth = 0;

    /**
        Draws the floating variant of the decorative bars: horizontal accent lines every few pixels.

        Inherits whatever colour the caller last set on `g` -- it sets none of its own, unlike
        drawHeaderBars(). `width` is the full component width, not the bar area; this subtracts the
        reserved right edge itself.
    */
    void drawHeaderBarsFloating(juce::Graphics& g, int x, int width, int height) const;

    /**
        Draws the resting variant of the decorative bars: a vertical gradient, five accent lines and
        an edge glow on each side.

        Sets its own colour from the config's accent role, so it does not depend on the caller's
        graphics state. Expects `width` to be the bar area already clipped to avoid the reserved
        right edge -- unlike drawHeaderBarsFloating(), it does not subtract that itself.
    */
    void drawHeaderBars(juce::Graphics& g, int x, int y, int width, int height) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderComponent)
};

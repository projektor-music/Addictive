/*
  ==============================================================================

    HeaderComponent.h
    Created: 27 Jun 2026 9:40:44am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/HeaderConfig.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Units/PresetBrowserComponent.h"

//==============================================================================
/**
    A panel's title strip: its name, its decorative bars, and whichever of the close button,
    minimize button and preset browser its config asks for.

    Every one of those three is optional and built only if the config names it. That is what lets a
    panel wire both callbacks unconditionally without knowing which buttons exist -- a callback for
    an absent button simply never fires.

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

    ~HeaderComponent() override;

    /** Fired when the close button is clicked. Never fired if the config declares no close button. */
    std::function<void()> onClose;

    /** Fired when the minimize button is clicked. Never fired if the config declares none. */
    std::function<void()> onMinimize;

    /**
        The strip's configured height in pixels.

        A fixed authored value, not measured from the text -- so it is the same before and after any
        layout pass, which is what lets the owning panel ask for it while positioning.
    */
    int getHeaderHeight() const;

    /**
        Mirrors the owning panel's floating state so the decorative bars restyle, and repaints.

        Set, not configured: the panel owns this and the header only reflects it. The header's top
        edge is an unconditional visual rather than pushed state.
    */
    void setFloating(bool shouldFloat);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const HeaderConfig& config;

    bool floating = false;

    std::unique_ptr<ButtonTextComponent> closeButton;
    std::unique_ptr<ButtonTextComponent> minimizeButton;
    std::unique_ptr<PresetBrowserComponent> presetBrowser;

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

    /**
        Total width reserved along the right edge for whichever optional children exist, which
        resized() fills sequentially right-to-left.

        Its purpose is to keep the decorative bars from drawing behind those children. Returns 0
        when the config declares none, which the callers treat differently from a real width.
    */
    int rightReservedWidth() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderComponent)
};

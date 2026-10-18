/*
  ==============================================================================

    FloatingWindowConfig.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================
/**
    Layout data shared by every floating window: how big one opens, how small it may get, how far
    each one cascades from the last, and how much of its top must stay reachable.

    One config for the whole floating system rather than one per kind of window. Every floating
    window is the same object hosting different content, so a second config would only be a second
    place for the same numbers.

    **`minVisibleTopHeight` is a reachability margin, not the header's height.** It says how much of a
    window's top edge has to remain inside the editor after a drag, so the part you grab to move it
    can always be grabbed again. Deliberately its own number rather than derived from the window's
    header config: the two happen to be similar and mean different things, and tying them would make
    a restyle of the header silently change how far a window may be dragged off-screen.

    Every value is in pixels and none of them scales with the global step -- a window is a free-floating
    surface rather than part of the laid-out interface, so it keeps its size when the editor grows.
*/
class FloatingWindowConfig
{
public:
    /**
        @param panelKey           Key for the PanelConfig a floating window is drawn as. Its header is
                                  the window's title bar.
        @param defaultWidth       Pixel width a window opens at.
        @param defaultHeight      Pixel height a window opens at.
        @param minWidth           Smallest pixel width a resize may reach.
        @param minHeight          Smallest pixel height a resize may reach.
        @param cascadeStep        Pixels each new window is offset from the last, on both axes.
        @param resizeGripSize     Pixel side of the bottom-right resize grip.
        @param minVisibleTopHeight How much of a window's top edge must stay inside the editor.
        @param menuButtonKey      The title-bar menu button, also on a detached window's strip.
        @param menuKey            The window menu's list.
        @param detachedStripKey   The fill of a detached window's strip.
    */
    FloatingWindowConfig(ConfigKeys::PanelType panelKey,
                         int defaultWidth, int defaultHeight,
                         int minWidth, int minHeight,
                         int cascadeStep, int resizeGripSize, int minVisibleTopHeight,
                         ConfigKeys::ButtonIconType menuButtonKey, ConfigKeys::MenuDropdownType menuKey,
                         ConfigKeys::StateColorType detachedStripKey)
        : panelKey(panelKey),
          defaultWidth(defaultWidth), defaultHeight(defaultHeight),
          minWidth(minWidth), minHeight(minHeight),
          cascadeStep(cascadeStep), resizeGripSize(resizeGripSize),
          minVisibleTopHeight(minVisibleTopHeight),
          menuButtonKey(menuButtonKey), menuKey(menuKey), detachedStripKey(detachedStripKey)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType getPanelKey() const { return panelKey; }
    [[nodiscard]] int getDefaultWidth()        const { return defaultWidth; }
    [[nodiscard]] int getDefaultHeight()       const { return defaultHeight; }
    [[nodiscard]] int getMinWidth()            const { return minWidth; }
    [[nodiscard]] int getMinHeight()           const { return minHeight; }
    [[nodiscard]] int getCascadeStep()         const { return cascadeStep; }
    [[nodiscard]] int getResizeGripSize()      const { return resizeGripSize; }
    [[nodiscard]] int getMinVisibleTopHeight() const { return minVisibleTopHeight; }
    [[nodiscard]] ConfigKeys::ButtonIconType   getMenuButtonKey()    const { return menuButtonKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getMenuKey()          const { return menuKey; }
    [[nodiscard]] ConfigKeys::StateColorType   getDetachedStripKey() const { return detachedStripKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked.
    */
    bool operator==(const FloatingWindowConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<FloatingWindowConfig>& describeFields()
    {
        static const FieldTable<FloatingWindowConfig> table {
            Fields::member("panelKey", &FloatingWindowConfig::panelKey),
            Fields::member("defaultWidth", &FloatingWindowConfig::defaultWidth, FieldBounds::nonNegative()),
            Fields::member("defaultHeight", &FloatingWindowConfig::defaultHeight, FieldBounds::nonNegative()),
            Fields::member("minWidth", &FloatingWindowConfig::minWidth, FieldBounds::nonNegative()),
            Fields::member("minHeight", &FloatingWindowConfig::minHeight, FieldBounds::nonNegative()),
            Fields::member("cascadeStep", &FloatingWindowConfig::cascadeStep),
            Fields::member("resizeGripSize", &FloatingWindowConfig::resizeGripSize, FieldBounds::nonNegative()),
            Fields::member("minVisibleTopHeight", &FloatingWindowConfig::minVisibleTopHeight, FieldBounds::nonNegative()),
            Fields::member("menuButtonKey", &FloatingWindowConfig::menuButtonKey),
            Fields::member("menuKey", &FloatingWindowConfig::menuKey),
            Fields::member("detachedStripKey", &FloatingWindowConfig::detachedStripKey),
        };

        return table;
    }

private:
    ConfigKeys::PanelType panelKey;
    int defaultWidth;
    int defaultHeight;
    int minWidth;
    int minHeight;
    int cascadeStep;
    int resizeGripSize;
    int minVisibleTopHeight;
    ConfigKeys::ButtonIconType menuButtonKey;
    ConfigKeys::MenuDropdownType menuKey;
    ConfigKeys::StateColorType detachedStripKey;
};

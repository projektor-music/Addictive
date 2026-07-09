/*
  ==============================================================================

    PresetBrowserConfig.h
    Created: 30 Jun 2026 8:24:27pm
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Visual style data for a PresetBrowserComponent.

    Holds the keys for its children — a ButtonIconType key shared by the back/forward/menu
    buttons, and a MenuDropdownType key for the preset-name dropdown — the same
    parent-holds-child-key pattern HeaderConfig uses for its close/minimize buttons.

    fixedWidth/fixedHeight and verticalOffset describe how the browser wants to be measured by
    whatever hosts it (HeaderComponent, PluginEditor's tab row, ...) — the same "child owns its own
    layout-fit description" pattern HeaderConfig's textOffset/textHeight use for PanelComponent to
    read. Both fixed sizes are absolute pixel constants authored against the 1300x700 default
    (100%) reference, never derived from the window's actual size at runtime.

    @param buttonIconKey   Key for the shared back/forward/menu icon button style.
    @param menuDropdownKey Key for the preset-name dropdown shown between the buttons.
    @param fixedWidth      Fixed pixel width the browser occupies within its host.
    @param fixedHeight     Fixed pixel height the browser keeps while non-resizable (hosts may
                            still inset it further via verticalOffset).
    @param verticalOffset  Inset applied symmetrically to the top and bottom of the browser's
                            area within its host, so it doesn't fill the host's full height.
    @param resizes         Whether the unit rescales with its parent (true) or keeps a fixed shape (false).
*/
class PresetBrowserConfig
{
public:
    /**
        @param buttonIconKey   Key for the shared back/forward/menu icon button style.
        @param menuDropdownKey Key for the preset-name dropdown shown between the buttons.
        @param fixedWidth      Fixed pixel width the browser occupies within its host.
        @param fixedHeight     Fixed pixel height the browser keeps while non-resizable (hosts may
                                still inset it further via verticalOffset).
        @param verticalOffset  Inset applied symmetrically to the top and bottom of the browser's
                                area within its host, so it doesn't fill the host's full height.
        @param resizes         Whether the unit rescales with its parent (true) or keeps a fixed shape (false).
    */
    PresetBrowserConfig(ConfigKeys::ButtonIconType buttonIconKey, ConfigKeys::MenuDropdownType menuDropdownKey,
                         int fixedWidth, int fixedHeight, int verticalOffset, bool resizes)
        : buttonIconKey(buttonIconKey), menuDropdownKey(menuDropdownKey),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), verticalOffset(verticalOffset), resizable(resizes)
    {
    }

    [[nodiscard]] ConfigKeys::ButtonIconType   getButtonIconKey()   const { return buttonIconKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getMenuDropdownKey() const { return menuDropdownKey; }
    [[nodiscard]] int getFixedWidth()                              const { return fixedWidth; }
    [[nodiscard]] int getFixedHeight()                             const { return fixedHeight; }
    [[nodiscard]] int getVerticalOffset()                          const { return verticalOffset; }
    [[nodiscard]] bool isResizable()                               const { return resizable; }

private:
    ConfigKeys::ButtonIconType   buttonIconKey;
    ConfigKeys::MenuDropdownType menuDropdownKey;
    int fixedWidth;
    int fixedHeight;
    int verticalOffset;
    bool resizable;
};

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

    width and verticalOffset describe how the browser wants to be measured by whatever hosts it
    (HeaderComponent, PluginEditor's tab row, ...) — the same "child owns its own layout-fit
    description" pattern HeaderConfig's textOffset/textHeight use for PanelComponent to read.

    @param buttonIconKey   Key for the shared back/forward/menu icon button style.
    @param menuDropdownKey Key for the preset-name dropdown shown between the buttons.
    @param width           Fixed pixel width the browser occupies within its host.
    @param verticalOffset  Inset applied symmetrically to the top and bottom of the browser's
                            area within its host, so it doesn't fill the host's full height.
*/
class PresetBrowserConfig
{
public:
    /**
        @param buttonIconKey   Key for the shared back/forward/menu icon button style.
        @param menuDropdownKey Key for the preset-name dropdown shown between the buttons.
        @param width           Fixed pixel width the browser occupies within its host.
        @param verticalOffset  Inset applied symmetrically to the top and bottom of the browser's
                                area within its host, so it doesn't fill the host's full height.
    */
    PresetBrowserConfig(ConfigKeys::ButtonIconType buttonIconKey, ConfigKeys::MenuDropdownType menuDropdownKey,
                         int width, int verticalOffset)
        : buttonIconKey(buttonIconKey), menuDropdownKey(menuDropdownKey),
          width(width), verticalOffset(verticalOffset)
    {
    }

    [[nodiscard]] ConfigKeys::ButtonIconType   getButtonIconKey()   const { return buttonIconKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getMenuDropdownKey() const { return menuDropdownKey; }
    [[nodiscard]] int getWidth()                                   const { return width; }
    [[nodiscard]] int getVerticalOffset()                          const { return verticalOffset; }

private:
    ConfigKeys::ButtonIconType   buttonIconKey;
    ConfigKeys::MenuDropdownType menuDropdownKey;
    int width;
    int verticalOffset;
};

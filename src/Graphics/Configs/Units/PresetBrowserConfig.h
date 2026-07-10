/*
  ==============================================================================

    PresetBrowserConfig.h
    Created: 30 Jun 2026 8:24:27pm
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <optional>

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
    (100%) reference, never derived from the window's actual size at runtime; std::nullopt on
    either means that axis flexes instead.

    @param buttonIconKey   Key for the shared back/forward/menu icon button style.
    @param menuDropdownKey Key for the preset-name dropdown shown between the buttons.
    @param fixedWidth      Fixed pixel width the browser occupies within its host, or std::nullopt if that axis flexes.
    @param fixedHeight     Fixed pixel height the browser keeps, or std::nullopt if that axis flexes
                            (hosts may still inset it further via verticalOffset).
    @param verticalOffset  Inset applied symmetrically to the top and bottom of the browser's
                            area within its host, so it doesn't fill the host's full height.
*/
class PresetBrowserConfig
{
public:
    /**
        @param buttonIconKey   Key for the shared back/forward/menu icon button style.
        @param menuDropdownKey Key for the preset-name dropdown shown between the buttons.
        @param fixedWidth      Fixed pixel width the browser occupies within its host, or std::nullopt if that axis flexes.
        @param fixedHeight     Fixed pixel height the browser keeps, or std::nullopt if that axis flexes
                                (hosts may still inset it further via verticalOffset).
        @param verticalOffset  Inset applied symmetrically to the top and bottom of the browser's
                                area within its host, so it doesn't fill the host's full height.
    */
    PresetBrowserConfig(ConfigKeys::ButtonIconType buttonIconKey, ConfigKeys::MenuDropdownType menuDropdownKey,
                         std::optional<int> fixedWidth, std::optional<int> fixedHeight, int verticalOffset)
        : buttonIconKey(buttonIconKey), menuDropdownKey(menuDropdownKey),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), verticalOffset(verticalOffset)
    {
    }

    [[nodiscard]] ConfigKeys::ButtonIconType   getButtonIconKey()   const { return buttonIconKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getMenuDropdownKey() const { return menuDropdownKey; }
    [[nodiscard]] std::optional<int> getFixedWidth()               const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()              const { return fixedHeight; }
    [[nodiscard]] int getVerticalOffset()                          const { return verticalOffset; }

private:
    ConfigKeys::ButtonIconType   buttonIconKey;
    ConfigKeys::MenuDropdownType menuDropdownKey;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    int verticalOffset;
};

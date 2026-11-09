/*
  ==============================================================================

    PresetBrowserConfig.h
    Created: 30 Jun 2026 8:24:27pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Visual style data for a PresetBrowserComponent.

    Holds the keys for its children — a ButtonIconType key shared by the back/forward/menu
    buttons, and a MenuDropdownType key for the preset-name dropdown — the same
    parent-holds-child-key pattern HeaderConfig uses for its close/minimize buttons.

    fixedWidth/fixedHeight describe how the browser wants to be measured by whatever hosts it
    (HeaderComponent, PluginEditor's tab row, ...) — the same "child owns its own layout-fit
    description" pattern HeaderConfig's textOffset/textHeight use for PanelComponent to read. Both
    are absolute pixel constants authored against the 1300x720 default (100%) reference, never
    derived from the window's actual size at runtime; std::nullopt on either means that axis flexes
    instead.

    The browser's inset within its host is a marginKey rather than a number the host applies. It
    replaced a verticalOffset field that the host read and used to shrink the browser's slot before
    handing it over — see this config's mirrored doc for why that direction was wrong.
*/
class PresetBrowserConfig
{
public:
    /**
        @param backgroundKey   Key for the fill behind the whole strip, spanning buttons and dropdown together.
        @param buttonIconKey   Key for the shared back/forward/menu icon button style.
        @param menuDropdownKey Key for the preset-name dropdown shown between the buttons.
        @param fixedWidth      Fixed pixel width the browser occupies within its host, or std::nullopt if that axis flexes.
        @param fixedHeight     Fixed pixel height the browser keeps, or std::nullopt if that axis flexes.
        @param marginKey       Key for the browser's margin -- the band outside its border, which its
                               host's layout leaves empty around it -- or std::nullopt for none.
        @param manualButtonKey Key for the manual button right of the menu button, or std::nullopt for none.
    */
    PresetBrowserConfig(ConfigKeys::StateColorType backgroundKey,
                         ConfigKeys::ButtonIconType buttonIconKey, ConfigKeys::MenuDropdownType menuDropdownKey,
                         std::optional<int> fixedWidth, std::optional<int> fixedHeight,
                         std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                         std::optional<ConfigKeys::ButtonIconType> manualButtonKey = std::nullopt)
        : backgroundKey(backgroundKey), buttonIconKey(buttonIconKey), menuDropdownKey(menuDropdownKey),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), marginKey(marginKey), manualButtonKey(manualButtonKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType   getBackgroundKey()   const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType   getButtonIconKey()   const { return buttonIconKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getMenuDropdownKey() const { return menuDropdownKey; }
    [[nodiscard]] std::optional<int> getFixedWidth()               const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()              const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const { return marginKey; }
    [[nodiscard]] std::optional<ConfigKeys::ButtonIconType> getManualButtonKey() const { return manualButtonKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const PresetBrowserConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<PresetBrowserConfig>& describeFields()
    {
        static const FieldTable<PresetBrowserConfig> table {
            Fields::member("backgroundKey", &PresetBrowserConfig::backgroundKey),
            Fields::member("buttonIconKey", &PresetBrowserConfig::buttonIconKey),
            Fields::member("menuDropdownKey", &PresetBrowserConfig::menuDropdownKey),
            Fields::member("fixedWidth", &PresetBrowserConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &PresetBrowserConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &PresetBrowserConfig::marginKey),
            Fields::member("manualButtonKey", &PresetBrowserConfig::manualButtonKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType   backgroundKey;
    ConfigKeys::ButtonIconType   buttonIconKey;
    ConfigKeys::MenuDropdownType menuDropdownKey;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::ButtonIconType> manualButtonKey;
};

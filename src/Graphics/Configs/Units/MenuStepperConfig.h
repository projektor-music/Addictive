/*
  ==============================================================================

    MenuStepperConfig.h
    Created: 17 Oct 2026 6:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================
/**
    Visual style data for a MenuStepperComponent.

    Holds the keys for its children: one ButtonIcon key shared by both arrows and the dropdown's key.
*/
class MenuStepperConfig
{
public:
    /**
        @param buttonIconKey   Key for the two arrow buttons.
        @param menuDropdownKey Key for the dropdown between them.
        @param fixedWidth      Pixel width the stepper keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight     Pixel height, same rule as fixedWidth.
        @param marginKey       Key for the stepper's margin, or std::nullopt for none.
    */
    MenuStepperConfig(ConfigKeys::ButtonIconType buttonIconKey, ConfigKeys::MenuDropdownType menuDropdownKey,
                      std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                      std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt)
        : buttonIconKey(buttonIconKey), menuDropdownKey(menuDropdownKey),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), marginKey(marginKey)
    {
    }

    [[nodiscard]] ConfigKeys::ButtonIconType   getButtonIconKey()   const { return buttonIconKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getMenuDropdownKey() const { return menuDropdownKey; }
    [[nodiscard]] std::optional<int> getFixedWidth()  const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight() const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const { return marginKey; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const MenuStepperConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<MenuStepperConfig>& describeFields()
    {
        static const FieldTable<MenuStepperConfig> table {
            Fields::member("buttonIconKey", &MenuStepperConfig::buttonIconKey),
            Fields::member("menuDropdownKey", &MenuStepperConfig::menuDropdownKey),
            Fields::member("fixedWidth", &MenuStepperConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &MenuStepperConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &MenuStepperConfig::marginKey),
        };

        return table;
    }

private:
    ConfigKeys::ButtonIconType buttonIconKey;
    ConfigKeys::MenuDropdownType menuDropdownKey;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
};

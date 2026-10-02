/*
  ==============================================================================

    ConsoleConfig.h
    Created: 2 Oct 2026 9:09:45pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Style and layout data for a ConsoleComponent: its fill, its five children's keys, the control row's
    height and the size its OS window opens at.
*/
class ConsoleConfig
{
public:
    /**
        @param backgroundKey    Key for the console's fill behind everything.
        @param terminalKey      Key for the scrolling log.
        @param levelDropdownKey Key for the log-level filter.
        @param entryKey         Key for the command field.
        @param sendButtonKey    Key for the send button.
        @param swapButtonKey    Key for the swap-window button.
        @param rowHeight        Height in pixels of the bottom row holding the four controls.
        @param osWindowWidth    Width the OS window opens at.
        @param osWindowHeight   Height the OS window opens at.
        @param paddingKey       Key for the inset between the console's edge and its children, or std::nullopt for none.
    */
    ConsoleConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::TextTerminalType terminalKey,
                  ConfigKeys::MenuDropdownType levelDropdownKey, ConfigKeys::TextEntryType entryKey,
                  ConfigKeys::ButtonIconType sendButtonKey, ConfigKeys::ButtonTextType swapButtonKey,
                  int rowHeight, int osWindowWidth, int osWindowHeight,
                  std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : backgroundKey(backgroundKey), terminalKey(terminalKey), levelDropdownKey(levelDropdownKey),
          entryKey(entryKey), sendButtonKey(sendButtonKey), swapButtonKey(swapButtonKey),
          rowHeight(rowHeight), osWindowWidth(osWindowWidth), osWindowHeight(osWindowHeight),
          paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType   getBackgroundKey()    const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::TextTerminalType getTerminalKey()      const { return terminalKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getLevelDropdownKey() const { return levelDropdownKey; }
    [[nodiscard]] ConfigKeys::TextEntryType    getEntryKey()         const { return entryKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType   getSendButtonKey()    const { return sendButtonKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType   getSwapButtonKey()    const { return swapButtonKey; }
    [[nodiscard]] int getRowHeight()      const { return rowHeight; }
    [[nodiscard]] int getOsWindowWidth()  const { return osWindowWidth; }
    [[nodiscard]] int getOsWindowHeight() const { return osWindowHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /** Field-by-field equality, so the round-trip tests compare a whole config in one expression. */
    bool operator==(const ConsoleConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ConsoleConfig>& describeFields()
    {
        static const FieldTable<ConsoleConfig> table {
            Fields::member("backgroundKey", &ConsoleConfig::backgroundKey),
            Fields::member("terminalKey", &ConsoleConfig::terminalKey),
            Fields::member("levelDropdownKey", &ConsoleConfig::levelDropdownKey),
            Fields::member("entryKey", &ConsoleConfig::entryKey),
            Fields::member("sendButtonKey", &ConsoleConfig::sendButtonKey),
            Fields::member("swapButtonKey", &ConsoleConfig::swapButtonKey),
            Fields::member("rowHeight", &ConsoleConfig::rowHeight, FieldBounds::nonNegative()),
            Fields::member("osWindowWidth", &ConsoleConfig::osWindowWidth, FieldBounds::nonNegative()),
            Fields::member("osWindowHeight", &ConsoleConfig::osWindowHeight, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &ConsoleConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType   backgroundKey;
    ConfigKeys::TextTerminalType terminalKey;
    ConfigKeys::MenuDropdownType levelDropdownKey;
    ConfigKeys::TextEntryType    entryKey;
    ConfigKeys::ButtonIconType   sendButtonKey;
    ConfigKeys::ButtonTextType   swapButtonKey;
    int rowHeight;
    int osWindowWidth;
    int osWindowHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};

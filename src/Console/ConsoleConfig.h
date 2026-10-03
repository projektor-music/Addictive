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
    Style and layout data for a ConsoleComponent: its fills, its children's keys, the header and row
    heights and the size its OS window opens at.
*/
class ConsoleConfig
{
public:
    /**
        @param backgroundKey       Key for the console's fill behind everything.
        @param headerBackgroundKey Key for the header strip's fill.
        @param terminalKey         Key for the scrolling log.
        @param menuButtonKey       Key for the header's menu button.
        @param menuDropdownKey     Key for the menu list the header button opens.
        @param completionDropdownKey Key for the Tab-completion list.
        @param completionRows      How many candidates the completion list shows before it scrolls.
        @param entryKey            Key for the command field.
        @param sendButtonKey       Key for the send button.
        @param headerHeight        Height in pixels of the header strip.
        @param rowHeight           Height in pixels of the bottom row; the send button is this wide too.
        @param osWindowWidth       Width the OS window opens at.
        @param osWindowHeight      Height the OS window opens at.
        @param paddingKey          Key for the inset between the console's edge and its children, or std::nullopt for none.
    */
    ConsoleConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType headerBackgroundKey,
                  ConfigKeys::TextTerminalType terminalKey, ConfigKeys::ButtonIconType menuButtonKey,
                  ConfigKeys::MenuDropdownType menuDropdownKey, ConfigKeys::MenuDropdownType completionDropdownKey,
                  int completionRows, ConfigKeys::TextEntryType entryKey,
                  ConfigKeys::ButtonIconType sendButtonKey,
                  int headerHeight, int rowHeight, int osWindowWidth, int osWindowHeight,
                  std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : backgroundKey(backgroundKey), headerBackgroundKey(headerBackgroundKey), terminalKey(terminalKey),
          menuButtonKey(menuButtonKey), menuDropdownKey(menuDropdownKey),
          completionDropdownKey(completionDropdownKey), completionRows(completionRows), entryKey(entryKey),
          sendButtonKey(sendButtonKey), headerHeight(headerHeight), rowHeight(rowHeight),
          osWindowWidth(osWindowWidth), osWindowHeight(osWindowHeight), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType   getBackgroundKey()       const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType   getHeaderBackgroundKey() const { return headerBackgroundKey; }
    [[nodiscard]] ConfigKeys::TextTerminalType getTerminalKey()         const { return terminalKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType   getMenuButtonKey()       const { return menuButtonKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getMenuDropdownKey()     const { return menuDropdownKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getCompletionDropdownKey() const { return completionDropdownKey; }
    [[nodiscard]] int getCompletionRows() const { return completionRows; }
    [[nodiscard]] ConfigKeys::TextEntryType    getEntryKey()            const { return entryKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType   getSendButtonKey()       const { return sendButtonKey; }
    [[nodiscard]] int getHeaderHeight()   const { return headerHeight; }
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
            Fields::member("headerBackgroundKey", &ConsoleConfig::headerBackgroundKey),
            Fields::member("terminalKey", &ConsoleConfig::terminalKey),
            Fields::member("menuButtonKey", &ConsoleConfig::menuButtonKey),
            Fields::member("menuDropdownKey", &ConsoleConfig::menuDropdownKey),
            Fields::member("completionDropdownKey", &ConsoleConfig::completionDropdownKey),
            Fields::member("completionRows", &ConsoleConfig::completionRows, FieldBounds::nonNegative()),
            Fields::member("entryKey", &ConsoleConfig::entryKey),
            Fields::member("sendButtonKey", &ConsoleConfig::sendButtonKey),
            Fields::member("headerHeight", &ConsoleConfig::headerHeight, FieldBounds::nonNegative()),
            Fields::member("rowHeight", &ConsoleConfig::rowHeight, FieldBounds::nonNegative()),
            Fields::member("osWindowWidth", &ConsoleConfig::osWindowWidth, FieldBounds::nonNegative()),
            Fields::member("osWindowHeight", &ConsoleConfig::osWindowHeight, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &ConsoleConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType   backgroundKey;
    ConfigKeys::StateColorType   headerBackgroundKey;
    ConfigKeys::TextTerminalType terminalKey;
    ConfigKeys::ButtonIconType   menuButtonKey;
    ConfigKeys::MenuDropdownType menuDropdownKey;
    ConfigKeys::MenuDropdownType completionDropdownKey;
    int completionRows;
    ConfigKeys::TextEntryType    entryKey;
    ConfigKeys::ButtonIconType   sendButtonKey;
    int headerHeight;
    int rowHeight;
    int osWindowWidth;
    int osWindowHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};

/*
  ==============================================================================

    TextTerminalConfig.h
    Created: 2 Oct 2026 9:09:45pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Visual style data for a TextTerminalComponent.

    Colour fields are single-state StateColorType keys; the terminal only ever reads their base colour.
*/
class TextTerminalConfig
{
public:
    /**
        @param backgroundKey Key for the terminal's fill colour.
        @param outlineKey    Key for its outline colour.
        @param textKey       Key for an ordinary line's colour.
        @param highlightKey  Key for a line reporting a config change.
        @param selectionKey  Key for the fill behind selected text.
        @param scrollBarKey  Key for the scrollbar thumb.
        @param font          Which FontManager font every line uses.
        @param textHeight    MAXIMUM line text height in pixels, capped by the content box like every textHeight.
        @param lineSpacing   Line pitch as a multiple of the line height, at least 1.
        @param outlineWidth  Outline stroke width in pixels.
        @param fixedWidth    Pixel width the terminal keeps, or std::nullopt if that axis flexes.
        @param fixedHeight   Pixel height, same rule as fixedWidth.
        @param marginKey     Key for the terminal's margin, or std::nullopt for none.
        @param paddingKey    Key for the inset between its border and its lines, or std::nullopt for none.
    */
    TextTerminalConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                       ConfigKeys::StateColorType textKey, ConfigKeys::StateColorType highlightKey,
                       ConfigKeys::StateColorType selectionKey, ConfigKeys::StateColorType scrollBarKey,
                       FontManager::Type font, int textHeight, float lineSpacing, float outlineWidth,
                       std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                       std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                       std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), textKey(textKey), highlightKey(highlightKey),
          selectionKey(selectionKey), scrollBarKey(scrollBarKey),
          font(font), textHeight(textHeight), lineSpacing(lineSpacing), outlineWidth(outlineWidth),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), marginKey(marginKey), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()    const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTextKey()       const { return textKey; }
    [[nodiscard]] ConfigKeys::StateColorType getHighlightKey()  const { return highlightKey; }
    [[nodiscard]] ConfigKeys::StateColorType getSelectionKey()  const { return selectionKey; }
    [[nodiscard]] ConfigKeys::StateColorType getScrollBarKey()  const { return scrollBarKey; }
    [[nodiscard]] FontManager::Type  getFont()         const { return font; }
    [[nodiscard]] int                getTextHeight()   const { return textHeight; }
    [[nodiscard]] float              getLineSpacing()  const { return lineSpacing; }
    [[nodiscard]] float              getOutlineWidth() const { return outlineWidth; }
    [[nodiscard]] std::optional<int> getFixedWidth()   const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()  const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const { return marginKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /** Field-by-field equality, so the round-trip tests compare a whole config in one expression. */
    bool operator==(const TextTerminalConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<TextTerminalConfig>& describeFields()
    {
        static const FieldTable<TextTerminalConfig> table {
            Fields::member("backgroundKey", &TextTerminalConfig::backgroundKey),
            Fields::member("outlineKey", &TextTerminalConfig::outlineKey),
            Fields::member("textKey", &TextTerminalConfig::textKey),
            Fields::member("highlightKey", &TextTerminalConfig::highlightKey),
            Fields::member("selectionKey", &TextTerminalConfig::selectionKey),
            Fields::member("scrollBarKey", &TextTerminalConfig::scrollBarKey),
            Fields::member("font", &TextTerminalConfig::font),
            Fields::member("textHeight", &TextTerminalConfig::textHeight, FieldBounds::nonNegative()),
            Fields::member("lineSpacing", &TextTerminalConfig::lineSpacing, FieldBounds { 1.0, 10.0 }),
            Fields::member("outlineWidth", &TextTerminalConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("fixedWidth", &TextTerminalConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &TextTerminalConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &TextTerminalConfig::marginKey),
            Fields::member("paddingKey", &TextTerminalConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType textKey;
    ConfigKeys::StateColorType highlightKey;
    ConfigKeys::StateColorType selectionKey;
    ConfigKeys::StateColorType scrollBarKey;
    FontManager::Type  font;
    int                textHeight;
    float              lineSpacing;
    float              outlineWidth;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};

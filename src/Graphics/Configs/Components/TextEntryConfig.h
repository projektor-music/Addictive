/*
  ==============================================================================

    TextEntryConfig.h

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Visual style data for a TextEntryComponent.

    Holds only shared style; the text being edited is per-instance runtime state and never config
    data. Colour fields are StateColorType keys rather than raw ColorManager::Type values -- each
    resolves (via ConfigFactory::getStateColorConfig) to a StateColorConfig carrying that role's
    base colour. These are single-state roles (TextEntryComponent only ever reads .getBase());
    hover/select on their StateColorConfig entries stay std::nullopt.

    Five colour roles rather than the usual three, because a text field has two states no other
    widget here does: a caret, and a selected run of text. Both are genuinely separate roles rather
    than reuses of the outline or text colour -- a caret that matched the text would vanish inside
    it, and a selection band that matched the background would not read as selected.

    A config is awarded here on the project's stated criterion -- will a user ever want to edit this
    component's appearance through the live editing system? A field that will appear on every
    parameter in the plugin is squarely yes.
*/
class TextEntryConfig
{
public:
    /**
        @param backgroundKey Key for the field's fill colour.
        @param outlineKey    Key for the field's outline colour.
        @param textKey       Key for the edited text's colour.
        @param caretKey      Key for the blinking caret's colour.
        @param selectionKey  Key for the fill behind a selected run of text.
        @param font          Which FontManager font the text uses.
        @param textHeight    MAXIMUM font height in pixels, not a fixed size. The text renders at this
                             height whenever the field's content box can hold it, and is capped to that
                             box's height when it cannot.
        @param outlineWidth  Outline stroke width in pixels.
        @param fixedWidth    Pixel width the field keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight   Pixel height, same rule as fixedWidth.
        @param marginKey     Key for the field's margin -- the band outside its border, which its
                             parent's layout leaves empty around it -- or std::nullopt for none.
        @param paddingKey    Key for the field's padding -- the band inside its border, which the text
                             is laid out within -- or std::nullopt for none.
    */
    TextEntryConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                    ConfigKeys::StateColorType textKey, ConfigKeys::StateColorType caretKey,
                    ConfigKeys::StateColorType selectionKey, FontManager::Type font, int textHeight,
                    float outlineWidth,
                    std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                    std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                    std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), textKey(textKey), caretKey(caretKey),
          selectionKey(selectionKey), font(font), textHeight(textHeight), outlineWidth(outlineWidth),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), marginKey(marginKey), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()    const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTextKey()       const { return textKey; }
    [[nodiscard]] ConfigKeys::StateColorType getCaretKey()      const { return caretKey; }
    [[nodiscard]] ConfigKeys::StateColorType getSelectionKey()  const { return selectionKey; }
    [[nodiscard]] FontManager::Type   getFont()         const { return font; }
    [[nodiscard]] int                 getTextHeight()   const { return textHeight; }
    [[nodiscard]] float               getOutlineWidth() const { return outlineWidth; }
    [[nodiscard]] std::optional<int>  getFixedWidth()   const { return fixedWidth; }
    [[nodiscard]] std::optional<int>  getFixedHeight()  const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const { return marginKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const TextEntryConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<TextEntryConfig>& describeFields()
    {
        static const FieldTable<TextEntryConfig> table {
            Fields::member("backgroundKey", &TextEntryConfig::backgroundKey),
            Fields::member("outlineKey", &TextEntryConfig::outlineKey),
            Fields::member("textKey", &TextEntryConfig::textKey),
            Fields::member("caretKey", &TextEntryConfig::caretKey),
            Fields::member("selectionKey", &TextEntryConfig::selectionKey),
            Fields::member("font", &TextEntryConfig::font),
            Fields::member("textHeight", &TextEntryConfig::textHeight, FieldBounds::nonNegative()),
            Fields::member("outlineWidth", &TextEntryConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("fixedWidth", &TextEntryConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &TextEntryConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &TextEntryConfig::marginKey),
            Fields::member("paddingKey", &TextEntryConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType textKey;
    ConfigKeys::StateColorType caretKey;
    ConfigKeys::StateColorType selectionKey;
    FontManager::Type  font;
    int                textHeight;
    float              outlineWidth;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};

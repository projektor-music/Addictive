/*
  ==============================================================================

    ModulationChipConfig.h
    Created: 13 Sep 2026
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
    Style data for a ModulationChipComponent, one modulator's grab handle on the assignment bar.

    **It carries no fill colour, and that is the point.** A chip is filled with its modulator's own
    type accent, which `ModulationUiState` resolves from the source rather than from a key here --
    one chip style serves every modulator precisely because the colour is not part of the style.

    What it does carry is the two OPACITIES that distinguish armed from at-rest. Arming is a mode,
    not a hover, so it reads as the accent at full strength against the same accent dimmed; using two
    different colour roles instead would have made the armed state a different colour rather than the
    same modulator turned up.

    Lives in `Modulation/` beside its component rather than in `Graphics/Configs/Components/`, for
    the reason AhdsrConfig does: it styles one section's own control, not a reusable widget.
*/
class ModulationChipConfig
{
public:
    /**
        @param textKey         Key for the chip's label colour.
        @param font            Typeface the label is drawn in.
        @param textHeight      Label height in pixels.
        @param outlineWidth    Border stroke width in pixels.
        @param outlineRounding Corner radius in pixels.
        @param armedOpacity    Opacity of the accent fill while this chip's modulator is armed, 0..1.
        @param restOpacity     Opacity of that same fill while it is not.
        @param hoverBoost      Added to whichever opacity applies while the pointer is over the chip,
                               clamped at 1. One number rather than two more, since hover means the
                               same thing in both states.
        @param menuDropdownKey Key for the list a right-click opens.
        @param fixedWidth      Pixel width the chip keeps, or std::nullopt if it flexes.
        @param fixedHeight     Pixel height, same rule as fixedWidth.
        @param marginKey       Key for the band outside the chip's border, or std::nullopt for none.
    */
    ModulationChipConfig(ConfigKeys::StateColorType textKey, FontManager::Type font, int textHeight,
                         float outlineWidth, float outlineRounding,
                         float armedOpacity, float restOpacity, float hoverBoost,
                         ConfigKeys::MenuDropdownType menuDropdownKey,
                         std::optional<int> fixedWidth = std::nullopt,
                         std::optional<int> fixedHeight = std::nullopt,
                         std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt)
        : textKey(textKey), font(font), textHeight(textHeight), outlineWidth(outlineWidth),
          outlineRounding(outlineRounding), armedOpacity(armedOpacity), restOpacity(restOpacity),
          hoverBoost(hoverBoost), menuDropdownKey(menuDropdownKey), fixedWidth(fixedWidth), fixedHeight(fixedHeight), marginKey(marginKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getTextKey() const { return textKey; }
    [[nodiscard]] FontManager::Type getFont()        const { return font; }
    [[nodiscard]] int   getTextHeight()              const { return textHeight; }
    [[nodiscard]] float getOutlineWidth()            const { return outlineWidth; }
    [[nodiscard]] float getOutlineRounding()         const { return outlineRounding; }
    [[nodiscard]] float getArmedOpacity()            const { return armedOpacity; }
    [[nodiscard]] float getRestOpacity()             const { return restOpacity; }
    [[nodiscard]] float getHoverBoost()              const { return hoverBoost; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getMenuDropdownKey() const { return menuDropdownKey; }
    [[nodiscard]] std::optional<int> getFixedWidth()  const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight() const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const { return marginKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked. Compares stored data, not
        rendered outcome -- two configs whose fields differ are unequal even where both resolve to
        the same appearance.
    */
    bool operator==(const ModulationChipConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ModulationChipConfig>& describeFields()
    {
        static const FieldTable<ModulationChipConfig> table {
            Fields::member("textKey", &ModulationChipConfig::textKey),
            Fields::member("font", &ModulationChipConfig::font),
            Fields::member("textHeight", &ModulationChipConfig::textHeight, FieldBounds::nonNegative()),
            Fields::member("outlineWidth", &ModulationChipConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("outlineRounding", &ModulationChipConfig::outlineRounding),
            Fields::member("armedOpacity", &ModulationChipConfig::armedOpacity),
            Fields::member("restOpacity", &ModulationChipConfig::restOpacity),
            Fields::member("hoverBoost", &ModulationChipConfig::hoverBoost),
            Fields::member("menuDropdownKey", &ModulationChipConfig::menuDropdownKey),
            Fields::member("fixedWidth", &ModulationChipConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &ModulationChipConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &ModulationChipConfig::marginKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType textKey;
    FontManager::Type font;
    int   textHeight;
    float outlineWidth;
    float outlineRounding;
    float armedOpacity;
    float restOpacity;
    float hoverBoost;
    ConfigKeys::MenuDropdownType menuDropdownKey;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
};

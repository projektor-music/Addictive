/*
  ==============================================================================

    ViewportVerticalConfig.h
    Created: 10 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Style/behaviour data for a ViewportVerticalComponent.

    The viewport has no colour styling of its own -- scroll feel and the per-axis fixed size are all
    it carries. Field-for-field identical to ViewportHorizontalConfig, deliberately: two configs that
    differ only in an axis should not also differ in shape.
*/
class ViewportVerticalConfig
{
public:
    /**
        @param scrollAmount Pixels travelled per unit of mouse-wheel movement.
        @param fixedWidth   Pixel width the viewport keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight  Pixel height, same rule as fixedWidth.
        @param marginKey    Key for the viewport's margin -- the band outside its border, which its
                            parent's layout leaves empty around it -- or std::nullopt for none.
        @param paddingKey   Key for the viewport's padding -- the band inside its border that its own
                            contents are inset by -- or std::nullopt for none.
    */
    explicit ViewportVerticalConfig(float scrollAmount,
                                    std::optional<int> fixedWidth = std::nullopt,
                                    std::optional<int> fixedHeight = std::nullopt,
                                    std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                                    std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : scrollAmount(scrollAmount), fixedWidth(fixedWidth), fixedHeight(fixedHeight),
          marginKey(marginKey), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] float getScrollAmount()             const { return scrollAmount; }
    [[nodiscard]] std::optional<int> getFixedWidth()  const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight() const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const { return marginKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked. Compares stored data, not
        rendered outcome -- two configs whose fields differ are unequal even where both resolve to
        the same appearance.
    */
    bool operator==(const ViewportVerticalConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ViewportVerticalConfig>& describeFields()
    {
        static const FieldTable<ViewportVerticalConfig> table {
            Fields::member("scrollAmount", &ViewportVerticalConfig::scrollAmount),
            Fields::member("fixedWidth", &ViewportVerticalConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &ViewportVerticalConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &ViewportVerticalConfig::marginKey),
            Fields::member("paddingKey", &ViewportVerticalConfig::paddingKey),
        };

        return table;
    }

private:
    float scrollAmount;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};

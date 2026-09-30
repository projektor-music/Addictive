/*
  ==============================================================================

    BoxSliderHorizontalConfig.h
    Created: 28 Jun 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Visual style data for a BoxSliderHorizontalComponent (a juce::Slider drawn as a filled box;
    the value range is set by the caller, since horizontal sliders vary).

    Colour fields are StateColorType keys rather than raw ColorManager::Type values — each
    resolves (via ConfigFactory::getStateColorConfig) to a StateColorConfig carrying that role's
    base colour. These are single-state roles (BoxSliderHorizontalComponent only ever reads
    .getBase()); hover/select on their StateColorConfig entries stay std::nullopt.
*/
class BoxSliderHorizontalConfig
{
public:
    /**
        @param backgroundKey   Key for the box's fill colour behind the value bar.
        @param outlineKey      Key for the box's outline colour.
        @param valueDisplayKey Key for the value bar's fill colour.
        @param outlineWidth    Outline stroke width in pixels. The box slider's value fill is inset
                               by this same amount, so stroke and fill can never disagree.
        @param modulatable     Whether the slider shows its modulation affordance.
        @param reverseValue    Whether the value bar fills from the opposite end.
        @param dragSensitivity Pixels of drag for the full range (lower = more sensitive); Ctrl multiplies it by
                               Constants::ctrlFineDragRatio for fine adjustment.
        @param fixedWidth      Pixel width the slider keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight     Pixel height, same rule as fixedWidth.
        @param marginKey       Key for the slider's margin -- the band outside its border, which its
                               parent's layout leaves empty around it -- or std::nullopt for none.
        @param paddingKey      Key for the slider's padding -- the band inside its border that its
                               own contents are inset by -- or std::nullopt for none.
    */
    BoxSliderHorizontalConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                              ConfigKeys::StateColorType valueDisplayKey, float outlineWidth,
                              bool modulatable, bool reverseValue, int dragSensitivity,
                              std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                              std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                              std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), valueDisplayKey(valueDisplayKey),
          outlineWidth(outlineWidth), modulatable(modulatable), reverseValue(reverseValue), dragSensitivity(dragSensitivity),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight),
          marginKey(marginKey), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()   const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()      const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getValueDisplayKey() const { return valueDisplayKey; }
    [[nodiscard]] float getOutlineWidth()              const { return outlineWidth; }
    [[nodiscard]] bool isModulatable()                 const { return modulatable; }
    [[nodiscard]] bool isReverseValue()                const { return reverseValue; }
    [[nodiscard]] int  getDragSensitivity()            const { return dragSensitivity; }
    [[nodiscard]] std::optional<int> getFixedWidth()   const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()  const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const { return marginKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const BoxSliderHorizontalConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<BoxSliderHorizontalConfig>& describeFields()
    {
        static const FieldTable<BoxSliderHorizontalConfig> table {
            Fields::member("backgroundKey", &BoxSliderHorizontalConfig::backgroundKey),
            Fields::member("outlineKey", &BoxSliderHorizontalConfig::outlineKey),
            Fields::member("valueDisplayKey", &BoxSliderHorizontalConfig::valueDisplayKey),
            Fields::member("outlineWidth", &BoxSliderHorizontalConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("modulatable", &BoxSliderHorizontalConfig::modulatable),
            Fields::member("reverseValue", &BoxSliderHorizontalConfig::reverseValue),
            Fields::member("dragSensitivity", &BoxSliderHorizontalConfig::dragSensitivity),
            Fields::member("fixedWidth", &BoxSliderHorizontalConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &BoxSliderHorizontalConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &BoxSliderHorizontalConfig::marginKey),
            Fields::member("paddingKey", &BoxSliderHorizontalConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType valueDisplayKey;
    float outlineWidth;
    bool modulatable;
    bool reverseValue;
    int  dragSensitivity;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};

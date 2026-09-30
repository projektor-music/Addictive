/*
  ==============================================================================

    ParameterPopupConfig.h

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Visual style data for a ParameterPopupComponent.

    Holds the keys for its four children -- three TextLabelStatic variants (the parameter's name,
    the unit beside the value, and the range hint) and one TextEntry for the value itself -- the
    same parent-holds-child-key pattern TuningConfig and PresetBrowserConfig use. Which parameter
    the popup is about is a constructor argument, never config data.

    Three label variants rather than one shared key, because the three say different things and
    have to read differently: the name is the popup's title, the unit is a quiet annotation on the
    value, and the range is the dimmest thing in the box. A single key would have made them one
    size and one colour, which would leave the reader nothing to scan by.

    It carries **no ratios**. How the popup divides itself is structure and stays as local constants
    in the component, the same split TuningComponent settled -- a ratio says how a unit divides,
    where the box model owns how far things sit apart.

    fixedWidth/fixedHeight are absolute pixel constants authored against the 1300x700 reference,
    like every other fixed size in the config tree. A popup is positioned rather than laid out, so
    unlike most components both axes are expected to be set rather than to flex.
*/
class ParameterPopupConfig
{
public:
    /**
        @param backgroundKey Key for the fill behind the whole popup.
        @param outlineKey    Key for the border drawn around it.
        @param nameKey       Key for the label showing the parameter's name.
        @param unitKey       Key for the label showing the unit beside the value field.
        @param rangeKey      Key for the label showing the parameter's range.
        @param valueKey      Key for the editable value field.
        @param outlineWidth  Outline stroke width in pixels.
        @param fixedWidth    Pixel width the popup occupies, or std::nullopt if that axis flexes.
        @param fixedHeight   Pixel height, same rule as fixedWidth.
        @param paddingKey    Key for the popup's padding -- the band inside its border, which its
                             three rows are laid out within -- or std::nullopt for none.
        @param marginKey     Key for the popup's margin, or std::nullopt for none. A floating popup
                             has no sibling to sit apart from, so this is normally unset.
    */
    ParameterPopupConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                         ConfigKeys::TextLabelStaticType nameKey, ConfigKeys::TextLabelStaticType unitKey,
                         ConfigKeys::TextLabelStaticType rangeKey, ConfigKeys::TextEntryType valueKey,
                         float outlineWidth,
                         std::optional<int> fixedWidth, std::optional<int> fixedHeight,
                         std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt,
                         std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), nameKey(nameKey), unitKey(unitKey),
          rangeKey(rangeKey), valueKey(valueKey), outlineWidth(outlineWidth),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight), paddingKey(paddingKey), marginKey(marginKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType      getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType      getOutlineKey()    const { return outlineKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getNameKey()       const { return nameKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getUnitKey()       const { return unitKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getRangeKey()      const { return rangeKey; }
    [[nodiscard]] ConfigKeys::TextEntryType       getValueKey()      const { return valueKey; }
    [[nodiscard]] float              getOutlineWidth() const { return outlineWidth; }
    [[nodiscard]] std::optional<int> getFixedWidth()   const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()  const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const { return marginKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const ParameterPopupConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ParameterPopupConfig>& describeFields()
    {
        static const FieldTable<ParameterPopupConfig> table {
            Fields::member("backgroundKey", &ParameterPopupConfig::backgroundKey),
            Fields::member("outlineKey", &ParameterPopupConfig::outlineKey),
            Fields::member("nameKey", &ParameterPopupConfig::nameKey),
            Fields::member("unitKey", &ParameterPopupConfig::unitKey),
            Fields::member("rangeKey", &ParameterPopupConfig::rangeKey),
            Fields::member("valueKey", &ParameterPopupConfig::valueKey),
            Fields::member("outlineWidth", &ParameterPopupConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("fixedWidth", &ParameterPopupConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &ParameterPopupConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &ParameterPopupConfig::paddingKey),
            Fields::member("marginKey", &ParameterPopupConfig::marginKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType      backgroundKey;
    ConfigKeys::StateColorType      outlineKey;
    ConfigKeys::TextLabelStaticType nameKey;
    ConfigKeys::TextLabelStaticType unitKey;
    ConfigKeys::TextLabelStaticType rangeKey;
    ConfigKeys::TextEntryType       valueKey;
    float              outlineWidth;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
    std::optional<ConfigKeys::EdgeType> marginKey;
};

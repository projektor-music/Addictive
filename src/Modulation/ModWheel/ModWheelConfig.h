/*
  ==============================================================================

    ModWheelConfig.h
    Created: 3 Oct 2026 2:44:28pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/** Layout and style for a ModWheelComponent: its panel, its graph, the marker and its fixed size. */
class ModWheelConfig
{
public:
    /**
        @param panelKey       Key for the card's panel and header.
        @param editorKey      Key for the remap graph's style.
        @param markerKey      Key for the live marker's colour.
        @param markerDiameter The marker's diameter in pixels.
        @param fixedWidth     The card's width; std::nullopt flexes.
        @param fixedHeight    The card's height; std::nullopt flexes.
    */
    ModWheelConfig(ConfigKeys::PanelType panelKey, ConfigKeys::CurveEditorType editorKey,
                   ConfigKeys::StateColorType markerKey, float markerDiameter,
                   std::optional<int> fixedWidth, std::optional<int> fixedHeight)
        : panelKey(panelKey), editorKey(editorKey), markerKey(markerKey), markerDiameter(markerDiameter),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType       getPanelKey()       const { return panelKey; }
    [[nodiscard]] ConfigKeys::CurveEditorType getEditorKey()      const { return editorKey; }
    [[nodiscard]] ConfigKeys::StateColorType  getMarkerKey()      const { return markerKey; }
    [[nodiscard]] float                       getMarkerDiameter() const { return markerDiameter; }
    [[nodiscard]] std::optional<int>          getFixedWidth()     const { return fixedWidth; }
    [[nodiscard]] std::optional<int>          getFixedHeight()    const { return fixedHeight; }

    /** Field-by-field equality, so the round-trip tests compare a whole config in one expression. */
    bool operator==(const ModWheelConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ModWheelConfig>& describeFields()
    {
        static const FieldTable<ModWheelConfig> table {
            Fields::member("panelKey", &ModWheelConfig::panelKey),
            Fields::member("editorKey", &ModWheelConfig::editorKey),
            Fields::member("markerKey", &ModWheelConfig::markerKey),
            Fields::member("markerDiameter", &ModWheelConfig::markerDiameter, FieldBounds::nonNegative()),
            Fields::member("fixedWidth", &ModWheelConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &ModWheelConfig::fixedHeight, FieldBounds::nonNegative()),
        };

        return table;
    }

private:
    ConfigKeys::PanelType panelKey;
    ConfigKeys::CurveEditorType editorKey;
    ConfigKeys::StateColorType markerKey;
    float markerDiameter;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
};

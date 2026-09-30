/*
  ==============================================================================

    ModulationRowConfig.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================
/**
    Style and layout data for a ModulationRowComponent, one assignment inside the parameter popup.

    Lives in `Graphics/Configs/Components/` rather than beside its component for the reason
    CurveEditorConfig does: the row is a piece of the popup, which is general-purpose infrastructure
    every parameter control raises, not one section's own control.

    **It carries no accent colour.** The strip down the row's left edge is the modulator's own type
    accent, resolved from `ModulationUiState` rather than from a key here -- which is why one row
    style serves every modulator, exactly as one chip style does.

    The three widths are pixels because each is what one control needs to read; the accent strip's
    is a stroke rather than a column, and is the only one that is not.
*/
class ModulationRowConfig
{
public:
    /**
        @param sourceNameKey  Key for the label naming which modulator this row is.
        @param depthFieldKey  Key for the drag-and-type depth field.
        @param bipolarKey     Key for the latching unipolar/bipolar toggle.
        @param removeKey      Key for the delete icon.
        @param accentWidth    Pixel width of the type-accent strip down the left edge.
        @param depthWidth     Pixel width of the depth field.
        @param bipolarWidth   Pixel width of the bipolar toggle.
        @param removeWidth    Pixel width of the delete icon, which is square.
        @param rowHeight      Pixel height of one row, which is also what the popup grows by per row.
        @param paddingKey     Key for the inset between the row's bounds and its controls, or
                              std::nullopt for none.
    */
    ModulationRowConfig(ConfigKeys::TextLabelStaticType sourceNameKey,
                        ConfigKeys::TextLabelDraggableType depthFieldKey,
                        ConfigKeys::ButtonTextType bipolarKey,
                        ConfigKeys::ButtonIconType removeKey,
                        int accentWidth, int depthWidth, int bipolarWidth, int removeWidth,
                        int rowHeight,
                        std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : sourceNameKey(sourceNameKey), depthFieldKey(depthFieldKey), bipolarKey(bipolarKey),
          removeKey(removeKey), accentWidth(accentWidth), depthWidth(depthWidth),
          bipolarWidth(bipolarWidth), removeWidth(removeWidth), rowHeight(rowHeight),
          paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::TextLabelStaticType    getSourceNameKey() const { return sourceNameKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getDepthFieldKey() const { return depthFieldKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType         getBipolarKey()    const { return bipolarKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType         getRemoveKey()     const { return removeKey; }
    [[nodiscard]] int getAccentWidth()  const { return accentWidth; }
    [[nodiscard]] int getDepthWidth()   const { return depthWidth; }
    [[nodiscard]] int getBipolarWidth() const { return bipolarWidth; }
    [[nodiscard]] int getRemoveWidth()  const { return removeWidth; }
    [[nodiscard]] int getRowHeight()    const { return rowHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked. Compares stored data, not
        rendered outcome -- two configs whose fields differ are unequal even where both resolve to
        the same appearance.
    */
    bool operator==(const ModulationRowConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ModulationRowConfig>& describeFields()
    {
        static const FieldTable<ModulationRowConfig> table {
            Fields::member("sourceNameKey", &ModulationRowConfig::sourceNameKey),
            Fields::member("depthFieldKey", &ModulationRowConfig::depthFieldKey),
            Fields::member("bipolarKey", &ModulationRowConfig::bipolarKey),
            Fields::member("removeKey", &ModulationRowConfig::removeKey),
            Fields::member("accentWidth", &ModulationRowConfig::accentWidth, FieldBounds::nonNegative()),
            Fields::member("depthWidth", &ModulationRowConfig::depthWidth, FieldBounds::nonNegative()),
            Fields::member("bipolarWidth", &ModulationRowConfig::bipolarWidth, FieldBounds::nonNegative()),
            Fields::member("removeWidth", &ModulationRowConfig::removeWidth, FieldBounds::nonNegative()),
            Fields::member("rowHeight", &ModulationRowConfig::rowHeight, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &ModulationRowConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::TextLabelStaticType sourceNameKey;
    ConfigKeys::TextLabelDraggableType depthFieldKey;
    ConfigKeys::ButtonTextType bipolarKey;
    ConfigKeys::ButtonIconType removeKey;
    int accentWidth;
    int depthWidth;
    int bipolarWidth;
    int removeWidth;
    int rowHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};

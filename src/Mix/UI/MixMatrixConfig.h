/*
  ==============================================================================

    MixMatrixConfig.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Core/Reflection/FieldTable.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/** Style and layout data for the Mix tab's grid and its cells; every size is in pixels at the 1300x700 reference. */
class MixMatrixConfig
{
public:
    /**
        @param fieldKey         Key for a cell's value field.
        @param buttonKey        Key for a cell's mode or count box.
        @param modTintKey       Key for the tint behind the modulation half.
        @param outputTintKey    Key for the tint behind the output half.
        @param labelKey         Key for row and column labels.
        @param modeMenuKey      Key for a modulation cell's mode menu.
        @param glowKey          Key for a row's wayfinding glow.
        @param tintOpacity      Alpha of the two tints.
        @param glowOpacity      Alpha of the glow.
        @param leftGap          Pixels left of the row labels.
        @param labelWidth       The row label column's width.
        @param rightGap         Pixels right of the last column.
        @param headerHeight     The column label row's height.
        @param rowHeight        One row's height.
        @param rowGap           Pixels between two rows, and under the column labels.
        @param secondaryWidth   A cell's mode or count box width.
    */
    MixMatrixConfig(ConfigKeys::TextLabelDraggableType fieldKey, ConfigKeys::ButtonTextType buttonKey,
                    ConfigKeys::StateColorType modTintKey, ConfigKeys::StateColorType outputTintKey,
                    ConfigKeys::StateColorType labelKey, ConfigKeys::MenuDropdownType modeMenuKey, ConfigKeys::StateColorType glowKey,
                    float tintOpacity, float glowOpacity, int leftGap, int labelWidth, int rightGap,
                    int headerHeight, int rowHeight, int rowGap, int secondaryWidth)
        : fieldKey(fieldKey), buttonKey(buttonKey), modTintKey(modTintKey), outputTintKey(outputTintKey),
          labelKey(labelKey), glowKey(glowKey), modeMenuKey(modeMenuKey), tintOpacity(tintOpacity), glowOpacity(glowOpacity),
          leftGap(leftGap), labelWidth(labelWidth), rightGap(rightGap), headerHeight(headerHeight),
          rowHeight(rowHeight), rowGap(rowGap), secondaryWidth(secondaryWidth)
    {
    }

    [[nodiscard]] ConfigKeys::TextLabelDraggableType getFieldKey() const { return fieldKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType getButtonKey()        const { return buttonKey; }
    [[nodiscard]] ConfigKeys::StateColorType getModTintKey()       const { return modTintKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutputTintKey()    const { return outputTintKey; }
    [[nodiscard]] ConfigKeys::StateColorType getLabelKey()         const { return labelKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getModeMenuKey()    const { return modeMenuKey; }
    [[nodiscard]] ConfigKeys::StateColorType getGlowKey()          const { return glowKey; }
    [[nodiscard]] float getTintOpacity() const { return tintOpacity; }
    [[nodiscard]] float getGlowOpacity() const { return glowOpacity; }
    [[nodiscard]] int getLeftGap()        const { return leftGap; }
    [[nodiscard]] int getLabelWidth()     const { return labelWidth; }
    [[nodiscard]] int getRightGap()       const { return rightGap; }
    [[nodiscard]] int getHeaderHeight()   const { return headerHeight; }
    [[nodiscard]] int getRowHeight()      const { return rowHeight; }
    [[nodiscard]] int getRowGap()         const { return rowGap; }
    [[nodiscard]] int getSecondaryWidth() const { return secondaryWidth; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const MixMatrixConfig&) const = default;

    /** This config's fields, by name. */
    [[nodiscard]] static const FieldTable<MixMatrixConfig>& describeFields()
    {
        static const FieldTable<MixMatrixConfig> table {
            Fields::member("fieldKey", &MixMatrixConfig::fieldKey),
            Fields::member("buttonKey", &MixMatrixConfig::buttonKey),
            Fields::member("modTintKey", &MixMatrixConfig::modTintKey),
            Fields::member("outputTintKey", &MixMatrixConfig::outputTintKey),
            Fields::member("labelKey", &MixMatrixConfig::labelKey),
            Fields::member("modeMenuKey", &MixMatrixConfig::modeMenuKey),
            Fields::member("glowKey", &MixMatrixConfig::glowKey),
            Fields::member("tintOpacity", &MixMatrixConfig::tintOpacity),
            Fields::member("glowOpacity", &MixMatrixConfig::glowOpacity),
            Fields::member("leftGap", &MixMatrixConfig::leftGap),
            Fields::member("labelWidth", &MixMatrixConfig::labelWidth),
            Fields::member("rightGap", &MixMatrixConfig::rightGap),
            Fields::member("headerHeight", &MixMatrixConfig::headerHeight),
            Fields::member("rowHeight", &MixMatrixConfig::rowHeight),
            Fields::member("rowGap", &MixMatrixConfig::rowGap),
            Fields::member("secondaryWidth", &MixMatrixConfig::secondaryWidth),
        };

        return table;
    }

private:
    ConfigKeys::TextLabelDraggableType fieldKey;
    ConfigKeys::ButtonTextType buttonKey;
    ConfigKeys::StateColorType modTintKey, outputTintKey, labelKey, glowKey;
    ConfigKeys::MenuDropdownType modeMenuKey;
    float tintOpacity, glowOpacity;
    int leftGap, labelWidth, rightGap, headerHeight, rowHeight, rowGap, secondaryWidth;
};

/*
  ==============================================================================

    VoiceSectionConfig.h
    Created: 3 Oct 2026 3:02:38pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/** Layout for a VoiceSectionComponent: its widget keys and the widths of its three rows' cells. */
class VoiceSectionConfig
{
public:
    /**
        @param captionKey   Key for the Voices, Glide and Keyboard captions.
        @param valueKey     Key for the two draggable values.
        @param toggleKey    Key for Legato and Scaled.
        @param modeKey      Key for the Always / Overlap button.
        @param keyboardKey  Key for the computer-keyboard toggle.
        @param keyboardBoxBackgroundKey Key for the fill of the box around the Keyboard caption and toggle.
        @param keyboardBoxOutlineKey    Key for that box's outline.
        @param captionWidth Width of a caption cell.
        @param valueWidth   Width of a value cell.
        @param toggleWidth  Width of a toggle cell.
        @param rowHeight    Height of each of the three rows.
        @param rowGap       Gap between the rows.
        @param keyboardBoxInset         Space between that box's edge and the caption and toggle inside it.
        @param captionIndent            Pixel indent of every caption's box from its row's left edge, so the three caption texts align inside the keyboard box.
        @param keyboardBoxOutlineWidth  Width of that box's outline.
        @param keyboardBoxRounding      Corner radius of that box.
    */
    VoiceSectionConfig(ConfigKeys::TextLabelStaticType captionKey, ConfigKeys::TextLabelDraggableType valueKey,
                       ConfigKeys::ButtonTextType toggleKey, ConfigKeys::ButtonTextType modeKey,
                       ConfigKeys::ButtonIconType keyboardKey,
                       ConfigKeys::StateColorType keyboardBoxBackgroundKey, ConfigKeys::StateColorType keyboardBoxOutlineKey,
                       int captionWidth, int valueWidth, int toggleWidth,
                       int rowHeight, int rowGap,
                       int keyboardBoxInset, int captionIndent, float keyboardBoxOutlineWidth, float keyboardBoxRounding)
        : captionKey(captionKey), valueKey(valueKey), toggleKey(toggleKey), modeKey(modeKey),
          keyboardKey(keyboardKey), keyboardBoxBackgroundKey(keyboardBoxBackgroundKey),
          keyboardBoxOutlineKey(keyboardBoxOutlineKey), captionWidth(captionWidth), valueWidth(valueWidth),
          toggleWidth(toggleWidth), rowHeight(rowHeight), rowGap(rowGap), keyboardBoxInset(keyboardBoxInset),
          captionIndent(captionIndent),
          keyboardBoxOutlineWidth(keyboardBoxOutlineWidth), keyboardBoxRounding(keyboardBoxRounding)
    {
    }

    [[nodiscard]] ConfigKeys::TextLabelStaticType    getCaptionKey() const { return captionKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getValueKey()   const { return valueKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType         getToggleKey()  const { return toggleKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType         getModeKey()    const { return modeKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType         getKeyboardKey() const { return keyboardKey; }
    [[nodiscard]] ConfigKeys::StateColorType getKeyboardBoxBackgroundKey() const { return keyboardBoxBackgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getKeyboardBoxOutlineKey()    const { return keyboardBoxOutlineKey; }
    [[nodiscard]] int getCaptionWidth() const { return captionWidth; }
    [[nodiscard]] int getValueWidth()   const { return valueWidth; }
    [[nodiscard]] int getToggleWidth()  const { return toggleWidth; }
    [[nodiscard]] int getRowHeight()    const { return rowHeight; }
    [[nodiscard]] int getRowGap()       const { return rowGap; }
    [[nodiscard]] int   getKeyboardBoxInset()        const { return keyboardBoxInset; }
    [[nodiscard]] int   getCaptionIndent()           const { return captionIndent; }
    [[nodiscard]] float getKeyboardBoxOutlineWidth() const { return keyboardBoxOutlineWidth; }
    [[nodiscard]] float getKeyboardBoxRounding()     const { return keyboardBoxRounding; }

    /** Field-by-field equality, so the round-trip tests compare a whole config in one expression. */
    bool operator==(const VoiceSectionConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<VoiceSectionConfig>& describeFields()
    {
        static const FieldTable<VoiceSectionConfig> table {
            Fields::member("captionKey", &VoiceSectionConfig::captionKey),
            Fields::member("valueKey", &VoiceSectionConfig::valueKey),
            Fields::member("toggleKey", &VoiceSectionConfig::toggleKey),
            Fields::member("modeKey", &VoiceSectionConfig::modeKey),
            Fields::member("keyboardKey", &VoiceSectionConfig::keyboardKey),
            Fields::member("keyboardBoxBackgroundKey", &VoiceSectionConfig::keyboardBoxBackgroundKey),
            Fields::member("keyboardBoxOutlineKey", &VoiceSectionConfig::keyboardBoxOutlineKey),
            Fields::member("captionWidth", &VoiceSectionConfig::captionWidth, FieldBounds::nonNegative()),
            Fields::member("valueWidth", &VoiceSectionConfig::valueWidth, FieldBounds::nonNegative()),
            Fields::member("toggleWidth", &VoiceSectionConfig::toggleWidth, FieldBounds::nonNegative()),
            Fields::member("rowHeight", &VoiceSectionConfig::rowHeight, FieldBounds::nonNegative()),
            Fields::member("rowGap", &VoiceSectionConfig::rowGap, FieldBounds::nonNegative()),
            Fields::member("keyboardBoxInset", &VoiceSectionConfig::keyboardBoxInset, FieldBounds::nonNegative()),
            Fields::member("captionIndent", &VoiceSectionConfig::captionIndent, FieldBounds::nonNegative()),
            Fields::member("keyboardBoxOutlineWidth", &VoiceSectionConfig::keyboardBoxOutlineWidth, FieldBounds::nonNegative()),
            Fields::member("keyboardBoxRounding", &VoiceSectionConfig::keyboardBoxRounding, FieldBounds::nonNegative()),
        };

        return table;
    }

private:
    ConfigKeys::TextLabelStaticType captionKey;
    ConfigKeys::TextLabelDraggableType valueKey;
    ConfigKeys::ButtonTextType toggleKey;
    ConfigKeys::ButtonTextType modeKey;
    ConfigKeys::ButtonIconType keyboardKey;
    ConfigKeys::StateColorType keyboardBoxBackgroundKey;
    ConfigKeys::StateColorType keyboardBoxOutlineKey;
    int captionWidth;
    int valueWidth;
    int toggleWidth;
    int rowHeight;
    int rowGap;
    int keyboardBoxInset;
    int captionIndent;
    float keyboardBoxOutlineWidth;
    float keyboardBoxRounding;
};

/*
  ==============================================================================

    ConfirmPopupConfig.h

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================
/**
    Style data for a ConfirmPopupComponent: the dimmed backdrop, the centred box, its message label
    and its two buttons.

    What the popup asks and what its confirm button says are constructor content, never config data.
*/
class ConfirmPopupConfig
{
public:
    /**
        @param backdropKey     Key for the colour dimming the window behind the box.
        @param backdropOpacity Alpha applied to the backdrop colour, 0..1.
        @param backgroundKey   Key for the box's fill.
        @param outlineKey      Key for the box's border.
        @param messageKey      Key for the label showing the question.
        @param buttonKey       Key for both buttons.
        @param outlineWidth    Box outline stroke width in pixels.
        @param boxWidth        Box width in pixels, authored against the 1300x754 reference.
        @param boxHeight       Box height in pixels, authored against the 1300x754 reference.
        @param buttonWidth     Width of each button in pixels, authored against the 1300x754 reference.
        @param buttonHeight    Height of each button in pixels, authored against the 1300x754 reference.
        @param buttonGap       Pixels between the two buttons and between the button row and the message.
        @param paddingKey      Key for the band inside the box's border, or std::nullopt for none.
    */
    ConfirmPopupConfig(ConfigKeys::StateColorType backdropKey, float backdropOpacity,
                       ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                       ConfigKeys::TextLabelStaticType messageKey, ConfigKeys::ButtonTextType buttonKey,
                       float outlineWidth, int boxWidth, int boxHeight,
                       int buttonWidth, int buttonHeight, int buttonGap,
                       std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : backdropKey(backdropKey), backdropOpacity(backdropOpacity),
          backgroundKey(backgroundKey), outlineKey(outlineKey),
          messageKey(messageKey), buttonKey(buttonKey),
          outlineWidth(outlineWidth), boxWidth(boxWidth), boxHeight(boxHeight),
          buttonWidth(buttonWidth), buttonHeight(buttonHeight), buttonGap(buttonGap),
          paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType      getBackdropKey()     const { return backdropKey; }
    [[nodiscard]] float                           getBackdropOpacity() const { return backdropOpacity; }
    [[nodiscard]] ConfigKeys::StateColorType      getBackgroundKey()   const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType      getOutlineKey()      const { return outlineKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getMessageKey()      const { return messageKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType      getButtonKey()       const { return buttonKey; }
    [[nodiscard]] float getOutlineWidth() const { return outlineWidth; }
    [[nodiscard]] int   getBoxWidth()     const { return boxWidth; }
    [[nodiscard]] int   getBoxHeight()    const { return boxHeight; }
    [[nodiscard]] int   getButtonWidth()  const { return buttonWidth; }
    [[nodiscard]] int   getButtonHeight() const { return buttonHeight; }
    [[nodiscard]] int   getButtonGap()    const { return buttonGap; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const ConfirmPopupConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ConfirmPopupConfig>& describeFields()
    {
        static const FieldTable<ConfirmPopupConfig> table {
            Fields::member("backdropKey", &ConfirmPopupConfig::backdropKey),
            Fields::member("backdropOpacity", &ConfirmPopupConfig::backdropOpacity, FieldBounds { 0.0, 1.0 }),
            Fields::member("backgroundKey", &ConfirmPopupConfig::backgroundKey),
            Fields::member("outlineKey", &ConfirmPopupConfig::outlineKey),
            Fields::member("messageKey", &ConfirmPopupConfig::messageKey),
            Fields::member("buttonKey", &ConfirmPopupConfig::buttonKey),
            Fields::member("outlineWidth", &ConfirmPopupConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("boxWidth", &ConfirmPopupConfig::boxWidth, FieldBounds::nonNegative()),
            Fields::member("boxHeight", &ConfirmPopupConfig::boxHeight, FieldBounds::nonNegative()),
            Fields::member("buttonWidth", &ConfirmPopupConfig::buttonWidth, FieldBounds::nonNegative()),
            Fields::member("buttonHeight", &ConfirmPopupConfig::buttonHeight, FieldBounds::nonNegative()),
            Fields::member("buttonGap", &ConfirmPopupConfig::buttonGap, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &ConfirmPopupConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType      backdropKey;
    float                           backdropOpacity;
    ConfigKeys::StateColorType      backgroundKey;
    ConfigKeys::StateColorType      outlineKey;
    ConfigKeys::TextLabelStaticType messageKey;
    ConfigKeys::ButtonTextType      buttonKey;
    float outlineWidth;
    int   boxWidth;
    int   boxHeight;
    int   buttonWidth;
    int   buttonHeight;
    int   buttonGap;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};

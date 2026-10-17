/*
  ==============================================================================

    EffectsCanvasConfig.h
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Core/Reflection/FieldTable.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/**
    Layout data for the EffectsCanvasComponent: the face and popup it builds, its menus and buttons, and
    the colours it paints cables, the marquee and toasts in.
*/
class EffectsCanvasConfig
{
public:
    /** Every field, in declaration order. */
    EffectsCanvasConfig(ConfigKeys::EffectFaceType faceKey, ConfigKeys::NodePopupType nodePopupKey, ConfigKeys::MenuDropdownType addMenuKey, ConfigKeys::ButtonTextType viewButtonKey, ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType cableKey, ConfigKeys::StateColorType cableSilencedKey, ConfigKeys::StateColorType cableSoloedKey, ConfigKeys::StateColorType cableDeleteKey, ConfigKeys::StateColorType marqueeKey, ConfigKeys::StateColorType toastKey, float cableWidth, int viewButtonWidth, int viewButtonHeight, int fitMargin, int toastMs)
        : faceKey(faceKey), nodePopupKey(nodePopupKey), addMenuKey(addMenuKey), viewButtonKey(viewButtonKey), backgroundKey(backgroundKey), cableKey(cableKey), cableSilencedKey(cableSilencedKey), cableSoloedKey(cableSoloedKey), cableDeleteKey(cableDeleteKey), marqueeKey(marqueeKey), toastKey(toastKey), cableWidth(cableWidth), viewButtonWidth(viewButtonWidth), viewButtonHeight(viewButtonHeight), fitMargin(fitMargin), toastMs(toastMs)
    {
    }

    /** The face every effect is drawn as. */
    [[nodiscard]] ConfigKeys::EffectFaceType getFaceKey() const { return faceKey; }

    /** The popup a hovered node opens. */
    [[nodiscard]] ConfigKeys::NodePopupType getNodePopupKey() const { return nodePopupKey; }

    /** The right-click add menu. */
    [[nodiscard]] ConfigKeys::MenuDropdownType getAddMenuKey() const { return addMenuKey; }

    /** The Fit and 100% buttons. */
    [[nodiscard]] ConfigKeys::ButtonTextType getViewButtonKey() const { return viewButtonKey; }

    /** The canvas fill. */
    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }

    /** A sounding cable. */
    [[nodiscard]] ConfigKeys::StateColorType getCableKey() const { return cableKey; }

    /** A muted cable, or one a solo silences. */
    [[nodiscard]] ConfigKeys::StateColorType getCableSilencedKey() const { return cableSilencedKey; }

    /** A soloed cable. */
    [[nodiscard]] ConfigKeys::StateColorType getCableSoloedKey() const { return cableSoloedKey; }

    /** The cable Alt+click would delete. */
    [[nodiscard]] ConfigKeys::StateColorType getCableDeleteKey() const { return cableDeleteKey; }

    /** The marquee fill and outline. */
    [[nodiscard]] ConfigKeys::StateColorType getMarqueeKey() const { return marqueeKey; }

    /** A toast text. */
    [[nodiscard]] ConfigKeys::StateColorType getToastKey() const { return toastKey; }

    /** A cable stroke width at 100 % zoom. */
    [[nodiscard]] float getCableWidth() const { return cableWidth; }

    /** Each view button width. */
    [[nodiscard]] int getViewButtonWidth() const { return viewButtonWidth; }

    /** Each view button height. */
    [[nodiscard]] int getViewButtonHeight() const { return viewButtonHeight; }

    /** The canvas margin Fit leaves around every face. */
    [[nodiscard]] int getFitMargin() const { return fitMargin; }

    /** How long a toast shows. */
    [[nodiscard]] int getToastMs() const { return toastMs; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const EffectsCanvasConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<EffectsCanvasConfig>& describeFields()
    {
        static const FieldTable<EffectsCanvasConfig> table {
            Fields::member("faceKey", &EffectsCanvasConfig::faceKey),
            Fields::member("nodePopupKey", &EffectsCanvasConfig::nodePopupKey),
            Fields::member("addMenuKey", &EffectsCanvasConfig::addMenuKey),
            Fields::member("viewButtonKey", &EffectsCanvasConfig::viewButtonKey),
            Fields::member("backgroundKey", &EffectsCanvasConfig::backgroundKey),
            Fields::member("cableKey", &EffectsCanvasConfig::cableKey),
            Fields::member("cableSilencedKey", &EffectsCanvasConfig::cableSilencedKey),
            Fields::member("cableSoloedKey", &EffectsCanvasConfig::cableSoloedKey),
            Fields::member("cableDeleteKey", &EffectsCanvasConfig::cableDeleteKey),
            Fields::member("marqueeKey", &EffectsCanvasConfig::marqueeKey),
            Fields::member("toastKey", &EffectsCanvasConfig::toastKey),
            Fields::member("cableWidth", &EffectsCanvasConfig::cableWidth, FieldBounds::nonNegative()),
            Fields::member("viewButtonWidth", &EffectsCanvasConfig::viewButtonWidth, FieldBounds::nonNegative()),
            Fields::member("viewButtonHeight", &EffectsCanvasConfig::viewButtonHeight, FieldBounds::nonNegative()),
            Fields::member("fitMargin", &EffectsCanvasConfig::fitMargin, FieldBounds::nonNegative()),
            Fields::member("toastMs", &EffectsCanvasConfig::toastMs, FieldBounds::nonNegative()),
        };

        return table;
    }

private:
    ConfigKeys::EffectFaceType faceKey;
    ConfigKeys::NodePopupType nodePopupKey;
    ConfigKeys::MenuDropdownType addMenuKey;
    ConfigKeys::ButtonTextType viewButtonKey;
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType cableKey;
    ConfigKeys::StateColorType cableSilencedKey;
    ConfigKeys::StateColorType cableSoloedKey;
    ConfigKeys::StateColorType cableDeleteKey;
    ConfigKeys::StateColorType marqueeKey;
    ConfigKeys::StateColorType toastKey;
    float cableWidth;
    int viewButtonWidth;
    int viewButtonHeight;
    int fitMargin;
    int toastMs;
};

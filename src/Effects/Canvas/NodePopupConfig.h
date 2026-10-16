/*
  ==============================================================================

    NodePopupConfig.h
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Core/Reflection/FieldTable.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/**
    Layout data for a NodePopupComponent: the widget keys one cable row is built from and the row size.
*/
class NodePopupConfig
{
public:
    /** Every field, in declaration order. */
    NodePopupConfig(ConfigKeys::PanelType panelKey, ConfigKeys::KnobType knobKey, ConfigKeys::ButtonTextType toggleKey, ConfigKeys::ButtonIconType deleteKey, ConfigKeys::TextLabelStaticType labelKey, int width, int rowHeight, int hoverDelayMs)
        : panelKey(panelKey), knobKey(knobKey), toggleKey(toggleKey), deleteKey(deleteKey), labelKey(labelKey), width(width), rowHeight(rowHeight), hoverDelayMs(hoverDelayMs)
    {
    }

    /** The headerless panel the popup is drawn as. */
    [[nodiscard]] ConfigKeys::PanelType getPanelKey() const { return panelKey; }

    /** Each row gain knob. */
    [[nodiscard]] ConfigKeys::KnobType getKnobKey() const { return knobKey; }

    /** Each row mute and solo toggle. */
    [[nodiscard]] ConfigKeys::ButtonTextType getToggleKey() const { return toggleKey; }

    /** Each row delete button. */
    [[nodiscard]] ConfigKeys::ButtonIconType getDeleteKey() const { return deleteKey; }

    /** Each row label naming the cable other end. */
    [[nodiscard]] ConfigKeys::TextLabelStaticType getLabelKey() const { return labelKey; }

    /** The popup width in pixels. */
    [[nodiscard]] int getWidth() const { return width; }

    /** One cable row height in pixels. */
    [[nodiscard]] int getRowHeight() const { return rowHeight; }

    /** How long the pointer rests on a node before the popup opens. */
    [[nodiscard]] int getHoverDelayMs() const { return hoverDelayMs; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const NodePopupConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<NodePopupConfig>& describeFields()
    {
        static const FieldTable<NodePopupConfig> table {
            Fields::member("panelKey", &NodePopupConfig::panelKey),
            Fields::member("knobKey", &NodePopupConfig::knobKey),
            Fields::member("toggleKey", &NodePopupConfig::toggleKey),
            Fields::member("deleteKey", &NodePopupConfig::deleteKey),
            Fields::member("labelKey", &NodePopupConfig::labelKey),
            Fields::member("width", &NodePopupConfig::width, FieldBounds::nonNegative()),
            Fields::member("rowHeight", &NodePopupConfig::rowHeight, FieldBounds::nonNegative()),
            Fields::member("hoverDelayMs", &NodePopupConfig::hoverDelayMs, FieldBounds::nonNegative()),
        };

        return table;
    }

private:
    ConfigKeys::PanelType panelKey;
    ConfigKeys::KnobType knobKey;
    ConfigKeys::ButtonTextType toggleKey;
    ConfigKeys::ButtonIconType deleteKey;
    ConfigKeys::TextLabelStaticType labelKey;
    int width;
    int rowHeight;
    int hoverDelayMs;
};
